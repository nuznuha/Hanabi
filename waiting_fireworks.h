// waiting_fireworks.h  -  HANABI : "Waiting for the fireworks" riverbank scene (dusk, mats, the first sparks)
#ifndef WAITING_FIREWORKS_H
#define WAITING_FIREWORKS_H

const float WAITING_DURATION = 16.0f;   // seconds the scene is shown

void resetWaiting();             // call when the scene starts
void updateWaiting(float dt);    // call every frame while the scene is shown
void drawWaiting();              // 1280 x 720 coordinates (same as the festival)

#endif