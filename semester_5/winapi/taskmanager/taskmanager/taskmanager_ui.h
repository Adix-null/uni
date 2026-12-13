#pragma once

#include <windows.h>

#include "TaskManager/taskcore.h"

int RunTaskManagerUI(HINSTANCE instance, int showCommand, const TaskCoreApi& taskCore);
