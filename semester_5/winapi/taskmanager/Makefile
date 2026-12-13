CXX ?= g++

TARGET := TaskManager.exe
BUILD_DIR := build
CORE_TARGET := TaskManager.dll
APP_TARGET := $(TARGET)
SOURCES := taskmanager\main.cpp taskmanager\taskmanager_ui.cpp taskmanager\process_snapshot.cpp
CORE_SOURCE := taskmanager\TaskManager\taskcore.cpp
CORE_DEPS := taskmanager\TaskManager\taskcore.h

CXXFLAGS := -std=c++20 -Wall -Wextra -O2 -DNDEBUG
CPPFLAGS := -DUNICODE -D_UNICODE
LDLIBS := -lcomctl32 -lcomdlg32 -luxtheme -lgdiplus -lshlwapi -lshell32 -lole32 -lgdi32 -luser32 -lkernel32
CORE_LDLIBS := -lpsapi -lkernel32
RC_SOURCE := taskmanager\taskmanager.rc
RC_DEPS := taskmanager\resource.h $(wildcard taskmanager/image_resources/*)
APP_DEPS := taskmanager\resource.h taskmanager\taskmanager_ui.h taskmanager\process_snapshot.h $(CORE_DEPS)
RESOURCE_OBJ := $(BUILD_DIR)\resources.o

.PHONY: all run clean

all: $(APP_TARGET) $(CORE_TARGET)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(APP_TARGET): $(SOURCES) $(APP_DEPS) $(RESOURCE_OBJ) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -mwindows $(SOURCES) $(RESOURCE_OBJ) -o $@ $(LDLIBS)

$(CORE_TARGET): $(CORE_SOURCE) $(CORE_DEPS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -shared -static-libgcc -static-libstdc++ $(CORE_SOURCE) -o $@ $(CORE_LDLIBS)

$(RESOURCE_OBJ): $(RC_SOURCE) $(RC_DEPS) | $(BUILD_DIR)
	windres $(CPPFLAGS) -I taskmanager -i $< -o $@

run: all
	@cmd.exe /c start "" "$(APP_TARGET)"

clean:
	@if exist "$(APP_TARGET)" del /q "$(APP_TARGET)"
	@if exist "$(CORE_TARGET)" del /q "$(CORE_TARGET)"
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
