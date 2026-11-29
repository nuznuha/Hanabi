// opening_title.cpp  -  HANABI : opening title scene
// A night festival entrance: red torii gate with gold plaque and fans, lantern-lit
// street, wooden houses, blue spirit flames, fireworks behind the gate, and the title.
// Drawing area: 1280 x 720 (same ortho as main.cpp).
#include "opening_title.h"
#include <GL/glut.h>
#include <cmath>

namespace {

const float W   = 1280.0f;
const float H   = 720.0f;
const float PI  = 3.14159265f;
const float VPY = 330.0f;          // horizon / vanishing point height
float g_t = 0.0f;                  // seconds since the title started

// ------------------------------------------------------------------ helpers
float clamp01(float v)            { return v < 0 ? 0 : (v > 1 ? 1 : v); }
float smooth(float t)             { t = clamp01(t); return t * t * (3.0f - 2.0f * t); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }
float X(bool right, float x)      { return right ? W - x : x; }

void quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3); glVertex2f(x4, y4);
    glEnd();
}
void rect(float x, float y, float w, float h) { quad(x, y, x + w, y, x + w, y + h, x, y + h); }

// vertical gradient rectangle: colour 0 at the bottom, colour 1 at the top
void vgrad(float x, float y, float w, float h,
           float r0, float g0, float b0, float r1, float g1, float b1) {
    glBegin(GL_QUADS);
    glColor4f(r0, g0, b0, 1); glVertex2f(x, y);     glVertex2f(x + w, y);
    glColor4f(r1, g1, b1, 1); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void ellipse(float cx, float cy, float rx, float ry, int seg = 28) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; i++) {
        float a = 2.0f * PI * i / seg;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

// soft additive light
void glow(float cx, float cy, float r, float cr, float cg, float cb, float a) {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(cr, cg, cb, a); glVertex2f(cx, cy);
    glColor4f(cr, cg, cb, 0);
    for (int i = 0; i <= 24; i++) {
        float ang = 2.0f * PI * i / 24;
        glVertex2f(cx + cosf(ang) * r, cy + sinf(ang) * r);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// soft dark patch (normal blending) - used behind the title text
void softDark(float cx, float cy, float rx, float ry, float a) {
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.02f, 0.01f, 0.03f, a); glVertex2f(cx, cy);
    glColor4f(0.02f, 0.01f, 0.03f, 0);
    for (int i = 0; i <= 32; i++) {
        float ang = 2.0f * PI * i / 32;
        glVertex2f(cx + cosf(ang) * rx, cy + sinf(ang) * ry);
    }
    glEnd();
}

void ringSector(float cx, float cy, float r0, float r1, float deg0, float deg1, int seg = 40) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= seg; i++) {
        float a = (deg0 + (deg1 - deg0) * i / seg) * PI / 180.0f;
        glVertex2f(cx + cosf(a) * r0, cy + sinf(a) * r0);
        glVertex2f(cx + cosf(a) * r1, cy + sinf(a) * r1);
    }
    glEnd();
}

void arcLine(float cx, float cy, float r, float deg0, float deg1, float width, int seg = 40) {
    glLineWidth(width);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= seg; i++) {
        float a = (deg0 + (deg1 - deg0) * i / seg) * PI / 180.0f;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

void spiral(float cx, float cy, float r, float width) {
    glLineWidth(width);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 40; i++) {
        float t = i / 40.0f, a = t * 4.2f * PI;
        glVertex2f(cx + cosf(a) * r * t, cy + sinf(a) * r * t);
    }
    glEnd();
}

void line(float x1, float y1, float x2, float y2, float w) {
    glLineWidth(w);
    glBegin(GL_LINES); glVertex2f(x1, y1); glVertex2f(x2, y2); glEnd();
}

// curved rope: quadratic curve from (x0,y0) to (x1,y1) sagging by `sag`
void cord(float x0, float y0, float x1, float y1, float sag, float w) {
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f - sag;
    glLineWidth(w);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 16; i++) {
        float t = i / 16.0f, u = 1 - t;
        glVertex2f(u * u * x0 + 2 * u * t * cx + t * t * x1,
                   u * u * y0 + 2 * u * t * cy + t * t * y1);
    }
    glEnd();
}

// ------------------------------------------------------------------ sky
void drawSky() {
    vgrad(0, VPY, W, H - VPY, 0.16f, 0.09f, 0.10f, 0.02f, 0.05f, 0.10f);
    // stars
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 80; i++) {
        float x = fmodf(i * 173.7f, W);
        float y = 470.0f + fmodf(i * 97.31f, 250.0f);
        float a = 0.35f + 0.35f * sinf(g_t * 2.0f + i);
        glColor4f(1, 0.95f, 0.85f, a);
        glVertex2f(x, y);
    }
    glEnd();
}

void drawFireworks() {
    static const float B[5][3] = { {495, 520, 135}, {785, 525, 140}, {640, 470, 95},
                                   {575, 590, 100}, {715, 595, 105} };
    static const float PAL[5][3] = { {1.0f, 0.35f, 0.45f}, {1.0f, 0.80f, 0.30f},
                                     {0.40f, 0.80f, 1.0f}, {0.75f, 0.50f, 1.0f},
                                     {0.50f, 1.0f, 0.60f} };
    const float period = 2.4f, dur = 1.9f;
    const int N = 56;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int b = 0; b < 5; b++) {
        float tt = g_t + b * 0.9f;
        float local = fmodf(tt, period);
        if (local > dur) continue;
        int   cyc = (int)(tt / period);
        const float* c = PAL[(b + cyc) % 5];
        float p = local / dur;
        float e = 1.0f - expf(-5.0f * p);
        float fade = powf(1.0f - p, 1.3f) * 0.9f;
        float R = B[b][2];
        if (p < 0.12f) glow(B[b][0], B[b][1], R * 1.2f, c[0], c[1], c[2], (1.0f - p / 0.12f) * 0.8f);

        glLineWidth(2.2f);
        glBegin(GL_LINES);
        for (int i = 0; i < N; i++) {
            float a  = 2.0f * PI * i / N;
            float sp = 1.0f + 0.22f * sinf(i * 2.7f + b);
            float px = B[b][0] + cosf(a) * R * e * sp;
            float py = B[b][1] + sinf(a) * R * e * sp - 38.0f * p * p;
            float tl = R * 0.18f * (1.0f - p);
            glColor4f(c[0], c[1], c[2], fade * 0.85f); glVertex2f(px, py);
            glColor4f(c[0], c[1], c[2], 0);            glVertex2f(px - cosf(a) * tl, py - sinf(a) * tl);
        }
        glEnd();
        glPointSize(4.5f);
        glBegin(GL_POINTS);
        for (int i = 0; i < N; i++) {
            float a  = 2.0f * PI * i / N;
            float sp = 1.0f + 0.22f * sinf(i * 2.7f + b);
            glColor4f(1, 1, 0.9f, fade);
            glVertex2f(B[b][0] + cosf(a) * R * e * sp, B[b][1] + sinf(a) * R * e * sp - 38.0f * p * p);
        }
        glEnd();
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// ------------------------------------------------------------------ street
void drawGround() {
    vgrad(0, 0, W, VPY, 0.10f, 0.06f, 0.05f, 0.20f, 0.11f, 0.07f);        // dark sides
    // the road
    glBegin(GL_POLYGON);
    glColor4f(0.72f, 0.43f, 0.18f, 1); glVertex2f(615, VPY); glVertex2f(665, VPY);
    glColor4f(0.58f, 0.33f, 0.14f, 1); glVertex2f(820, 228);
    glColor4f(0.30f, 0.16f, 0.08f, 1); glVertex2f(1010, 0); glVertex2f(270, 0);
    glColor4f(0.58f, 0.33f, 0.14f, 1); glVertex2f(460, 228);
    glEnd();
    // steps
    glColor4f(0.50f, 0.28f, 0.12f, 1); rect(455, 196, 370, 10);
    glColor4f(0.58f, 0.33f, 0.14f, 1); rect(459, 206, 362, 10);
    glColor4f(0.66f, 0.38f, 0.16f, 1); rect(463, 216, 354, 12);
    glColor4f(0.85f, 0.55f, 0.25f, 0.8f);
    rect(455, 205, 370, 2); rect(459, 215, 362, 2); rect(463, 227, 354, 2);
    // dark pavement band at the very bottom
    glColor4f(0.05f, 0.03f, 0.03f, 0.55f); rect(0, 0, W, 60);
    // warm light at the end of the street
    glow(640, VPY + 10, 260, 1.0f, 0.55f, 0.20f, 0.45f);
    glow(640, VPY + 5, 120, 1.0f, 0.75f, 0.35f, 0.40f);
}

void drawDistantBuildings() {
    for (int s = 0; s < 2; s++) {
        bool R = (s == 1);
        for (int k = 0; k < 7; k++) {
            float bx = 470.0f + k * 24.0f;
            float h  = 105.0f - k * 11.0f;
            float x0 = R ? W - bx - 22.0f : bx;
            glColor4f(0.14f, 0.08f, 0.06f, 1); rect(x0, VPY - 12.0f + k * 2.0f, 22, h + 20.0f);
            glColor4f(0.30f, 0.12f, 0.08f, 1); rect(x0 - 2, VPY + 8.0f + h - 4.0f + k * 2.0f, 26, 6);
            float fl = 0.85f + 0.15f * sinf(g_t * 2.4f + k + s * 2);
            glColor4f(1.0f * fl, 0.65f * fl, 0.25f * fl, 1);
            rect(x0 + 4, VPY + 6.0f + k * 2.0f, 6, 9);
            rect(x0 + 13, VPY + 30.0f + k * 2.0f, 6, 9);
        }
    }
    glColor4f(0.10f, 0.06f, 0.05f, 1); rect(600, VPY - 5.0f, 80, 38);
    for (int i = 0; i < 5; i++) {
        glColor4f(1.0f, 0.70f, 0.30f, 1); rect(606.0f + i * 15.0f, VPY + 6.0f, 7, 10);
    }
}

// ------------------------------------------------------------------ houses
void wallPt(bool R, float u, float v, float& x, float& y) {
    float bx = lerpf(0, 470, u);
    float yb = lerpf(150, 300, u), yt = lerpf(640, 470, u);
    y = lerpf(yb, yt, v);
    x = R ? W - bx : bx;
}
void wq(bool R, float u0, float v0, float u1, float v1) {
    float x[4], y[4];
    wallPt(R, u0, v0, x[0], y[0]); wallPt(R, u1, v0, x[1], y[1]);
    wallPt(R, u1, v1, x[2], y[2]); wallPt(R, u0, v1, x[3], y[3]);
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++) glVertex2f(x[i], y[i]);
    glEnd();
}

void drawWall(bool R) {
    glColor4f(0.20f, 0.10f, 0.07f, 1); wq(R, 0, 0, 1, 1);
    glColor4f(0.13f, 0.07f, 0.05f, 1); wq(R, 0, 0.80f, 1, 1);
    glColor4f(0.08f, 0.04f, 0.03f, 1); wq(R, 0, 0.43f, 1, 0.47f); wq(R, 0, 0.78f, 1, 0.81f);
    for (int k = 0; k < 5; k++) { float u = k * 0.25f; wq(R, u, 0, u + 0.012f, 0.8f); }

    for (int i = 0; i < 4; i++) {
        float u0 = 0.07f + 0.24f * i, u1 = u0 + 0.16f;
        for (int row = 0; row < 2; row++) {
            float v0 = row ? 0.52f : 0.10f, v1 = row ? 0.76f : 0.38f;
            bool lit = ((i + row + (R ? 1 : 0)) % 3) != 0;
            if (lit) {
                float fl = 0.92f + 0.08f * sinf(g_t * 3.1f + i * 1.7f + row * 2.3f + (R ? 1.0f : 0.0f));
                float x[4], y[4];
                wallPt(R, u0, v0, x[0], y[0]); wallPt(R, u1, v0, x[1], y[1]);
                wallPt(R, u1, v1, x[2], y[2]); wallPt(R, u0, v1, x[3], y[3]);
                glBegin(GL_QUADS);
                glColor4f(0.90f * fl, 0.50f * fl, 0.16f * fl, 1); glVertex2f(x[0], y[0]); glVertex2f(x[1], y[1]);
                glColor4f(1.00f * fl, 0.82f * fl, 0.40f * fl, 1); glVertex2f(x[2], y[2]); glVertex2f(x[3], y[3]);
                glEnd();
                float cx, cy; wallPt(R, (u0 + u1) * 0.5f, (v0 + v1) * 0.5f, cx, cy);
                glow(cx, cy, 70.0f * (1.0f - 0.55f * u0), 1.0f, 0.6f, 0.2f, 0.22f * fl);
            } else {
                glColor4f(0.10f, 0.07f, 0.07f, 1); wq(R, u0, v0, u1, v1);
            }
            glColor4f(0.11f, 0.05f, 0.04f, 1);
            for (int k = 1; k <= 3; k++) {
                float u = u0 + (u1 - u0) * k / 4.0f;
                wq(R, u - 0.004f, v0, u + 0.004f, v1);
            }
            float vm = (v0 + v1) * 0.5f;
            wq(R, u0, vm - 0.012f, u1, vm + 0.012f);
            wq(R, u0 - 0.01f, v1, u1 + 0.01f, v1 + 0.025f);
            wq(R, u0 - 0.01f, v0 - 0.025f, u1 + 0.01f, v0);
        }
    }
    // roof overhang
    float a = X(R, 0), b = X(R, 470);
    glColor4f(0.30f, 0.12f, 0.08f, 1); quad(a, 628, b, 458, b, 508, a, 692);
    glColor4f(0.55f, 0.22f, 0.12f, 1); quad(a, 628, b, 458, b, 466, a, 637);
    glColor4f(0.05f, 0.03f, 0.03f, 0.6f); quad(a, 628, b, 458, b, 440, a, 610);   // shadow under eave
}

// ------------------------------------------------------------------ arches
void swirl(float x, float y, float r) {
    glColor4f(0.92f, 0.72f, 0.25f, 1); spiral(x, y, r, 2.5f);
    glColor4f(0.60f, 0.10f, 0.08f, 1); ellipse(x, y, r * 0.22f, r * 0.22f, 12);
}

void drawArches() {
    // centre arch behind the gate
    glColor4f(0.17f, 0.15f, 0.07f, 1); ringSector(640, 310, 272, 306, 0, 180, 60);
    glColor4f(0.45f, 0.10f, 0.07f, 1); ringSector(640, 310, 262, 272, 0, 180, 60);
    glColor4f(0.92f, 0.72f, 0.25f, 0.9f); arcLine(640, 310, 289, 0, 180, 2.0f, 60);
    for (int i = 0; i < 7; i++) {
        float a = (15.0f + i * 25.0f) * PI / 180.0f;
        swirl(640 + cosf(a) * 289, 310 + sinf(a) * 289, 15);
    }
    // side arches (left / right)
    for (int s = 0; s < 2; s++) {
        bool R = (s == 1);
        float cx = X(R, 385.0f), cy = 160.0f;
        float d0 = R ? 0.0f : 90.0f, d1 = R ? 90.0f : 180.0f;
        glColor4f(0.17f, 0.15f, 0.07f, 1); ringSector(cx, cy, 215, 252, d0, d1, 40);
        glColor4f(0.45f, 0.10f, 0.07f, 1); ringSector(cx, cy, 252, 262, d0, d1, 40);
        glColor4f(0.92f, 0.72f, 0.25f, 0.9f); arcLine(cx, cy, 233, d0, d1, 2.0f, 40);
        for (int i = 0; i < 3; i++) {
            float deg = d0 + 15.0f + i * 30.0f;
            float a = deg * PI / 180.0f;
            swirl(cx + cosf(a) * 233, cy + sinf(a) * 233, 17);
        }
    }
}

// ------------------------------------------------------------------ lanterns
void lantern(float x, float y, float r, float flick) {
    glow(x, y, r * 3.2f, 1.0f, 0.45f, 0.12f, 0.35f * flick);
    glColor4f(0.55f, 0.05f, 0.04f, 1); ellipse(x, y, r, r * 1.15f, 20);
    glColor4f(0.95f, 0.22f, 0.10f, 1); ellipse(x - r * 0.1f, y + r * 0.05f, r * 0.75f, r * 0.95f, 20);
    glColor4f(1.0f, 0.60f, 0.30f, 0.9f * flick); ellipse(x - r * 0.2f, y + r * 0.15f, r * 0.35f, r * 0.55f, 14);
    if (r > 7.0f) {
        glColor4f(0.45f, 0.04f, 0.03f, 0.8f);
        for (int k = -1; k <= 1; k++) {
            float yy = y + k * r * 0.45f;
            float hw = r * sqrtf(fmaxf(0.0f, 1.0f - powf(k * 0.45f / 1.15f, 2.0f)));
            line(x - hw, yy, x + hw, yy, 1.0f);
        }
    }
    glColor4f(0.10f, 0.06f, 0.04f, 1);
    rect(x - r * 0.45f, y + r * 1.10f, r * 0.9f, r * 0.24f);
    rect(x - r * 0.45f, y - r * 1.34f, r * 0.9f, r * 0.24f);
    glColor4f(0.95f, 0.75f, 0.25f, 1); line(x, y - r * 1.34f, x, y - r * 1.95f, r > 7 ? 2.0f : 1.0f);
}

void drawLanternRows() {
    static const float OFF[5] = { -130, -65, 0, 65, 130 };
    for (int j = 9; j >= 0; j--) {
        float s  = 1.0f / (1.0f + j * 0.42f);
        float y0 = VPY + 190.0f * s;
        glColor4f(0.08f, 0.04f, 0.03f, 0.9f);
        line(640 - 150 * s, y0 + 22 * s, 640 + 150 * s, y0 + 22 * s, 1.0f);   // string
        for (int i = 0; i < 5; i++) {
            float x = 640 + OFF[i] * s * 1.15f;
            float y = y0 + sinf(i * 1.7f + j) * 10.0f * s;
            float fl = 0.85f + 0.15f * sinf(g_t * 3.0f + i * 1.3f + j * 0.9f);
            lantern(x, y, 17.0f * s + 2.0f, fl);
        }
    }
}

// ------------------------------------------------------------------ trees
void leaves(float cx, float cy, float rx, float ry, float r, float g, float b) {
    glColor4f(r, g, b, 1); ellipse(cx, cy, rx, ry, 24);
    glColor4f(r * 1.5f, g * 1.5f, b * 1.4f, 0.55f); ellipse(cx + rx * 0.15f, cy + ry * 0.2f, rx * 0.6f, ry * 0.6f, 20);
}

void drawTrees() {
    for (int s = 0; s < 2; s++) {
        bool R = (s == 1);
        leaves(X(R, 45), 330, 120, 110, 0.05f, 0.13f, 0.07f);
        leaves(X(R, 120), 400, 85, 75, 0.06f, 0.15f, 0.07f);
        leaves(X(R, 15), 440, 90, 70, 0.05f, 0.12f, 0.06f);
        leaves(X(R, 170), 290, 55, 50, 0.07f, 0.16f, 0.08f);
        // small street trees
        float tx = X(R, 455);
        glColor4f(0.17f, 0.10f, 0.06f, 1); rect(tx - 3, 250, 6, 100);
        leaves(tx, 390, 30, 62, 0.28f, 0.34f, 0.12f);
        leaves(tx - 12, 340, 20, 38, 0.30f, 0.36f, 0.13f);
        // grass behind the fence
        leaves(X(R, 200), 120, 70, 35, 0.04f, 0.11f, 0.06f);
        leaves(X(R, 60), 110, 80, 40, 0.04f, 0.10f, 0.05f);
    }
}

// ------------------------------------------------------------------ torii gate
void pillar(float cx) {
    float x0 = cx - 30;
    glColor4f(0.72f, 0.14f, 0.09f, 1); rect(x0, 190, 60, 450);
    glColor4f(0.90f, 0.32f, 0.17f, 1); rect(x0 + 6, 190, 14, 450);
    glColor4f(0.40f, 0.06f, 0.05f, 1); rect(x0 + 44, 190, 16, 450);
    glow(cx, 400, 130, 1.0f, 0.5f, 0.2f, 0.16f);
    // stone base
    glColor4f(0.17f, 0.13f, 0.11f, 1); quad(cx - 50, 125, cx + 50, 125, cx + 43, 205, cx - 43, 205);
    glColor4f(0.30f, 0.22f, 0.17f, 1); quad(cx - 50, 125, cx - 36, 125, cx - 30, 205, cx - 43, 205);
    glColor4f(0.60f, 0.12f, 0.08f, 1); rect(cx - 33, 205, 66, 7);
}

void fan(float cx, float cy) {
    const int n = 9;
    for (int i = 0; i < n; i++) {
        float a0 = (40.0f + 100.0f * i / n) * PI / 180.0f, a1 = (40.0f + 100.0f * (i + 1) / n) * PI / 180.0f;
        if (i % 2) glColor4f(0.98f, 0.80f, 0.30f, 1); else glColor4f(0.80f, 0.55f, 0.16f, 1);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx, cy - 25);
        glVertex2f(cx + cosf(a0) * 130, cy - 25 + sinf(a0) * 130);
        glVertex2f(cx + cosf(a1) * 130, cy - 25 + sinf(a1) * 130);
        glEnd();
    }
    glColor4f(0.50f, 0.28f, 0.08f, 1);
    arcLine(cx, cy - 25, 130, 40, 140, 2.5f, 40);
    // red knot ribbon
    glColor4f(0.75f, 0.10f, 0.08f, 1);
    ellipse(cx, cy - 30, 14, 12, 14);
    quad(cx - 10, cy - 38, cx - 2, cy - 38, cx - 12, cy - 78, cx - 22, cy - 74);
    quad(cx + 2, cy - 38, cx + 10, cy - 38, cx + 22, cy - 74, cx + 12, cy - 78);
}

void tag(float x, float y, float w, float h, float ang) {
    glPushMatrix();
    glTranslatef(x, y, 0); glRotatef(ang, 0, 0, 1);
    glColor4f(0.92f, 0.85f, 0.70f, 0.95f); rect(-w / 2, -h / 2, w, h);
    glColor4f(0.6f, 0.1f, 0.08f, 0.9f); rect(-w / 2 + 2, -h / 2 + 2, w - 4, 2);
    glPopMatrix();
}

void drawTorii() {
    pillar(380); pillar(900);
    fan(380, 350); fan(900, 350);

    // lower beam (nuki)
    glColor4f(0.72f, 0.14f, 0.09f, 1); rect(255, 545, 770, 40);
    glColor4f(0.90f, 0.32f, 0.17f, 1); rect(255, 574, 770, 11);
    glColor4f(0.35f, 0.05f, 0.04f, 1); rect(255, 545, 770, 8);
    // top beam (kasagi), ends curve upward
    glColor4f(0.68f, 0.12f, 0.08f, 1); quad(215, 625, 1065, 625, 1130, 702, 150, 702);
    glColor4f(0.88f, 0.30f, 0.16f, 1); quad(215, 668, 1065, 668, 1100, 692, 180, 692);
    glColor4f(0.30f, 0.04f, 0.04f, 1); quad(215, 625, 1065, 625, 1075, 640, 205, 640);
    glColor4f(0.09f, 0.05f, 0.05f, 1); rect(165, 702, 950, 14);
    // paper talismans stuck on the gate
    tag(300, 600, 12, 22, 20);  tag(470, 640, 10, 18, -25); tag(760, 650, 12, 20, 30);
    tag(960, 600, 12, 22, -18); tag(840, 562, 9, 16, 40);   tag(430, 562, 9, 16, -35);

    // gold plaque
    glow(640, 625, 120, 1.0f, 0.75f, 0.30f, 0.25f);
    glColor4f(0.95f, 0.75f, 0.25f, 1);
    glBegin(GL_POLYGON);
    glVertex2f(612, 548); glVertex2f(668, 548); glVertex2f(692, 575); glVertex2f(692, 670);
    glVertex2f(668, 702); glVertex2f(612, 702); glVertex2f(588, 670); glVertex2f(588, 575);
    glEnd();
    glColor4f(0.22f, 0.10f, 0.06f, 1);
    glBegin(GL_POLYGON);
    glVertex2f(617, 558); glVertex2f(663, 558); glVertex2f(681, 579); glVertex2f(681, 666);
    glVertex2f(663, 691); glVertex2f(617, 691); glVertex2f(599, 666); glVertex2f(599, 579);
    glEnd();
    glColor4f(0.95f, 0.75f, 0.25f, 1);                       // stylised "writing"
    for (int i = 0; i < 4; i++) rect(633, 575 + i * 26, 14, 16);
    rect(620, 665, 40, 4);
}

// ------------------------------------------------------------------ foreground
void drawHangingLanterns() {
    static const float LX[2] = { 93, 249 };
    for (int s = 0; s < 2; s++) {
        bool R = (s == 1);
        for (int i = 0; i < 2; i++) {
            float x = X(R, LX[i]);
            float fl = 0.88f + 0.12f * sinf(g_t * 2.6f + i * 2.0f + s * 1.4f);
            glColor4f(0.30f, 0.06f, 0.05f, 1);
            line(x, 560, x, 540, 2.0f);                       // hanging cord
            lantern(x, 509, 31, fl);
        }
        // draped cord between the lantern and the pillar
        glColor4f(0.42f, 0.07f, 0.06f, 1);
        cord(X(R, 249), 478, X(R, 352), 395, 55, 3.0f);
        cord(X(R, 93), 478, X(R, 249), 478, 35, 3.0f);
    }
}

void drawFence() {
    static const float PX[4] = { 38, 125, 215, 318 };
    for (int s = 0; s < 2; s++) {
        bool R = (s == 1);
        float x0 = R ? 945.0f : 0.0f, w = R ? 335.0f : 335.0f;
        glColor4f(0.55f, 0.10f, 0.07f, 1); rect(x0, 186, w, 13);
        glColor4f(0.85f, 0.28f, 0.14f, 1); rect(x0, 194, w, 5);
        glColor4f(0.50f, 0.09f, 0.06f, 1); rect(x0, 138, w, 12);
        for (int i = 0; i < 4; i++) {
            float px = X(R, PX[i]) - 8;
            glColor4f(0.62f, 0.12f, 0.08f, 1); rect(px, 72, 16, 150);
            glColor4f(0.92f, 0.34f, 0.18f, 1); rect(px + 2, 72, 4, 150);
            glColor4f(0.30f, 0.05f, 0.04f, 1); rect(px + 11, 72, 5, 150);
            glColor4f(0.12f, 0.07f, 0.06f, 1); quad(px - 2, 222, px + 18, 222, px + 12, 232, px + 4, 232);
        }
    }
}

void hitodama(float x, float y, float s, float ph) {
    float fl = 0.85f + 0.15f * sinf(g_t * 6.0f + ph);
    glow(x, y + s * 0.8f, s * 3.4f, 0.20f, 0.55f, 1.0f, 0.55f * fl);
    for (int layer = 0; layer < 2; layer++) {
        float k = layer ? 0.55f : 1.0f;
        if (layer) glColor4f(0.80f, 0.97f, 1.0f, 0.95f); else glColor4f(0.15f, 0.45f, 1.0f, 0.95f);
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 14; i++) {
            float t   = i / 14.0f;
            float w   = s * 0.55f * k * sinf(PI * powf(t, 0.45f));
            float yy  = y + t * s * 1.9f * k;
            float wob = sinf(g_t * 5.0f + ph + t * 5.0f) * s * 0.18f * t;
            glVertex2f(x + wob - w, yy); glVertex2f(x + wob + w, yy);
        }
        glEnd();
    }
}

void drawSpirits() {
    hitodama(268, 600, 30, 0.0f);
    hitodama(412, 470, 32, 1.7f);
    hitodama(980, 590, 30, 3.1f);
    hitodama(538, 380, 12, 2.2f);
    hitodama(412, 312, 11, 4.0f);
    hitodama(756, 395, 10, 5.3f);
    hitodama(860, 460, 13, 0.9f);
}

void drawSparkles() {                        // drifting lantern embers
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 40; i++) {
        float x = fmodf(i * 97.3f, W) + sinf(g_t * 0.8f + i) * 20.0f;
        float y = 100.0f + fmodf(i * 53.1f + g_t * (14.0f + (i % 5) * 4.0f), 480.0f);
        float a = 0.25f + 0.35f * sinf(g_t * 2.5f + i * 1.9f);
        glColor4f(1.0f, 0.75f, 0.35f, a < 0 ? 0 : a);
        glVertex2f(x, y);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void drawPetals() {                          // drifting cherry-blossom petals
    for (int i = 0; i < 46; i++) {
        float speed = 38.0f + (i % 5) * 12.0f;
        float y = H + 20.0f - fmodf(g_t * speed + i * 61.3f, H + 60.0f);
        float x = fmodf(i * 97.1f + g_t * 14.0f, W + 40.0f) - 20.0f + sinf(g_t * 0.9f + i) * 35.0f;
        float sz = 4.0f + (i % 4) * 1.6f;
        glPushMatrix();
        glTranslatef(x, y, 0);
        glRotatef(g_t * 55.0f + i * 40.0f, 0, 0, 1);
        glColor4f(1.0f, 0.70f, 0.82f, 0.9f);  ellipse(0, 0, sz, sz * 0.6f, 10);
        glColor4f(1.0f, 0.88f, 0.92f, 0.8f);  ellipse(-sz * 0.2f, 0, sz * 0.5f, sz * 0.28f, 8);
        glPopMatrix();
    }
}

void drawVignette() {
    glBegin(GL_QUADS);
    glColor4f(0, 0, 0, 0.55f); glVertex2f(0, 0);   glVertex2f(0, H);
    glColor4f(0, 0, 0, 0);     glVertex2f(220, H); glVertex2f(220, 0);
    glColor4f(0, 0, 0, 0);     glVertex2f(W - 220, 0); glVertex2f(W - 220, H);
    glColor4f(0, 0, 0, 0.55f); glVertex2f(W, H);       glVertex2f(W, 0);
    glEnd();
}

// ------------------------------------------------------------------ title text
float strokeLen(const char* s, float track) {
    float l = 0;
    for (; *s; s++) l += glutStrokeWidth(GLUT_STROKE_ROMAN, *s) + track;
    return l - track;
}
void strokeText(const char* s, float cx, float baseY, float scale, float track) {
    float len = strokeLen(s, track) * scale;
    glPushMatrix();
    glTranslatef(cx - len * 0.5f, baseY, 0);
    glScalef(scale, scale, 1);
    for (; *s; s++) { glutStrokeCharacter(GLUT_STROKE_ROMAN, *s); glTranslatef(track, 0, 0); }
    glPopMatrix();
}

void drawTitle() {
    float a  = smooth((g_t - 0.6f) / 1.2f);
    float a2 = smooth((g_t - 1.7f) / 1.0f);
    float pop = 1.0f + (1.0f - a) * 0.15f;

    // soft dark panel on the road so the letters stay readable
    softDark(640, 150, 430, 120, 0.65f * a);

    // HANABI (on the road, below the gate)
    const char* title = "HANABI";
    float sc = 560.0f / strokeLen(title, 30.0f);
    glPushMatrix();
    glTranslatef(640, 200, 0); glScalef(pop, pop, 1); glTranslatef(-640, -200, 0);
    glow(640, 200, 300, 1.0f, 0.45f, 0.15f, 0.20f * a);
    glColor4f(0.30f, 0.02f, 0.04f, a); glLineWidth(16.0f); strokeText(title, 643, 157, sc, 30.0f);
    glColor4f(0.95f, 0.55f, 0.12f, a); glLineWidth(10.0f); strokeText(title, 640, 161, sc, 30.0f);
    glColor4f(1.00f, 0.92f, 0.62f, a); glLineWidth(3.5f);  strokeText(title, 640, 161, sc, 30.0f);
    glPopMatrix();

    // decoration line with diamonds
    glColor4f(0.95f, 0.75f, 0.30f, a2);
    line(400, 138, 610, 138, 2.0f);  line(670, 138, 880, 138, 2.0f);
    quad(640, 148, 650, 138, 640, 128, 630, 138);

    // subtitle
    const char* sub = "Japanese Summer Festival";
    float ss = 470.0f / strokeLen(sub, 12.0f);
    glColor4f(0.30f, 0.03f, 0.05f, a2); glLineWidth(5.0f); strokeText(sub, 641, 97, ss, 12.0f);
    glColor4f(1.00f, 0.90f, 0.72f, a2); glLineWidth(2.2f); strokeText(sub, 640, 99, ss, 12.0f);
}

} // namespace

// ================================================================== public API
void resetOpeningTitle()          { g_t = 0.0f; }
void updateOpeningTitle(float dt) { g_t += dt; }

void drawOpeningTitle() {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT | GL_POINT_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);

    // very slow camera push-in
    float zoom = 1.0f + 0.03f * clamp01(g_t / OPENING_TITLE_DURATION);
    glPushMatrix();
    glTranslatef(W * 0.5f, H * 0.5f, 0); glScalef(zoom, zoom, 1); glTranslatef(-W * 0.5f, -H * 0.5f, 0);

    drawSky();
    drawDistantBuildings();
    drawGround();
    drawWall(false); drawWall(true);
    drawArches();
    drawLanternRows();
    drawTrees();
    drawTorii();
    drawHangingLanterns();
    drawFence();
    drawSpirits();
    drawFireworks();
    drawSparkles();
    drawPetals();
    drawVignette();
    glPopMatrix();

    drawTitle();

    // fade in from black / fade out to black
    float fade = 0.0f;
    if (g_t < 0.8f) fade = 1.0f - g_t / 0.8f;
    float tail = g_t - (OPENING_TITLE_DURATION - 0.8f);
    if (tail > 0) fade = clamp01(tail / 0.8f);
    if (fade > 0.001f) { glColor4f(0, 0, 0, fade); rect(0, 0, W, H); }

    glPopAttrib();
}