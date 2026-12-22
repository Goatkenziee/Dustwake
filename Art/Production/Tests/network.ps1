$ErrorActionPreference='Stop'
$folder=(New-Item -ItemType Directory -Force -Path 'work/Production').FullName
$root=(Resolve-Path 'outputs/Dustwake Lab').Path
$game=Join-Path $root 'Dustwake\Binaries\Win64\Dustwake.exe'
$procs=@()
foreach($name in 'host','guest'){
    $log=Join-Path $folder "link$name.log"
    $address=if($name -eq 'host'){'/Game/Choir?listen -port=17795'}else{'127.0.0.1:17795'}
    $opt="$address -Courier=Link$name -nullrhi -nosound -unattended -DustwakeTest -LabLink -NoSplash -NoCrashDialog -MULTIHOME=127.0.0.1 -NoVSync -NoScreenMessages -abslog=`"$log`" -ExecCmds=`"t.MaxFPS 60`""
    $procs+=Start-Process -WindowStyle Hidden -FilePath $game -ArgumentList $opt -PassThru -WorkingDirectory $root
    Start-Sleep 3
}
foreach($proc in $procs){if(-not $proc.WaitForExit(36000)){ $proc.Kill(); 'Test timed out' }}
Select-String -Path "$folder\link*.log" -Pattern 'LABLINK |Join succeeded|FailureReceived|FATAL|bind failed|Connection failed|dodge start|NetworkFailure'|ForEach-Object Line|Select-Object -Last 10
