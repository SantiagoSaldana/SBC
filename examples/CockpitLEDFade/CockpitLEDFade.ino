#include <SBC.h>

#if !defined(JOYSTICK_SIZE) || JOYSTICK_SIZE != 64
#error Build this example with tools/Build-CockpitJoystick.ps1 -Example CockpitLEDFade (64-byte joystick profile).
#else

USBHost host;
SBCController cockpit(host);
alignas(32) Pipe_t cockpitPipes[2];
alignas(32) Transfer_t cockpitTransfers[8];

uint16_t axis16(unsigned value) {
  return (value << 6) | (value >> 4);
}

struct ButtonLED {
  ButtonEnum button;
  ControllerLEDEnum led;
  bool pressed;
  bool fading;
  uint8_t intensity;
  uint32_t releasedAt;
};

ButtonLED buttonLEDs[] = {
  {ButtonEnum::Eject, ControllerLEDEnum::Eject},
  {ButtonEnum::CockpitHatch, ControllerLEDEnum::CockpitHatch},
  {ButtonEnum::Ignition, ControllerLEDEnum::Ignition},
  {ButtonEnum::Start, ControllerLEDEnum::Start},
  {ButtonEnum::MultiMonOpenClose, ControllerLEDEnum::OpenClose},
  {ButtonEnum::MultiMonMapZoomInOut, ControllerLEDEnum::MapZoomInOut},
  {ButtonEnum::MultiMonModeSelect, ControllerLEDEnum::ModeSelect},
  {ButtonEnum::MultiMonSubMonitor, ControllerLEDEnum::SubMonitorModeSelect},
  {ButtonEnum::MainMonZoomIn, ControllerLEDEnum::MainMonitorZoomIn},
  {ButtonEnum::MainMonZoomOut, ControllerLEDEnum::MainMonitorZoomOut},
  {ButtonEnum::FunctionFSS, ControllerLEDEnum::ForecastShootingSystem},
  {ButtonEnum::FunctionManipulator, ControllerLEDEnum::Manipulator},
  {ButtonEnum::FunctionLineColorChange, ControllerLEDEnum::LineColorChange},
  {ButtonEnum::Washing, ControllerLEDEnum::Washing},
  {ButtonEnum::Extinguisher, ControllerLEDEnum::Extinguisher},
  {ButtonEnum::Chaff, ControllerLEDEnum::Chaff},
  {ButtonEnum::FunctionTankDetach, ControllerLEDEnum::TankDetach},
  {ButtonEnum::FunctionOverride, ControllerLEDEnum::Override},
  {ButtonEnum::FunctionNightScope, ControllerLEDEnum::NightScope},
  {ButtonEnum::FunctionF1, ControllerLEDEnum::F1},
  {ButtonEnum::FunctionF2, ControllerLEDEnum::F2},
  {ButtonEnum::FunctionF3, ControllerLEDEnum::F3},
  {ButtonEnum::WeaponConMain, ControllerLEDEnum::MainWeaponControl},
  {ButtonEnum::WeaponConSub, ControllerLEDEnum::SubWeaponControl},
  {ButtonEnum::WeaponConMagazine, ControllerLEDEnum::MagazineChange},
  {ButtonEnum::Comm1, ControllerLEDEnum::Comm1},
  {ButtonEnum::Comm2, ControllerLEDEnum::Comm2},
  {ButtonEnum::Comm3, ControllerLEDEnum::Comm3},
  {ButtonEnum::Comm4, ControllerLEDEnum::Comm4},
  {ButtonEnum::Comm5, ControllerLEDEnum::Comm5}
};

const uint32_t fadeDurationMs = 500;
bool initializeLEDs = true;

void updateButtonLEDs() {
  bool refreshLEDs = initializeLEDs;
  if (initializeLEDs) {
    for (unsigned i = 0; i < sizeof(buttonLEDs) / sizeof(buttonLEDs[0]); ++i) {
      cockpit.SetLEDState(buttonLEDs[i].led, 0, false);
      buttonLEDs[i].intensity = 0;
    }
    initializeLEDs = false;
  }

  const uint32_t now = millis();
  for (unsigned i = 0; i < sizeof(buttonLEDs) / sizeof(buttonLEDs[0]); ++i) {
    ButtonLED &buttonLED = buttonLEDs[i];
    const bool pressed = cockpit.getButtonState(buttonLED.button);
    if (pressed == buttonLED.pressed) continue;

    buttonLED.pressed = pressed;
    if (pressed) {
      buttonLED.fading = false;
      buttonLED.intensity = cockpit.maxLightIntensity;
      cockpit.SetLEDState(buttonLED.led, buttonLED.intensity, false);
      refreshLEDs = true;
    } else {
      buttonLED.releasedAt = now;
      buttonLED.fading = true;
    }
  }

  if (refreshLEDs) cockpit.RefreshLEDState();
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

  updateButtonLEDs();
}

void updateFades() {
  const uint32_t now = millis();
  bool refreshLEDs = false;

  for (unsigned i = 0; i < sizeof(buttonLEDs) / sizeof(buttonLEDs[0]); ++i) {
    ButtonLED &buttonLED = buttonLEDs[i];
    if (!buttonLED.fading) continue;

    const uint32_t elapsed = now - buttonLED.releasedAt;
    const uint8_t intensity = elapsed >= fadeDurationMs
      ? 0
      : (cockpit.maxLightIntensity * (fadeDurationMs - elapsed)) / fadeDurationMs;
    if (intensity != buttonLED.intensity) {
      buttonLED.intensity = intensity;
      cockpit.SetLEDState(buttonLED.led, intensity, false);
      refreshLEDs = true;
    }
    if (elapsed >= fadeDurationMs) buttonLED.fading = false;
  }

  if (refreshLEDs) cockpit.RefreshLEDState();
}

void setup() {
  host.contribute_Pipes(cockpitPipes, 2);
  host.contribute_Transfers(cockpitTransfers, 8);
  Joystick.useManualSend(true);
  for (int i = 1; i <= 4; ++i) Joystick.hat(i, 360);
  cockpit.data_received = sendCockpit;
  host.begin();
}

void loop() {
  host.Task();
  updateFades();
}
#endif
