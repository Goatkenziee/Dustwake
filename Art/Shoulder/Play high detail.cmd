@echo off
pushd "%~dp0"
"Dustwake\Binaries\Win64\Dustwake.exe" -windowed -ResX=1280 -ResY=720 -d3d11 -NoSplash -AudioMixer -ExecCmds="r.ScreenPercentage 135,r.Tonemapper.Sharpen 0.22,r.AntiAliasingMethod 2,r.TemporalAASamples 8,r.SSGI.Quality 3,r.SSR.Quality 3"
popd
