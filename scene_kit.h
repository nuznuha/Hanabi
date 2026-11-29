// scene_kit.h  -  HANABI : small shared drawing toolkit for the NEW scenes
// (shrine, Bon Odori, taiko, waiting for the fireworks).
// Header-only, everything lives in namespace kit. Drawing area: 1280 x 720.
// It does not touch any existing module, so nobody's files change.
#ifndef SCENE_KIT_H
#define SCENE_KIT_H

#include <GL/glut.h>
#include <cmath>

namespace kit {

const float W  = 1280.0f;
const float H  = 720.0f;
const float PI = 3.14159265f;

// ---------------------------------------------------------------- maths
inline float clamp01(float v)                 { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float smooth(float t)                  { t = clamp01(t); return t * t * (3.0f - 2.0f * t); }
inline float lerp(float a, float b, float t)  { return a + (b - a) * t; }
inline float ramp(float t, float a, float b)  { return clamp01((t - a) / (b - a)); }   // 0 before a, 1 after b
inline float hash(int i)                      { float s = sinf(i * 12.9898f + 4.1414f) * 43758.5453f; return s - floorf(s); }
inline float pulseWindow(float t, float a, float b, float fade)   // 0 -> 1 -> 0 : rises at a, falls at b
{
    return smooth((t - a) / fade) * (1.0f - smooth((t - b) / fade));
}

// ---------------------------------------------------------------- shapes
inline void col(float r, float g, float b, float a = 1.0f) { glColor4f(r, g, b, a); }

inline void quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3); glVertex2f(x4, y4);
    glEnd();
}
inline void rect(float x, float y, float w, float h) { quad(x, y, x + w, y, x + w, y + h, x, y + h); }
inline void tri(float x1, float y1, float x2, float y2, float x3, float y3)
{
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3);
    glEnd();
}

// vertical gradient rectangle: colour 0 at the bottom, colour 1 at the top
inline void vgrad(float x, float y, float w, float h,
                  float r0, float g0, float b0, float r1, float g1, float b1, float a = 1.0f)
{
    glBegin(GL_QUADS);
    glColor4f(r0, g0, b0, a); glVertex2f(x, y);         glVertex2f(x + w, y);
    glColor4f(r1, g1, b1, a); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

inline void ellipse(float cx, float cy, float rx, float ry, int seg = 32)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; i++) {
        float a = 2.0f * PI * i / seg;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}
inline void circle(float cx, float cy, float r, int seg = 32) { ellipse(cx, cy, r, r, seg); }

inline void ellipseLine(float cx, float cy, float rx, float ry, float w, int seg = 48)
{
    glLineWidth(w);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < seg; i++) {
        float a = 2.0f * PI * i / seg;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

inline void line(float x1, float y1, float x2, float y2, float w)
{
    glLineWidth(w);
    glBegin(GL_LINES); glVertex2f(x1, y1); glVertex2f(x2, y2); glEnd();
}

// thick limb / rope between two points, drawn as a real quad so it never has gaps
inline void bar(float x1, float y1, float x2, float y2, float w)
{
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.001f) return;
    float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
    quad(x1 + nx, y1 + ny, x1 - nx, y1 - ny, x2 - nx, y2 - ny, x2 + nx, y2 + ny);
}

// soft additive light
inline void glow(float cx, float cy, float r, float cr, float cg, float cb, float a)
{
    if (a <= 0.002f) return;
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

// curved rope: quadratic curve from (x0,y0) to (x1,y1) sagging by `sag`. Returns point at t via px/py.
inline void cordPoint(float x0, float y0, float x1, float y1, float sag, float t, float& px, float& py)
{
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f - sag * 2.0f;
    float u = 1 - t;
    px = u * u * x0 + 2 * u * t * cx + t * t * x1;
    py = u * u * y0 + 2 * u * t * cy + t * t * y1;
}
inline void cord(float x0, float y0, float x1, float y1, float sag, float w)
{
    glLineWidth(w);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 20; i++) {
        float px, py; cordPoint(x0, y0, x1, y1, sag, i / 20.0f, px, py);
        glVertex2f(px, py);
    }
    glEnd();
}

// ---------------------------------------------------------------- text (GLUT stroke font)
inline float strokeLen(const char* s, float track)
{
    float l = 0;
    for (; *s; s++) l += glutStrokeWidth(GLUT_STROKE_ROMAN, *s) + track;
    return l - track;
}
inline void strokeText(const char* s, float cx, float baseY, float scale, float track)
{
    float len = strokeLen(s, track) * scale;
    glPushMatrix();
    glTranslatef(cx - len * 0.5f, baseY, 0);
    glScalef(scale, scale, 1);
    for (; *s; s++) { glutStrokeCharacter(GLUT_STROKE_ROMAN, *s); glTranslatef(track, 0, 0); }
    glPopMatrix();
}
// gold title card in the same look as the opening title: dark outline, orange body, pale core
inline void goldText(const char* s, float cx, float baseY, float width, float a)
{
    if (a <= 0.01f) return;
    float sc = width / strokeLen(s, 14.0f);
    glColor4f(0.25f, 0.02f, 0.04f, a);        glLineWidth(9.0f); strokeText(s, cx + 2, baseY - 3, sc, 14.0f);
    glColor4f(0.95f, 0.55f, 0.12f, a);        glLineWidth(5.0f); strokeText(s, cx,     baseY,     sc, 14.0f);
    glColor4f(1.00f, 0.92f, 0.62f, a);        glLineWidth(2.0f); strokeText(s, cx,     baseY,     sc, 14.0f);
}
// small caption under the gold title
inline void captionText(const char* s, float cx, float baseY, float width, float a)
{
    if (a <= 0.01f) return;
    float sc = width / strokeLen(s, 8.0f);
    glColor4f(0.15f, 0.02f, 0.05f, a * 0.9f); glLineWidth(4.0f); strokeText(s, cx + 1, baseY - 2, sc, 8.0f);
    glColor4f(1.00f, 0.90f, 0.72f, a);        glLineWidth(1.7f); strokeText(s, cx,     baseY,     sc, 8.0f);
}

// ---------------------------------------------------------------- common pieces
inline void skyStars(float t, float yMin, float yMax, float alpha, int count = 90)
{
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < count; i++) {
        float x = hash(i * 3 + 1) * W;
        float y = yMin + hash(i * 3 + 2) * (yMax - yMin);
        float tw = 0.55f + 0.45f * sinf(t * (1.5f + hash(i * 3) * 2.0f) + i);
        glColor4f(1, 0.96f, 0.85f, alpha * tw * (0.35f + 0.65f * hash(i * 7)));
        glVertex2f(x, y);
    }
    glEnd();
}

// paper lantern (chochin): red or white body with ribs, caps, and an optional additive glow
inline void lantern(float cx, float cy, float w, float h, float r, float g, float b, float lit)
{
    if (lit > 0.01f) {
        glow(cx, cy, w * 2.6f, 1.0f, 0.55f, 0.20f, 0.38f * lit);
        glow(cx, cy, w * 1.4f, 1.0f, 0.75f, 0.35f, 0.30f * lit);
    }
    glColor4f(0.12f, 0.08f, 0.06f, 1);                       // caps
    rect(cx - w * 0.30f, cy + h * 0.5f - 1, w * 0.60f, h * 0.10f);
    rect(cx - w * 0.30f, cy - h * 0.6f + 1, w * 0.60f, h * 0.10f);
    float k = 0.55f + 0.45f * lit;                           // darker when unlit
    glColor4f(r * k, g * k, b * k, 1);
    ellipse(cx, cy, w * 0.5f, h * 0.5f, 20);
    glColor4f(0.1f, 0.03f, 0.03f, 0.55f);                    // ribs
    for (int i = -1; i <= 1; i++) {
        float yy = cy + i * h * 0.22f;
        float half = w * 0.5f * sqrtf(fmaxf(0.0f, 1.0f - (yy - cy) * (yy - cy) / (h * h * 0.25f)));
        line(cx - half, yy, cx + half, yy, 1.2f);
    }
    if (lit > 0.01f) { glColor4f(1.0f, 0.85f, 0.45f, 0.28f * lit); ellipse(cx, cy, w * 0.28f, h * 0.36f, 16); }
    glColor4f(0.78f, 0.12f, 0.10f, 0.9f);                    // tassel
    line(cx, cy - h * 0.6f, cx, cy - h * 0.6f - h * 0.28f, 2.0f);
}

// a string of lanterns hanging from (x0,y0) to (x1,y1)
inline void lanternString(float x0, float y0, float x1, float y1, float sag, int n,
                          float lw, float lh, float lit, float t, int seed)
{
    glColor4f(0.08f, 0.05f, 0.05f, 1);
    cord(x0, y0, x1, y1, sag, 2.0f);
    for (int i = 1; i <= n; i++) {
        float px, py; cordPoint(x0, y0, x1, y1, sag, (float)i / (n + 1), px, py);
        float sw = sinf(t * 1.3f + i * 0.9f + seed) * 2.0f;
        bool white = (i + seed) % 3 == 0;
        float flick = 0.88f + 0.12f * sinf(t * 7.0f + i * 2.3f + seed);
        if (white) lantern(px + sw, py - lh * 0.55f, lw, lh, 0.96f, 0.90f, 0.78f, lit * flick);
        else       lantern(px + sw, py - lh * 0.55f, lw, lh, 0.88f, 0.14f, 0.12f, lit * flick);
    }
}

// ---------------------------------------------------------------- people
struct Look {
    float body[3];      // yukata colour
    float obi[3];       // sash colour
    float hair[3];
    float bun;          // 1 = hair bun on top, 0 = short hair
};

inline void skinCol() { glColor4f(0.96f, 0.78f, 0.63f, 1); }

// sleeve hanging from a hand
inline void sleeve(float hx, float hy, float side, const float* c, float len)
{
    glColor4f(c[0], c[1], c[2], 1);
    quad(hx - 4 * side, hy + 3, hx + 7 * side, hy + 1, hx + 9 * side, hy - len, hx - 3 * side, hy - len + 3);
}

// Standing person in a yukata.
//  (x, y)   : centre of the feet on the ground, s = size (1 = about 110 px tall)
//  back     : true = seen from behind (obi bow visible, no face)
//  armL/R   : arm angle in degrees, 0 = hanging down, 90 = straight out sideways, 180 = straight up
//  bow      : 0..1  forward bow (head and shoulders drop)
//  bob      : vertical hop in pixels
inline void person(float x, float y, float s, const Look& L, bool back,
                   float armL, float armR, float bow, float bob, float look = 0.0f)
{
    glPushMatrix();
    glTranslatef(x, y + bob, 0);
    glScalef(s, s, 1);

    // geta / feet
    glColor4f(0.18f, 0.10f, 0.07f, 1);
    rect(-13, 0, 11, 5); rect(2, 0, 11, 5);

    // lower yukata (hem to waist)
    glColor4f(L.body[0], L.body[1], L.body[2], 1);
    quad(-18, 5, 18, 5, 13, 52, -13, 52);

    // upper body: scaled about the waist for the bow
    glPushMatrix();
    glTranslatef(0, 50, 0);
    glScalef(1.0f, 1.0f - 0.22f * bow, 1);
    glTranslatef(0, -50, 0);

    glColor4f(L.body[0], L.body[1], L.body[2], 1);
    quad(-13, 50, 13, 50, 15, 76, -15, 76);

    // collar (front only)
    if (!back) {
        glColor4f(0.98f, 0.96f, 0.92f, 1);
        tri(-6, 76, 6, 76, 0, 58);
    }
    // obi
    glColor4f(L.obi[0], L.obi[1], L.obi[2], 1);
    rect(-14, 44, 28, 11);
    if (back) {                                             // big bow on the back
        glColor4f(L.obi[0] * 0.9f, L.obi[1] * 0.9f, L.obi[2] * 0.9f, 1);
        tri(0, 50, -17, 62, -15, 40);
        tri(0, 50, 17, 62, 15, 40);
        glColor4f(L.obi[0] * 0.7f, L.obi[1] * 0.7f, L.obi[2] * 0.7f, 1);
        circle(0, 50, 4.5f, 10);
    }
    glPopMatrix();

    // head (drops when bowing, turns up when looking)
    float hy = 90.0f - 14.0f * bow + 3.0f * look;
    float hx = 0.0f;
    skinCol(); rect(-3, 74 - 10 * bow, 6, 8);                // neck
    skinCol(); circle(hx, hy, 11.5f, 22);
    glColor4f(L.hair[0], L.hair[1], L.hair[2], 1);
    if (back) circle(hx, hy, 11.8f, 22);
    else {
        ellipse(hx, hy + 4, 12, 9, 20);                        // hair cap
        quad(hx - 12, hy + 4, hx - 9, hy - 6, hx - 11.5f, hy - 4, hx - 12.5f, hy);
        quad(hx + 12, hy + 4, hx + 9, hy - 6, hx + 11.5f, hy - 4, hx + 12.5f, hy);
    }
    if (L.bun > 0.5f) circle(hx, hy + 14, 6, 12);            // bun
    glColor4f(0.95f, 0.30f, 0.45f, 1);                        // hair ornament
    circle(hx + 7, hy + 12, 2.6f, 8);
    if (!back) {                                              // face
        glColor4f(0.12f, 0.06f, 0.05f, 1);
        circle(hx - 4, hy - 1 + look * 1.5f, 1.4f, 6); circle(hx + 4, hy - 1 + look * 1.5f, 1.4f, 6);
        glColor4f(0.95f, 0.50f, 0.50f, 0.55f);
        circle(hx - 7, hy - 5, 2.2f, 8); circle(hx + 7, hy - 5, 2.2f, 8);
        glColor4f(0.70f, 0.22f, 0.22f, 1);
        line(hx - 2, hy - 6, hx + 2, hy - 6, 1.4f);
    }

    // arms: angle 0 = down, 180 = up. Sleeve = yukata colour, hand = skin.
    float shy = 70.0f - 10.0f * bow;
    for (int sd = -1; sd <= 1; sd += 2) {
        float ang = (sd < 0 ? armL : armR) * PI / 180.0f;
        float sx = sd * 13.0f;
        float ex = sx + sd * sinf(ang) * 30.0f, ey = shy - cosf(ang) * 30.0f;
        glColor4f(L.body[0], L.body[1], L.body[2], 1);
        bar(sx, shy, ex, ey, 9.0f);
        skinCol(); circle(ex + sd * sinf(ang) * 4, ey - cosf(ang) * 4, 4.2f, 10);
        float hx2 = ex + sd * sinf(ang) * 4, hy2 = ey - cosf(ang) * 4;
        (void)hx2; (void)hy2;
        // hanging sleeve
        glColor4f(L.body[0] * 0.93f, L.body[1] * 0.93f, L.body[2] * 0.93f, 1);
        quad(sx, shy + 4, ex + sd * 6, ey + 4, ex + sd * 6, ey - 20, ex - sd * 2, ey - 16);
    }
    glPopMatrix();
}

// a few ready colour sets
inline const Look& lookN(int i)
{
    static const Look L[] = {
        {{0.90f, 0.22f, 0.38f}, {0.98f, 0.80f, 0.20f}, {0.08f, 0.05f, 0.05f}, 1},
        {{0.25f, 0.35f, 0.75f}, {0.95f, 0.95f, 0.98f}, {0.07f, 0.05f, 0.06f}, 0},
        {{0.10f, 0.62f, 0.55f}, {0.98f, 0.45f, 0.30f}, {0.10f, 0.06f, 0.05f}, 1},
        {{0.98f, 0.60f, 0.10f}, {0.35f, 0.15f, 0.10f}, {0.05f, 0.04f, 0.05f}, 0},
        {{0.55f, 0.25f, 0.70f}, {0.98f, 0.85f, 0.25f}, {0.09f, 0.05f, 0.07f}, 1},
        {{0.95f, 0.55f, 0.70f}, {0.30f, 0.45f, 0.80f}, {0.12f, 0.07f, 0.06f}, 1},
        {{0.20f, 0.55f, 0.85f}, {0.92f, 0.92f, 0.40f}, {0.06f, 0.05f, 0.05f}, 0},
        {{0.80f, 0.15f, 0.20f}, {0.95f, 0.90f, 0.80f}, {0.08f, 0.04f, 0.04f}, 1},
    };
    return L[((i % 8) + 8) % 8];
}

// stateless firework burst (used only for the little "first sparks" scenes)
// radius = final size in pixels, tau = seconds since the burst, gravity = pixels the sparks sink
inline void sparkBurst(float cx, float cy, float tau, float radius, float r, float g, float b, int n = 48, float gravity = 60.0f)
{
    const float life = 1.6f, k = 2.6f;
    if (tau <= 0.0f || tau >= life) return;
    float fade = 1.0f - tau / life;
    fade = fade * fade * (3.0f - 2.0f * fade);                    // smooth fade-out
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    if (tau < 0.3f) glow(cx, cy, radius * 1.1f, r, g, b, 0.55f * (1.0f - tau / 0.3f));
    glow(cx, cy, radius * 1.3f, r, g, b, 0.10f * fade);
    glLineWidth(2.6f);
    glBegin(GL_LINES);                                           // glowing trails
    for (int i = 0; i < n; i++) {
        float a = 2.0f * PI * i / n + 0.15f * hash(i);
        float v = radius * (0.82f + 0.18f * hash(i + 99));
        float t0 = fmaxf(0.0f, tau - 0.22f);
        float d1 = v * (1.0f - expf(-k * tau)), d0 = v * (1.0f - expf(-k * t0));
        float x1 = cx + cosf(a) * d1, y1 = cy + sinf(a) * d1 - gravity * tau * tau;
        float x0 = cx + cosf(a) * d0, y0 = cy + sinf(a) * d0 - gravity * t0 * t0;
        glColor4f(r, g, b, 0.0f);            glVertex2f(x0, y0);
        glColor4f(r, g, b, fminf(1.0f, 1.25f * fade)); glVertex2f(x1, y1);
    }
    glEnd();
    glPointSize(3.6f);
    glBegin(GL_POINTS);                                          // bright heads
    for (int i = 0; i < n; i++) {
        float a = 2.0f * PI * i / n + 0.15f * hash(i);
        float v = radius * (0.82f + 0.18f * hash(i + 99));
        float d1 = v * (1.0f - expf(-k * tau));
        glColor4f(1.0f, 0.96f, 0.85f, fade);
        glVertex2f(cx + cosf(a) * d1, cy + sinf(a) * d1 - gravity * tau * tau);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

} // namespace kit

#endif