// scene_manager.h  -  HANABI : central scene controller (JOINT file)
// Nuzhat + Tasnia agree on this interface. Only the festival scenes are
// wired up right now; Tasnia adds her scenes later at the marked places.
#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

enum Scene {
    SCENE_FESTIVAL_DAY = 0,     // Nuzhat
    SCENE_DAY_TO_NIGHT,         // Nuzhat
    SCENE_FESTIVAL_NIGHT,       // Nuzhat
    SCENE_KIDS_ZONE,            // Tasnia  (not wired yet)
    SCENE_FIREWORKS,            // Tasnia  (not wired yet)
    SCENE_COUNT
};

void  sceneInit();                       // call once after window creation
void  sceneUpdate(float dt);             // call every frame
void  sceneDraw();                       // call from display()
void  sceneKeyboard(unsigned char key);  // Space, R, N, (M = sound later)
void  sceneMouse(int button, int state, int x, int y);   // click on the NIGHT MODE button
void  sceneMouseMove(int x, int y);                      // hover effect + hand cursor
void  sceneStartNight();                 // begin the sunset -> night transition
Scene sceneCurrent();
bool  scenePaused();

#endif