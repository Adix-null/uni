# Simple Task Manager

My project is a process viewer. `main.cpp` loads `taskcore.dll` at runtime, while `taskmanager_ui.cpp` contains the window, controls, and process-list UI. `process_snapshot.cpp` handles writing timestamped CSV snapshots. The DLL provides process listing, metrics, formatting, sorting, and process termination. You can sort process metrics columns, end a selected process immediately (except itself and some important system ones) or append a snapshot to a chosen log file.

First, if it's not setup already, include mingw32 in PATH:
```
set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
```

Then from the containing folder, run the program with:
```
.\pr_winapi.exe
```

Or build and run with:

```
mingw32-make run
```

The Makefile builds the executable and `taskcore.dll` in the project directory.
