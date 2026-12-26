
<#
.SYNOPSIS
  Automatic Purble Place UWP ARM32 build and packaging.

.EXAMPLE
  .\build-uwp-arm.ps1

.EXAMPLE
  .\build-uwp-arm.ps1 -Version "0.2.0.0"

.EXAMPLE
  .\build-uwp-arm.ps1 -Clean -Version "1.0.0.0"
#>

param(
    [string]$Version = "0.1.0.0",
    [switch]$Clean,
    [string]$PfxPassword = "PurbleDev123"
)

$ErrorActionPreference = 'Stop'

# ------------------------------------------------------------
# Project configuration
# ------------------------------------------------------------

$Root = $PSScriptRoot

$BuildDir = Join-Path $Root 'build\pple-uwp-arm'
$SourceDir = Join-Path $Root 'tools\pple-res'
$ThirdParty = Join-Path $Root 'tools\third_party'

$UwpDir = Join-Path $SourceDir 'uwp'
$PackageScript = Join-Path $UwpDir 'package-uwp.ps1'
$CertScript = Join-Path $UwpDir 'new-dev-cert.ps1'

$Publisher = "CN=PurblePlaceUWP"
$PackageName = "PurblePlaceReconstruction"

$Pfx = Join-Path $BuildDir 'uwp-package\uwp-dev.pfx'

$SdkVersion = "10.0.19041.0"
$SdkBin = "C:\Program Files (x86)\Windows Kits\10\bin\$SdkVersion\x64"

# ------------------------------------------------------------
# Helpers
# ------------------------------------------------------------

function Write-Step {
    param([string]$Message)

    Write-Host ""
    Write-Host "==> $Message" -ForegroundColor Cyan
}

function Stop-Build {
    param([string]$Message)

    Write-Host ""
    Write-Host "BUILD FAILED: $Message" -ForegroundColor Red
    exit 1
}

# ------------------------------------------------------------
# Validation
# ------------------------------------------------------------

if ($Version -notmatch '^\d+\.\d+\.\d+\.\d+$') {
    Stop-Build "Invalid version: $Version"
}

foreach ($part in $Version.Split('.')) {
    if ([long]$part -gt 65535) {
        Stop-Build "Version components cannot exceed 65535."
    }
}

foreach ($path in @(
    $SourceDir,
    $ThirdParty,
    $PackageScript,
    $CertScript
)) {
    if (-not (Test-Path $path)) {
        Stop-Build "Required path not found: $path"
    }
}

# ------------------------------------------------------------
# Visual Studio 2017
# ------------------------------------------------------------

Write-Step "Finding Visual Studio 2017"

$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"

$VsTools = $null

if ($env:VS150COMNTOOLS) {
    $VsTools = Join-Path $env:VS150COMNTOOLS `
        '..\..\VC\Auxiliary\Build\vcvarsall.bat'
}
elseif (Test-Path $VsWhere) {
    $VsInstall = & $VsWhere -version '[15.0,16.0)' `
        -products '*' -property installationPath

    if ($VsInstall) {
        $VsTools = Join-Path $VsInstall `
            'VC\Auxiliary\Build\vcvarsall.bat'
    }
}

if (-not $VsTools -or -not (Test-Path $VsTools)) {
    Stop-Build "Visual Studio 2017 C++ tools not found."
}

$VsTools = (Resolve-Path $VsTools).Path

Write-Host "Visual Studio: $VsTools"

# ------------------------------------------------------------
# CMake and Ninja
# ------------------------------------------------------------

Write-Step "Checking build tools"

foreach ($tool in @('cmake', 'ninja')) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Stop-Build "$tool not found in PATH."
    }
}

Write-Host "CMake:"
cmake --version | Select-Object -First 1

Write-Host "Ninja:"
ninja --version

# ------------------------------------------------------------
# Windows SDK
# ------------------------------------------------------------

Write-Step "Checking Windows SDK"

$MakeAppx = Join-Path $SdkBin 'makeappx.exe'
$SignTool = Join-Path $SdkBin 'signtool.exe'

if (-not (Test-Path $MakeAppx)) {
    Stop-Build "makeappx.exe not found: $MakeAppx"
}

if (-not (Test-Path $SignTool)) {
    Stop-Build "signtool.exe not found: $SignTool"
}

# ------------------------------------------------------------
# Clean build
# ------------------------------------------------------------

if ($Clean -and (Test-Path $BuildDir)) {
    Write-Step "Cleaning previous build"
    Remove-Item -Recurse -Force $BuildDir
}

New-Item -ItemType Directory -Force $BuildDir | Out-Null

# ------------------------------------------------------------
# Configure and compile
# ------------------------------------------------------------

Write-Step "Configuring and compiling UWP ARM32"


# ------------------------------------------------------------
# Configure and compile
# ------------------------------------------------------------

Write-Step "Configuring and compiling UWP ARM32"

$CmakeArgs = @(
    '-S', $SourceDir,
    '-B', $BuildDir,
    '-G', 'Ninja',
    '-DCMAKE_SYSTEM_NAME=WindowsStore',
    "-DCMAKE_SYSTEM_VERSION=$SdkVersion",
    '-DCMAKE_CXX_COMPILER=cl',
    '-DCMAKE_CXX_STANDARD=17',
    '-DCMAKE_BUILD_TYPE=Release',
    '-DPPLE_BUILD_VIEW=ON',
    '-DBUILD_TESTING=OFF',
    '-DPPLE_USE_MEDIA_FOUNDATION=OFF',
    "-DPPLE_SDL2_ROOT=$ThirdParty\SDL2-uwp-arm",
    "-DPPLE_SDL2_IMAGE_ROOT=$ThirdParty\SDL2_image-uwp-arm",
    "-DPPLE_SDL2_TTF_ROOT=$ThirdParty\SDL2_ttf-uwp-arm"
)

$BuildBatch = Join-Path $env:TEMP 'purble-build-arm32.cmd'

$BatchContent = @"
@echo off
call "$VsTools" x64_arm
if errorlevel 1 exit /b 1

cmake $($CmakeArgs -join ' ')
if errorlevel 1 exit /b 1

cmake --build "$BuildDir" --target pple-view
if errorlevel 1 exit /b 1

exit /b 0
"@

Set-Content -Path $BuildBatch -Value $BatchContent -Encoding ASCII

try {
    & $env:ComSpec /d /c "`"$BuildBatch`""

    if ($LASTEXITCODE -ne 0) {
        Stop-Build "CMake configuration or compilation failed."
    }
}
finally {
    Remove-Item $BuildBatch -Force -ErrorAction SilentlyContinue
}

$Exe = Join-Path $BuildDir 'pple-view.exe'

if (-not (Test-Path $Exe)) {
    Stop-Build "pple-view.exe was not generated."
}

Write-Host "Executable created: $Exe" -ForegroundColor Green


if ($LASTEXITCODE -ne 0) {
    Stop-Build "CMake configuration or compilation failed."
}

$Exe = Join-Path $BuildDir 'pple-view.exe'

if (-not (Test-Path $Exe)) {
    Stop-Build "pple-view.exe was not generated."
}

Write-Host "Executable created: $Exe" -ForegroundColor Green

# ------------------------------------------------------------
# Development certificate
# ------------------------------------------------------------

Write-Step "Checking development certificate"

if (-not (Test-Path $Pfx)) {
    Write-Host "Certificate not found. Creating one..."

    & $CertScript `
        -Publisher $Publisher `
        -OutDir (Split-Path $Pfx) `
        -Password $PfxPassword

    if ($LASTEXITCODE -ne 0) {
        Stop-Build "Certificate creation failed."
    }
}

if (-not (Test-Path $Pfx)) {
    Stop-Build "Development PFX was not generated."
}

# ------------------------------------------------------------
# Package and sign
# ------------------------------------------------------------

Write-Step "Packaging version $Version"

& $PackageScript `
    -BuildDir $BuildDir `
    -ThirdParty $ThirdParty `
    -Publisher $Publisher `
    -PackageName $PackageName `
    -Version $Version `
    -Pfx $Pfx `
    -PfxPassword $PfxPassword

if ($LASTEXITCODE -ne 0) {
    Stop-Build "Packaging or signing failed."
}

# ------------------------------------------------------------
# Final result
# ------------------------------------------------------------

$Appx = Join-Path $BuildDir `
    "uwp-package\${PackageName}_${Version}_arm.appx"

if (-not (Test-Path $Appx)) {
    Stop-Build "Final APPX not found: $Appx"
}

$File = Get-Item $Appx

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "       BUILD COMPLETED SUCCESSFULLY" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host ""
Write-Host "Project:  Purble Place"
Write-Host "Version:  $Version"
Write-Host "Platform: UWP ARM32"
Write-Host "Package:  $Appx"
Write-Host ("Size:     {0:N2} MB" -f ($File.Length / 1MB))
Write-Host ""
