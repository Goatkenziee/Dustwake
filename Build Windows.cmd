@echo off
setlocal
call "%~dp0Build Editor.cmd"
if errorlevel 1 exit /b 1
set "UE=C:\Program Files\Epic Games\UE_5.8\Engine"
call "%UE%\Build\BatchFiles\Build.bat" Dustwake Win64 Development "-Project=%~dp0Dustwake.uproject" -MaxParallelActions=2 -WaitMutex -NoUnity -NoEngineChanges
if errorlevel 1 exit /b 1
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=%~dp0Dustwake.uproject" -noP4 -platform=Win64 -clientconfig=Development -map=Choir -cook -stage -pak -archive "-archivedirectory=%~dp0Builds" -unattended -utf8output -nocompileeditor -skipbuildeditor -installed -NoDebugInfo
if errorlevel 1 exit /b 1
for %%F in (PLAY.txt Join.cmd CREDITS.txt) do copy /Y "%~dp0%%F" "%~dp0Builds\Windows\%%F" >nul
echo Your Windows build is in Builds\Windows.
endlocal
