// scene_manager.cpp  -  HANABI : central scene controller (JOINT file)
#include "scene_manager.h"
#include "festival.h"
#include <GL/glut.h>
// #include "kids_zone.h"     // <- Tasnia: uncomment when kids_zone is ready
// #include "fireworks.h"     // <- Tasnia: uncomment when fireworks is ready
// #include "audio.h"         // <- Tasnia: uncomment when audio is ready

#include <cstdlib>
#include <cstdio>

namespace {

// true  = the street starts in DAY mode and the round sun/moon button switches DAY <-> NIGHT
//         (sunset when going to night, sunrise when going back to day)
// false = fully automatic timeline (day -> transition -> night -> loop)
const bool MANUAL_NIGHT = true;

// set to true to print every mouse click (position) in the terminal - handy for testing
const bool DEBUG_CLICKS = false;

// Seconds a sunset / sunrise takes (manual mode)
const float TRANSITION = 7.0f;

// ----- automatic mode only -----
// Tasnia: add SCENE_KIDS_ZONE / SCENE_FIREWORKS here when her modules exist.
const Scene SEQUENCE[]   = { SCENE_FESTIVAL_DAY, SCENE_DAY_TO_NIGHT, SCENE_FESTIVAL_NIGHT };
const float DURATION[]   = { 8.0f,               9.0f,               8.0f };
const int   SEQ_LENGTH   = sizeof(SEQUENCE) / sizeof(SEQUENCE[0]);

int   g_index  = 0;
float g_timer  = 0.0f;
bool  g_paused = false;

// ----- manual mode -----
float g_p      = 0.0f;   // progress: 0 = day ... 1 = night
int   g_target = 0;      // 0 = going to / staying in day, 1 = going to / staying in night

float smoothstep01(float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return t * t * (3.0f - 2.0f * t);
}

void toScene(int wx, int wy, float& lx, float& ly) {     // window pixels -> scene coordinates
    float w = (float)glutGet(GLUT_WINDOW_WIDTH), h = (float)glutGet(GLUT_WINDOW_HEIGHT);
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    lx = wx * FESTIVAL_W / w;
    ly = FESTIVAL_H - wy * FESTIVAL_H / h;
}

void enterScene(int index) {
    g_index = index;
    g_timer = 0.0f;
    // Tasnia: start music / ambience for the new scene here, e.g. audioPlayScene(...)
}

void applyNightValue() {
    switch (SEQUENCE[g_index]) {
        case SCENE_FESTIVAL_DAY:   festivalSetNight(0.0f); break;
        case SCENE_DAY_TO_NIGHT:   festivalSetNight(smoothstep01(g_timer / DURATION[g_index])); break;
        case SCENE_FESTIVAL_NIGHT: festivalSetNight(1.0f); break;
        default: break;
    }
}

void nextScene() {
    int next = g_index + 1;
    if (next >= SEQ_LENGTH) next = 0;   // loops for now; final version ends at the finale
    enterScene(next);
    applyNightValue();
}

} // namespace

void sceneInit() {
    festivalInit();
    enterScene(0);
    g_p = 0.0f; g_target = 0;
    applyNightValue();
}

void sceneToggleMode() {
    if (MANUAL_NIGHT) { g_target = 1 - g_target; festivalPressButton(); }     // works in the middle of a transition too
}

void sceneUpdate(float dt) {
    if (g_paused) return;

    if (MANUAL_NIGHT) {
        float step = dt / TRANSITION;
        if (g_target == 1) { g_p += step; if (g_p > 1.0f) g_p = 1.0f; }
        else               { g_p -= step; if (g_p < 0.0f) g_p = 0.0f; }
        festivalSetNight(0.5f * (g_p + smoothstep01(g_p)));      // gentle ease, starts moving right away
        festivalSetModeButton(true, g_target == 1);              // day: MOON button, night: SUN button
        festivalUpdate(dt);
        return;
    }

    g_timer += dt;
    if (g_timer >= DURATION[g_index]) nextScene();
    applyNightValue();
    festivalSetModeButton(false, false);

    switch (SEQUENCE[g_index]) {
        case SCENE_FESTIVAL_DAY:
        case SCENE_DAY_TO_NIGHT:
        case SCENE_FESTIVAL_NIGHT:
            festivalUpdate(dt);
            break;
        // case SCENE_KIDS_ZONE: kidsZoneUpdate(dt); break;     // Tasnia
        // case SCENE_FIREWORKS: fireworksUpdate(dt); break;    // Tasnia
        default: break;
    }
}

void sceneDraw() {
    if (MANUAL_NIGHT) { festivalDraw(); return; }
    switch (SEQUENCE[g_index]) {
        case SCENE_FESTIVAL_DAY:
        case SCENE_DAY_TO_NIGHT:
        case SCENE_FESTIVAL_NIGHT:
            festivalDraw();
            break;
        // case SCENE_KIDS_ZONE: kidsZoneDraw(); break;         // Tasnia
        // case SCENE_FIREWORKS: fireworksDraw(); break;        // Tasnia
        default: break;
    }
}

void sceneMouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    float lx, ly;
    toScene(x, y, lx, ly);
    if (DEBUG_CLICKS) printf("click at scene (%.0f, %.0f)\n", lx, ly);
    if (MANUAL_NIGHT && festivalModeButtonHit(lx, ly)) sceneToggleMode();
}

void sceneMouseMove(int x, int y) {
    float lx, ly;
    toScene(x, y, lx, ly);
    festivalSetMouse(lx, ly);
    glutSetCursor((MANUAL_NIGHT && festivalModeButtonHit(lx, ly)) ? GLUT_CURSOR_INFO : GLUT_CURSOR_LEFT_ARROW);
}

void sceneKeyboard(unsigned char key) {
    switch (key) {
        case ' ':  g_paused = !g_paused; break;               // pause / resume
        case 'r':
        case 'R':  enterScene(0); g_p = 0.0f; g_target = 0; applyNightValue(); if (MANUAL_NIGHT) festivalSetNight(0.0f); g_paused = false; break;   // back to day
        case 'n':
        case 'N':  if (MANUAL_NIGHT) sceneToggleMode(); else nextScene(); break;   // day <-> night / skip scene
        // case 'm': case 'M': audioToggle(); break;          // Tasnia
        case 27:   exit(0); break;                            // ESC
        default: break;
    }
}

Scene sceneCurrent() {
    if (MANUAL_NIGHT) {
        if (g_p <= 0.0f && g_target == 0) return SCENE_FESTIVAL_DAY;
        if (g_p >= 1.0f && g_target == 1) return SCENE_FESTIVAL_NIGHT;
        return SCENE_DAY_TO_NIGHT;
    }
    return SEQUENCE[g_index];
}
bool scenePaused()  { return g_paused; }