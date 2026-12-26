# Puts the new version of Dustwake in its own folder next to the old one, builds it with your Unreal Engine and starts it.
# The old folder is only read, never changed. Nothing is deleted anywhere.
# -Old, -To, -Engine: folders, if they are not where the script looks. -OnlyCopy: stop before the build. -NoPlay: build, but do not start the game.
param([string]$Old='',[string]$To='',[string]$Engine='',[switch]$OnlyCopy,[switch]$NoPlay)
$ErrorActionPreference='Continue'
$here=$PSScriptRoot;$bundle=Join-Path $here 'dustwake-new.bundle';$branch='claude/hospital-chain-crews';$base='4f694606fea0cea0f254b27da4d4538d36948982'
$web='https://github.com/Goatkenziee/Dustwake.git';$home_=[Environment]::GetFolderPath('UserProfile')
$desk=[Environment]::GetFolderPath('Desktop');if(-not $desk -or -not (Test-Path $desk)){$desk=Split-Path $here}
$log=Join-Path $desk 'Dustwake report.txt';$script:lines=New-Object System.Collections.Generic.List[string]
function Step($n,$t){try{$host.UI.RawUI.WindowTitle="Dustwake - step $n of 4 - $t"}catch{};Say '';Say "STEP $n OF 4   $t" Cyan}
function Say($t,$c='Gray'){Write-Host $t -ForegroundColor $c;$script:lines.Add("$t")}
# Nobody's name, folder, computer or address goes into a report.
function Scrub($t){
  $t="$t";if($home_){$t=$t.Replace($home_,'~').Replace($home_.Replace('\','/'),'~')}
  foreach($w in @($env:USERNAME,$env:COMPUTERNAME)){if($w -and $w.Length -gt 2){$t=$t -replace [regex]::Escape($w),'***'}}
  $t -replace '\b\d{1,3}(\.\d{1,3}){3}\b','*.*.*.*'
}
$private='(LogInit: (Computer|User|Command Line|Login|OS User)|LoginId|EpicAccountId|MachineId|DeviceId)'
function Fail($t){
  Say '';Say $t Red
  $all=$script:lines|Where-Object{$_ -notmatch $private}|ForEach-Object{Scrub $_}
  $bad=$all|Where-Object{$_ -match '(error [A-Z]+[0-9]+|: error|fatal|Error:|failed|unresolved)'}|Select-Object -Unique -First 120
  $text=@('DUSTWAKE BUILD REPORT','','WHAT WENT WRONG',$t,'','ERROR LINES')+$bad+@('','THE LAST 250 LINES')+($all|Select-Object -Last 250)
  [IO.File]::WriteAllLines($log,[string[]]$text)
  Write-Host '';Write-Host 'I wrote everything into this file on your desktop:' -ForegroundColor Yellow;Write-Host "  $log" -ForegroundColor Yellow
  Write-Host 'Send that file to Claude in the chat and the problem gets fixed. Your old game is untouched.' -ForegroundColor Yellow
  if(-not $OnlyCopy -and (Get-Command explorer.exe -ErrorAction SilentlyContinue)){explorer.exe "/select,$log"}
  exit 1
}
function Ask-Git{$out=& $script:git @args 2>&1|ForEach-Object{"$_"};$script:gitCode=$LASTEXITCODE;foreach($l in $out){$script:lines.Add("  git: $l")};$out}

Say 'DUSTWAKE - get the new version' Cyan
Say ''
Say 'This makes a NEW folder with the new version, builds it with your Unreal Engine 5.8 and starts the game.'
Say 'Your old game folder stays exactly as it is.'
Say 'The first time can take an hour or more, because Unreal has to build everything. You can leave it running and do something else.'
Say 'When it is ready, the game opens by itself. To stop, close this window.'
Step 1 'Looking for your game and your tools'

# 1. Tools
$script:git=(Get-Command git -CommandType Application -ErrorAction SilentlyContinue|Select-Object -First 1).Source
if(-not $script:git){$g='C:\Program Files\Git\cmd\git.exe';if(Test-Path $g){$script:git=$g;$env:Path+=';C:\Program Files\Git\cmd'}}
if(-not $script:git){Fail 'Git is not installed. Get it from https://git-scm.com/download/win , click Next until it is done, then start this again.'}
[void](Ask-Git lfs version);if($script:gitCode -ne 0){Fail 'Git LFS is not installed. Get it from https://git-lfs.com , then start this again.'}
if(-not (Test-Path $bundle)){Fail 'The file dustwake-new.bundle is missing. Unpack the whole zip first (right click, Extract All), then start it from the unpacked folder.'}

# The second file: the hospital with its guards and machines. Both files have to come from the same day, otherwise the walls and the light do not fit the code.
function Stop-Here($t){Write-Host '';foreach($l in $t){Write-Host $l -ForegroundColor Yellow};exit 1}
function Zip-Version($zip){
  try{$z=[IO.Compression.ZipFile]::OpenRead($zip);try{$e=$z.GetEntry('version.txt');if(-not $e){return 'old'};$r=New-Object IO.StreamReader($e.Open());try{return $r.ReadToEnd().Trim()}finally{$r.Dispose()}}finally{$z.Dispose()}}catch{return 'broken'}
}
$house=Join-Path $here 'Hospital';$mine="$(Get-Content -LiteralPath (Join-Path $here 'version.txt') -ErrorAction SilentlyContinue|Select-Object -First 1)".Trim();$second=''
if(-not (Test-Path (Join-Path $house 'World'))){
  Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem -ErrorAction SilentlyContinue
  $spots=@($env:DW_FROM,(Split-Path $here),(Split-Path (Split-Path $here)),(Join-Path $home_ 'Downloads'),(Join-Path $home_ 'Desktop'),$desk);if($env:SELF){$spots+=Split-Path $env:SELF}
  try{$spots+=(New-Object -ComObject Shell.Application).Namespace('shell:Downloads').Self.Path}catch{}
  $spots=@($spots|Where-Object{$_ -and (Test-Path -LiteralPath $_)}|Select-Object -Unique)
  $zips=@($spots|ForEach-Object{Get-ChildItem -LiteralPath $_ -Filter '*ustwake hospital*.zip' -File -ErrorAction SilentlyContinue}|Sort-Object LastWriteTime -Descending)
  $says=@($zips|ForEach-Object{[pscustomobject]@{Path=$_.FullName;Version=(Zip-Version $_.FullName)}})
  $second="$(($says|Where-Object{$_.Version -eq $mine}|Select-Object -First 1).Path)"
  if(-not $second){
    # Somebody may have unpacked it by hand.
    $open=@($spots|ForEach-Object{Get-ChildItem -LiteralPath $_ -Filter '*ustwake hospital*' -Directory -ErrorAction SilentlyContinue}|Where-Object{"$(Get-Content -LiteralPath (Join-Path $_.FullName 'version.txt') -ErrorAction SilentlyContinue|Select-Object -First 1)".Trim() -eq $mine})
    if($open.Count){$house=$open[0].FullName}
    elseif(@($says|Where-Object{$_.Version -eq 'broken'}).Count){Stop-Here @('The file "Dustwake hospital" is not complete. Maybe the download is still running or was cut off.','Wait until it is finished, or download it once more. Then start PLAY again.')}
    elseif($says.Count){Stop-Here @('The file "Dustwake hospital" in your Downloads is an older one. It does not fit this version.','Download the new "Dustwake hospital" from the chat, leave it next to "Dustwake PC", and start PLAY again.')}
    else{Stop-Here @('There is a second file, "Dustwake hospital". I cannot find it.','Download it from the chat, leave it in Downloads next to "Dustwake PC" without opening it, and start PLAY again.')}
  }
}

# 2. The game you have now
function Look($roots,$depth,$seconds){
  $clock=[Diagnostics.Stopwatch]::StartNew();$found=@();$now=@($roots|Where-Object{$_ -and (Test-Path $_)})
  $skip='^(Windows|Program Files.*|ProgramData|AppData|node_modules|\$.*|Recovery|System Volume Information|Intermediate|Saved|Binaries|DerivedDataCache|Content|\.git)$'
  for($d=0;$d -le $depth -and $now.Count;$d++){
    $next=New-Object System.Collections.Generic.List[string]
    foreach($p in $now){
      if($clock.Elapsed.TotalSeconds -gt $seconds){return $found}
      if((Test-Path (Join-Path $p 'Dustwake.uproject')) -and (Test-Path (Join-Path $p '.git'))){$found+=$p;continue}
      foreach($k in (Get-ChildItem -LiteralPath $p -Directory -ErrorAction SilentlyContinue)){if($k.Name -notmatch $skip){$next.Add($k.FullName)}}
    }
    if($found.Count){return $found}
    $now=$next
  }
  $found
}
if(-not $Old){
  Say 'Looking for the Dustwake folder you have now ...'
  $roots=@($home_)+@(Get-PSDrive -PSProvider FileSystem -ErrorAction SilentlyContinue|ForEach-Object{$_.Root})
  $all=@(Look $roots 5 60|Where-Object{(Split-Path $_ -Leaf) -ne 'Dustwake-new'}|Select-Object -Unique)
  foreach($p in $all){[void](Ask-Git -C $p cat-file -e "$base^{commit}");if($script:gitCode -eq 0){$Old=$p;break}}
}
if($Old){Say "Found:    $Old"}else{Say 'Not found, so everything comes from GitHub (about 1 GB).' Yellow}
if(-not $To){$To=Join-Path $(if($Old){Split-Path $Old}else{$home_}) 'Dustwake-new'}
Say "New:      $To"
$drive=(Get-PSDrive -PSProvider FileSystem -ErrorAction SilentlyContinue|Where-Object{$To.StartsWith($_.Root)}|Sort-Object{$_.Root.Length} -Descending|Select-Object -First 1)
if($drive -and $drive.Free -and $drive.Free -lt 25GB){Say ('Only {0:N0} GB are free on that drive. 25 GB would be safer, but it may still work.' -f ($drive.Free/1GB)) Yellow}

# 3. The new folder
if(-not (Test-Path (Join-Path $To '.git'))){
  if((Test-Path $To) -and @(Get-ChildItem -LiteralPath $To -Force).Count){Fail "There is already a folder $To with other things in it. Rename it, then start this again."}
  Step 2 'Copying the project'
  $env:GIT_LFS_SKIP_SMUDGE='1'
  if($Old){[void](Ask-Git clone --no-hardlinks --no-checkout $Old $To)}else{[void](Ask-Git clone --no-checkout $web $To)}
  if($script:gitCode -ne 0){Fail 'The project could not be copied.'}
  [void](Ask-Git -C $To remote set-url origin $web)
  if($Old){
    $from=Join-Path $Old '.git/lfs/objects';$into=Join-Path $To '.git/lfs'
    if(Test-Path $from){New-Item -ItemType Directory -Force $into|Out-Null;Copy-Item -LiteralPath $from -Destination $into -Recurse -Force}
  }
}else{
  $dirty=@(Ask-Git -C $To status --porcelain|Where-Object{$_})
  if($dirty.Count){Say 'Files that were changed since the last time are kept aside (git stash).';[void](Ask-Git -C $To stash push -u -m 'before the update')}
}
$env:GIT_LFS_SKIP_SMUDGE='1'
[void](Ask-Git -C $To cat-file -e "$base^{commit}");if($script:gitCode -ne 0){[void](Ask-Git -C $To fetch origin main);[void](Ask-Git -C $To cat-file -e "$base^{commit}");if($script:gitCode -ne 0){Fail 'This copy does not know the version the new work starts from.'}}
Step 3 'Adding the new version'
[void](Ask-Git -C $To fetch --force $bundle "refs/heads/${branch}:refs/remotes/claude/new");if($script:gitCode -ne 0){Fail 'The new version could not be read from the bundle.'}
[void](Ask-Git -C $To checkout -B $branch refs/remotes/claude/new);if($script:gitCode -ne 0){Fail 'The new version could not be unpacked.'}
Remove-Item Env:GIT_LFS_SKIP_SMUDGE -ErrorAction SilentlyContinue
$large=Join-Path $here 'lfs';if(Test-Path $large){$into=Join-Path $To '.git/lfs';New-Item -ItemType Directory -Force $into|Out-Null;Copy-Item -Path (Join-Path $large '*') -Destination $into -Recurse -Force}      # large files that are not on GitHub yet
[void](Ask-Git -C $To lfs install --local);[void](Ask-Git -C $To lfs checkout)
$new=@(Ask-Git -C $To log -1 '--format=%h %s')[0];Say "Version:  $new" Green
$sounds=Join-Path $here 'Foundry.dwr';$shelf=Join-Path $To 'Content/FieldTakes'
if(Test-Path $sounds){New-Item -ItemType Directory -Force $shelf|Out-Null;Copy-Item -LiteralPath $sounds -Destination (Join-Path $shelf 'Foundry.dwr') -Force;Say 'Sounds:   the new ones are in' Green}
$forge=Join-Path $here 'Forge';$bench=Join-Path $To 'Saved/Forge'
if(Test-Path $forge){New-Item -ItemType Directory -Force $bench|Out-Null;Copy-Item -Path (Join-Path $forge '*') -Destination $bench -Recurse -Force;Say "Guns:     $(@(Get-ChildItem $forge -Directory).Count) new sets are in" Green}
# The hospital: rooms, furniture, pictures, the finished light, and who lives in it. It lies beside this script, or in the second file.
if($second){Say 'Hospital: unpacking the second file ...';try{[IO.Compression.ZipFile]::ExtractToDirectory($second,$house)}catch{Fail "The file `"Dustwake hospital`" could not be unpacked: $($_.Exception.Message) Maybe the download was cut off. Download it once more, then start this again."}}
$crowd=Join-Path $house 'Forge'
if(Test-Path $crowd){New-Item -ItemType Directory -Force $bench|Out-Null;Copy-Item -Path (Join-Path $crowd '*') -Destination $bench -Recurse -Force;Say "Guards:   $(@(Get-ChildItem $crowd -Directory).Count) sets of guards and machines are in" Green}
if(Test-Path (Join-Path $house 'World')){
  foreach($d in 'World','Kit'){New-Item -ItemType Directory -Force (Join-Path $To "Saved/$d")|Out-Null;Copy-Item -Path (Join-Path $house "$d/*") -Destination (Join-Path $To "Saved/$d") -Recurse -Force}
  $lamp=Join-Path $To 'Content/Light';New-Item -ItemType Directory -Force $lamp|Out-Null;Copy-Item -Path (Join-Path $house 'Light/*') -Destination $lamp -Force -ErrorAction SilentlyContinue
  Say "Hospital: $(@(Get-ChildItem (Join-Path $house 'World/shell') -File).Count) rooms are in" Green
}else{Say 'Hospital: not in this download. The game starts on the street.' Yellow}
# What Unreal makes out of them in this folder is not a change of yours.
$quiet=Join-Path $To '.git/info/exclude';if(-not (Select-String -Path $quiet -SimpleMatch 'Content/World/Forge/' -Quiet -ErrorAction SilentlyContinue)){Add-Content -Path $quiet -Value 'Content/World/Forge/'}
if($OnlyCopy){exit 0}

# 4. Build and play
Step 4 'Building. This is the long part'
Say 'Lines will run through this window; that is normal. It is working as long as new ones come.'
$clock=[Diagnostics.Stopwatch]::StartNew()
$setup=@('-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $To 'setup.ps1'),'-Package');if($Engine){$setup+=@('-Engine',$Engine)}
& powershell.exe @setup 2>&1|ForEach-Object{$l="$_";Write-Host $l;$script:lines.Add($l)}
$code=$LASTEXITCODE;$exe=Join-Path $To 'Builds\Windows\Dustwake.exe'
if($code -ne 0 -or -not (Test-Path $exe)){Fail 'Unreal could not build the new version.'}
Say ('Built in {0:N0} minutes.' -f $clock.Elapsed.TotalMinutes) Green
try{$s=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path ([Environment]::GetFolderPath('Desktop')) 'Dustwake NEW.lnk'));$s.TargetPath=$exe;$s.WorkingDirectory=Split-Path $exe;$s.Save();Say 'To play again: double-click "Dustwake NEW" on your desktop.' Green}catch{Say "To play again: $exe" Green}

if($NoPlay){Say "Ready: $exe" Green;exit 0}

# 5. Play, and write down how the game ran
$fatal='Fatal error|Assertion failed|Unhandled Exception|EXCEPTION_|appError'
function Lines($file){if(Test-Path $file){Get-Content $file|Where-Object{$_ -notmatch $private}|ForEach-Object{(Scrub $_) -replace '^\[[^\]]*\]\[[^\]]*\]',''}}}
function Report([string[]]$played,$head){
  $text=@();$ends=@();$crashes=0
  foreach($f in $played){
    $own=@(Lines $f);$text+=$own
    if(@($own|Where-Object{$_ -match $fatal}).Count){$crashes++;$ends+=@('',"THE LAST 200 LINES OF $(Split-Path $f -Leaf)")+@($own|Select-Object -Last 200)}
  }
  $out=@('DUSTWAKE PLAY REPORT',"Version $new",$(if($head){$head}elseif($crashes){'THE GAME CRASHED'}else{'The game was closed normally'}),'','THIS COMPUTER')
  $out+=@($text|Where-Object{$_ -match 'LogD3D11RHI:.*(Adapter|Memory|Driver)|LogRHI:.*(Adapter|Driver)|LogInit: (CPU|Memory total|OS)|LogMemory: Platform Memory|SystemResolution'}|Select-Object -Unique -First 30)
  $out+=@('','SPEED')+@($text|Where-Object{$_ -match 'PACE fps='}|Select-Object -Last 90)
  $out+=@('','WHAT THE GAME SAID ABOUT ITSELF')+@($text|Where-Object{$_ -match 'WORKS |LIGHT |ASTRAY|VIELLE (act|awake|dead|pieces)|EAR |KITBAG|WALK |district ready'}|Select-Object -Unique -First 80)
  $out+=@('','PROBLEMS')+@($text|Where-Object{$_ -match 'Error:|Warning:|Ensure condition failed'}|Select-Object -Unique -First 150)
  [IO.File]::WriteAllLines($log,[string[]]($out+$ends));$crashes
}
Say 'Starting the game. Have fun!' Green
Say 'Please leave this window open while you play. When you close the game it writes a short report.'
function Play($name,$map){
  $file=Join-Path $To "Saved/$name.log";if(Test-Path $file){Remove-Item $file -Force}
  $p=Start-Process -FilePath $exe -ArgumentList "$map -abslog=`"$file`"" -WorkingDirectory (Split-Path $exe) -PassThru;$null=$p.Handle;$p.WaitForExit();Start-Sleep 2
  $file
}
$first=Play 'play' '';$fell=Report @($first) ''
if($fell -gt 0 -and (Select-String -Path $first -SimpleMatch '/Game/Cecilia/Cecilia' -Quiet -ErrorAction SilentlyContinue)){
  # The hospital is new and has never run on a PC. The street has.
  Say 'The game stopped by itself in the hospital. Sorry about that! It starts once more, on the street map.' Yellow
  $second=Play 'play street' '/Game/Choir';[void](Report @($first,$second) 'THE GAME CRASHED IN THE HOSPITAL. It was started again on the street map; both runs are below, one after the other.')
}elseif($fell -gt 0){Say 'The game stopped by itself. Sorry about that!' Red}else{Say 'Thanks for playing!' Green}
Say 'How it ran on your PC (speed, warnings, graphics card, no names) is in this file on your desktop:' Yellow
Say "  $log" Yellow
Say 'Send it to Claude in the chat. That is how the next version gets faster and better on your PC.' Yellow
if(Get-Command explorer.exe -ErrorAction SilentlyContinue){explorer.exe "/select,$log"}
