<#  Runs the game's scripted checks against a packaged build and prints the lines that matter.
    powershell -File Art\Milestone1\check.ps1 -Build Builds\Recovered -Cases route,rescue,proof -Tag recovered
    The game opens in the hospital, and these checks walk the street, so every one of them names its map. -Map /Game/Cecilia/Cecilia runs them in the hospital.
    'net' starts a host and a guest on this PC. Headless cases run side by side. Cases that render run one at a time so timings stay honest.  #>
param([string]$Build='Builds\Recovered',[string[]]$Cases=@('route','rescue','proof'),[string]$Tag='run',[int]$Width=1280,[int]$Height=720,[int]$Limit=150,[string]$Extra='',[string]$Rhi='d3d11',[string]$Map='/Game/Choir')
$ErrorActionPreference='Stop'
$Cases=@($Cases|ForEach-Object{$_ -split ','}|ForEach-Object{if($_ -eq 'net'){'host','guest'}else{$_}})
$repo=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$root=(Resolve-Path (Join-Path $repo $Build)).Path
$logs=Join-Path $repo "Saved\Checks\$Tag";New-Item -ItemType Directory -Force $logs|Out-Null
$game=Join-Path $root 'Dustwake\Binaries\Win64\Dustwake.exe'
$common="-DustwakeTest -Courier=Check -unattended -NoSplash -NoCrashDialog"
$render="-RenderOffscreen -windowed -ForceRes -ResX=$Width -ResY=$Height -NoVSync -$Rhi -AudioMixer"
$headless='-nullrhi -nosound'
$table=@{
  route =@{Args="$common $headless -DustwakeRoute";Headless=$true;Want='route completed success=1'}
  rescue=@{Args="$common $headless -MindReview -CrownTest -CrownMove -DistrictLine -RescueTest -UseFixedTimeStep -FPS=60";Headless=$true;Want='RECLAIM test carry=1 roundtrip=1'}
  proof =@{Args="$common $headless -WireProof -UseFixedTimeStep -FPS=60";Headless=$true;Want='PROOF lost bank=3'}
  host  =@{Args="/Game/Choir?listen -port=17795 -MULTIHOME=127.0.0.1 $common $headless -LabLink -ExecCmds=`"t.MaxFPS 60`"";Headless=$true;Want='peers=2 tierMask=12'}
  guest =@{Args="127.0.0.1:17795 -MULTIHOME=127.0.0.1 $common $headless -LabLink -ExecCmds=`"t.MaxFPS 60`"";Headless=$true;Want='peers=2 tierMask=12'}
  line  =@{Args="$common $render -CrownTest -CrownMove -DistrictLine -MeasureRaid -ExecCmds=`"t.MaxFPS 0`"";Headless=$false;Want='LINE end shots='}
  boss  =@{Args="$common $render -CrownTest -SigTest -MeasureRaid -ExecCmds=`"t.MaxFPS 0`"";Headless=$false;Want='CROWN complete'}
  plates=@{Args="$common $render -DustwakePlates -ExecCmds=`"t.MaxFPS 0`"";Headless=$false;Want='PLATE finished'}
}
function Start-Case($name){
  $log=Join-Path $logs "$name.log";if(Test-Path $log){Remove-Item $log}
  $user=Join-Path $logs "User-$name"
  $first=if($name -in 'host','guest'){''}else{"$Map "}
  $a="$first$($table[$name].Args) -abslog=`"$log`" -UserDir=`"$user`" $Extra"
  [pscustomobject]@{Name=$name;Log=$log;User=$user;Proc=(Start-Process -FilePath $game -ArgumentList $a -PassThru -WindowStyle Hidden -WorkingDirectory $root);Began=Get-Date}
}
function Stop-Case($run){
  $left=[math]::Max(1,$Limit-((Get-Date)-$run.Began).TotalSeconds)
  $null=$run.Proc.Handle
  $done=$run.Proc.WaitForExit([int]($left*1000))
  if(-not $done){Stop-Process -Id $run.Proc.Id -Force;"[$($run.Name)] TIMED OUT after $Limit s"}
  $text=if(Test-Path $run.Log){Get-Content $run.Log}else{@()}
  $want=$table[$run.Name].Want
  $bad=@($text|Select-String -Pattern 'Fatal error|Assertion failed|Unhandled Exception|Ensure condition failed')
  $hit=@($text|Select-String -SimpleMatch $want).Count -gt 0
  # A run that rendered at any other size than the one asked for is a failed measurement, not a result.
  $size='';$sized=$true
  if(-not $table[$run.Name].Headless){
    $real=@($text|Select-String -Pattern 'systemresolution\.res([xy])="(\d+)"'|ForEach-Object{$_.Matches[0]})
    $x=($real|Where-Object{$_.Groups[1].Value -eq 'x'}|Select-Object -Last 1).Groups[2].Value
    $y=($real|Where-Object{$_.Groups[1].Value -eq 'y'}|Select-Object -Last 1).Groups[2].Value
    $shots=@(Get-ChildItem (Join-Path $run.User 'Saved\Screenshots\Windows') -Filter *.png -ErrorAction SilentlyContinue|Where-Object{$_.LastWriteTime -ge $run.Began})
    if($shots.Count){Add-Type -AssemblyName System.Drawing;$im=[System.Drawing.Image]::FromFile($shots[0].FullName);$x="$($im.Width)";$y="$($im.Height)";$im.Dispose()}
    $sized=($x -eq "$Width" -and $y -eq "$Height");$size="  rendered=${x}x${y}$(if(-not $sized){" WANTED ${Width}x${Height}"})"
  }
  $state=if($sized -and $done -and $run.Proc.ExitCode -eq 0 -and $bad.Count -eq 0 -and $hit){'PASS'}else{'FAIL'}
  "[$($run.Name)] $state  exit=$(if($done){$run.Proc.ExitCode}else{'killed'})  seconds=$([int]((Get-Date)-$run.Began).TotalSeconds)  faults=$($bad.Count)$size"
  $text|Select-String -Pattern 'route completed|RECLAIM test|PROOF |LABLINK |WIRENET |LINE samples|LINE end|FIELD TEST|CROWN complete|PLATE |district ready|CHOIR streamed|Fatal error|Assertion failed|Ensure condition failed'|ForEach-Object{'    '+($_.Line -replace '^\[[^\]]*\]\[[^\]]*\]','')}|Select-Object -Last 28
}
$quiet=@($Cases|Where-Object{$table[$_].Headless})
$loud=@($Cases|Where-Object{-not $table[$_].Headless})
$runs=@($quiet|ForEach-Object{if($_ -eq 'guest'){Start-Sleep 4};Start-Case $_});$runs|ForEach-Object{Stop-Case $_}
foreach($c in $loud){Stop-Case (Start-Case $c)}
