# Compile and upload the Audiobook Knob firmware.
#
# Usage (from a PowerShell window in this folder):
#   .\upload.ps1                 # compile + upload to COM4 (amber theme)
#   .\upload.ps1 -Theme Cyan     # compile + upload with cyan accent theme
#   .\upload.ps1 -Port COM7      # use a different port
#   .\upload.ps1 -CompileOnly    # just check that the code compiles
#   .\upload.ps1 -Monitor        # compile + upload + watch serial output
#
# Requires the Arduino IDE to be installed (it bundles the arduino-cli tool
# this script uses). Board settings and libraries come from sketch.yaml and
# are downloaded automatically on the first compile.

param(
    [string]$Port = "COM4",
    [ValidateSet("Amber", "Cyan")]
    [string]$Theme = "Amber",
    [switch]$CompileOnly,
    [switch]$Monitor
)

$ErrorActionPreference = "Stop"

$Sketch = $PSScriptRoot

# Find arduino-cli: prefer one on PATH, else use the Arduino IDE's bundled copy
$Cli = (Get-Command arduino-cli -ErrorAction SilentlyContinue).Source
if (-not $Cli) {
    $Cli = Join-Path $env:LOCALAPPDATA "Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
}
if (-not (Test-Path $Cli)) {
    Write-Error "arduino-cli not found. Install the Arduino IDE first (see README.md)."
}

$CompileArgs = @("compile")
if ($Theme -eq "Cyan") {
    $CompileArgs += @("--build-property", "compiler.cpp.extra_flags=-DTHEME_CYAN")
}
$CompileArgs += $Sketch

Write-Host ">> Compiling ($Theme theme, using sketch.yaml)..." -ForegroundColor Cyan
& $Cli @CompileArgs
if ($LASTEXITCODE -ne 0) { Write-Error "Compile failed." }

if ($CompileOnly) {
    Write-Host ">> Compile OK (upload skipped)." -ForegroundColor Green
    exit 0
}

$UploadArgs = @("upload", "-p", $Port, $Sketch)

Write-Host ">> Uploading to $Port ($Theme theme)..." -ForegroundColor Cyan
& $Cli @UploadArgs
if ($LASTEXITCODE -ne 0) {
    Write-Error "Upload failed. Is the device plugged into $Port? If it won't connect, hold the BOOT button while the upload starts."
}

Write-Host ">> Done! The device is restarting." -ForegroundColor Green

if ($Monitor) {
    Write-Host ">> Serial monitor (Ctrl+C to quit):" -ForegroundColor Cyan
    & $Cli monitor -p $Port --config 115200
}
