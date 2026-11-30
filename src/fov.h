// What the other parts use from fov.cpp.
#pragma once
#include "common.h"

void InstallFov();
void FovSave();                 // the writer thread: offsets changed with the keys go to the ini
