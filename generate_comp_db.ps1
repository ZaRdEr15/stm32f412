$ErrorActionPreference = "Stop"

# Generate compile_commands.json file for clangd extension

# Ensure script executes in the directory where it lives
if ($PSScriptRoot) { Set-Location $PSScriptRoot }

$JSONOut = Join-Path (Get-Location) "compile_commands.json"
if (Test-Path $JSONOut) { Remove-Item $JSONOut -Force }

Write-Host "Generating clangd compile_commands.json..."

& "C:\arm-gnu-toolchain\.venv\Scripts\compiledb.exe" -n -o $JSONOut make -B

if ((Test-Path $JSONOut) -and ((Get-Item $JSONOut).Length -gt 0)) {
    Write-Host "compile_commands.json created successfully!"
} else {
    Write-Error "Error: Failed to generate compile_commands.json."
}
