# TaskManager

### Overview of file structure
`main.cpp` loads `TaskManager.dll` at runtime, while `taskmanager_ui.cpp` contains the window, controls, and process-list UI. `process_snapshot.cpp` handles writing timestamped CSV snapshots. The DLL code is in `taskmanager/TaskManager/` and provides process listing, metrics, formatting, sorting, and process termination. The Makefile builds `TaskManager.exe` and `TaskManager.dll` in the project directory.


### UI
You can scroll the list to view each process, sort process metrics columns by clicking on the header, end a selected process immediately (except itself and some important system ones) or append a snapshot to a chosen log file.

### Running the program
I didn't want to use Codeblocks, but I wrote a makefile so that the project is still easy to run with mingw32 installed. First, if it's not setup already, include mingw32 in PATH:
```
set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
```

Then from the containing folder, build and run the program with:
```
mingw32-make run
```

Or just run with:
```
.\TaskManager.exe
```