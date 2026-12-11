# Build and run using the Qt 6.12.1 + MinGW 15.1 environment configured on this PC.
# Run from PowerShell: .\build_and_run.ps1
param([switch]$Clean, [switch]$NoRun)

$qt = "D:\VS studio code setup\QT\6.12.1\mingw_64"
$mingw = "D:\VS studio code setup\QT\Tools\mingw1510_64\bin"
$cmakeExe = "D:\VS studio code setup\bin\cmake.EXE"

if (-not (Test-Path "$qt\bin\qmake.exe")) {
    Write-Host "Qt path not found: $qt" -ForegroundColor Red
    exit 1
}
if (-not (Test-Path "$mingw\g++.exe")) {
    Write-Host "MinGW compiler not found: $mingw" -ForegroundColor Red
    exit 1
}
if (-not (Test-Path $cmakeExe)) {
    $cmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue
    if ($null -eq $cmakeCommand) {
        Write-Host "CMake was not found. Check the CMake installation path." -ForegroundColor Red
        exit 1
    }
    $cmakeExe = $cmakeCommand.Source
}

$env:Path = "$mingw;$qt\bin;$(Split-Path $cmakeExe);$env:Path"
Set-Location $PSScriptRoot

if ($Clean -and (Test-Path "build")) {
    Remove-Item -Recurse -Force "build"
}

& $cmakeExe -S . -B build -G "MinGW Makefiles" `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH="$qt" `
    -DCMAKE_C_COMPILER="$mingw\gcc.exe" `
    -DCMAKE_CXX_COMPILER="$mingw\g++.exe" `
    -DCMAKE_MAKE_PROGRAM="$mingw\mingw32-make.exe"

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configure failed. Copy the full error output." -ForegroundColor Red
    exit 1
}

& $cmakeExe --build build -j 8
if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed. Copy the first compiler error and nearby lines." -ForegroundColor Red
    exit 1
}

Write-Host "Build successful." -ForegroundColor Green
if (-not $NoRun) {
    & ".\build\IntrusionDetection.exe"
}
