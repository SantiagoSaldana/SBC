# Steel Battalion Controller Library for Arduino
[![arduino-library-badge](https://www.ardu-badge.com/badge/SBC.svg?)](https://www.ardu-badge.com/SBC)

Allows communications with a Steel Battalion Controller using a Teensy 4.0 or 4.1

Requires an original XBOX -> USB adapter.  Make sure it is no longer than 3 ft.

Additionally the library currently only works when plugged in directly into a computer.  It does NOT work when plugged in through a USB hub.
This seems to be a power negotiation issue, but I have not been able to resolve it.  Also will not work if a hub is used between the Teensy and the controller.


## Button LED fade example

[CockpitLEDFade](examples/CockpitLEDFade/CockpitLEDFade.ino) retains the 64-byte
CockpitJoystick mapping and additionally lights each supported button while held,
then fades its LED to off over one second after release. The controller has 16
brightness levels, so the fade is stepped. Matching LEDs cover Eject through
Comm5; the library continues to manage the shifter indicator.


## Testing missing cockpit inputs on Windows 11

The [HIDJoystick example](examples/HIDJoystick/HIDJoystick.ino) sends six axes
and buttons 1-32 to Windows. It sends the left pedal, but not the middle or
right pedal, gear value, tuner dial, or five toggles (library button indices 34-38).
`joy.cpl` cannot establish whether the Teensy receives those inputs.

1. Note your working sketch and **Tools > USB Type** so you can restore them.
   Keep the cockpit connected to the Teensy's USB **host** port and the Teensy's
   programming USB port connected directly to the PC. Avoid hubs on either side.
2. Open [CockpitDiagnostics.ino](examples/CockpitDiagnostics/CockpitDiagnostics.ino)
   in Arduino IDE with the same SBC library and Teensy board package as your
   working sketch. Choose **Tools > Board > Teensy 4.1**, **USB Type > Serial**,
   select the Teensy port and upload. This temporarily replaces the joystick sketch;
   no joystick is expected in `joy.cpl` during this test.
3. Open **Tools > Serial Monitor**, select the Teensy's new serial port if it
   changed, and choose **115200**. Each line samples the latest report, four
   times per second. Check that `report=` advances while you move a control.
   A blank monitor suggests checking the port and USB Type first. If you see
   `Cockpit not claimed by SBC driver`, leave the monitor open, unplug and
   reconnect the cockpit at the Teensy's host port, and save the startup lines.
   `Cockpit claimed; waiting for first input report` means the driver attached
   but no input callback has run yet. Neither message, a frozen counter during
   movement, nor `short report` is evidence of a bad pedal: check the direct connections, reset
   the Teensy with the cockpit attached (power-cycle, not the Program button),
   and retry. Verify the known-working left pedal before testing the others.
4. Save a resting line. Slowly press and release **one pedal at a time**, holding
   halfway and at full travel for a second each. Look for a repeatable sweep in
   the matching `left`, `middle` (brake), or `right` (accelerator) field. These
   are 10-bit readings (0-1023); exact endpoints are not required.
5. Hold each shifter detent for a second. Expected `gear`: R = -2, N = -1,
   then 1 through 5. Flip each toggle on and off independently; `filter`,
   `oxygen`, `fuel`, `buffer`, and `vt` should each change between 0 and 1
   and stay there until flipped back. Turn the tuner clockwise one detent at a
   time, pausing at each. Expected `tuner`: 0 at 9 o'clock, 12 at 6 o'clock,
   then 13-15 through the unmarked sector before wrapping to 0.
6. Copy labeled before/after lines, including `raw=` (first 26 bytes in hex),
   for any failure. Repeat the motion to distinguish it from idle pedal noise.
   If the matching decoded field changes correctly, capture works: the next
   change belongs in the Windows-facing HID mapping/report, not the cockpit
   reader. If raw bytes track the control but the field is flat or the wrong
   field moves, investigate decoding on a follow-up branch. If neither changes
   while the left pedal works, check cockpit/pedal connections before changing HID.
7. Restore your original USB Type and upload the original sketch. Run `joy.cpl`
   again to verify the original joystick behavior.

## Expanded joystick for Godot 4.7 .NET (Windows)

[CockpitJoystick](examples/CockpitJoystick/CockpitJoystick.ino) sends one 64-byte HID
report per cockpit sample. Godot 4.7's [SDL joystick backend](https://github.com/godotengine/godot/blob/4.7/drivers/sdl/joypad_sdl.cpp)
forwards raw joystick events; its [limits](https://github.com/godotengine/godot/blob/4.7/core/input/input_enums.h)
are 128 buttons and 10 axes. This mapping uses 62 buttons and the first eight
HID axes. Use the Teensy as an unmapped joystick, not an emulated Xbox pad:
SDL gamepad mappings and Steam Input may hide the extra controls.

1. With Arduino IDE 2 and Teensy 1.62.0 installed, open PowerShell in this
   repository and run `& .\tools\Build-CockpitJoystick.ps1`. The script copies
   the core to a temporary directory and selects its built-in 64-byte report
   for **Serial + Keyboard + Mouse + Joystick**. It does not flash the board or
   modify installed packages. The normal Arduino IDE Upload button uses the
   stock 12-byte report and is not the build path for this example.
2. In Teensy Loader, disable **Auto**, select **File > Open HEX File**, and
   open `%LOCALAPPDATA%\SBC\CockpitJoystick\CockpitJoystick.ino.hex`. With the
   cockpit connected, briefly press the Teensy's Program button, click **Program**,
   then **Reboot**. To roll back, upload the original HIDJoystick sketch from
   Arduino IDE using its original USB Type.
3. Start a focused Godot test scene with the cockpit connected. Add this method
   to a C# Node script attached to the scene, run it, and watch **Output**:

   ```csharp
   public override void _Input(Godot.InputEvent e)
   {
       if (e is Godot.InputEventJoypadButton b)
           Godot.GD.Print($"device={b.Device} button={(int)b.ButtonIndex} pressed={b.Pressed}");
       else if (e is Godot.InputEventJoypadMotion m)
           Godot.GD.Print($"device={m.Device} axis={(int)m.Axis} value={m.AxisValue:F2}");
   }
   ```

4. Move each analog control separately. Expect eight independent axes: aiming
   X/Y, rotation Z, brake Rx, accelerator Ry, left pedal Rz, and sight X/Y on
   sliders 1/2. Bind the numeric axis IDs **observed in the game**; Windows/SDL
   can order axes differently. For buttons, Godot indices start at zero:

   | Control | HID button | Expected raw Godot index |
   |---|---:|---:|
   | Physical buttons and switches | 1-39 | 0-38 (toggles 34-38) |
   | Gear R, N, 1 through 5 | 40-46 | 39-45 |
   | Tuner 0 through 15 | 47-62 | 46-61 |

   Move the shifter and tuner after starting the scene. Each should release
   the previous position and press the new one. Confirm tuner position 15
   produces index 61. If only standard gamepad events appear, test outside
   Steam and remove any custom gamepad mapping for this device. Use these game
   events, not the number of controls drawn in `joy.cpl`, as the acceptance test.

## License

Copyright (c) 2010 Arduino LLC. All right reserved.

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301 USA

## Godot input binding reference

This is the expected **raw, zero-based Godot** layout for [CockpitJoystick](examples/CockpitJoystick/CockpitJoystick.ino), not the stock HIDJoystick or XInput sketch. USB HID button numbers are one higher. Names for indices 0-38 below come directly from [ButtonEnum](src/SBC.h); they identify physical controls, not mandatory game action names.

| Godot index | Controls, in ascending index order |
|---|---|
| 0-2 | `RightJoyMainWeapon`, `RightJoyFire`, `RightJoyLockOn` |
| 3-6 | `Eject`, `CockpitHatch`, `Ignition`, `Start` |
| 7-10 | `MultiMonOpenClose`, `MultiMonMapZoomInOut`, `MultiMonModeSelect`, `MultiMonSubMonitor` |
| 11-15 | `MainMonZoomIn`, `MainMonZoomOut`, `FunctionFSS`, `FunctionManipulator`, `FunctionLineColorChange` |
| 16-21 | `Washing`, `Extinguisher`, `Chaff`, `FunctionTankDetach`, `FunctionOverride`, `FunctionNightScope` |
| 22-27 | `FunctionF1`, `FunctionF2`, `FunctionF3`, `WeaponConMain`, `WeaponConSub`, `WeaponConMagazine` |
| 28-33 | `Comm1`, `Comm2`, `Comm3`, `Comm4`, `Comm5`, `LeftJoySightChange` |
| 34-38 | `ToggleFilterControl`, `ToggleOxygenSupply`, `ToggleFuelFlowRate`, `ToggleBufferMaterial`, `ToggleVTLocation` |
| 39-45 | Shifter: R, N, 1, 2, 3, 4, 5 |
| 46-61 | Tuner: position = index minus 46 (0-15) |

- **Device selection:** Use `Input.GetConnectedJoypads()` to list devices and `Input.GetJoyName(id)` / `Input.GetJoyGuid(id)` to help the player identify the Teensy. Do not assume device 0 or persist its runtime ID. Filter events by the selected `Device`; on disconnect, clear held inputs and resolve the device again on reconnect.
- **Momentary buttons (0-33):** Bind the numeric `ButtonIndex` to the game's named InputMap actions. For example, a cockpit Start binding uses `new InputEventJoypadButton { Device = id, ButtonIndex = (JoyButton)6 }`. Use press edges for one-shot commands and held state for continuous actions.
- **Maintained controls (34-61):** A physical toggle sets a boolean; assign `Pressed` rather than inverting game state on each press. Gear and tuner each hold one button at a time. On press, assign the corresponding absolute value; a release is **not** a shift to neutral or a tuner step. Neutral is its own button, index 40. On scene entry or reconnect, read held states with `Input.IsJoyButtonPressed(id, (JoyButton)index)` after input arrives, so a switch already on does not need to be cycled. If no selector position is held yet, leave it unknown.
- **Analog controls:** Bind eight numeric `JoyAxis` IDs using the movement test above: aim X/Y (HID X/Y), rotation (Z), brake (Rx), accelerator (Ry), left pedal (Rz), sight X/Y (sliders 1/2). Do not infer the actual Godot indices from these HID names or from Xbox stick/trigger enums. Record the sign and resting value of each axis. Read continuous values with `Input.GetJoyAxis(id, (JoyAxis)index)`. For a pedal, measure `released` and `full` separately, then use `Mathf.Clamp((value - released) / (full - released), 0f, 1f)`; reject calibration if the endpoints are indistinguishable. This handles reversed travel without discarding half the pedal range.

**Handoff from the hardware test:** Give the game agent the observed device name/GUID, the eight measured axis IDs with direction and endpoints, and the game's existing action names. The table is the firmware contract; the monitor test confirms cockpit capture, not Windows/SDL ordering. In the game, verify both pedals can be held independently, a toggle stays on across scene entry, and tuner position 15 reports index 61.
