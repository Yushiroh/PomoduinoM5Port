// The painted world behind the time: a desk with a window, a garden, a starry hill, a desert with an hourglass,
// a party. Everything is worked out from the scene's clock and the progress of the round; nothing is stored.
#pragma once
#include "mascot.h"

struct Light {                 // what a scene needs to know
  uint32_t ms = 0;             // scene clock: stands still while paused
  float prog = 0;              // 0..1 of the phase
  bool full = true;            // false: calm, only the slow background
};

const int GROUND = 118;        // scenes are painted from y 16 to here

void deskBack(Px &p, const Light &l);
void deskFront(Px &p, const Light &l);        // in front of the mascot's body
void gardenBack(Px &p, const Light &l);
void gardenFront(Px &p, const Light &l);
void gardenAir(Px &p, const Light &l);        // what flies about: painted anew in every picture
void nightBack(Px &p, const Light &l);
void nightFront(Px &p, const Light &l);
void nightAir(Px &p, const Light &l);
void desertBack(Px &p, const Light &l);
void desertFront(Px &p, const Light &l);
void desertAir(Px &p, const Light &l);
void partyBack(Px &p, const Light &l, uint16_t a, uint16_t b);
void confetti(Px &p, uint32_t ms);
void dotsBack(Px &p, uint32_t ms, uint16_t ground, uint16_t dot);   // menus: big soft dots drifting by

// props
void laptop(Px &p, int x, int y, uint32_t ms);
void book(Px &p, float x, float y, float turn);     // turn 0..1: a page on its way over
void glass(Px &p, float x, float y, float full);
void zs(Px &p, uint32_t ms, float x, float y);
void questionMark(Px &p, float x, float y);
void sweat(Px &p, float x, float y);
void thinking(Px &p, uint32_t ms, float x, float y);
void miniTomato(Px &p, int x, int y);               // 9x9, for the round counter and the progress bar
