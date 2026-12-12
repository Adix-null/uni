CXX ?= g++

TARGET := pr_winapi.exe
SOURCE := pr_winapi\pr_winapi.cpp
BUILD_DIR := build

CXXFLAGS := -std=c++20 -Wall -Wextra
CPPFLAGS := -DUNICODE -D_UNICODE
LDLIBS := -lcomctl32 -luxtheme -lpsapi -lgdiplus -lshlwapi -lshell32 -lole32 -lgdi32 -luser32 -lkernel32
RC_SOURCE := pr_winapi\pr_winapi.rc
RC_DEPS := pr_winapi\resource.h $(wildcard pr_winapi/image_resources/*)
DEBUG_RES := $(BUILD_DIR)\Debug\resources.o
RELEASE_RES := $(BUILD_DIR)\Release\resources.o

DEBUG_FLAGS := -g -O0
RELEASE_FLAGS := -O2 -DNDEBUG

DEBUG_TARGET := $(BUILD_DIR)\Debug\$(TARGET)
RELEASE_TARGET := $(BUILD_DIR)\Release\$(TARGET)

.PHONY: all debug release run clean

all: release

debug: $(DEBUG_TARGET)

release: $(RELEASE_TARGET)

$(DEBUG_TARGET): $(SOURCE) $(DEBUG_RES)
	@if not exist "$(BUILD_DIR)\Debug" mkdir "$(BUILD_DIR)\Debug"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEBUG_FLAGS) -mwindows $(SOURCE) $(DEBUG_RES) -o $@ $(LDLIBS)

$(RELEASE_TARGET): $(SOURCE) $(RELEASE_RES)
	@if not exist "$(BUILD_DIR)\Release" mkdir "$(BUILD_DIR)\Release"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(RELEASE_FLAGS) -mwindows $(SOURCE) $(RELEASE_RES) -o $@ $(LDLIBS)

$(DEBUG_RES): $(RC_SOURCE) $(RC_DEPS)
	@if not exist "$(BUILD_DIR)\Debug" mkdir "$(BUILD_DIR)\Debug"
	windres $(CPPFLAGS) -I pr_winapi -i $< -o $@

$(RELEASE_RES): $(RC_SOURCE) $(RC_DEPS)
	@if not exist "$(BUILD_DIR)\Release" mkdir "$(BUILD_DIR)\Release"
	windres $(CPPFLAGS) -I pr_winapi -i $< -o $@

run: release
	@cmd.exe /c start "" "$(RELEASE_TARGET)"

clean:
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
