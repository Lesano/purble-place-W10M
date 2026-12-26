<#
.SYNOPSIS
  Create a self-signed code-signing certificate for sideloading the UWP ARM32 package.
  Install the resulting .cer on the Windows 10 Mobile device (Trusted People / Root),
  then pass the .pfx to package-uwp.ps1 -Pfx.
#>
param(
  [string]$Publisher = "CN=PurblePlaceUWP",
  [string]$OutDir    = "$PSScriptRoot\..\..\..\build\pple-uwp-arm\uwp-package",
  [string]$Password  = "PurbleDev123"
)

$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $OutDir | Out-Null
$cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject $Publisher `
  -CertStoreLocation Cert:\CurrentUser\My -KeyLength 2048 -NotAfter (Get-Date).AddYears(3)
$secure = ConvertTo-SecureString $Password -AsPlainText -Force
$pfx = Join-Path $OutDir 'uwp-dev.pfx'
$cer = Join-Path $OutDir 'uwp-dev.cer'
Export-PfxCertificate -Cert $cert -FilePath $pfx -Password $secure | Out-Null
Export-Certificate -Cert $cert -FilePath $cer | Out-Null
Write-Host "Certificate: $cer"
Write-Host "PFX:         $pfx (password: $Password)"
Write-Host "Publisher:   $Publisher (must match package-uwp.ps1 -Publisher)"
