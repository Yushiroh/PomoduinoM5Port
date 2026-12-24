// Draws the app's current screen on a 240x135, 16-bit sprite. Same code and fonts on the Cardputer and in the preview.
#pragma once
#ifdef ARDUINO
#include <M5GFX.h>
#else
#include <lgfx/v1/LGFX_Sprite.hpp>
#endif
#include "app.h"

void drawScreen(lgfx::LGFX_Sprite &cv, const App &app);
