<#
.SYNOPSIS
  Build Purble Place for Windows Phone 8.1 (ARM) and package it. See README.md.

.DESCRIPTION
  The first run also downloads the SDL2 sources and converts the game's sounds to WAV.

.EXAMPLE
  .\build-wp81-arm.ps1 -Version "1.2.0.6"
#>
param(
    [string]$Version = "1.0.0.0",
    [string]$GameDir = "$PSScriptRoot\Purble Place",
    [string]$ThirdParty = "$PSScriptRoot\tools\third_party",
    [string]$AudioPack = "$PSScriptRoot\build\audio",
    [string]$BuildDir = "$PSScriptRoot\build\wp81",
    [int]$Jobs = [Math]::Max(1, [Environment]::ProcessorCount - 2),
    # Show window and touch coordinates over the game, to diagnose a phone.
    [switch]$TouchTest
)
$ErrorActionPreference = 'Stop'

if ($Version -notmatch '^\d+\.\d+\.\d+\.\d+$' -or ($Version.Split('.') | Where-Object { [long]$_ -gt 65535 })) {
    throw "Invalid version '$Version'. Use four numbers up to 65535, such as 1.2.0.6."
}
foreach ($file in @('PurblePlace.dll', 'PurblePlace2.dll', 'CardGames.dll', 'en-US\PurblePlace.exe.mui')) {
    if (-not (Test-Path (Join-Path $GameDir $file))) { throw "Missing game file: $(Join-Path $GameDir $file)" }
}

$sdk = '10.0.15063.0'
$kits = "${env:ProgramFiles(x86)}\Windows Kits\10"
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) {
    & $vswhere -version '[15.0,16.0)' -products * -property installationPath | Select-Object -First 1
}
if (-not $vs) { throw 'Visual Studio 2017 was not found.' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'

& "$PSScriptRoot\tools\fetch-sdl.ps1" -OutDir $ThirdParty

# The phone plays WAV files; a small PC tool makes them out of the game's WMA sounds.
if (-not (Test-Path "$AudioPack\manifest.txt")) {
    Write-Host '==> Converting the sounds'
    $tool = "$PSScriptRoot\build\pc-tool"
    cmd /c "`"$vcvars`" x64 >nul && cmake -S `"$PSScriptRoot\tools\pple-res`" -B `"$tool`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl -DCMAKE_CXX_STANDARD=17 -DBUILD_TESTING=OFF && cmake --build `"$tool`" --target pple-res"
    if ($LASTEXITCODE) { throw "The sound tool did not build: $LASTEXITCODE" }
    & "$tool\pple-res.exe" audio-pack "$GameDir\PurblePlace.dll" "$GameDir\CardGames.dll" --out $AudioPack
    if ($LASTEXITCODE) { throw "The sounds were not converted: $LASTEXITCODE" }
}

# Enter the ARM environment: run vcvarsall and keep the variables it sets.
cmd /c "`"$vcvars`" x64_arm $sdk >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2] }
}
if ($env:VSCMD_ARG_TGT_ARCH -ne 'arm') { throw 'The Visual Studio 2017 ARM tools are not installed.' }
$vc = $env:VCToolsInstallDir

Write-Host '==> Building the phone app'
cmake -S "$PSScriptRoot\tools\wp81" -B $BuildDir -G Ninja `
    -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=ARM -DCMAKE_BUILD_TYPE=Release `
    "-DPPLE_TOUCH_TEST=$(if ($TouchTest) { 'ON' } else { 'OFF' })" `
    -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl `
    "-DPPLE_SDL2_SRC=$ThirdParty\SDL2-src" `
    "-DPPLE_SDL2_IMAGE_SRC=$ThirdParty\SDL2_image-src" `
    "-DPPLE_SDL2_TTF_SRC=$ThirdParty\SDL2_ttf-src" `
    "-DPPLE_WINMD_DIR=$kits\UnionMetadata\$sdk" `
    "-DPPLE_PHONE_WINMD=$kits\References\$sdk\Windows.Phone.PhoneContract\1.0.0.0\Windows.Phone.PhoneContract.winmd" `
    "-DPPLE_PLATFORM_WINMD_DIR=${vc}lib\x86\store\references" `
    "-DPPLE_VCCORLIB=${vc}lib\arm\store\vccorlib.lib"
if ($LASTEXITCODE) { throw "CMake failed: $LASTEXITCODE" }
cmake --build $BuildDir -j $Jobs
if ($LASTEXITCODE) { throw "The build failed: $LASTEXITCODE" }

& "$PSScriptRoot\tools\wp81\package.ps1" -Exe "$BuildDir\pple-view.exe" -GameDir $GameDir `
    -AudioPack $AudioPack -OutDir "$BuildDir\package" -Version $Version
