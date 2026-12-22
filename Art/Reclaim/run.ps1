param([string]$Cases='pair,cad30,cad60,cad90,play',[string]$Base='outputs/Dustwake Reclaim',[string]$Prefix='qa')
$ErrorActionPreference='Stop'
$root=(Resolve-Path $Base).Path
$folder=(Resolve-Path 'work/Production').Path
foreach($case in $Cases.Split(',')){
 $log=Join-Path $folder "$Prefix$case.log"
 $game=Join-Path $root 'Dustwake\Binaries\Win64\Dustwake.exe'
 $opt="-DustwakeTest -TrackGrips -Courier=Cut -unattended -NoSplash -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -d3d11 -NoCrashDialog -NoSoundSplash -abslog=`"$log`" -AudioMixer -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=0.40"
 $rate=60
 switch -Wildcard ($case){
   'rescue' {$opt+=' -MindReview -CrownTest -CrownMove -DistrictLine -RescueTest -UseFixedTimeStep -FPS=60 -nullrhi -nosound';$rate=0}
   'proof' {$opt+=' -WireProof -nullrhi -nosound -UseFixedTimeStep -FPS=60';$rate=0}
   'weapons' {$opt+=' -GunPass';$rate=60}
   'line*' {$opt+=' -CrownTest -CrownMove -DistrictLine -MeasureRaid';$rate=0
    if($case -like '*mind*'){$opt+=' -MindReview'}
    if($case -like '*wire*'){$opt+=' -WireReview'}
    if($case -like '*rack*'){$opt+=' -WorksReview'}
    if($case -like '*old*'){$opt+=' -WorksPrior'}
    if($case -like '*view*'){$opt+=' -ViewStudy'}
    if($case -like '*armor*'){$opt+=' -ArmorCheck'}
    if($case -like '*switch*'){$opt+=' -SwitchStress'}
    if($case -like '*shield*'){$opt+=' -ShieldStress'}
    if($case -like '*hands*'){$opt+=' -CheckHands'}
    if($case -like '*before*'){$opt+=' -PriorLine'}
    if($case -like '*film'){$opt+=' -CrownFilm -DustwakeReel -FieldFilm -UseFixedTimeStep -FPS=30 -DeterministicAudio'}
   }
   'cad*' { $opt+=' -DustwakeCadence';$rate=[int]$case.Substring(3) }
   'fixed*' {$opt+=" -DustwakeCadence -nullrhi -nosound -UseFixedTimeStep -FPS=$($case.Substring(5))";$rate=0}
   'ears' {$opt+=' -FieldQA';$rate=48}
   'walk' {$opt+=' -FieldQA -FieldWalk';$rate=48}
   'foley' {$opt+=' -FieldQA -FieldMove';$rate=48}
   'red' {$opt+=' -DustwakeRescue';$rate=48}
   'move' {$opt+=' -CrownTest -CrownMove -nosound';$rate=48}
   'timmy' {$opt+=' -CrownTest -SigTest';$rate=48}
   'fit' {$opt+=' -StudioReview -DustwakeReel -UseFixedTimeStep -FPS=30 -DeterministicAudio -FitOnly';$rate=0}
   'peak*' {$opt+=' -DustwakeCadence -PeakTest';$rate=[int]$case.Substring(4)}
   'print' {$opt+=' -StudioReview -KitPrint -DustwakeReel -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'perf' {$opt+=' -CrownTest -SigTest -MeasureRaid';$rate=0}
   'queen' {$opt+=' -CrownTest';$rate=48}
   'reelrun' {$opt+=' -CrownTest -CrownMove -CrownFilm -DustwakeReel -FieldFilm -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'studio54' {$opt+=' -StudioReview -DustwakeReel -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'bench' {$opt+=' -FieldQA -BenchTest -DustwakeReel -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'swap' {$opt+=' -FieldQA -CheckSwap';$rate=48}
   'signature' {$opt+=' -CrownTest -SigTest -CrownFilm -DustwakeReel -FieldFilm -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'reelboss' {$opt+=' -CrownTest -CrownFilm -DustwakeReel -FieldFilm -UseFixedTimeStep -FPS=30 -DeterministicAudio';$rate=0}
   'film' {$opt+=' -CrownTest -CrownMove -CrownFilm -DustwakeReel -nosound';$rate=0}
   'burn' {$opt+=' -CrownTest -CrownFilm -DustwakeReel -nosound';$rate=0}
   'pair' {$opt+=' -DustwakePair';$rate=48 }
   'play' {$opt+=' -DustwakeWren -DustwakeBounce';$rate=48}
   'shoulder' { $opt+=' -DustwakeShoulder' }
   'studio' {$opt+=' -DustwakeStudio'}
   'route' {$game=Join-Path $root 'Dustwake.exe';$opt="-unattended -RenderOffscreen -nullrhi -nosound -nosplash -DustwakeTest -DustwakeRoute -Courier=Cut -NoCrashDialog -abslog=`"$log`" -UserDir=`"$folder\RouteUser`""}
 }
 $look=''
 if($case -like '*fine*'){
    $look=',r.ScreenPercentage 135,r.Tonemapper.Sharpen 0.22,r.AntiAliasingMethod 2,r.TemporalAASamples 8,r.SSGI.Quality 3,r.SSR.Quality 3'
    if($case -like '*film'){$opt+=' -PriorLine'}
 }
 $opt+=" -ExecCmds=`"t.MaxFPS $rate$look`""
 $proc=Start-Process -WindowStyle Hidden -FilePath $game -ArgumentList $opt -PassThru -Wait -WorkingDirectory $root
 "$case code $($proc.ExitCode)"
 if(Test-Path $log){
  Select-String -Path $log -Pattern 'FOUNDRY |FIELD |CROWN |WREN stereo|CADENCE mag|WREN PAIR|WREN bank|NIGHT (Lens|Burst|Switch)|route completed|underrun|Fatal error|Error:|Assertion failed' |ForEach-Object Line|Select-Object -Last 9
  if($case -eq 'pair' -or $case -eq 'play'){
   $wav=if($case -eq 'pair'){'WrenPair.wav'}else{'WrenTake.wav'}
   $p=Join-Path $root "Dustwake\Saved\BouncedWavFiles\$wav"
   if(Test-Path $p){ Copy-Item $p -Destination (Join-Path $folder "$Prefix$case.wav") }
  }
 }else{ 'Missing log' }
 if($proc.ExitCode){break}
}





