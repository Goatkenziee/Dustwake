# Local tests

These are the Windows dev harnesses. Run from the original workspace root with the game at outputs/Dustwake Lab and source in work/Dustwake. For example, run the PowerShell script qa.ps1 with the case list 'perf,peak30,peak60,cad60' and base 'outputs/Dustwake Lab'. Use a new log prefix to preserve the recorded results. Run network.ps1 for the localhost listen-server check. The tests use an isolated QA profile. The 'signature', 'reelrun' and 'print' cases write captures under the test installation. Run them in a separate copy to preserve previous raw frames.

The media scripts also expect the two local archive paths work/Pack9/Windows and work/Shift9 for the 0.9 raw runs, and work/Production for final logs. They are workspace-specific helpers. The standalone audio session one folder above works without these materials. Compare.html is the template for the Review directory next to Dustwake.exe.
