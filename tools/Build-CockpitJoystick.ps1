param(
    [ValidateSet('CockpitJoystick', 'CockpitLEDFade')]
    [string]$Example = 'CockpitJoystick',
    [string]$OutputDirectory = "$env:LOCALAPPDATA\SBC\$Example",
    [string]$ArduinoCli = "${env:ProgramFiles}\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$platform = "$env:LOCALAPPDATA\Arduino15\packages\teensy\hardware\avr\1.62.0"
if (!(Test-Path "$platform\boards.txt")) { throw 'Install Teensy 1.62.0 with Arduino Boards Manager first.' }
$scratch = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid()))
$previous = $env:ARDUINO_DIRECTORIES_USER
try {
    $env:ARDUINO_DIRECTORIES_USER = $scratch.FullName
    $board = New-Item -ItemType Directory -Force -Path "$scratch\hardware\sbc\avr"
    Copy-Item "$platform\boards.txt", "$platform\platform.txt" $board
    New-Item -ItemType Directory "$board\cores" | Out-Null
    Copy-Item "$platform\cores\teensy4" "$board\cores" -Recurse
    $header = "$board\cores\teensy4\usb_desc.h"
    $text = [IO.File]::ReadAllText($header)
    $pattern = [regex]'(?ms)(^#elif defined\(USB_SERIAL_HID\)\s*$(?:(?!^#el|^#endif).)*?^\s*#define JOYSTICK_SIZE\s+)12\b'
    if ($pattern.Matches($text).Count -ne 1) { throw 'Unexpected Teensy serial HID layout; no build performed.' }
    [IO.File]::WriteAllText($header, $pattern.Replace($text, '${1}64'))
    $sketch = Join-Path $root "examples\$Example"
    & $ArduinoCli compile --fqbn sbc:avr:teensy41:usb=serialhid --build-path "$scratch\build" --output-dir $OutputDirectory --library $root --libraries "$platform\libraries" $sketch
    if ($LASTEXITCODE) { throw "Firmware build failed ($LASTEXITCODE)." }
    Write-Output "Firmware: $OutputDirectory\$Example.ino.hex"
} finally {
    $env:ARDUINO_DIRECTORIES_USER = $previous
    Remove-Item -LiteralPath $scratch.FullName -Recurse -Force
}
