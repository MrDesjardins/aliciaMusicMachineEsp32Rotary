# Compile and upload the Audiobook Knob firmware.
#
# Usage (from a PowerShell window in this folder):
#   .\upload.ps1                 # compile + upload to COM4
#   .\upload.ps1 -Port COM7      # use a different port
#   .\upload.ps1 -CompileOnly    # just check that the code compiles
#   .\upload.ps1 -Monitor        # compile + upload + watch serial output
#
# Requires the Arduino IDE to be installed (it bundles the arduino-cli tool
# this script uses), with the esp32 board package and the libraries from
# README.md already installed.

param(
    [string]$Port = "COM4",
    [switch]$CompileOnly,
    [switch]$Monitor
)

$ErrorActionPreference = "Stop"

# Board settings (same as the Tools menu values listed in README.md)
$Fqbn = "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,CDCOnBoot=cdc"
$Sketch = $PSScriptRoot

# Find arduino-cli: prefer one on PATH, else use the Arduino IDE's bundled copy
$Cli = (Get-Command arduino-cli -ErrorAction SilentlyContinue).Source
if (-not $Cli) {
    $Cli = Join-Path $env:LOCALAPPDATA "Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
}
if (-not (Test-Path $Cli)) {
    Write-Error "arduino-cli not found. Install the Arduino IDE first (see README.md)."
}

Write-Host ">> Compiling..." -ForegroundColor Cyan
& $Cli compile --fqbn $Fqbn $Sketch
if ($LASTEXITCODE -ne 0) { Write-Error "Compile failed." }

if ($CompileOnly) {
    Write-Host ">> Compile OK (upload skipped)." -ForegroundColor Green
    exit 0
}

Write-Host ">> Uploading to $Port..." -ForegroundColor Cyan
& $Cli upload -p $Port --fqbn $Fqbn $Sketch
if ($LASTEXITCODE -ne 0) {
    Write-Error "Upload failed. Is the device plugged into $Port? If it won't connect, hold the BOOT button while the upload starts."
}

Write-Host ">> Done! The device is restarting." -ForegroundColor Green

if ($Monitor) {
    Write-Host ">> Serial monitor (Ctrl+C to quit):" -ForegroundColor Cyan
    & $Cli monitor -p $Port --config 115200
}
