<#
.SYNOPSIS
  Download the SDL2, SDL2_image and SDL2_ttf sources this project builds, from libsdl.org.
  Trees that are already there are left alone.
#>
param([string]$OutDir = "$PSScriptRoot\third_party")

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Add-Type -AssemblyName System.IO.Compression.FileSystem

$archives = @(
    @{ Dir = 'SDL2-src'; Name = 'SDL2-2.0.14'; Url = 'https://www.libsdl.org/release/SDL2-2.0.14.zip'
       Sha256 = '2c1e870d74e13dfdae870600bfcb6862a5eab4ea5b915144aff8d75a0f9bf046' },
    @{ Dir = 'SDL2_image-src'; Name = 'SDL2_image-2.0.5'; Url = 'https://www.libsdl.org/projects/SDL_image/release/SDL2_image-2.0.5.zip'
       Sha256 = 'eee0927d1e7819d57c623fe3e2b3c6761c77c474fe9bc425e8674d30ac049b1c' },
    @{ Dir = 'SDL2_ttf-src'; Name = 'SDL2_ttf-2.0.15'; Url = 'https://www.libsdl.org/projects/SDL_ttf/release/SDL2_ttf-2.0.15.zip'
       Sha256 = 'cdb72b5b1c3b27795fa128af36f369fee5d3e38a96c350855da0b81880555dbc' }
)

New-Item -ItemType Directory -Force $OutDir | Out-Null
foreach ($a in $archives) {
    $target = Join-Path $OutDir $a.Dir
    if (Test-Path $target) { continue }
    Write-Host "==> Downloading $($a.Name)"
    $zip = Join-Path $OutDir "$($a.Name).zip"
    Invoke-WebRequest -UseBasicParsing $a.Url -OutFile $zip
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $a.Sha256) { throw "Unexpected checksum: $zip" }
    [System.IO.Compression.ZipFile]::ExtractToDirectory($zip, $OutDir)
    Move-Item (Join-Path $OutDir $a.Name) $target
    Remove-Item $zip
}
