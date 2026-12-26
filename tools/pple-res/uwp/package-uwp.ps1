
<#
.SYNOPSIS
    Stage, package and sign the Purble Place UWP ARM32 application.

.DESCRIPTION
    Creates the APPX package for Windows 10 Mobile.
    Supports ARM32, SDL2, WAV audio resources and optional signing.

.EXAMPLE
    .\package-uwp.ps1 -Version "0.1.0.0"

.EXAMPLE
    .\package-uwp.ps1 -Version "0.1.0.0" -Pfx ".\uwp-dev.pfx" -PfxPassword "secret"
#>

param(
    [string]$BuildDir = "$PSScriptRoot\..\..\..\build\pple-uwp-arm",
    [string]$GameDir = "$PSScriptRoot\..\..\..\Purble Place",
    [string]$AudioPack = "$PSScriptRoot\..\..\..\build\audio",
    [string]$ThirdParty = "$PSScriptRoot\..\..\third_party",
    [string]$OutDir = "",
    [string]$Publisher = "CN=PurblePlaceUWP",
    [string]$PackageName = "PurblePlaceReconstruction",
    [string]$Version = "0.1.0.0",
    [string]$Pfx = "",
    [string]$PfxPassword = "",
    [switch]$NoGameFiles
)

$ErrorActionPreference = "Stop"

# ------------------------------------------------------------
# Validate version
# ------------------------------------------------------------

if ($Version -notmatch '^\d+\.\d+\.\d+\.\d+$') {
    throw "Invalid version '$Version'. Expected Major.Minor.Build.Revision."
}

foreach ($part in $Version.Split('.')) {
    if ([long]$part -gt 65535) {
        throw "Version components cannot exceed 65535."
    }
}

# ------------------------------------------------------------
# Resolve paths
# ------------------------------------------------------------

$BuildDir = (Resolve-Path $BuildDir).Path
$ThirdParty = (Resolve-Path $ThirdParty).Path

if (-not $OutDir) {
    $OutDir = Join-Path $BuildDir "uwp-package"
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

$Stage = Join-Path $OutDir "stage"

if (Test-Path $Stage) {
    Remove-Item -Recurse -Force $Stage
}

New-Item -ItemType Directory -Force `
    $Stage, `
    (Join-Path $Stage "game"), `
    (Join-Path $Stage "audio"), `
    (Join-Path $Stage "fonts"), `
    (Join-Path $Stage "Assets") | Out-Null

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "       PURBLE PLACE UWP PACKAGER" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Version: $Version"
Write-Host "Architecture: ARM32"

# ------------------------------------------------------------
# Viewer executable
# ------------------------------------------------------------

Write-Host ""
Write-Host "==> Copying application executable"

$exe = Join-Path $BuildDir "pple-view.exe"

if (-not (Test-Path $exe)) {
    throw "Missing UWP executable: $exe"
}

Copy-Item $exe $Stage

# ------------------------------------------------------------
# SDL2 UWP ARM32 runtime DLLs
# ------------------------------------------------------------

Write-Host "==> Copying SDL2 runtime libraries"

foreach ($dll in @(
    "SDL2-uwp-arm\bin\SDL2.dll",
    "SDL2_image-uwp-arm\bin\SDL2_image.dll",
    "SDL2_ttf-uwp-arm\bin\SDL2_ttf.dll"
)) {
    $src = Join-Path $ThirdParty $dll

    if (-not (Test-Path $src)) {
        throw "Missing SDL2 runtime: $src"
    }

    Copy-Item $src $Stage
}

# ------------------------------------------------------------
# Font
# ------------------------------------------------------------

Write-Host "==> Copying font"

$font = Join-Path $PSScriptRoot "..\..\..\fonts\NotoSans-Regular.ttf"

if (-not (Test-Path $font)) {
    throw "Missing font: $font"
}

Copy-Item $font (Join-Path $Stage "fonts\NotoSans-Regular.ttf")

# ------------------------------------------------------------
# Audio pack
# ------------------------------------------------------------

Write-Host "==> Copying audio resources"

if (-not (Test-Path $AudioPack)) {
    throw "Audio pack not found: $AudioPack"
}

$wavFiles = @(Get-ChildItem $AudioPack -Filter "*.wav" -File)

if ($wavFiles.Count -eq 0) {
    throw "No WAV files found in: $AudioPack"
}

$wavFiles | Copy-Item -Destination (Join-Path $Stage "audio")

$audioManifest = Join-Path $AudioPack "manifest.txt"

if (Test-Path $audioManifest) {
    Copy-Item $audioManifest (Join-Path $Stage "audio")
}

Write-Host "Copied $($wavFiles.Count) WAV files."

# ------------------------------------------------------------
# Original Purble Place game resources
# ------------------------------------------------------------

if (-not $NoGameFiles) {
    Write-Host "==> Copying game resources"

    foreach ($rel in @(
        "PurblePlace.dll",
        "PurblePlace2.dll",
        "CardGames.dll",
        "en-US\PurblePlace.exe.mui",
        "fr-FR\PurblePlace.exe.mui"
    )) {
        $src = Join-Path $GameDir $rel

        if (Test-Path $src) {
            $dst = Join-Path $Stage ("game\" + $rel)

            New-Item -ItemType Directory -Force `
                (Split-Path $dst) | Out-Null

            Copy-Item $src $dst
        }
        elseif ($rel -notlike "fr-FR*") {
            throw "Missing game file: $src"
        }
    }
}

# ------------------------------------------------------------
# Generate UWP assets
# ------------------------------------------------------------

Write-Host "==> Generating package assets"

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

New-PurbleAsset (Join-Path $assets "Logo.png") 150 150
New-PurbleAsset (Join-Path $assets "SmallLogo.png") 50 50
New-PurbleAsset (Join-Path $assets "SmallLogo44x44.png") 44 44
New-PurbleAsset (Join-Path $assets "StoreLogo.png") 50 50
New-PurbleAsset (Join-Path $assets "SplashScreen.png") 620 300 $true

# ------------------------------------------------------------
# Appx manifest
# ------------------------------------------------------------

Write-Host "==> Generating AppxManifest.xml"

$manifest = @"
<?xml version="1.0" encoding="utf-8"?>
<Package
  xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10"
  xmlns:mp="http://schemas.microsoft.com/appx/2014/phone/manifest"
  xmlns:uap="http://schemas.microsoft.com/appx/manifest/uap/windows10"
  IgnorableNamespaces="uap mp">

  <Identity
    Name="$PackageName"
    Publisher="$Publisher"
    Version="$Version"
    ProcessorArchitecture="arm" />

  <mp:PhoneIdentity
    PhoneProductId="6C3B5F1A-9E42-4E7B-8D21-4A0F7C2E9B31"
    PhonePublisherId="00000000-0000-0000-0000-000000000000" />

  <Properties>
    <DisplayName>Purble Place Reconstruction</DisplayName>
    <PublisherDisplayName>Purble Place Reconstruction</PublisherDisplayName>
    <Logo>Assets\StoreLogo.png</Logo>
  </Properties>

  <Dependencies>
    <TargetDeviceFamily
      Name="Windows.Universal"
      MinVersion="10.0.15063.0"
      MaxVersionTested="10.0.19041.0" />

    <PackageDependency
      Name="Microsoft.VCLibs.140.00"
      MinVersion="14.0.26706.0"
      Publisher="CN=Microsoft Corporation, O=Microsoft Corporation, L=Redmond, S=Washington, C=US" />
  </Dependencies>

  <Resources>
    <Resource Language="en-US" />
  </Resources>

  <Applications>
    <Application
      Id="App"
      Executable="pple-view.exe"
      EntryPoint="$PackageName.App">

      <uap:VisualElements
        DisplayName="Purble Place"
        Description="Purble Place reconstruction (SDL2 UWP ARM32)"
        BackgroundColor="#336699"
        Square150x150Logo="Assets\Logo.png"
        Square44x44Logo="Assets\SmallLogo44x44.png">

        <uap:InitialRotationPreference>
          <uap:Rotation Preference="landscape"/>
          <uap:Rotation Preference="landscapeFlipped"/>
        </uap:InitialRotationPreference>

        <uap:SplashScreen Image="Assets\SplashScreen.png" />

      </uap:VisualElements>
    </Application>
  </Applications>
</Package>
"@

$manifestPath = Join-Path $Stage "AppxManifest.xml"

[System.IO.File]::WriteAllText(
    $manifestPath,
    $manifest,
    (New-Object System.Text.UTF8Encoding($false))
)

# ------------------------------------------------------------
# Windows SDK tools
# ------------------------------------------------------------

Write-Host "==> Checking Windows SDK tools"

$sdkBin = "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.0.19041.0\x64"

$makeappx = Join-Path $sdkBin "makeappx.exe"
$signtool = Join-Path $sdkBin "signtool.exe"

if (-not (Test-Path $makeappx)) {
    throw "makeappx.exe not found: $makeappx"
}

if (-not (Test-Path $signtool)) {
    throw "signtool.exe not found: $signtool"
}

# ------------------------------------------------------------
# Create APPX
# ------------------------------------------------------------

$appx = Join-Path $OutDir "${PackageName}_${Version}_arm.appx"

if (Test-Path $appx) {
    Remove-Item -Force $appx
}

Write-Host ""
Write-Host "==> Creating APPX version $Version"

& $makeappx pack /d $Stage /p $appx /o

if ($LASTEXITCODE -ne 0) {
    throw "makeappx failed with exit code $LASTEXITCODE"
}

if (-not (Test-Path $appx)) {
    throw "APPX file was not created."
}

# ------------------------------------------------------------
# Sign APPX
# ------------------------------------------------------------

if ($Pfx) {
    Write-Host ""
    Write-Host "==> Signing APPX"

    if (-not (Test-Path $Pfx)) {
        throw "Signing certificate not found: $Pfx"
    }

    & $signtool sign /fd SHA256 /a /f $Pfx /p $PfxPassword $appx

    $signExitCode = $LASTEXITCODE

    if ($signExitCode -ne 0) {
        throw "signtool signing failed: $signExitCode"
    }

    Write-Host "APPX signed successfully." -ForegroundColor Green

    # Verify signature
    Write-Host ""
    Write-Host "==> Verifying signature"

    & $signtool verify /pa /v $appx

    $verifyExitCode = $LASTEXITCODE

    if ($verifyExitCode -ne 0) {
        Write-Warning "Signature verification returned exit code $verifyExitCode."
        Write-Warning "Check that the development certificate is trusted on this PC."
        Write-Warning "The package was signed, but Windows could not validate its trust chain."
    }
    else {
        Write-Host "Signature verified successfully." -ForegroundColor Green
    }
}
else {
    Write-Warning "APPX is unsigned. Use -Pfx to sign it for sideloading."
}

# ------------------------------------------------------------
# Summary
# ------------------------------------------------------------

$stagedFiles = @(Get-ChildItem $Stage -Recurse -File)
$totalBytes = ($stagedFiles | Measure-Object Length -Sum).Sum

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "       PACKAGING COMPLETED" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host ""
Write-Host "Version: $Version"
Write-Host "Architecture: ARM32"
Write-Host "APPX: $appx"
Write-Host ("Staged {0} files, {1:N1} MB" -f `
    $stagedFiles.Count, ($totalBytes / 1MB))

# Prevent a non-fatal signature verification warning
# from being interpreted as a packaging failure.
$global:LASTEXITCODE = 0
