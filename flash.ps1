# Flashes firmware onto device board using STM32F412-DISCO configuration file.
# Works on Windows 10/11.
# Guarantees flash succeeded without corruption, reboots microcontroller 
# so code executes immediately and closes OpenOCD process.

# Ensure script executes in the directory where it lives
if ($PSScriptRoot) { Set-Location $PSScriptRoot }

$Firmware = "build/stm32f412.elf"
$BoardCfg = "board/stm32f412g-disco.cfg"

if (-not (Test-Path -Path $Firmware)) {
    Write-Host "Error: Firmware file '$Firmware' not found!"
    Write-Host "Please build your project first."
    exit 1
}

Write-Host "Flashing $Firmware to Discovery Kit..."
openocd -f $BoardCfg -c "program $Firmware verify reset exit"

if ($LASTEXITCODE -eq 0) {
    Write-Host "Flashing and verification successful!"
} else {
    Write-Host "Error: Flashing failed! Check if the board is plugged in and ready."
    exit 1
}
