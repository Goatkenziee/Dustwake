<#  First steps after cloning.   powershell -ExecutionPolicy Bypass -File setup.ps1 [-Build] [-Package] [-Scans] [-Engine "D:\Epic\UE_5.8"]
      (nothing)   checks the big files and copies Epic's template files out of your own Unreal Engine 5.8 (they may not be published here)
      -Build      also compiles the editor, so Dustwake.uproject opens straight away
      -Package    also makes a playable Windows build in Builds\Windows
      -Scans      also downloads the Poly Haven scans (2 GB, CC0). Only needed to rebuild the hospital from its sources  #>
param([string]$Engine='',[switch]$Build,[switch]$Package,[switch]$Scans)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot;Set-Location $root
function Say($text,$color='Gray'){Write-Host $text -ForegroundColor $color}
# Runs a program with exactly this command line and hands over what it says, line by line. Unreal reads its line raw, so quotes must stay where they are.
function Run-Raw($exe,$line){
  $p=New-Object Diagnostics.Process;$i=$p.StartInfo;$i.FileName=$exe;$i.Arguments=$line;$i.UseShellExecute=$false;$i.RedirectStandardOutput=$true;$i.WorkingDirectory=$root
  [void]$p.Start();while($null -ne ($l=$p.StandardOutput.ReadLine())){$l};$p.WaitForExit();$script:rawCode=$p.ExitCode
}
# One of our import scripts inside the editor, without a window. True when it reports that it is complete.
function Import-Work($script,$what){
  Say "$what ..."
  $clock=[Diagnostics.Stopwatch]::StartNew();$ok=$false
  Run-Raw "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "`"$root\Dustwake.uproject`" -run=pythonscript -script=`"$($root.Replace('\','/'))/Art/$script`" -unattended -nosplash -stdout -FullStdOutLogOutput"|ForEach-Object{
    if($_ -match 'WORLD complete'){$ok=$true}
    if($_ -match 'WORLD (failed|note|forged|rooms|kit|scans|pieces|lights|map|light)|LogPython: Error|WORLDKIT|Traceback|Fatal error|Assertion failed|Failed to compile'){Say ('  '+($_ -replace '^.*LogPython: (Display: |Error: )?',''))}
  }
  Say ("  {0} after {1:N0} minutes" -f $(if($ok){'done'}else{'NOT complete'}),[math]::Ceiling($clock.Elapsed.TotalMinutes)) $(if($ok){'Green'}else{'Yellow'})
  $ok
}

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
# 5. What the workshops made outside of Unreal. Without it the game still runs, with the older guns.
if(($Build -or $Package) -and (Test-Path 'Saved\Forge\*\info.json')){
  if(-not (Import-Work 'Milestone1/forge.py' 'Bringing in the new guns, the courier and the hunter (5 to 20 minutes the first time)')){Say '  The game will show the older guns instead. Nothing else is affected.' Yellow}
  if(-not (Test-Path 'Content\World\M_Lens.uasset')){if(-not (Import-Work 'Milestone1/lens.py' 'Making the glass of the sights (1 minute)')){Say '  The sights stay without glass. Nothing else is affected.' Yellow}}
}
# The hospital. Its light is already calculated and lies in the pictures, so there is no lighting pass. Without it the game starts on the street, as before.
$hospital=$false;$level='Content\Cecilia\Cecilia.umap'
if(($Build -or $Package) -and (Test-Path 'Saved\World\cecilia.json') -and (Test-Path 'Saved\World\light\out\rooms.json')){
  if(Import-Work 'Milestone1/suits.py' 'Teaching clothes and machines the light of the hospital (2 to 5 minutes)'){
    $hospital=(Import-Work 'World/world.py' 'Building the hospital: 60 rooms, 3850 pieces (15 to 40 minutes the first time)') -and (Test-Path $level)
  }else{git checkout -- Content/World 2>$null}   # half of new clothes would be worse than the old ones
  if(-not $hospital){Say '  The hospital could not be built. The game will start on the street instead. Please send the report, then it gets fixed.' Yellow}
}
# Which places are packed. The game opens with the first one.
function Set-Places([string[]]$maps){
  $f="$root\Config\DefaultEngine.ini";$t=[IO.File]::ReadAllText($f);$n=$t -replace '(?m)^(GameDefaultMap|ServerDefaultMap)=[^\r\n]*',"`$1=$($maps[0])"
  if($n -ne $t){[IO.File]::WriteAllText($f,$n)}
  $f="$root\Config\DefaultGame.ini";$t=[IO.File]::ReadAllText($f);$list=($maps|ForEach-Object{"+MapsToCook=(FilePath=`"$_`")"}) -join "`r`n"
  $n=[regex]::Replace($t,'(?m)^\+MapsToCook=[^\r\n]*(\r?\n\+MapsToCook=[^\r\n]*)*',$list)
  if($n -ne $t){[IO.File]::WriteAllText($f,$n)}
  Say "Places: $($maps -join ', ')"
}
# Packs the game with the places it has. The names of materials that did not compile end up in $script:sick.
function Pack-Game{
  $script:sick=@()
  Run-Raw "$env:ComSpec" "/c `"`"$Engine\Engine\Build\BatchFiles\RunUAT.bat`" BuildCookRun `"-project=$root\Dustwake.uproject`" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -cook -stage -pak -archive `"-archivedirectory=$root\Builds`" -unattended -utf8output -nocompileeditor -skipbuildeditor -installed -NoDebugInfo`""|ForEach-Object{
    Say $_
    if($_ -match 'Failed to compile Material'){$script:sick+=$_}
  }
  $script:rawCode
}
if($Package){
  & "$Engine\Engine\Build\BatchFiles\Build.bat" Dustwake Win64 Development "-Project=$root\Dustwake.uproject" -WaitMutex -NoUnity -NoEngineChanges
  if($LASTEXITCODE -ne 0){exit 1}
  $street='/Game/Choir';$house='/Game/Cecilia/Cecilia'
  Set-Places $(if($hospital){@($house,$street)}else{@($street)})
  $code=Pack-Game
  # The hospital is only worth opening when its walls can be drawn. If it stands in the way, the street alone is packed.
  if($hospital -and ($code -ne 0 -or @($script:sick -match '/Game/Cecilia/').Count)){
    Say 'The hospital could not be packed on this computer. Packing again with the street alone ...' Yellow
    $hospital=$false;Set-Places @($street);$code=Pack-Game
  }
  if($code -eq 0 -and @($script:sick -match 'M_Forge').Count -and (Test-Path 'Content\World\Forge')){
    # A gun that cannot be drawn would be a grey chequerboard. The older guns are better than that.
    Say 'The new gun skins did not compile on this computer. Packing again with the older guns ...' Yellow
    if(Test-Path 'Saved\ForgeAside'){Remove-Item 'Saved\ForgeAside' -Recurse -Force}
    Move-Item 'Content\World\Forge' 'Saved\ForgeAside';$code=Pack-Game
  }
  if($code -ne 0){exit 1}
  Copy-Item PLAY.txt,Join.cmd,CREDITS.txt 'Builds\Windows' -Force
  Say 'Playable build: Builds\Windows\Dustwake.exe' Green
}
Say ''
Say 'Ready. Open Dustwake.uproject and press Play. HANDOFF.md says where everything is and what to do next.' Green
