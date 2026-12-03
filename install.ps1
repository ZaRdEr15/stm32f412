#Requires -RunAsAdministrator
$ErrorActionPreference = "Stop"

# Installation of necessary tools on Windows 10/11 systems:
# - ARM GNU compiler toolchain
# - WinLibs GCC & Make (make.exe alias)
# - OpenOCD for flashing and debugging
# - CompileDB for compile_commands.json generation
# - PuTTY for serial terminal monitoring

# Ensure script executes in the directory where it lives
if ($PSScriptRoot) { Set-Location $PSScriptRoot }

Write-Host "Running setup with administrator privileges..."

# Suppress the progress bar to make downloads significantly faster
$ProgressPreference = "SilentlyContinue"

Write-Host "Installing OpenOCD, MinGW-w64, Python, and PuTTY via Winget..."
winget install --id xpack-dev-tools.openocd-xpack -e --accept-source-agreements --accept-package-agreements -s winget
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e --accept-source-agreements --accept-package-agreements -s winget
winget install --id Python.Python.3.12 -e --accept-source-agreements --accept-package-agreements -s winget
winget install --id PuTTY.PuTTY -e --accept-source-agreements --accept-package-agreements -s winget

# Pull fresh PATH straight from registry
$env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")

$makeCmd = Get-Command mingw32-make.exe -ErrorAction SilentlyContinue
if ($makeCmd) {
    $makeExePath = $makeCmd.Source
    $targetPath = Join-Path (Split-Path $makeExePath) "make.exe"
    if (-not (Test-Path $targetPath)) {
        Copy-Item $makeExePath $targetPath
        Write-Host "Successfully created make.exe alias."
    }
}

$ArmVer = "15.3.rel1"
$ArmZip = "arm-gnu-toolchain-$ArmVer-mingw-w64-x86_64-arm-none-eabi.zip"
$ArmZipUrl = "https://gitlab.arm.com/api/v4/projects/tooling%2Fgnu-toolchains-for-arm/packages/generic/gnu-toolchain/$ArmVer/$ArmZip"
$ArmDestDir = "C:\arm-gnu-toolchain"

$ArmBinDir = "$ArmDestDir\bin"

if (-not (Test-Path $ArmBinDir)) {
    Write-Host "Downloading and installing ARM GNU toolchain..."
    Write-Host "Link to zip: $ArmZipUrl"
    New-Item -ItemType Directory -Path $ArmDestDir -Force | Out-Null
    curl.exe -sSL -o $ArmZip $ArmZipUrl
    tar -xf $ArmZip -C $ArmDestDir
    Remove-Item -Path $ArmZip -Force
} else {
    Write-Host "ARM GNU Toolchain already installed in $ArmDestDir. Skipping download."
}

# Add ARM to User PATH without duplicates
$UserPath = [Environment]::GetEnvironmentVariable("Path", "User")
if (($UserPath -split ';') -notcontains $ArmBinDir) {
    Write-Host "Adding $ArmBinDir to User PATH..."
    [Environment]::SetEnvironmentVariable("Path", "$ArmBinDir;$UserPath", "User")
} else {
    Write-Host "$ArmBinDir User PATH entry already exists. Skipping."
}

$VenvDir = "$ArmDestDir\.venv"
$VenvScripts = "$VenvDir\Scripts"

if (-not (Test-Path "$VenvScripts\compiledb.exe")) {
    Write-Host "Creating isolated Python environment for compiledb in $VenvDir..."
    python -m venv $VenvDir

    & "$VenvScripts\python.exe" -m pip install --upgrade pip
    & "$VenvScripts\python.exe" -m pip install compiledb
} else {
    Write-Host "compiledb virtual environment already exists."
}

Write-Host "Installation complete! Close and reopen your terminal for PATH changes to take effect."
