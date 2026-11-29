// taiko.h  -  HANABI : Taiko drum scene (festival drummers, beat rings, lantern flicker)
#ifndef TAIKO_H
#define TAIKO_H

const float TAIKO_DURATION = 14.0f;   // seconds the scene is shown

void resetTaiko();                    // call when the scene starts
void updateTaiko(float dt);           // call every frame while the scene is shown
void drawTaiko();                     // 1280 x 720 coordinates (same as the festival)
bool taikoClick(float x, float y);    // mouse click in scene coordinates: hit a drum yourself

#endif