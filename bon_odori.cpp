// bon_odori.cpp  -  HANABI : Bon Odori (the circle dance at the heart of a summer festival)
// Night plaza, a wooden yagura tower with a taiko drummer and a red-and-white curtain,
// lantern strings running out to poles around the plaza, and yukata dancers circling
// the tower in time with the drum. Far dancers show their faces, near dancers their backs.
#include "bon_odori.h"
#include "scene_kit.h"

using namespace kit;

namespace {

float g_t = 0.0f;

const float TX      = 640.0f;     // tower centre x
const float TOP_Y   = 520.0f;     // where the lantern strings start
const float RING_CX = 640.0f, RING_CY = 150.0f, RING_RX = 440.0f, RING_RY = 92.0f;
const int   DANCERS = 12;
const float BEAT    = 0.54f;      // seconds per drum beat

// ------------------------------------------------------------------ backdrop
void drawBackdrop() {
    // sky
    vgrad(0, 300, W, 420, 0.33f, 0.15f, 0.22f, 0.03f, 0.04f, 0.13f);
    skyStars(g_t, 430, 715, 1.0f, 100);

    // soft hills
    col(0.10f, 0.09f, 0.18f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 16; i++) {
        float x = i * (W / 16.0f);
        glVertex2f(x, 300); glVertex2f(x, 345 + 38 * sinf(i * 0.9f) + 22 * sinf(i * 2.3f + 1));
    }
    glEnd();
    col(0.05f, 0.06f, 0.10f);                                 // tree line
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 64; i++) {
        float x = i * (W / 64.0f);
        glVertex2f(x, 300); glVertex2f(x, 322 + 16 * hash(i * 5) + 8 * sinf(i * 0.7f));
    }
    glEnd();

    // distant festival stalls (silhouettes with warm light)
    for (int i = 0; i < 11; i++) {
        float x = 40 + i * 118 + 18 * hash(i);
        if (x > 470 && x < 810) continue;                      // keep the centre clear for the tower
        float w = 78, h = 30 + 10 * hash(i + 20);
        col(0.07f, 0.05f, 0.09f); rect(x, 296, w, h);
        col(0.16f, 0.08f, 0.12f); tri(x - 8, 296 + h, x + w + 8, 296 + h, x + w * 0.5f, 296 + h + 20);
        float fl = 0.85f + 0.15f * sinf(g_t * 6 + i * 1.7f);
        col(1.0f, 0.70f, 0.32f, 0.65f * fl); rect(x + 10, 304, w - 20, 16);
        glow(x + w * 0.5f, 312, 70, 1.0f, 0.6f, 0.25f, 0.18f * fl);
    }

    // ground
    vgrad(0, 0, W, 306, 0.09f, 0.06f, 0.07f, 0.20f, 0.14f, 0.14f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    col(0.36f, 0.26f, 0.20f, 0.85f); ellipse(RING_CX, RING_CY - 4, RING_RX + 150, RING_RY + 66, 48);   // dance plaza
    col(0.44f, 0.32f, 0.24f, 0.55f); ellipse(RING_CX, RING_CY - 4, RING_RX + 60,  RING_RY + 28, 48);
    col(0.30f, 0.21f, 0.16f, 0.9f);  ellipse(RING_CX, 236, 190, 24, 32);                              // tower footing
    glow(RING_CX, 170, 560, 1.0f, 0.62f, 0.30f, 0.16f);
}

// ------------------------------------------------------------------ yagura tower
void drumAndDrummer(float lit) {
    float p = g_t / BEAT;
    float f = p - floorf(p);
    float hit = 1.0f - powf(0.5f - 0.5f * cosf(2 * PI * f), 0.7f);     // 1 at the moment of contact

    // drummer standing behind the drum (happi coat)
    Look hap = {{0.96f, 0.95f, 0.92f}, {0.78f, 0.12f, 0.12f}, {0.06f, 0.05f, 0.05f}, 0};
    person(TX, 360, 0.95f, hap, false, 130, 130, 0, 0);
    col(0.95f, 0.95f, 0.95f); rect(TX - 12, 446, 24, 5);                // hachimaki
    col(0.78f, 0.12f, 0.12f); rect(TX - 12, 448, 24, 2);

    // drum on its stand (seen from the front)
    col(0.28f, 0.14f, 0.08f); rect(TX - 36, 358, 8, 36); rect(TX + 28, 358, 8, 36);
    col(0.40f, 0.20f, 0.10f); circle(TX, 408, 40, 36);
    col(0.82f, 0.68f, 0.46f); circle(TX, 408, 33, 36);
    col(0.90f, 0.78f, 0.56f); circle(TX, 408, 21, 28);
    col(0.60f, 0.40f, 0.20f); circle(TX, 408, 7, 16);
    col(0.95f, 0.80f, 0.35f);
    for (int i = 0; i < 16; i++) {
        float a = 2 * PI * i / 16;
        circle(TX + cosf(a) * 37, 408 + sinf(a) * 37, 1.7f, 6);
    }
    glow(TX, 408, 70, 1.0f, 0.7f, 0.3f, 0.35f * hit * lit);

    // sticks: one raised while the other strikes
    for (int sd = -1; sd <= 1; sd += 2) {
        float raise = (sd < 0) ? (1 - hit) : hit;
        float hx = TX + sd * (38 + 8 * raise), hy = 436 + 42 * raise;
        col(0.55f, 0.34f, 0.16f);
        bar(hx, hy, TX + sd * 10, 408 + 4, 4.0f);
    }
}

void drawYagura(float lit) {
    // posts
    col(0.30f, 0.16f, 0.09f);
    for (int sd = -1; sd <= 1; sd += 2) {
        rect(TX + sd * 128 - 7, 238, 14, 122);
        rect(TX + sd * 124 - 5, 358, 10, 118);
    }
    col(0.22f, 0.11f, 0.07f);                                           // cross braces
    bar(TX - 128, 244, TX + 128, 346, 5); bar(TX + 128, 244, TX - 128, 346, 5);

    // kujira-maku curtain: red & white stripes with scalloped hem
    float sway = 2.0f * sinf(g_t * 1.6f);
    for (int i = 0; i < 14; i++) {
        float x0 = TX - 140 + i * 20, x1 = x0 + 20;
        if (i % 2 == 0) col(0.80f, 0.12f, 0.12f); else col(0.96f, 0.94f, 0.90f);
        float hem = 284 + sway * (i % 2 ? 1 : -1) * 0.4f;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f((x0 + x1) * 0.5f, 335);
        glVertex2f(x0, 346); glVertex2f(x0, hem + 10);
        glVertex2f((x0 + x1) * 0.5f, hem - 4);
        glVertex2f(x1, hem + 10); glVertex2f(x1, 346);
        glEnd();
    }
    // deck
    col(0.46f, 0.27f, 0.14f); rect(TX - 150, 346, 300, 14);
    col(0.30f, 0.16f, 0.09f); rect(TX - 150, 346, 300, 3);

    // railing
    col(0.30f, 0.16f, 0.09f);
    for (int i = 0; i <= 6; i++) rect(TX - 148 + i * 49.3f, 360, 5, 26);
    rect(TX - 150, 384, 300, 5);

    drumAndDrummer(lit);

    // roof
    col(0.10f, 0.08f, 0.10f);
    quad(TX - 175, 468, TX + 175, 468, TX + 118, 520, TX - 118, 520);
    col(0.20f, 0.14f, 0.14f);
    quad(TX - 175, 468, TX + 175, 468, TX + 168, 474, TX - 168, 474);
    col(0.85f, 0.65f, 0.28f); rect(TX - 4, 520, 8, 16); tri(TX - 6, 536, TX + 6, 536, TX, 556);   // finial
    // hanging big lanterns under the eaves
    for (int sd = -1; sd <= 1; sd += 2)
        lantern(TX + sd * 150, 436, 34, 44, 0.90f, 0.14f, 0.12f, lit * (0.9f + 0.1f * sinf(g_t * 7 + sd)));
}

// ------------------------------------------------------------------ lantern strings & poles
struct Pole { float x, top, base; };
const Pole POLES[6] = {
    {  40, 372, 205}, { 250, 404, 120}, { 455, 428, 78},
    { 825, 428, 78}, {1030, 404, 120}, {1240, 372, 205}
};

void drawPolesBack() {                                          // poles first (they are behind lanterns)
    for (int i = 0; i < 6; i++) {
        float w = 5.0f + (i == 2 || i == 3 ? 0 : 1) * 1.5f;
        col(0.26f, 0.14f, 0.09f);
        bar(POLES[i].x, POLES[i].base, POLES[i].x, POLES[i].top + 8, w);
    }
}

void drawStrings(float lit) {
    for (int i = 0; i < 6; i++) {
        const Pole& p = POLES[i];
        float dist = fabsf(p.x - TX);
        int n = (int)(dist / 85.0f) + 3;
        float sag = 18.0f + dist * 0.045f;
        lanternString(TX + (p.x < TX ? -60.0f : 60.0f), TOP_Y - 6, p.x, p.top, sag, n,
                      24 + (dist > 500 ? 4 : 0), 32 + (dist > 500 ? 4 : 0), lit, g_t, i * 3);
    }
}

// ------------------------------------------------------------------ dancers
struct DancerPos { float x, y, s; bool back; int id; };

void danceArms(int id, float& L, float& R, float& bob) {
    float ph = g_t * (2 * PI / (BEAT * 4.0f)) + id * 0.05f;     // one dance gesture = 4 beats
    L = 75 + 55 * sinf(ph);
    R = 75 + 55 * sinf(ph + PI * 0.5f);
    bob = 2.5f * fabsf(sinf(g_t * PI / BEAT));
}

void drawDancer(const DancerPos& d) {
    // shadow
    col(0, 0, 0, 0.28f); ellipse(d.x, d.y + 1, 22 * d.s, 6 * d.s, 16);
    float L, R, bob;
    danceArms(d.id, L, R, bob);
    person(d.x, d.y, d.s, lookN(d.id), d.back, L, R, 0, bob * d.s);
}

void drawDancers(bool farSide) {
    DancerPos list[DANCERS];
    int n = 0;
    float rot = g_t * 0.36f;
    for (int i = 0; i < DANCERS; i++) {
        float a = 2 * PI * i / DANCERS + rot;
        float sn = sinf(a);
        if ((sn >= 0.12f) != farSide) continue;
        DancerPos d;
        d.x = RING_CX + cosf(a) * RING_RX;
        d.y = RING_CY + sn * RING_RY;
        d.s = lerp(1.18f, 0.66f, clamp01((d.y - 58.0f) / 190.0f));
        d.back = !farSide;                                           // near side: we see backs
        d.id = i;
        list[n++] = d;
    }
    for (int i = 1; i < n; i++) {                                // far (high y) first -> near last
        DancerPos k = list[i]; int j = i - 1;
        while (j >= 0 && list[j].y < k.y) { list[j + 1] = list[j]; j--; }
        list[j + 1] = k;
    }
    for (int i = 0; i < n; i++) drawDancer(list[i]);
}

void drawFireflies() {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int i = 0; i < 16; i++) {
        float x = fmodf(hash(i) * W + g_t * (6 + 8 * hash(i + 30)), W);
        float y = 90 + hash(i + 60) * 260 + 14 * sinf(g_t * 0.9f + i);
        float a = 0.35f + 0.35f * sinf(g_t * 2.2f + i * 1.9f);
        glow(x, y, 9, 1.0f, 0.92f, 0.45f, a);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

} // namespace

// ================================================================== public API
void resetBonOdori()          { g_t = 0.0f; }
void updateBonOdori(float dt) { g_t += dt; }

void drawBonOdori() {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float lit = smooth(g_t / 1.5f);                                // lanterns warm up at the start

    drawBackdrop();
    drawPolesBack();
    drawDancers(true);                                             // dancers behind the tower
    drawYagura(lit);
    drawStrings(lit);
    drawDancers(false);                                            // dancers in front
    drawFireflies();

    // title card
    float a = pulseWindow(g_t, 0.8f, BON_ODORI_DURATION - 3.0f, 1.0f);
    goldText("BON ODORI", TX, 640, 380, a);
    captionText("The Lantern Dance", TX, 606, 230, a);

    glPopAttrib();
}