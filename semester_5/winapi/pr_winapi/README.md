# Simple Task Manager

A Win32 process viewer. `main.cpp` loads `taskcore.dll` at runtime, while
`taskmanager_ui.cpp` contains the window, controls, and process-list UI. The DLL
provides process enumeration, metrics, formatting, sorting, and process
termination. The UI can end a selected process after confirmation or append a
timestamped CSV snapshot to a chosen log file.

Build and run with:

```text
mingw32-make run
```

The Makefile builds one optimized executable and `taskcore.dll` in `build`.
Keep the DLL beside the executable when launching it directly.
