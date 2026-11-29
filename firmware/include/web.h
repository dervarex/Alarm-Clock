#pragma once
#include "alarms.h"
#include "display.h"
#include "engine.h"

void webBegin(Config& cfg, Engine& engine, Display& display);
void webLoop();
