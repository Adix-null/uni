# Simple Task Manager

A Win32 process viewer. `main.cpp` loads `taskcore.dll` at runtime, while
`taskmanager_ui.cpp` contains the window, controls, and process-list UI.
`process_snapshot.cpp` handles writing timestamped CSV snapshots. The DLL provides process enumeration, metrics, formatting, sorting, and process
termination. The UI can end a selected process immediately or append a snapshot to a chosen log file.

Build and run with:

```text
mingw32-make run
```

The Makefile builds the executable and `taskcore.dll` in the project directory.
The DLL must stay beside the executable when launching it directly.
