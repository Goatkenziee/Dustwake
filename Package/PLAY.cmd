@echo off
setlocal
title Dustwake
set "SELF=%~f0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText($env:SELF);Invoke-Expression $t.Substring($t.IndexOf('#'+'PS#'))"
echo.
echo You can close this window now.
pause >nul
exit /b
#PS#
# Everything below is PowerShell. It works no matter from where it was started: from the unpacked folder,
# or by a double-click inside the zip, where Windows hands out this one file alone and nothing beside it.
$ErrorActionPreference='Continue'
$here=Split-Path $env:SELF
$run=Join-Path $here 'files/play_new.ps1'
if(-not (Test-Path -LiteralPath $run)){
  Write-Host 'Unpacking the game first. Nothing to do for you.' -ForegroundColor Cyan
  Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem -ErrorAction SilentlyContinue
  $me=[Environment]::GetFolderPath('UserProfile')
  $spots=New-Object System.Collections.Generic.List[string]
  try{$spots.Add((New-Object -ComObject Shell.Application).Namespace('shell:Downloads').Self.Path)}catch{}
  foreach($n in 'Downloads','Desktop','Documents','OneDrive/Desktop','OneDrive/Documents','OneDrive/Downloads'){$spots.Add((Join-Path $me $n))}
  foreach($k in 'Desktop','MyDocuments'){$spots.Add([Environment]::GetFolderPath($k))}
  function Good($zip){
    try{$z=[IO.Compression.ZipFile]::OpenRead($zip);try{return [bool]@($z.Entries|Where-Object{$_.FullName -match '(^|[\\/])files[\\/]play_new\.ps1$'}).Count}finally{$z.Dispose()}}catch{return $false}
  }
  function Newest($places,$depth){
    $all=foreach($p in ($places|Where-Object{$_ -and (Test-Path -LiteralPath $_)}|Select-Object -Unique)){Get-ChildItem -LiteralPath $p -Filter '*ustwake*.zip' -File -Recurse -Depth $depth -ErrorAction SilentlyContinue}
    foreach($f in ($all|Sort-Object LastWriteTime -Descending)){if(Good $f.FullName){return $f.FullName}}
  }
  $zip=Newest $spots 1
  if(-not $zip){$zip=Newest @($me) 3}
  if(-not $zip){$zip=Newest @(Get-PSDrive -PSProvider FileSystem -ErrorAction SilentlyContinue|ForEach-Object{$_.Root}) 2}
  while(-not $zip){
    Write-Host ''
    Write-Host 'I cannot find the zip file. Drag it into this window with the mouse, then press Enter.' -ForegroundColor Yellow
    $typed="$(Read-Host)".Trim().Trim('"');if(-not $typed){return}
    if((Test-Path -LiteralPath $typed) -and (Good $typed)){$zip=$typed}else{Write-Host 'That is not the Dustwake zip.' -ForegroundColor Red}
  }
  $base=[Environment]::GetFolderPath('LocalApplicationData');if(-not $base){$base=[IO.Path]::GetTempPath()}
  $into=Join-Path $base ('Dustwake setup/'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
  New-Item -ItemType Directory -Force -Path $into|Out-Null
  try{[IO.Compression.ZipFile]::ExtractToDirectory($zip,$into)}catch{Write-Host "The zip could not be unpacked: $($_.Exception.Message)" -ForegroundColor Red;Write-Host 'Maybe the download was cut off. Download it once more, then start this again.' -ForegroundColor Yellow;return}
  $run=@(Get-ChildItem -LiteralPath $into -Filter 'play_new.ps1' -Recurse -File|Select-Object -First 1).FullName
  $env:DW_FROM=Split-Path $zip
  if(-not $run){Write-Host 'The zip is not complete. Download it once more, then start this again.' -ForegroundColor Red;return}
}
& $run @args
