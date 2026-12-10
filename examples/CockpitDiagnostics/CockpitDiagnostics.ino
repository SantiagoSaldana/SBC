#include <SBC.h>

USBHost host;
SBCController cockpit(host);
// The SBC driver needs IN and OUT pipes in addition to the host's control pipe.
alignas(32) Pipe_t cockpitPipes[2];
alignas(32) Transfer_t cockpitTransfers[8];

struct Sample {
  uint32_t number;
  uint32_t length;
  uint16_t left, middle, right;
  int8_t gear;
  uint8_t tuner;
  bool toggles[5];
  uint8_t raw[SBCController::rawControlDataLength];
};

volatile Sample latest;
const ButtonEnum switches[] = {
  ButtonEnum::ToggleFilterControl, ButtonEnum::ToggleOxygenSupply,
  ButtonEnum::ToggleFuelFlowRate, ButtonEnum::ToggleBufferMaterial,
  ButtonEnum::ToggleVTLocation
};

void capture(const Transfer_t *transfer) {
  ++latest.number;
  latest.length = transfer->length - ((transfer->qtd.token >> 16) & 0x7fff);
  if (latest.length < sizeof(latest.raw)) return;

  const uint8_t *bytes = static_cast<const uint8_t *>(transfer->buffer);
  for (unsigned i = 0; i < sizeof(latest.raw); ++i) latest.raw[i] = bytes[i];
  latest.left = cockpit.getLeftPedal();
  latest.middle = cockpit.getMiddlePedal();
  latest.right = cockpit.getRightPedal();
  latest.gear = cockpit.getGearLever();
  latest.tuner = cockpit.getTunerDial();
  for (unsigned i = 0; i < 5; ++i) latest.toggles[i] = cockpit.getButtonState(switches[i]);
}

void setup() {
  Serial.begin(115200);
  host.contribute_Pipes(cockpitPipes, sizeof(cockpitPipes) / sizeof(Pipe_t));
  host.contribute_Transfers(cockpitTransfers, sizeof(cockpitTransfers) / sizeof(Transfer_t));
  cockpit.data_received = capture;
  host.begin();
}

void loop() {
  host.Task();
  static elapsedMillis sincePrint;
  if (!Serial || sincePrint < 250) return;
  sincePrint = 0;

  // Keep the decoded fields and the raw evidence from the same USB transfer.
  Sample s;
  noInterrupts();
  s.number = latest.number;
  s.length = latest.length;
  s.left = latest.left;
  s.middle = latest.middle;
  s.right = latest.right;
  s.gear = latest.gear;
  s.tuner = latest.tuner;
  for (unsigned i = 0; i < 5; ++i) s.toggles[i] = latest.toggles[i];
  for (unsigned i = 0; i < sizeof(s.raw); ++i) s.raw[i] = latest.raw[i];
  interrupts();

  if (!s.number) {
    Serial.println(cockpit ? "Cockpit claimed; waiting for first input report"
                           : "Cockpit not claimed by SBC driver");
    return;
  }
  Serial.printf("report=%lu bytes=%lu", (unsigned long)s.number, (unsigned long)s.length);
  if (s.length < sizeof(s.raw)) {
    Serial.println(" short report; not decoded");
    return;
  }
  Serial.printf(" left=%u middle=%u right=%u gear=%d tuner=%u filter=%d oxygen=%d fuel=%d buffer=%d vt=%d raw=",
                s.left, s.middle, s.right, s.gear, s.tuner, s.toggles[0], s.toggles[1],
                s.toggles[2], s.toggles[3], s.toggles[4]);
  for (unsigned i = 0; i < sizeof(s.raw); ++i) Serial.printf("%02X ", s.raw[i]);
  Serial.println();
}
