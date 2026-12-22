@echo off
pushd "%~dp0"
"Dustwake\Binaries\Win64\Dustwake.exe" -windowed -ResX=1280 -ResY=720 -d3d11 -NoVSync -NoSplash -AudioMixer -DustwakeTest -Courier=RunCheck -CrownTest -CrownMove -DistrictLine -MeasureRaid -WorksReview
popd
