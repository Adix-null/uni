#pragma once

#include <windows.h>

#include "taskcore/taskcore.h"

int RunTaskManagerUI(HINSTANCE instance, int showCommand, const TaskCoreApi& taskCore);
