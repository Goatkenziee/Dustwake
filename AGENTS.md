# Notes for coding assistants

Unreal Engine 5.8 project, one C++ module, Windows. Read `HANDOFF.md` first, then `TECHNICAL_ARCHITECTURE.md`.

- Fresh clone: `powershell -ExecutionPolicy Bypass -File setup.ps1 -Build`.
- Compile: `Art/Milestone1/make.sh code` (game) and `make.sh editor` (editor module), from Git Bash. After changes to a class or `UPROPERTY`, compile both. Local variables that hide class members are errors.
- Check: `Art\Milestone1\check.ps1 -Build BUILD -Cases route,rescue,proof,net -Tag NAME`. Write results into `TEST_RESULTS.md`, including failures.
- Never commit Epic's files, access tokens, e-mail addresses or home folders. `python Docs/publish_check.py` must be clean before every push.
- Big binary files count against the storage every time they change. Commit them when they are finished.
- `Source/Dustwake/CeciliaMarks.inl` and everything in `Content/Cecilia` are written by tools. Change the generator in `Art/World`, not the output.
- `District.cpp` builds the street from one fixed random stream. Do not add or remove random calls in the middle.
- Do not describe something as finished because a picture looks right. Compile it, run the checks, measure it.
