// bon_odori.h  -  HANABI : Bon Odori scene (yukata dancers circling a lantern-hung yagura tower)
#ifndef BON_ODORI_H
#define BON_ODORI_H

const float BON_ODORI_DURATION = 18.0f;   // seconds the scene is shown

void resetBonOdori();             // call when the scene starts
void updateBonOdori(float dt);    // call every frame while the scene is shown
void drawBonOdori();              // 1280 x 720 coordinates (same as the festival)

#endif