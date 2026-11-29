// scene_manager.cpp  -  HANABI : central scene controller (JOINT file)
#include "scene_manager.h"
#include "festival.h"
#include "kids_playzone.h"
#include "fireworks.h"
#include "opening_title.h"      // opening title scene
#include "bon_odori.h"          // NEW: Bon Odori dance
#include "taiko.h"              // NEW: taiko drums
#include "waiting_fireworks.h"   // NEW: waiting for the fireworks (riverbank)
#include "audio.h"
#include <GL/glut.h>

#include <cstdlib>
#include <cstdio>

namespace {

// true  = the street starts in DAY mode; the round sun/moon button (or N) switches DAY <-> NIGHT.
//         From NIGHT, press N to continue:  Kids' Play Zone -> Fireworks -> Finale -> back to day.
// false = fully automatic timeline (all scenes play one after another and loop)
const bool MANUAL_NIGHT = false;

// set to true to print every mouse click (position) in the terminal - handy for testing
const bool DEBUG_CLICKS = false;

// Seconds a sunset / sunrise takes (manual mode)
const float TRANSITION = 7.0f;

// ----- automatic mode only -----
// One line per scene, played top to bottom. Index 0 is the opening title: it plays once,
// then the loop continues from LOOP_START.  To drop a scene from the show, comment out its line.
// fadeIn / fadeOut = short fade through black at the start / end of the scene.
// (Not used where the scene continues smoothly: day -> sunset -> night, fireworks -> finale,
//  and not for the title, which fades itself.)
struct Step { Scene scene; float duration; bool fadeIn; bool fadeOut; };
const Step SEQ[] = {
    { SCENE_OPENING_TITLE,   OPENING_TITLE_DURATION, false, false },
    { SCENE_FESTIVAL_DAY,    20.0f,                  true,  false },
    { SCENE_DAY_TO_NIGHT,     7.0f,                  false, false },
    { SCENE_FESTIVAL_NIGHT,  20.0f,                  false, true  },
    { SCENE_BON_ODORI,       BON_ODORI_DURATION,     true,  true  },   // circle dance around the yagura
    { SCENE_KIDS_ZONE,       20.0f,                  true,  true  },
    { SCENE_TAIKO,           TAIKO_DURATION,         true,  true  },   // drums build the excitement
    { SCENE_WAITING,         WAITING_DURATION,       true,  true  },   // riverbank, first sparks
    { SCENE_FIREWORKS,       25.0f,                  true,  false },
    { SCENE_FINALE,          15.0f,                  false, true  },
};
const int   SEQ_LENGTH = sizeof(SEQ) / sizeof(SEQ[0]);
const int   LOOP_START = 1;                    // after the finale, go back to Festival Street - Day (skip the title)
const float FADE_TIME  = 0.5f;                 // seconds of each fade

int   g_index  = 0;
float g_timer  = 0.0f;
bool  g_paused = false;

// ----- manual mode -----
float g_p      = 0.0f;   // progress: 0 = day ... 1 = night
int   g_target = 0;      // 0 = going to / staying in day, 1 = going to / staying in night
int   g_stage  = 0;      // 0 = festival street, 1 = kids' zone, 2 = fireworks, 3 = finale

float smoothstep01(float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return t * t * (3.0f - 2.0f * t);
}

void toScene(int wx, int wy, float& lx, float& ly) {     // window pixels -> festival coordinates
    float w = (float)glutGet(GLUT_WINDOW_WIDTH), h = (float)glutGet(GLUT_WINDOW_HEIGHT);
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    lx = wx * FESTIVAL_W / w;
    ly = FESTIVAL_H - wy * FESTIVAL_H / h;
}

bool isTasniaScene(Scene s) {
    return s == SCENE_KIDS_ZONE || s == SCENE_FIREWORKS || s == SCENE_FINALE;
}

bool isTitleScene(Scene s) {
    return s == SCENE_OPENING_TITLE;
}

// the added scenes (Bon Odori, taiko, waiting for the fireworks) draw in 1280 x 720 themselves
bool isExtraScene(Scene s) {
    return s == SCENE_BON_ODORI || s == SCENE_TAIKO || s == SCENE_WAITING;
}

void drawExtraScene(Scene s) {
    switch (s) {
        case SCENE_BON_ODORI: drawBonOdori(); break;
        case SCENE_TAIKO:     drawTaiko();    break;
        default:              drawWaiting();  break;
    }
}

void updateExtraScene(Scene s, float dt) {
    switch (s) {
        case SCENE_BON_ODORI: updateBonOdori(dt); break;
        case SCENE_TAIKO:     updateTaiko(dt);    break;
        default:              updateWaiting(dt);  break;
    }
}

// Tasnia's scenes are drawn in a 1000 x 600 world; scale it to the 1280 x 720 festival window.
void drawTasniaScene(Scene s) {
    glPushMatrix();
    glScalef(FESTIVAL_W / 1000.0f, FESTIVAL_H / 600.0f, 1.0f);
    if (s == SCENE_KIDS_ZONE)      drawKidsPlayzone();
    else if (s == SCENE_FIREWORKS) drawFireworks(false);
    else                           drawFireworks(true);
    glPopMatrix();
}

// start-of-scene setup for Tasnia's scenes (and the title)
void startTasniaScene(Scene s) {
    if (s == SCENE_OPENING_TITLE) resetOpeningTitle();
    if (s == SCENE_BON_ODORI) resetBonOdori();
    if (s == SCENE_TAIKO)     resetTaiko();
    if (s == SCENE_WAITING)   resetWaiting();
    if (s == SCENE_KIDS_ZONE) resetKidsPlayzone();
    if (s == SCENE_FIREWORKS) resetFireworks();   // the finale continues the same sky, so no reset there
}

Scene stageScene(int stage) {
    switch (stage) {
        case 1:  return SCENE_KIDS_ZONE;
        case 2:  return SCENE_FIREWORKS;
        case 3:  return SCENE_FINALE;
        default: return SCENE_FESTIVAL_DAY;
    }
}

// current black-overlay strength (0 = none, 1 = fully black)
float fadeAlpha() {
    float a = 0.0f;
    if (SEQ[g_index].fadeIn && g_timer < FADE_TIME)
        a = 1.0f - g_timer / FADE_TIME;
    float remaining = SEQ[g_index].duration - g_timer;
    if (SEQ[g_index].fadeOut && remaining < FADE_TIME) {
        float b = 1.0f - remaining / FADE_TIME;
        if (b > a) a = b;
    }
    return a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a);
}

void drawFadeOverlay() {
    float a = fadeAlpha();
    if (a <= 0.001f) return;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, a);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(FESTIVAL_W, 0);
    glVertex2f(FESTIVAL_W, FESTIVAL_H); glVertex2f(0, FESTIVAL_H);
    glEnd();
    glPopAttrib();
}

void enterScene(int index) {
    g_index = index;
    g_timer = 0.0f;
    startTasniaScene(SEQ[index].scene);
}

void applyNightValue() {
    switch (SEQ[g_index].scene) {
        case SCENE_FESTIVAL_DAY:   festivalSetNight(0.0f); break;
        case SCENE_DAY_TO_NIGHT:   festivalSetNight(smoothstep01(g_timer / SEQ[g_index].duration)); break;
        case SCENE_FESTIVAL_NIGHT: festivalSetNight(1.0f); break;
        default: break;
    }
}

void nextScene() {
    int next = g_index + 1;
    if (next >= SEQ_LENGTH) next = LOOP_START;     // loop without replaying the title
    enterScene(next);
    applyNightValue();
}

// manual mode: jump to a stage
void enterStage(int stage) {
    g_stage = stage;
    startTasniaScene(stageScene(stage));
}

void restartAll() {
    g_stage = 0;
    g_p = 0.0f; g_target = 0;
    enterScene(0);                    // R = start again from the opening title
    applyNightValue();
    if (MANUAL_NIGHT) festivalSetNight(0.0f);
    resetFireworks();
    resetKidsPlayzone();
    g_paused = false;
}

} // namespace

void sceneInit() {
    festivalInit();
    audioInit();                      // music + festival ambience
    enterScene(0);
    g_p = 0.0f; g_target = 0; g_stage = 0;
    applyNightValue();
}

void sceneToggleMode() {
    if (MANUAL_NIGHT && g_stage == 0) { g_target = 1 - g_target; festivalPressButton(); }
}

void sceneUpdate(float dt) {
    if (g_paused) return;

    if (MANUAL_NIGHT) {
        if (g_stage != 0) return;     // Tasnia's scenes animate themselves while drawing
        float step = dt / TRANSITION;
        if (g_target == 1) { g_p += step; if (g_p > 1.0f) g_p = 1.0f; }
        else               { g_p -= step; if (g_p < 0.0f) g_p = 0.0f; }
        festivalSetNight(0.5f * (g_p + smoothstep01(g_p)));
        festivalSetModeButton(true, g_target == 1);
        festivalUpdate(dt);
        return;
    }

    g_timer += dt;
    if (g_timer >= SEQ[g_index].duration) nextScene();
    applyNightValue();
    festivalSetModeButton(false, false);

    Scene s = SEQ[g_index].scene;
    if (isTitleScene(s))           updateOpeningTitle(dt);
    else if (isExtraScene(s))      updateExtraScene(s, dt);
    else if (!isTasniaScene(s))    festivalUpdate(dt);
}

void sceneDraw() {
    if (MANUAL_NIGHT) {
        if (g_stage == 0) festivalDraw();
        else              drawTasniaScene(stageScene(g_stage));
        return;
    }
    Scene s = SEQ[g_index].scene;
    if (isTitleScene(s))       drawOpeningTitle();
    else if (isExtraScene(s))  drawExtraScene(s);
    else if (isTasniaScene(s)) drawTasniaScene(s);
    else                       festivalDraw();
    drawFadeOverlay();                                     // fade through black between scenes
}

void sceneMouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    float lx, ly;
    toScene(x, y, lx, ly);
    if (DEBUG_CLICKS) printf("click at scene (%.0f, %.0f)\n", lx, ly);

    if (sceneCurrent() == SCENE_KIDS_ZONE) {         // click the three games
        kidsPlayzoneMouseClick(x, y, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
        return;
    }
    if (!MANUAL_NIGHT && sceneCurrent() == SCENE_TAIKO) {        // click a drum to play it yourself
        taikoClick(lx, ly);
        return;
    }
    if (MANUAL_NIGHT && g_stage == 0 && festivalModeButtonHit(lx, ly)) sceneToggleMode();
}

void sceneMouseMove(int x, int y) {
    float lx, ly;
    toScene(x, y, lx, ly);

    if (sceneCurrent() == SCENE_KIDS_ZONE) {
        kidsPlayzoneMouseMove(x, y, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
        glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
        return;
    }
    festivalSetMouse(lx, ly);
    bool overButton = MANUAL_NIGHT && g_stage == 0 && festivalModeButtonHit(lx, ly);
    glutSetCursor(overButton ? GLUT_CURSOR_INFO : GLUT_CURSOR_LEFT_ARROW);
}

void sceneKeyboard(unsigned char key) {
    switch (key) {
        case ' ':  g_paused = !g_paused; break;               // pause / resume (festival street)
        case 'r':
        case 'R':  restartAll(); break;                        // back to the opening title
        case 'n':
        case 'N':
            if (!MANUAL_NIGHT) { nextScene(); break; }
            if (g_stage == 0) {
                if (g_target == 0) sceneToggleMode();          // day -> night
                else               enterStage(1);              // night -> kids' zone
            } else if (g_stage == 3) {
                restartAll();                                  // after the finale: start again
            } else {
                enterStage(g_stage + 1);                       // kids -> fireworks -> finale
            }
            break;
        case 'm':
        case 'M':  audioToggle(); break;                      // sound on / off
        case 27:   exit(0); break;                            // ESC
        default: break;
    }
}

Scene sceneCurrent() {
    if (MANUAL_NIGHT) {
        if (g_stage != 0) return stageScene(g_stage);
        if (g_p <= 0.0f && g_target == 0) return SCENE_FESTIVAL_DAY;
        if (g_p >= 1.0f && g_target == 1) return SCENE_FESTIVAL_NIGHT;
        return SCENE_DAY_TO_NIGHT;
    }
    return SEQ[g_index].scene;
}
bool scenePaused()  { return g_paused; }