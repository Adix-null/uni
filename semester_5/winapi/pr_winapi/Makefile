CXX ?= g++

TARGET := pr_winapi.exe
SOURCE := pr_winapi\pr_winapi.cpp
BUILD_DIR := build

CXXFLAGS := -std=c++20 -Wall -Wextra
CPPFLAGS := -DUNICODE -D_UNICODE
LDLIBS := -lcomctl32 -luxtheme -lpsapi -lgdi32 -luser32 -lkernel32

DEBUG_FLAGS := -g -O0
RELEASE_FLAGS := -O2 -DNDEBUG

DEBUG_TARGET := $(BUILD_DIR)\Debug\$(TARGET)
RELEASE_TARGET := $(BUILD_DIR)\Release\$(TARGET)

.PHONY: all debug release run clean

all: release

debug: $(DEBUG_TARGET)

release: $(RELEASE_TARGET)

$(DEBUG_TARGET): $(SOURCE)
	@if not exist "$(BUILD_DIR)\Debug" mkdir "$(BUILD_DIR)\Debug"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEBUG_FLAGS) -mwindows $< -o $@ $(LDLIBS)

$(RELEASE_TARGET): $(SOURCE)
	@if not exist "$(BUILD_DIR)\Release" mkdir "$(BUILD_DIR)\Release"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(RELEASE_FLAGS) -mwindows $< -o $@ $(LDLIBS)

run: release
	@cmd.exe /c start "" "$(RELEASE_TARGET)"

clean:
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
