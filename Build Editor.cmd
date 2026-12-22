@echo off
setlocal
set "UE=C:\Program Files\Epic Games\UE_5.8\Engine"
if not exist "%UE%\Build\BatchFiles\Build.bat" (
  echo Set UE to the Unreal Engine 5.8 Engine directory in this script.
  exit /b 1
)
call "%UE%\Build\BatchFiles\Build.bat" DustwakeEditor Win64 Development "-Project=%~dp0Dustwake.uproject" -NoHotReloadFromIDE -MaxParallelActions=2 -WaitMutex -NoUnity -NoEngineChanges
exit /b %errorlevel%
