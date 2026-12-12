# Simple Task Manager

A Win32 process viewer. `main.cpp` loads `taskcore.dll` at runtime, while
`taskmanager_ui.cpp` contains the window, controls, and process-list UI. The DLL
provides process enumeration, metrics, formatting, and sorting.

Build and run with:

```text
mingw32-make run
```

The Makefile builds one optimized executable and `taskcore.dll` in `build`.
Keep the DLL beside the executable when launching it directly.
