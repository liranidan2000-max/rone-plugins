' Started by the Windows task "RONE Release Check". No window, nothing takes focus, no prompts.
' nightly.mjs brings its own clone of this repo to GitHub's main and runs the check from there; it leaves nightly-run.json
' behind, and the task's result is its exit code (0 = it looked at every product, red stations or not). 31.12.2026
Set sh = CreateObject("WScript.Shell")
WScript.Quit sh.Run("""D:\RONE PLUGINS\tools\node-v24.20.0-win-x64\node.exe"" ""D:\RONE PLUGINS\rone-plugins\scripts\release-check\nightly.mjs"" --quiet", 0, True)
