#!/bin/bash
# Build steps for one look iteration.  make.sh code | content | cook NAME   (or several in order)
# Logs go to Saved/Logs/Milestone1. Run from Git Bash.
. "$(dirname "${BASH_SOURCE[0]}")/../env.sh"; L="$R/Saved/Logs/Milestone1"; mkdir -p "$L" "$R/Saved/Look"
# Everything here gives way to a game that is being played. Children inherit the priority.
powershell -NoProfile -Command "(Get-Process -Id $(cat /proc/$$/winpid)).PriorityClass='BelowNormal'" 2>/dev/null
# True while somebody is playing: a Dustwake window that this script did not open is in front.
busy(){ powershell -NoProfile -Command "Add-Type 'using System;using System.Runtime.InteropServices;public class Fg{[DllImport(\"user32.dll\")]public static extern IntPtr GetForegroundWindow();[DllImport(\"user32.dll\")]public static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);}'; \$p=0; [void][Fg]::GetWindowThreadProcessId([Fg]::GetForegroundWindow(),[ref]\$p); if((Get-Process -Id \$p -EA 0).ProcessName -eq 'Dustwake'){exit 0}; exit 1"; }
code(){ "$UE/Build/BatchFiles/Build.bat" Dustwake Win64 Development -Project="$W\\Dustwake.uproject" -MaxParallelActions=${JOBS:-3} -WaitMutex -NoUnity -NoEngineChanges > $L/code.log 2>&1; r=$?; grep -E "error C|error LNK|fatal error|Result:" $L/code.log | sort -u | head -12 | cut -c1-230; return $r; }
editor(){ "$UE/Build/BatchFiles/Build.bat" DustwakeEditor Win64 Development -Project="$W\\Dustwake.uproject" -MaxParallelActions=${JOBS:-3} -WaitMutex -NoUnity -NoEngineChanges > $L/editor.log 2>&1; r=$?; grep -E "error C|error LNK|fatal error|Result:" $L/editor.log | sort -u | head -12 | cut -c1-230; return $r; }
script(){ "$UE/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\Dustwake.uproject" -run=pythonscript -script="$RW/Art/Milestone1/$1.py" -unattended -nosplash -stdout -FullStdOutLogOutput > $L/$1.log 2>&1; grep -E "WORLD |LogPython: Error" $L/$1.log | grep -v "Summary" | sed 's/.*LogPython: //' | sort | uniq -c | sort -rn | head -${2:-6} | cut -c1-200; ! grep -q "WORLD failed" $L/$1.log; }
# world: Art/World/world.py, stages in STAGES
world(){ "$UE/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\Dustwake.uproject" -run=pythonscript -script="$RW/Art/World/world.py" -unattended -nosplash -stdout -FullStdOutLogOutput ${EXTRA} > $L/world.log 2>&1; grep -E "WORLD |LogPython: Error|WORLDKIT|Failed to compile|error X[0-9]+|Shader compil.*error" $L/world.log | grep -v "WORLD variant\|WORLD material\|WORLD textures" | sed "s/.*LogPython: //" | awk "!s[\$0]++" | head -${2:-40} | cut -c1-420; ! grep -q "WORLD failed" $L/world.log; }
# bake [Preview|Medium|High|Production]: light, mirrors and light volume of the hospital. A full bake keeps the PC busy, so it runs at low priority.
bake(){ "$UE/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\Dustwake.uproject" -run=ResavePackages -Map=Cecilia -BuildLighting -BuildReflectionCaptures -AllowCommandletRendering -Quality=${1:-Preview} -unattended -nosplash -stdout -FullStdOutLogOutput > $L/bake.log 2>&1; r=$?; grep -E "Failed to compile Material|error X[0-9]+|Lightmass|Swarm|Illumination|LogStaticLighting|LogEditorBuild|Total time|: Error" $L/bake.log | sed 's/^\[[^]]*\]\[[^]]*\]//' | awk '!s[$0]++' | head -${2:-40} | cut -c1-260; return $r; }
# Stages, then mirrors into Builds/NAME. A build that is being played is never overwritten: pick another NAME.
cook(){ if powershell -NoProfile -Command "if(Get-Process Dustwake -EA 0|?{\$_.Path -like '*\\Builds\\$1\\*'}){exit 7}"; [ $? -eq 7 ]; then echo "Builds/$1 is running, choose another name"; return 7; fi
  "$UE/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$W\\Dustwake.uproject" -noP4 -platform=Win64 -clientconfig=Development -map=${MAPS:-Choir} -skipbuild -cook -stage -pak -unattended -utf8output -nocompileeditor -skipbuildeditor -installed -NoDebugInfo > $L/cook.log 2>&1; r=$?; grep -E "Failed to compile Material|error X[0-9]+|BUILD SUCCESSFUL|BUILD FAILED|: error:|LogCook: Error" $L/cook.log | sort | uniq -c | sort -rn | head -14 | cut -c1-300; [ $r -eq 0 ] && copy "$1"; return $r; }
copy(){ robocopy "$W\\Saved\\StagedBuilds\\Windows" "$W\\Builds\\$1\\Windows" //MIR //XD Saved //MT:8 //NFL //NDL //NJH //NJS //NP //R:1 //W:1 > /dev/null; [ $? -lt 8 ] && echo "staged -> Builds/$1"; }
clone(){ robocopy "$W\\Builds\\$1\\Windows" "$W\\Builds\\$2\\Windows" //MIR //XD Saved //MT:4 //NFL //NDL //NJH //NJS //NP //R:1 //W:1 > /dev/null; [ $? -lt 8 ] && echo "Builds/$1 -> Builds/$2"; }
exe(){ cp "$R/Binaries/Win64/Dustwake.exe" "$R/Builds/$1/Windows/Dustwake/Binaries/Win64/Dustwake.exe" && echo "exe -> $1"; }
# plates BUILD TAG all|Name+Name [LOOK] [extra switches]
plates(){ if [ -z "$FORCE" ] && busy; then echo "somebody is playing, no pictures now"; return 9; fi; X=""; if [ "$3" != all ]; then X="-PlateOnly=$3"; fi; if [ -n "$4" ]; then X="$X -Look=$RW/Saved/Looks/${4}.txt"; fi
  cd "$R"; B="Builds/$1"; if [ -d "$B/Windows" ]; then B="$B/Windows"; fi
  powershell -NoProfile -ExecutionPolicy Bypass -File Art/Milestone1/check.ps1 -Build "$B" -Cases plates -Tag "$2" -Width 1920 -Height 1080 -Limit 170 -Extra "$X $5" 2>&1 | grep -E "^\[|PLATE [A-Z]|WORLD missing|Fatal|Assert|Exception" | sed 's/.*Display: //' | cut -c1-130
  python Art/Milestone1/sheet.py "$2" "$RW/Saved/Look/${2}.jpg"; }
"$@"
