<#  First steps after cloning.   powershell -ExecutionPolicy Bypass -File setup.ps1 [-Build] [-Package] [-Scans] [-Engine "D:\Epic\UE_5.8"]
      (nothing)   checks the big files and copies Epic's template files out of your own Unreal Engine 5.8 (they may not be published here)
      -Build      also compiles the editor, so Dustwake.uproject opens straight away
      -Package    also makes a playable Windows build in Builds\Windows
      -Scans      also downloads the Poly Haven scans (2 GB, CC0). Only needed to rebuild the hospital from its sources  #>
param([string]$Engine='',[switch]$Build,[switch]$Package,[switch]$Scans)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot;Set-Location $root
function Say($text,$color='Gray'){Write-Host $text -ForegroundColor $color}

# 1. The engine
if(-not $Engine){
  $key=Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8' -ErrorAction SilentlyContinue
  $Engine=if($key){$key.InstalledDirectory}else{'C:\Program Files\Epic Games\UE_5.8'}
}
$Engine=$Engine.TrimEnd('\','/')
if(-not (Test-Path "$Engine\Engine\Build\BatchFiles\Build.bat")){
  Say "Unreal Engine 5.8 was not found in $Engine." Red
  Say 'Install 5.8 with the Epic Games Launcher, or run setup.ps1 -Engine "D:\path\to\UE_5.8".';exit 1
}
Say "Engine:   $Engine"

# 2. Big files (Git LFS)
$sample=Join-Path $root 'Content\Choir.umap'
$pointer={param($f)(Get-Item $f).Length -lt 400 -and (Get-Content $f -TotalCount 1) -like 'version https://git-lfs*'}
if(& $pointer $sample){
  Say 'Fetching the big files with Git LFS (about 1 GB) ...'
  git lfs install --local | Out-Null;git lfs pull
  if($LASTEXITCODE -ne 0 -or (& $pointer $sample)){Say 'Git LFS could not fetch the big files. Install Git LFS, then run "git lfs pull".' Red;exit 1}
}
Say 'Big files: present'

# 3. Epic's template files
$copied=0;$kept=0;$missing=@();$changed=@()
foreach($line in Get-Content 'Config\EpicFiles.txt'){
  if(-not $line -or $line.StartsWith('#')){continue}
  $hash,$to,$from=$line.Split('|')
  $source=Join-Path "$Engine\Templates\TemplateResources" $from
  $target=Join-Path $root $to
  if((Test-Path $target) -and (Get-FileHash $target -Algorithm SHA256).Hash -eq $hash){$kept++;continue}
  if(-not (Test-Path $source)){$missing+=$from;continue}
  New-Item -ItemType Directory -Force (Split-Path $target)|Out-Null
  Copy-Item $source $target -Force;$copied++
  if((Get-FileHash $target -Algorithm SHA256).Hash -ne $hash){$changed+=$to}
}
Say "Epic files: $copied copied, $kept already there"
if($missing.Count){
  Say "$($missing.Count) of Epic's template files are not in this engine." Red
  Say 'Epic Games Launcher > Library > Engine 5.8 > Options > tick "Templates and Feature Packs", then run this again.';exit 1
}
if($changed.Count){Say "$($changed.Count) files differ from the version this project was made with (5.8.3). The game should still work." Yellow}

# 4. Optional parts
if($Scans){
  if(-not (Get-Command python -ErrorAction SilentlyContinue)){Say 'Python 3 is needed for -Scans.' Red;exit 1}
  python Art\World\supply.py fetch;if($LASTEXITCODE -ne 0){exit 1}
}
if($Build -or $Package){
  Say 'Compiling the editor (5 to 15 minutes the first time) ...'
  & "$Engine\Engine\Build\BatchFiles\Build.bat" DustwakeEditor Win64 Development "-Project=$root\Dustwake.uproject" -WaitMutex -NoUnity -NoEngineChanges
  if($LASTEXITCODE -ne 0){Say 'The compile failed. Visual Studio 2022 needs "Desktop development with C++" and a Windows SDK.' Red;exit 1}
}
if($Package){
  & "$Engine\Engine\Build\BatchFiles\Build.bat" Dustwake Win64 Development "-Project=$root\Dustwake.uproject" -WaitMutex -NoUnity -NoEngineChanges
  if($LASTEXITCODE -ne 0){exit 1}
  & "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$root\Dustwake.uproject" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -cook -stage -pak -archive "-archivedirectory=$root\Builds" -unattended -utf8output -nocompileeditor -skipbuildeditor -installed -NoDebugInfo
  if($LASTEXITCODE -ne 0){exit 1}
  Copy-Item PLAY.txt,Join.cmd,CREDITS.txt 'Builds\Windows' -Force
  Say 'Playable build: Builds\Windows\Dustwake.exe' Green
}
Say ''
Say 'Ready. Open Dustwake.uproject and press Play. HANDOFF.md says where everything is and what to do next.' Green
