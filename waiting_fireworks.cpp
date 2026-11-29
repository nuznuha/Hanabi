// waiting_fireworks.cpp  -  HANABI : a crowd waiting by the river
// Dusk turns to night while a crowd gathers along the river, some already filming on phones. Then a launch
// whistle: three small rockets climb from a barge on the river and open into the first
// sparks, with reflections on the water. This leads straight into Tasnia's fireworks scene.
#include "waiting_fireworks.h"
#include "scene_kit.h"
#include "audio.h"

using namespace kit;

namespace {

float g_t = 0.0f;

const float RIVER_TOP = 330.0f, BANK_TOP = 132.0f;

struct Rocket { float launch, x0, xb, yb, r, g, b, radius; bool whistle, boom; };
Rocket R[3];

float night() { return smooth(g_t / (WAITING_DURATION * 0.62f)); }      // 0 = sunset, 1 = dark

// ------------------------------------------------------------------ sky, mountains, river
void drawSky(float k) {
    // two-stop gradient lower (horizon) -> upper
    float hr = lerp(0.98f, 0.16f, k), hg = lerp(0.52f, 0.11f, k), hb = lerp(0.30f, 0.26f, k);
    float tr = lerp(0.22f, 0.02f, k), tg = lerp(0.15f, 0.03f, k), tb = lerp(0.38f, 0.11f, k);
    vgrad(0, RIVER_TOP, W, 720 - RIVER_TOP, hr, hg, hb, tr, tg, tb);
    // low warm band over the horizon
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    vgrad(0, RIVER_TOP, W, 120, 1.0f, 0.55f, 0.25f, 1.0f, 0.55f, 0.25f, 0.0f);
    glBegin(GL_QUADS);
    glColor4f(1.0f, 0.55f, 0.25f, 0.30f * (1 - k)); glVertex2f(0, RIVER_TOP); glVertex2f(W, RIVER_TOP);
    glColor4f(1.0f, 0.55f, 0.25f, 0.0f);            glVertex2f(W, RIVER_TOP + 150); glVertex2f(0, RIVER_TOP + 150);
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    skyStars(g_t, 400, 715, ramp(k, 0.35f, 1.0f), 100);

    // moon rises and turns from orange to pale
    float my = lerp(385, 560, smooth(g_t / WAITING_DURATION)), mx = 250;
    float mr = lerp(1.0f, 0.95f, k), mg = lerp(0.72f, 0.95f, k), mb = lerp(0.40f, 0.80f, k);
    glow(mx, my, 170, mr, mg, mb, 0.25f);
    col(mr, mg, mb); circle(mx, my, 40, 40);
    col(mr * 0.88f, mg * 0.88f, mb * 0.84f, 0.6f); circle(mx - 11, my + 8, 8, 12); circle(mx + 12, my - 9, 10, 12);

    // soft evening clouds
    for (int i = 0; i < 5; i++) {
        float cx = fmodf(i * 300.0f + g_t * (4 + i), W + 400) - 200, cy = 470 + 60 * hash(i + 4);
        col(lerp(1.0f, 0.30f, k), lerp(0.62f, 0.25f, k), lerp(0.50f, 0.42f, k), 0.28f);
        ellipse(cx, cy, 160, 14, 24); ellipse(cx + 60, cy + 8, 110, 10, 24);
    }
}

void drawMountains(float k) {
    for (int layer = 0; layer < 2; layer++) {
        float f = layer == 0 ? 0.0f : 1.0f;
        col(lerp(lerp(0.40f, 0.09f, k), lerp(0.28f, 0.05f, k), f),
            lerp(lerp(0.26f, 0.08f, k), lerp(0.18f, 0.06f, k), f),
            lerp(lerp(0.44f, 0.17f, k), lerp(0.34f, 0.12f, k), f));
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 32; i++) {
            float x = i * (W / 32.0f);
            float h = (layer == 0 ? 80.0f : 46.0f) + (layer == 0 ? 42 : 20) * sinf(i * 0.55f + layer * 2.0f)
                      + (layer == 0 ? 20 : 10) * sinf(i * 1.7f + layer);
            glVertex2f(x, RIVER_TOP); glVertex2f(x, RIVER_TOP + h);
        }
        glEnd();
    }
    // far shore with houses and tiny lights
    col(lerp(0.15f, 0.03f, k), lerp(0.11f, 0.04f, k), lerp(0.20f, 0.08f, k)); rect(0, RIVER_TOP - 6, W, 14);
    for (int i = 0; i < 44; i++) {
        float x = 20 + i * 29.0f + 9 * hash(i);
        float a = ramp(k, 0.3f, 1.0f) * (0.5f + 0.5f * hash(i + 50));
        col(1.0f, 0.82f, 0.45f, a); rect(x, RIVER_TOP - 2 + 3 * hash(i + 9), 3, 3);
    }
}

void drawRiver(float k) {
    float hr = lerp(0.62f, 0.08f, k), hg = lerp(0.36f, 0.07f, k), hb = lerp(0.40f, 0.20f, k);
    vgrad(0, BANK_TOP - 4, W, RIVER_TOP - BANK_TOP + 4, 0.03f, 0.04f, 0.10f, hr, hg, hb);
    // moon reflection (shimmering bars)
    float my = lerp(385, 560, smooth(g_t / WAITING_DURATION));
    float refY = RIVER_TOP - (my - RIVER_TOP) * 0.55f;
    for (int i = 0; i < 9; i++) {
        float y = refY - 22 + i * 6.0f;
        float w = 54 - fabsf(i - 4) * 7 + 10 * sinf(g_t * 2.0f + i * 1.3f);
        col(1.0f, 0.90f, 0.62f, 0.34f * ramp(k, 0.1f, 0.8f));
        rect(250 - w * 0.5f + 5 * sinf(g_t * 1.1f + i), y, w, 2.6f);
    }
    // gentle ripples
    for (int i = 0; i < 38; i++) {
        float x = fmodf(hash(i) * W + g_t * (3 + 5 * hash(i + 20)), W);
        float y = BANK_TOP + 14 + hash(i + 40) * (RIVER_TOP - BANK_TOP - 28);
        float w = 26 + 40 * hash(i + 70);
        col(0.85f, 0.75f, 0.90f, 0.10f + 0.07f * sinf(g_t * 1.8f + i));
        rect(x, y, w, 1.6f);
    }
    // launch barge with a few lights (the fireworks come from here)
    float bx = 700, by = 262;
    col(0.04f, 0.04f, 0.07f); quad(bx - 80, by + 6, bx + 80, by + 6, bx + 66, by - 8, bx - 66, by - 8);
    col(0.06f, 0.05f, 0.09f); rect(bx - 40, by - 8, 80, 8);
    col(1.0f, 0.78f, 0.40f, 0.7f * ramp(k, 0.3f, 0.9f)); rect(bx - 30, by - 4, 5, 3); rect(bx + 24, by - 4, 5, 3);
    // far-shore light reflections
    for (int i = 0; i < 20; i++) {
        float x = 40 + i * 62.0f + 12 * hash(i);
        col(1.0f, 0.78f, 0.40f, 0.26f * ramp(k, 0.3f, 1.0f));
        rect(x, RIVER_TOP - 20 - 16 * hash(i + 1), 2, 14 + 10 * hash(i + 2));
    }
}

// ------------------------------------------------------------------ the little rockets
void drawRocket(const Rocket& r) {
    float t = g_t - r.launch;
    if (t < 0) return;
    const float RISE = 1.15f;
    if (t < RISE) {
        float u = t / RISE, e = 1 - (1 - u) * (1 - u);
        float x = lerp(r.x0, r.xb, u), y = lerp(268, r.yb, e);
        float u2 = fmaxf(0.0f, (t - 0.18f) / RISE), e2 = 1 - (1 - u2) * (1 - u2);
        float x2 = lerp(r.x0, r.xb, u2), y2 = lerp(268, r.yb, e2);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glBegin(GL_LINES);
        glColor4f(1.0f, 0.75f, 0.35f, 0.0f); glVertex2f(x2, y2);
        glColor4f(1.0f, 0.90f, 0.60f, 0.9f); glVertex2f(x, y);
        glEnd();
        glow(x, y, 16, 1.0f, 0.8f, 0.4f, 0.6f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        return;
    }
    float tau = t - RISE;
    sparkBurst(r.xb, r.yb, tau, r.radius, r.r, r.g, r.b, 56);
    // reflection on the river
    if (tau < 1.5f) {
        float fade = 1.0f - tau / 1.5f;
        float ry = RIVER_TOP - (r.yb - RIVER_TOP) * 0.55f;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        for (int i = 0; i < 10; i++) {
            float y = ry - 14 + i * 4.0f + 6 * tau;
            float w = (r.radius * 0.9f) * (1 - fabsf(i - 4.5f) / 6.0f) * (0.6f + 0.4f * hash(i + 3));
            col(r.r, r.g, r.b, 0.35f * fade);
            rect(r.xb - w + 7 * sinf(g_t * 4 + i), y, w * 2, 2.2f);
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// ------------------------------------------------------------------ the bank: grass and reeds
void drawBank(float k) {
    // grass
    vgrad(0, 0, W, BANK_TOP + 6, lerp(0.14f, 0.03f, k), lerp(0.20f, 0.06f, k), lerp(0.16f, 0.08f, k),
                                 lerp(0.20f, 0.05f, k), lerp(0.26f, 0.09f, k), lerp(0.18f, 0.10f, k));
    // reeds along the edge
    col(lerp(0.10f, 0.02f, k), lerp(0.14f, 0.04f, k), lerp(0.12f, 0.06f, k));
    for (int i = 0; i < 90; i++) {
        float x = i * 14.5f, h = 14 + 22 * hash(i + 77), sw = 3.0f * sinf(g_t * 1.2f + i * 0.7f);
        tri(x - 3, BANK_TOP, x + 3, BANK_TOP, x + sw, BANK_TOP + h);
    }
}

// ---- standing person seen from behind, in everyday clothes ------------------------------
// mode: 0 = arms down, 1 = filming with one phone, 2 = filming with both hands,
//       3 = pointing at the sky, 4 = waving, 5 = both arms up (cheering)
void phoneAt(float x, float y, float tilt, float lit) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(tilt, 0, 0, 1);
    glow(0, 6, 40, 0.65f, 0.85f, 1.0f, 0.38f * lit);                 // screen light spilling around the phone
    col(0.07f, 0.07f, 0.09f); rect(-6, -3, 12, 21);                  // phone body
    col(0.62f, 0.85f, 1.0f, 0.95f); rect(-4.6f, -1.2f, 9.2f, 17.0f); // lit screen
    col(1, 1, 1, 0.55f); rect(-3.5f, 9, 3.5f, 5);                    // bright patch on the screen
    glPopMatrix();
}

void stander(float x, float y, float s, int id, int mode, float ph, float look, bool noLegs = false) {
    static const float SH[8][3] = {{0.85f, 0.25f, 0.30f}, {0.25f, 0.45f, 0.80f}, {0.95f, 0.85f, 0.30f}, {0.30f, 0.70f, 0.50f},
                                   {0.90f, 0.90f, 0.92f}, {0.55f, 0.30f, 0.70f}, {0.95f, 0.55f, 0.20f}, {0.22f, 0.25f, 0.36f}};
    static const float PT[4][3] = {{0.15f, 0.18f, 0.30f}, {0.25f, 0.25f, 0.28f}, {0.45f, 0.38f, 0.28f}, {0.10f, 0.12f, 0.16f}};
    static const float HR[5][3] = {{0.06f, 0.05f, 0.05f}, {0.06f, 0.05f, 0.05f}, {0.20f, 0.12f, 0.08f}, {0.35f, 0.22f, 0.10f}, {0.60f, 0.60f, 0.62f}};
    static const float SK[3][3] = {{0.96f, 0.78f, 0.63f}, {0.85f, 0.62f, 0.45f}, {0.62f, 0.42f, 0.30f}};
    const float* sh = SH[id % 8];
    const float* pt = PT[(id / 3) % 4];
    const float* hr = HR[(id / 2) % 5];
    const float* sk = SK[(id / 7) % 3];
    bool longHair = (id % 4 == 1) || (id % 7 == 3);

    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);
    if (!noLegs) {
        col(0.08f, 0.07f, 0.07f); rect(-11, 0, 10, 4); rect(1, 0, 10, 4);               // shoes
        col(pt[0], pt[1], pt[2]); bar(-6, 46, -7, 4, 10); bar(6, 46, 7, 4, 10);           // legs
    }
    col(sh[0], sh[1], sh[2]); quad(-14, 42, 14, 42, 16, 82, -16, 82);                   // top
    col(sh[0] * 0.8f, sh[1] * 0.8f, sh[2] * 0.8f); rect(-14, 42, 28, 4);                // hem
    float hy = 96.0f + 2.5f * look;
    col(sk[0], sk[1], sk[2]); rect(-3.5f, 82, 7, 8);                                    // neck
    col(hr[0], hr[1], hr[2]);
    if (longHair) quad(-11, hy, 11, hy, 12, 68, -12, 68);                               // long hair falls to the shoulders
    circle(0, hy, 11.5f, 22);

    // arms
    const float shy = 78.0f;
    for (int sd = -1; sd <= 1; sd += 2) {
        float ex, ey, hx, hy2;                                                          // elbow, hand
        int m = mode;
        bool right = sd > 0;
        if (m == 1 && !right) m = 0;                                                    // one phone: only the right arm is up
        if (m == 3 && !right) m = 0;
        if (m == 4 && !right) m = 0;
        switch (m) {
            case 1: ex = 30; ey = 86; hx = 25; hy2 = 113 + 2 * sinf(ph * 2.0f); break;
            case 2: ex = sd * 27.0f; ey = 90; hx = sd * 7.0f; hy2 = 112 + 2 * sinf(ph * 2.0f); break;
            case 3: ex = 24; ey = 100; hx = 30; hy2 = 126; break;
            case 4: ex = 26; ey = 100; hx = 26 + 9 * sinf(ph * 7.0f); hy2 = 123; break;
            case 5: ex = sd * 25.0f; ey = 100; hx = sd * (27.0f + 4 * sinf(ph * 6.0f + sd)); hy2 = 125; break;
            default: ex = sd * 19.0f; ey = 62; hx = sd * 19.0f; hy2 = 46; break;
        }
        col(sh[0], sh[1], sh[2]);
        bar(sd * 15, shy, ex, ey, 9);
        bar(ex, ey, hx, hy2, 8);
        col(sk[0], sk[1], sk[2]); circle(hx, hy2 + (m == 0 ? -2 : 3), 4.3f, 10);
    }
    if (mode == 1) phoneAt(25, 119 + 2 * sinf(ph * 2.0f), -6, 1.0f);
    if (mode == 2) phoneAt(0, 118 + 2 * sinf(ph * 2.0f), 0, 1.0f);
    glPopMatrix();
}

// whole riverside crowd: three rows, near people bigger, far people smaller
void drawCrowd(float k, float excite) {
    struct Row { int n; float y; float s; float shade; };
    const Row rows[3] = { {26, 98.0f, 0.60f, 0.30f}, {22, 56.0f, 0.82f, 0.18f}, {15, 6.0f, 1.12f, 0.0f} };
    float look = fminf(1.0f, 0.30f + 0.45f * k + 0.50f * excite);

    for (int r = 0; r < 3; r++) {
        const Row& rw = rows[r];
        for (int i = 0; i < rw.n; i++) {
            int id = r * 100 + i;
            float slot = W / rw.n;
            float x = (i + 0.5f) * slot + (hash(id + 3) - 0.5f) * slot * 0.7f;
            float sc = rw.s * (0.92f + 0.16f * hash(id + 5));
            bool child = hash(id + 8) < 0.12f;
            if (child) sc *= 0.62f;
            float sway = 2.0f * sinf(g_t * 0.9f + id);
            float ph = g_t + hash(id + 9) * 6.0f;

            // what this person is doing
            int mode = 0;
            float m = hash(id + 11);
            if (m > 0.64f && m <= 0.74f) mode = 3;            // pointing
            else if (m > 0.74f && m <= 0.80f) mode = 4;       // waving
            else if (excite > 0.6f && m > 0.80f && m <= 0.86f) mode = 5;   // cheering once the rockets fly
            if (hash(id + 30) < 0.16f + 0.50f * excite)       // phones come out, more of them when the first rocket flies
                mode = hash(id + 40) < 0.45f ? 2 : 1;

            if (hash(id + 14) < 0.30f && !child) {            // yukata
                float aL = 6, aR = 6;
                if (mode == 3) aR = 165;
                else if (mode == 4) aR = 150 + 22 * sinf(ph * 7.0f);
                else if (mode == 5) { aL = 150 + 15 * sinf(ph * 6.0f); aR = 150 + 15 * sinf(ph * 6.0f + 2); }
                else if (mode == 1 || mode == 2) { aR = 160; if (mode == 2) aL = 160; }
                col(0, 0, 0, 0.25f); ellipse(x + sway, rw.y + 1, 22 * sc, 5 * sc, 14);
                person(x + sway, rw.y, sc, lookN(id), true, aL, aR, 0, 0, look);
                if (mode == 1 || mode == 2) {                 // phone in the raised hand
                    float hx = x + sway + (13 + sinf(165 * PI / 180) * 38) * sc;
                    float hy = rw.y + (70 + 36) * sc;
                    glPushMatrix(); glTranslatef(hx, hy + 8 * sc, 0); glScalef(sc, sc, 1);
                    phoneAt(0, 0, -6, 1.0f);
                    glPopMatrix();
                    if (mode == 2) {
                        float hx2 = x + sway - (13 + sinf(165 * PI / 180) * 38) * sc;
                        glPushMatrix(); glTranslatef(hx2, hy + 8 * sc, 0); glScalef(sc, sc, 1);
                        phoneAt(0, 0, 6, 1.0f);
                        glPopMatrix();
                    }
                }
            } else {
                col(0, 0, 0, 0.25f); ellipse(x + sway, rw.y + 1, 18 * sc, 4.5f * sc, 14);
                stander(x + sway, rw.y, sc, id, mode, ph, look);
                if (hash(id + 21) < 0.10f && !child && r > 0) {  // a child up on the shoulders
                    float ks = sc * 0.45f;
                    stander(x + sway, 108 * sc - 42 * ks + rw.y, ks, id + 33, 5, ph, look, true);
                }
            }
        }
        // each row sits in a bit more evening light than the one in front of it
        if (rw.shade > 0.0f) { col(0.03f, 0.04f, 0.12f, rw.shade); rect(0, 0, W, rw.y + 150); }
    }
}

void drawNightVeil(float k) {                    // evening light fades on the bank
    col(0.02f, 0.03f, 0.10f, 0.14f * k);
    rect(0, 0, W, BANK_TOP + 40);
}

} // namespace

// ================================================================== public API
void resetWaiting() {
    g_t = 0.0f;
    //             launch  x0   xb   yb   colour               radius
    R[0] = { 9.2f,  700, 640, 470, 1.00f, 0.40f, 0.50f, 110, false, false };
    R[1] = { 11.6f, 700, 470, 520, 0.55f, 0.80f, 1.00f, 115, false, false };
    R[2] = { 13.6f, 700, 860, 505, 1.00f, 0.82f, 0.35f, 130, false, false };
}

void updateWaiting(float dt) {
    g_t += dt;
    for (int i = 0; i < 3; i++) {
        if (!R[i].whistle && g_t >= R[i].launch)        { R[i].whistle = true; audioPlay(SFX_WHISTLE, 0.8f); }
        if (!R[i].boom    && g_t >= R[i].launch + 1.15f) { R[i].boom = true;    audioPlay(SFX_BOOM, 0.55f); audioPlay(SFX_CRACKLE, 0.35f); }
    }
}

void drawWaiting() {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float k = night();
    // how excited the crowd is: rises when the first rocket whistles
    float excite = smooth(ramp(g_t, R[0].launch, R[0].launch + 1.0f));

    drawSky(k);
    drawMountains(k);
    drawRiver(k);
    for (int i = 0; i < 3; i++) drawRocket(R[i]);
    drawBank(k);
    drawCrowd(k, excite);
    drawNightVeil(k);

    float a = pulseWindow(g_t, 0.8f, 7.8f, 1.0f);
    goldText("WAITING FOR FIREWORKS", 640, 650, 560, a);
    captionText("Everyone is looking at the sky", 640, 616, 420, a);

    glPopAttrib();
}
