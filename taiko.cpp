// taiko.cpp  -  HANABI : Taiko (festival drums building up to the fireworks)
// A big odaiko in the middle with a drummer on each side, a small drum at each end,
// and a cheering crowd. Every hit sends a ring pulse out of the drum, makes the
// lanterns flare, and plays a drum sound. Click a drum to play it yourself.
#include "taiko.h"
#include "scene_kit.h"
#include "audio.h"

using namespace kit;

namespace {

float g_t = 0.0f;
const float BPS = 2.0f;               // beats per second (120 bpm)

// ------------------------------------------------------------------ drums & drummers
struct Drum { float x, y, r; };
const Drum ODAIKO = {640, 335, 125};
const Drum CHU_L  = {172, 148, 56};
const Drum CHU_R  = {1108, 148, 56};

struct Drummer {
    float x, base, s;            // position and size
    int   kind;                  // 0 = odaiko player, 1 = small-drum player
    int   side;                  // -1 = stands left of his drum, +1 = right
    float period, phase;         // hit every `period` beats, offset by `phase` beats
    int   lastHit;
    float lastHitTime;           // g_t of the last hit (for the hit flash)
};
Drummer DR[4];

struct Pulse { float t0, x, y, r0, strength; float c[3]; };
const int MAXP = 32;
Pulse g_pulse[MAXP];
int   g_pn = 0;

float g_energy = 0.0f;            // 1 right after a big hit, fades away: drives lantern flicker
float g_userFlash = 0.0f;         // extra flash when the player clicks a drum

void addPulse(float x, float y, float r0, float strength, float r, float g, float b) {
    Pulse& p = g_pulse[g_pn++ % MAXP];
    p.t0 = g_t; p.x = x; p.y = y; p.r0 = r0; p.strength = strength;
    p.c[0] = r; p.c[1] = g; p.c[2] = b;
}

void resetDrummers() {
    DR[0] = { 640 - 190, 150, 1.45f, 0, -1, 1.0f, 0.0f,  -1, -10 };
    DR[1] = { 640 + 190, 150, 1.45f, 0, +1, 1.0f, 0.5f,  -1, -10 };
    DR[2] = { 172,       170, 1.20f, 1, -1, 0.5f, 0.25f, -1, -10 };
    DR[3] = { 1108,      170, 1.20f, 1, +1, 0.5f, 0.0f,  -1, -10 };
}

// raise amount of a stick: 0 at the moment of contact, 1 at the top of the swing
float swing(float beat, float period, float phase) {
    float f = beat / period - phase;
    f -= floorf(f);
    return powf(0.5f - 0.5f * cosf(2 * PI * f), 0.7f);
}

void doHit(int d, int k) {
    Drummer& m = DR[d];
    m.lastHitTime = g_t;
    if (m.kind == 0) {
        bool strong = (k % 4 == 0) && d == 0;
        addPulse(ODAIKO.x, ODAIKO.y, ODAIKO.r * 0.95f, strong ? 1.5f : 0.85f,
                 strong ? 1.0f : 1.0f, strong ? 0.75f : 0.55f, strong ? 0.35f : 0.30f);
        g_energy = strong ? 1.0f : fmaxf(g_energy, 0.7f);
        audioPlay(SFX_THUD, strong ? 1.0f : 0.75f);
        if (strong) audioPlay(SFX_BOOM, 0.30f);
    } else {
        const Drum& dr = (d == 2) ? CHU_L : CHU_R;
        addPulse(dr.x, dr.y, dr.r * 0.9f, 0.5f, 0.55f, 0.85f, 1.0f);
        g_energy = fmaxf(g_energy, 0.45f);
        audioPlay(SFX_THUD, 0.35f);
    }
}

// ------------------------------------------------------------------ backdrop
void drawStage(float E) {
    // dark wall
    vgrad(0, 200, W, 520, 0.14f, 0.04f, 0.06f, 0.03f, 0.02f, 0.07f);

    // red & white curtain (kujira-maku)
    for (int i = 0; i < 32; i++) {
        float x0 = i * 40.0f, x1 = x0 + 40;
        float k = 0.55f + 0.30f * E;
        if (i % 2 == 0) col(0.62f * k + 0.10f, 0.07f * k, 0.09f * k);
        else            col(0.80f * k, 0.76f * k, 0.70f * k);
        float top = 585 + 4 * sinf(g_t * 1.2f + i * 0.5f);
        glBegin(GL_QUADS);
        glVertex2f(x0, 214); glVertex2f(x1, 214); glVertex2f(x1, top); glVertex2f(x0, top);
        glEnd();
        // fold shadows
        col(0, 0, 0, 0.18f); rect(x1 - 6, 214, 6, top - 214);
    }
    col(0.05f, 0.02f, 0.03f); rect(0, 585, W, 135);                // valance / dark ceiling
    col(0.55f, 0.40f, 0.15f); rect(0, 580, W, 5);                  // gold trim

    // stage floor
    vgrad(0, 0, W, 214, 0.20f, 0.10f, 0.07f, 0.46f, 0.24f, 0.13f);
    col(0.10f, 0.05f, 0.04f, 0.55f);
    for (int i = 0; i < 10; i++) {                                  // planks with perspective
        float x = i * 142.0f - 40;
        line(x, 0, 640 + (x - 640) * 0.45f, 214, 2.0f);
    }
    col(0.62f, 0.36f, 0.20f); rect(0, 208, W, 7);                   // front edge of the back wall / stage lip
    glow(640, 140, 520, 1.0f, 0.55f, 0.25f, 0.16f + 0.14f * E);

    // spotlights from the ceiling
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float sx[5] = {160, 400, 640, 880, 1120};
    for (int i = 0; i < 5; i++) {
        float a = 0.05f + 0.10f * E;
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.82f, 0.55f, a);     glVertex2f(sx[i], 585);
        glColor4f(1.0f, 0.82f, 0.55f, 0.0f);  glVertex2f(sx[i] - 150, 150); glVertex2f(sx[i] + 150, 150);
        glEnd();
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void drawLanterns(float E) {
    float lit = 0.55f + 0.45f * E;
    for (int row = 0; row < 2; row++) {
        float y = row == 0 ? 682 : 640;
        float sag = row == 0 ? 26 : 22;
        for (int seg = 0; seg < 4; seg++) {
            float x0 = seg * 340.0f - 40, x1 = x0 + 360;
            lanternString(x0, y + 20, x1, y + 20, sag, 4, 30, 40, lit, g_t, seg * 5 + row * 2);
        }
    }
}

// ------------------------------------------------------------------ drum drawing
void drawOdaiko(float hitFlash) {
    float x = ODAIKO.x, y = ODAIKO.y;
    // stand
    col(0.25f, 0.12f, 0.07f);
    quad(x - 150, 140, x - 120, 140, x - 62, 280, x - 92, 280);
    quad(x + 150, 140, x + 120, 140, x + 62, 280, x + 92, 280);
    col(0.20f, 0.09f, 0.05f); rect(x - 170, 128, 340, 18);
    // shell edge (slightly bigger than the face so the drum feels thick)
    col(0.18f, 0.08f, 0.05f); circle(x, y, ODAIKO.r + 14, 48);
    col(0.40f, 0.19f, 0.09f); circle(x, y, ODAIKO.r + 6, 48);
    // skin vibrates a little after a hit
    float wob = 1.0f + 0.018f * hitFlash * sinf(g_t * 60.0f);
    col(0.30f, 0.14f, 0.07f); circle(x, y, ODAIKO.r - 2, 48);       // tack ring base
    col(0.95f, 0.78f, 0.35f);
    for (int i = 0; i < 40; i++) {
        float a = 2 * PI * i / 40;
        circle(x + cosf(a) * (ODAIKO.r - 8), y + sinf(a) * (ODAIKO.r - 8), 2.6f, 8);
    }
    col(0.86f, 0.74f, 0.52f); circle(x, y, (ODAIKO.r - 18) * wob, 48);
    col(0.92f, 0.82f, 0.60f); circle(x, y, 68 * wob, 40);
    col(0.78f, 0.60f, 0.36f); circle(x, y, 26 * wob, 28);
    col(0.60f, 0.12f, 0.10f, 0.6f);                                 // painted ring
    ellipseLine(x, y, 52 * wob, 52 * wob, 3.0f, 40);
    // flash on the skin
    glow(x, y, ODAIKO.r * 1.5f, 1.0f, 0.75f, 0.35f, 0.32f * hitFlash);
}

void drawChu(const Drum& d, float hitFlash) {
    float x = d.x, y = d.y;
    col(0.22f, 0.10f, 0.06f); rect(x - d.r - 10, 40, 14, y - 30); rect(x + d.r - 4, 40, 14, y - 30);   // legs
    col(0.38f, 0.18f, 0.09f); rect(x - d.r, y - 60, d.r * 2, 60);                                       // shell
    col(0.30f, 0.14f, 0.07f); ellipse(x, y - 60, d.r, 14, 28);
    col(0.95f, 0.78f, 0.35f);
    for (int i = 0; i < 7; i++) circle(x - d.r + 12 + i * (d.r * 2 - 24) / 6.0f, y - 22, 3.0f, 8);
    col(0.40f, 0.19f, 0.09f); ellipse(x, y, d.r + 4, 24, 32);        // top face
    col(0.88f, 0.76f, 0.54f); ellipse(x, y, d.r - 5, 19, 32);
    col(0.78f, 0.62f, 0.38f); ellipse(x, y, 14, 7, 16);
    glow(x, y, d.r * 1.4f, 1.0f, 0.75f, 0.35f, 0.5f * hitFlash);
}

// draw a drummer and the two sticks
void drawDrummer(const Drummer& m, float beat) {
    Look hap = {{0.93f, 0.92f, 0.88f}, {0.78f, 0.12f, 0.12f}, {0.07f, 0.05f, 0.05f}, 0};
    float s = m.s;
    float shy = m.base + 70 * s;

    float armA[2];               // [0] = left arm (sd -1), [1] = right arm (sd +1)
    float tipX[2], tipY[2];
    for (int ai = 0; ai < 2; ai++) {
        int sd = ai == 0 ? -1 : 1;
        float raise;
        float tx, ty, lift;
        if (m.kind == 0) {
            bool inner = (sd == -m.side);                  // arm nearest to the drum
            if (inner) {
                raise = swing(beat, m.period, m.phase);
                tx = ODAIKO.x + m.side * 70; ty = ODAIKO.y + 10; lift = 110;
            } else {
                raise = 0.92f + 0.08f * sinf(g_t * 3.0f + m.side);     // outer arm stays raised
                lift = 0;
                tx = m.x + sd * 60 * s;                                 // stick points up and outward
                ty = m.base + 150 * s;
            }
            ty += lift * raise;
            if (inner) tx += m.side * 34 * raise;           // swing a little outward while raised
        } else {
            const Drum& dr = m.side < 0 ? CHU_L : CHU_R;
            float f = beat / (m.period * 2.0f) - m.phase * 0.5f;     // each stick hits every 2 periods
            if (sd > 0) f += 0.5f;
            f -= floorf(f);
            raise = powf(0.5f - 0.5f * cosf(2 * PI * f), 0.7f);
            tx = dr.x + sd * 26; ty = dr.y + 8 + 78 * raise;
            tx += sd * 14 * raise;
        }
        tipX[ai] = tx; tipY[ai] = ty;
        float sx = m.x + sd * 13 * s;
        float dx = tx - sx, dy = ty - shy;
        armA[ai] = atan2f(sd * dx, -dy) * 180.0f / PI;
    }
    person(m.x, m.base, s, hap, false, armA[0], armA[1], 0, 0);
    // hachimaki headband
    float hy = m.base + 90 * s;
    col(0.96f, 0.96f, 0.96f); rect(m.x - 12 * s, hy + 4 * s, 24 * s, 5 * s);
    col(0.78f, 0.12f, 0.12f); circle(m.x, hy + 6.5f * s, 2.2f * s, 8);

    // sticks (bachi)
    for (int ai = 0; ai < 2; ai++) {
        int sd = ai == 0 ? -1 : 1;
        float a = armA[ai] * PI / 180.0f;
        float sx = m.x + sd * 13 * s;
        float hx = sx + sd * sinf(a) * 34 * s, hy2 = shy - cosf(a) * 34 * s;
        col(0.70f, 0.46f, 0.22f);
        bar(hx, hy2, tipX[ai], tipY[ai], 4.5f);
        col(0.95f, 0.85f, 0.65f); circle(tipX[ai], tipY[ai], 3.0f, 8);
    }
}

// ------------------------------------------------------------------ crowd
void drawCrowd(float E, float beat) {
    // two rows of festival-goers seen from behind (yukata, hair, skin-coloured hands), cheering at the drummers.
    // The back row is drawn first and darkened, so the front row stands out in front of it.
    for (int row = 0; row < 2; row++) {
        int   n  = row == 0 ? 17 : 12;
        float y  = row == 0 ? -6.0f : -46.0f;
        float sc = row == 0 ? 0.86f : 1.22f;
        for (int i = 0; i < n; i++) {
            int   id = row * 50 + i;
            float x  = (i + 0.5f) * (W / n) + (hash(id + 2) - 0.5f) * (W / n) * 0.5f;
            float s  = sc * (0.94f + 0.14f * hash(id + 4));
            float bob = (3.0f + 4.0f * E) * fabsf(sinf(PI * beat + id * 0.7f));
            float up  = 0.5f + 0.5f * sinf(g_t * 5.5f + id * 1.3f);
            float aL = 135 + 35 * up, aR = 135 + 35 * (1.0f - up);       // arms up, clapping in time
            if (id % 5 == 2) aL = 8;                                       // a few only wave one arm
            col(0, 0, 0, 0.3f); ellipse(x, y + 4, 24 * s, 6 * s, 14);
            person(x, y + bob * 0.5f, s, lookN(id), true, aL, aR, 0, bob, 0.8f);

            if (id % 3 == 0) {                                             // glowing orange light-stick in one hand
                float ang = aR * PI / 180.0f;
                float hx = x + (13 + sinf(ang) * 38) * s, hy = y + bob + (70 - cosf(ang) * 38) * s;
                glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                col(1.0f, 0.55f, 0.15f, 0.9f); bar(hx, hy, hx + 3, hy + 28 * s, 4.0f * s);
                glow(hx + 3, hy + 14 * s, 36 * s, 1.0f, 0.6f, 0.2f, 0.45f);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            }
        }
        if (row == 0) { col(0.10f, 0.03f, 0.04f, 0.38f); rect(0, 0, W, 130); }   // back row sits in the shade
    }
    col(0.10f, 0.03f, 0.04f, 0.14f); rect(0, 0, W, 120);                        // warm shade over the whole crowd
    col(0.12f, 0.05f, 0.04f); rect(0, 0, W, 6);                                 // stage edge
}

// ------------------------------------------------------------------ pulses
void drawPulses() {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int i = 0; i < MAXP; i++) {
        Pulse& p = g_pulse[i];
        float age = g_t - p.t0;
        if (p.strength <= 0 || age < 0 || age > 1.1f) continue;
        float u = age / 1.1f;
        float r = p.r0 + (260.0f * p.strength) * (1.0f - (1.0f - u) * (1.0f - u));
        float a = (1.0f - u) * (1.0f - u) * 0.75f * fminf(p.strength, 1.2f);
        glColor4f(p.c[0], p.c[1], p.c[2], a);
        ellipseLine(p.x, p.y, r, r, 5.0f * (1.0f - u) + 1.5f, 72);
        glColor4f(p.c[0], p.c[1], p.c[2], a * 0.5f);
        ellipseLine(p.x, p.y, r * 0.86f, r * 0.86f, 2.5f * (1.0f - u) + 1.0f, 72);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void drawBurstRays(float E) {
    if (E < 0.05f) return;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int i = 0; i < 18; i++) {
        float a = g_t * 0.15f + i * (2 * PI / 18);
        float w = 0.07f;
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.70f, 0.30f, 0.16f * E); glVertex2f(ODAIKO.x, ODAIKO.y);
        glColor4f(1.0f, 0.70f, 0.30f, 0.0f);
        glVertex2f(ODAIKO.x + cosf(a - w) * 700, ODAIKO.y + sinf(a - w) * 700);
        glVertex2f(ODAIKO.x + cosf(a + w) * 700, ODAIKO.y + sinf(a + w) * 700);
        glEnd();
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

float sinceHit(const Drummer& m) { return g_t - m.lastHitTime; }
float flashOf(float since) { return since < 0.0f ? 0.0f : expf(-since * 9.0f); }

} // namespace

// ================================================================== public API
void resetTaiko() {
    g_t = 0.0f; g_energy = 0.0f; g_userFlash = 0.0f; g_pn = 0;
    for (int i = 0; i < MAXP; i++) g_pulse[i].strength = 0;
    resetDrummers();
}

void updateTaiko(float dt) {
    g_t += dt;
    g_energy = fmaxf(0.0f, g_energy - dt * 2.4f);
    g_userFlash = fmaxf(0.0f, g_userFlash - dt * 4.0f);

    // the drums start after a short pause so the scene can fade in first
    float beat = (g_t - 1.0f) * BPS;
    if (beat < 0) return;
    for (int d = 0; d < 4; d++) {
        float f = beat / DR[d].period - DR[d].phase;
        int k = (int)floorf(f);
        if (k != DR[d].lastHit) {
            if (f >= 0.0f) doHit(d, k);
            DR[d].lastHit = k;
        }
    }
}

bool taikoClick(float x, float y) {
    float dx = x - ODAIKO.x, dy = y - ODAIKO.y;
    if (dx * dx + dy * dy <= ODAIKO.r * ODAIKO.r) {
        addPulse(ODAIKO.x, ODAIKO.y, ODAIKO.r, 1.3f, 0.45f, 0.85f, 1.0f);
        g_energy = 1.0f; g_userFlash = 1.0f;
        audioPlay(SFX_THUD, 1.0f); audioPlay(SFX_BOOM, 0.25f);
        return true;
    }
    const Drum* ds[2] = {&CHU_L, &CHU_R};
    for (int i = 0; i < 2; i++) {
        float ex = x - ds[i]->x, ey = (y - ds[i]->y) * 2.4f;
        if (ex * ex + ey * ey <= ds[i]->r * ds[i]->r * 1.3f) {
            addPulse(ds[i]->x, ds[i]->y, ds[i]->r, 0.8f, 0.45f, 0.85f, 1.0f);
            g_energy = fmaxf(g_energy, 0.6f); g_userFlash = 0.6f;
            audioPlay(SFX_THUD, 0.6f);
            return true;
        }
    }
    return false;
}

void drawTaiko() {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float beat = fmaxf(0.0f, g_t - 1.0f) * BPS;
    float E = fmaxf(g_energy, g_userFlash);

    drawStage(E);
    drawBurstRays(E);
    drawLanterns(E);

    // small drums behind their players, then the odaiko players, then the big drum
    drawDrummer(DR[2], beat);  drawChu(CHU_L, flashOf(sinceHit(DR[2])));
    drawDrummer(DR[3], beat);  drawChu(CHU_R, flashOf(sinceHit(DR[3])));
    float oFlash = fmaxf(flashOf(fminf(sinceHit(DR[0]), sinceHit(DR[1]))), g_userFlash);
    drawOdaiko(oFlash);
    drawDrummer(DR[0], beat);
    drawDrummer(DR[1], beat);
    drawPulses();
    drawCrowd(E, beat);

    // title card
    float a = pulseWindow(g_t, 0.5f, TAIKO_DURATION - 2.6f, 0.9f);
    goldText("TAIKO", 640, 628, 250, a);
    captionText("The Drums of the Festival", 640, 598, 330, a);

    glPopAttrib();
}