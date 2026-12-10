#include <SBC.h>

#if !defined(JOYSTICK_SIZE) || JOYSTICK_SIZE != 64
#error Build this example with tools/Build-CockpitJoystick.ps1 (64-byte joystick profile).
#else

USBHost host;
SBCController cockpit(host);
alignas(32) Pipe_t cockpitPipes[2];
alignas(32) Transfer_t cockpitTransfers[8];

uint16_t axis16(unsigned value) {
  return (value << 6) | (value >> 4);
}

void sendCockpit(const Transfer_t *transfer) {
  if (transfer->length - ((transfer->qtd.token >> 16) & 0x7fff) < SBCController::rawControlDataLength) return;
  Joystick.X(axis16(cockpit.getAimingX()));
  Joystick.Y(axis16(cockpit.getAimingY()));
  Joystick.Z(axis16(cockpit.getRotationLever() + 512));
  Joystick.Xrotate(axis16(cockpit.getMiddlePedal()));
  Joystick.Yrotate(axis16(cockpit.getRightPedal()));
  Joystick.Zrotate(axis16(cockpit.getLeftPedal()));
  Joystick.slider(1, axis16(cockpit.getSightChangeX() + 512));
  Joystick.slider(2, axis16(cockpit.getSightChangeY() + 512));

  for (int i = 0; i < cockpit.getTotalButtons(); ++i)
    Joystick.button(i + 1, cockpit.getButtonState(i));
  const int gears[] = {-2, -1, 1, 2, 3, 4, 5};
  for (int i = 0; i < 7; ++i) Joystick.button(40 + i, cockpit.getGearLever() == gears[i]);
  for (int i = 0; i < 16; ++i) Joystick.button(47 + i, cockpit.getTunerDial() == i);
  Joystick.send_now();
}

void setup() {
  host.contribute_Pipes(cockpitPipes, 2);
  host.contribute_Transfers(cockpitTransfers, 8);
  Joystick.useManualSend(true);
  for (int i = 1; i <= 4; ++i) Joystick.hat(i, 360); // Neutral on the 64-byte Teensy profile.
  cockpit.data_received = sendCockpit;
  host.begin();
}

void loop() {
  host.Task();
}
#endif
