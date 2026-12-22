param([string]$Base="outputs/Dustwake Playtest")
$ErrorActionPreference="Stop"
$root=(Resolve-Path $Base).Path
$folder=(Resolve-Path "work/Production").Path
$game=Join-Path $root 'Dustwake\Binaries\Win64\Dustwake.exe'
foreach($size in 2,3,4){
 $list=@()
 $port=17811+$size
 foreach($idx in 1..$size){
    $address=if($idx -eq 1){"/Game/Choir?listen -port=$port"}else{"127.0.0.1:$port"}
    $log=Join-Path $folder "squad$size-$idx.log"
    $opt="$address -Courier=Test$size-$idx -nullrhi -nosound -unattended -DustwakeTest -DustwakeRescue -NoSplash -NoCrashDialog -MULTIHOME=127.0.0.1 -NoVSync -NoScreenMessages -abslog=`"$log`" -ExecCmds=`"t.MaxFPS 40`""
    $list+=Start-Process -WindowStyle Hidden -FilePath $game -ArgumentList $opt -PassThru -WorkingDirectory $root
    if($idx -eq 1){Start-Sleep -Seconds 3} else{Start-Sleep -Milliseconds 700}
 }
 foreach($proc in $list){if(-not $proc.WaitForExit(45000)){ $proc.Kill(); 'Timeout' }else{$proc.ExitCode}}
 Select-String -Path "$folder\squad$size-1.log" -Pattern 'entered, active couriers|rescue test down|Join succeeded|NetworkFailure|LogNet: Error'|ForEach-Object Line|Select-Object -Last 7
}
