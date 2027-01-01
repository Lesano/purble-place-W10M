<#
.SYNOPSIS
  Package the built app, the game's files and the sounds as a Windows Phone 8.1 .appx.

.DESCRIPTION
  Called by build-wp81-arm.ps1. The package is left unsigned on purpose: Windows Phone 8.1 refuses
  a self-signed one, and an interop-unlocked phone installs an unsigned one.
#>
param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$AudioPack,
    [Parameter(Mandatory)][string]$OutDir,
    [Parameter(Mandatory)][string]$Version,
    [string]$PackageName = "PurblePlaceWP81",
    # Name, publisher and the manifest's product id identify the installed app: changing any of
    # them turns an update into a second app.
    [string]$Publisher = "CN=PurblePlaceUWP"
)

$ErrorActionPreference = "Stop"

$sdkBin = "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.0.19041.0\x64"
$vclibs = "${env:ProgramFiles(x86)}\Microsoft SDKs\Windows Kits\10\ExtensionSDKs\Microsoft.VCLibs.120\14.0\Appx\Retail\ARM\Microsoft.VCLibs.arm.12.00.Universal.appx"
$repo = (Resolve-Path "$PSScriptRoot\..\..").Path

foreach ($needed in @($Exe, $vclibs, "$sdkBin\makeappx.exe", "$sdkBin\makepri.exe")) {
    if (-not (Test-Path $needed)) { throw "Missing: $needed" }
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$Stage = Join-Path $OutDir "stage"
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
foreach ($dir in @("game", "audio", "fonts", "Assets")) {
    New-Item -ItemType Directory -Force (Join-Path $Stage $dir) | Out-Null
}

Write-Host "==> Copying the app, the font and the sounds"
Copy-Item $Exe (Join-Path $Stage "pple-view.exe")
Copy-Item "$repo\fonts\NotoSans-Regular.ttf" "$Stage\fonts"
$sounds = @(Get-ChildItem $AudioPack -File | Where-Object { $_.Extension -eq ".wav" -or $_.Name -eq "manifest.txt" })
if ($sounds.Count -lt 2) { throw "No sounds in $AudioPack" }
$sounds | Copy-Item -Destination "$Stage\audio"

# The Visual C++ 2013 runtime that SDL2's WinRT code uses ships inside the package, so the phone
# needs no framework package installed beforehand.
Write-Host "==> Copying the Visual C++ 2013 runtime"
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::OpenRead($vclibs)
try {
    foreach ($name in @("vccorlib120_app.dll", "msvcr120_app.dll", "msvcp120_app.dll")) {
        $entry = $zip.GetEntry($name)
        if (-not $entry) { throw "$name not found in $vclibs" }
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, (Join-Path $Stage $name))
    }
}
finally { $zip.Dispose() }

# Desktop DLLs read as plain data, so they travel with a neutral extension (phone_args.cpp).
Write-Host "==> Copying the game's files"
$game = [ordered]@{
    "PurblePlace.dll" = "PurblePlace.dat"; "PurblePlace2.dll" = "PurblePlace2.dat"
    "CardGames.dll" = "CardGames.dat"; "en-US\PurblePlace.exe.mui" = "PurblePlace.mui.dat"
}
foreach ($file in $game.Keys) {
    $src = Join-Path $GameDir $file
    if (-not (Test-Path $src)) { throw "Missing game file: $src" }
    Copy-Item $src (Join-Path "$Stage\game" $game[$file])
}

Write-Host "==> Drawing the tiles and the splash screen"
Add-Type -AssemblyName System.Drawing

function New-PurbleAsset {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [int]$Width,

        [Parameter(Mandatory = $true)]
        [int]$Height,

        [bool]$Splash = $false
    )

    $bitmap = New-Object System.Drawing.Bitmap($Width, $Height)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)

    try {
        $graphics.SmoothingMode =
            [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias

        $graphics.Clear(
            [System.Drawing.Color]::FromArgb(45, 65, 130)
        )

        $rect = New-Object System.Drawing.Rectangle(
            0, 0, $Width, $Height
        )

        $gradient = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
            $rect,
            [System.Drawing.Color]::FromArgb(91, 65, 180),
            [System.Drawing.Color]::FromArgb(35, 155, 190),
            35
        )

        $graphics.FillRectangle($gradient, $rect)
        $gradient.Dispose()

        # Placeholder mascot
        $size = [float]([Math]::Min($Width, $Height) * 0.62)
        $x = [float](($Width - $size) / 2)
        $y = [float](($Height - $size) / 2)

        $graphics.FillEllipse(
            [System.Drawing.Brushes]::White,
            $x, $y, $size, $size
        )

        $inner = [float]($size * 0.76)
        $innerX = [float]($x + ($size - $inner) / 2)
        $innerY = [float]($y + ($size - $inner) / 2)

        $purple = New-Object System.Drawing.SolidBrush(
            [System.Drawing.Color]::FromArgb(220, 205, 255)
        )

        $graphics.FillEllipse(
            $purple,
            $innerX, $innerY, $inner, $inner
        )

        $purple.Dispose()

        # Eyes
        $eyeSize = [float]($size * 0.09)
        $eyeY = [float]($y + $size * 0.37)

        $graphics.FillEllipse(
            [System.Drawing.Brushes]::MidnightBlue,
            [float]($x + $size * 0.34),
            $eyeY,
            $eyeSize,
            $eyeSize
        )

        $graphics.FillEllipse(
            [System.Drawing.Brushes]::MidnightBlue,
            [float]($x + $size * 0.57),
            $eyeY,
            $eyeSize,
            $eyeSize
        )

        # Splash screen title
        if ($Splash) {
            $fontSize = [Math]::Max(16, [int]($Height * 0.09))

            $titleFont = New-Object System.Drawing.Font(
                "Segoe UI",
                $fontSize,
                [System.Drawing.FontStyle]::Bold
            )

            $format = New-Object System.Drawing.StringFormat
            $format.Alignment = [System.Drawing.StringAlignment]::Center

            $titleRect = New-Object System.Drawing.RectangleF(
                [float]($Width * 0.05),
                [float]($Height * 0.76),
                [float]($Width * 0.90),
                [float]($Height * 0.18)
            )

            $graphics.DrawString(
                "Purble Place",
                $titleFont,
                [System.Drawing.Brushes]::White,
                $titleRect,
                $format
            )

            $titleFont.Dispose()
            $format.Dispose()
        }

        $bitmap.Save(
            $Path,
            [System.Drawing.Imaging.ImageFormat]::Png
        )
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

$assets = Join-Path $Stage "Assets"
New-PurbleAsset "$assets\Logo.png" 150 150
New-PurbleAsset "$assets\SmallLogo44x44.png" 44 44
New-PurbleAsset "$assets\StoreLogo.png" 50 50
New-PurbleAsset "$assets\Square71x71Logo.png" 71 71
New-PurbleAsset "$assets\WideLogo.png" 310 150
New-PurbleAsset "$assets\SplashScreen.png" 480 800 $true

$manifest = @"
<?xml version="1.0" encoding="utf-8"?>
<Package
  xmlns="http://schemas.microsoft.com/appx/2010/manifest"
  xmlns:m2="http://schemas.microsoft.com/appx/2013/manifest"
  xmlns:m3="http://schemas.microsoft.com/appx/2014/manifest"
  xmlns:mp="http://schemas.microsoft.com/appx/2014/phone/manifest">

  <Identity
    Name="$PackageName"
    Publisher="$Publisher"
    Version="$Version"
    ProcessorArchitecture="arm" />

  <mp:PhoneIdentity
    PhoneProductId="5d1f3c6e-8b27-4f0a-a6d9-71c04e9b2f58"
    PhonePublisherId="00000000-0000-0000-0000-000000000000" />

  <Properties>
    <DisplayName>Purble Place Reconstruction</DisplayName>
    <PublisherDisplayName>Purble Place Reconstruction</PublisherDisplayName>
    <Logo>Assets\StoreLogo.png</Logo>
  </Properties>

  <Prerequisites>
    <OSMinVersion>6.3.1</OSMinVersion>
    <OSMaxVersionTested>6.3.1</OSMaxVersionTested>
  </Prerequisites>

  <Resources>
    <Resource Language="en-US" />
  </Resources>

  <Applications>
    <Application
      Id="App"
      Executable="pple-view.exe"
      EntryPoint="$PackageName.App">

      <m3:VisualElements
        DisplayName="Purble Place"
        Description="Purble Place reconstruction for Windows Phone 8.1"
        ForegroundText="light"
        BackgroundColor="#336699"
        Square150x150Logo="Assets\Logo.png"
        Square44x44Logo="Assets\SmallLogo44x44.png">

        <m3:DefaultTile
          Square71x71Logo="Assets\Square71x71Logo.png"
          Wide310x150Logo="Assets\WideLogo.png" />

        <m3:SplashScreen Image="Assets\SplashScreen.png" />

        <m3:InitialRotationPreference>
          <m3:Rotation Preference="landscape" />
          <m3:Rotation Preference="landscapeFlipped" />
        </m3:InitialRotationPreference>

      </m3:VisualElements>
    </Application>
  </Applications>
</Package>
"@
[System.IO.File]::WriteAllText("$Stage\AppxManifest.xml", $manifest, (New-Object System.Text.UTF8Encoding($false)))

# Windows Phone 8.1 apps carry a resource index. Only the images the manifest names go in it.
Write-Host "==> Creating resources.pri"
$priRoot = Join-Path $OutDir "pri"
if (Test-Path $priRoot) { Remove-Item -Recurse -Force $priRoot }
New-Item -ItemType Directory $priRoot | Out-Null
Copy-Item -Recurse $assets "$priRoot\Assets"
& "$sdkBin\makepri.exe" createconfig /cf "$OutDir\priconfig.xml" /dq en-US /pv 6.3.0 /o | Out-Null
if ($LASTEXITCODE) { throw "makepri createconfig failed: $LASTEXITCODE" }
& "$sdkBin\makepri.exe" new /pr $priRoot /cf "$OutDir\priconfig.xml" /in $PackageName /of "$Stage\resources.pri" /o | Out-Null
if ($LASTEXITCODE) { throw "makepri failed: $LASTEXITCODE" }

Write-Host "==> Creating the package"
$appx = Join-Path $OutDir "${PackageName}_${Version}_arm.appx"
& "$sdkBin\makeappx.exe" pack /o /d $Stage /p $appx | Out-Null
if ($LASTEXITCODE) { throw "makeappx failed: $LASTEXITCODE" }
Write-Host "Package: $appx" -ForegroundColor Green
