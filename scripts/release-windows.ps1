param(
  [string]$BuildPreset = "windows-x64-release",
  [string]$CertificateThumbprint = $env:GP2_CERTIFICATE_THUMBPRINT
)

$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($CertificateThumbprint)) {
  throw "Set GP2_CERTIFICATE_THUMBPRINT before signing a release."
}

cmake --preset $BuildPreset
cmake --build --preset $BuildPreset --parallel 2
ctest --preset $BuildPreset --output-on-failure

$artefacts = "build/$BuildPreset/GrandProphet2_artefacts/Release"
$signTool = (Get-Command signtool.exe -ErrorAction Stop).Source
Get-ChildItem $artefacts -Recurse -Include *.exe,*.dll | ForEach-Object {
  & $signTool sign /sha1 $CertificateThumbprint /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 $_.FullName
  & $signTool verify /pa /all $_.FullName
}
Get-FileHash "$artefacts/*" -Algorithm SHA256 | Format-Table -AutoSize
