# Opens PuTTY serial monitor on the ST-LINK/V2-1 Virtual COM Port (USART2 via CN6)
# for the STM32F412G-DISCO kit on Windows 10/11.

$BaudRate = 115200
$SerCfg = "$BaudRate,8,n,1,N"

# Find COM port
$port = (Get-CimInstance Win32_PnPEntity |
    Where-Object {
        $_.Name -match '\(COM\d+\)' -and (
            $_.DeviceID -like "*VID_0483*" -or
            $_.Manufacturer -like "STMicroelectronics"
        )
    } |
    Select-Object -ExpandProperty Name |
    ForEach-Object { [regex]::Match($_, 'COM\d+').Value } |
    Select-Object -First 1)

if ($port) {
    Write-Host "Detected ST-LINK Virtual COM Port on $port..."
    plink -serial $port -sercfg $SerCfg
} else {
    Write-Host "Error: ST-LINK Virtual COM Port not found! Ensure the board is plugged in and drivers are installed."
    exit 1
}
