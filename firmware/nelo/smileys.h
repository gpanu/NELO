/*
  NELO - smileys.h v2 (animations validated by Georges on the
  real TFT; do not degrade behavior)
  10 2D smileys + 10 3D smileys, CONTINUOUS-TIME animation.

  Principle (the opposite of v1):
  - No discrete frames, no steps: every position is a
    continuous function of t = (nowMs - startMs), computed in
    float and rounded at the last moment. Calling at 60 fps =
    60 different poses, all smooth.
  - Easing everywhere: easeOutBack on entry (pop with
    overshoot), easeInOutSine for round trips, damped spring
    exp(-kt)*sin(wt) for shakes, anticipation + squash &
    stretch on jumps.
  - Seamless loops: sines and fract() phases only, so it
    returns to the start point with no visible jump.
  - Deterministic particles: fixed seed (hash of the index),
    position = pure function of time, gravity included, no
    state to store, no allocation, seamless recycling.
  - Natural blinking, smooth Lissajous gaze trajectory,
    subtle breathing on every face.
  - Everything is parametric in viewport fractions: nothing
    is hard-coded for 160x128.
  - Red/blue as fixed accent only. No strobe, no light-bar
    imitation: pulses are slow (period >= 1.6 s) and small.

  Estimated cost per frame (160x128 viewport, ESP32-S3):
  - Gradient background: 18 fillRect bands (~20k pixels).
  - 2D face: line-by-line ellipse (~110 drawFastHLine,
    ~9k pixels, 1 sqrt per line, no sqrt per pixel).
  - 3D sphere: 2 px horizontal bands, 9 color segments per
    band (~470 fillRect, ~9k pixels) instead of concentric
    circles that would redraw the sphere 18 times.
  - Strokes/arcs: capsules stamped every w/2 px.
  - Particles: 8 to 28 primitives per smiley.
  Measured with a g++ stub (3 s simulation at 60 fps,
  20 smileys): 39k to 69k pixels requested per frame
  depending on the smiley (background rays are the most
  expensive, and part is off-screen, clipped by the driver
  before SPI). Drawing directly on the ST7735, expect ~30 to
  45 fps and slight flicker. Recommended for true smooth
  60 fps: draw into an off-screen GFXcanvas16 (160x128x2 =
  41 KB of RAM) then blit at once: 41 KB per frame over SPI,
  ~8 ms at 40 MHz, zero flicker.
  Math: a few hundred sinf/cosf/expf per frame, negligible
  on the ESP32-S3 FPU. No delay, no dynamic allocation, no
  mutable global state.

  The SMILEY2D_NAMES / SMILEY3D_NAMES strings are product
  labels kept exactly as chosen; do not translate them.
*/
#ifndef SMILEYS_H
#define SMILEYS_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <math.h>
#include <stdint.h>

static const int SMILEY_COUNT = 10;
static const char *const SMILEY2D_NAMES[10] = {
  "WOW", "CHOC", "MDR", "OUPS", "POKER",
  "BOSS", "POUCE", "SALUT", "FRETTE", "ALERTE"
};
static const char *const SMILEY3D_NAMES[10] = {
  "WOW", "CHOC", "MDR", "CHILL", "COEUR",
  "BOSS", "ETOURDI", "GO", "PARTY", "ALERTE"
};

struct SmileyState {
  uint32_t startMs = 0;
  bool     started = false;
  int16_t  lastIndex = -1;   // restarts on its own if the index changes
  uint8_t  lastKind = 255;   // 0 = 2D, 1 = 3D
};

static inline void smileyReset(SmileyState &st) {
  st.startMs = 0;
  st.started = false;
  st.lastIndex = -1;
  st.lastKind = 255;
}

// ============================================================
// Continuous math: easing, phases, springs
// ============================================================
static const float SMX_PI = 3.14159265f;
static const float SMX_TAU = 6.28318531f;

static inline float smxClamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
static inline float smxClamp01(float v) { return smxClamp(v, 0.0f, 1.0f); }
static inline float smxLerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float smxFract(float v) { return v - floorf(v); }
static inline int16_t smxI(float v) { return (int16_t)lroundf(v); }
static inline int16_t smxMax1(float v) { int16_t r = smxI(v); return r < 1 ? 1 : r; }

// Smooths a 0->1 transition (zero derivative at both ends).
static inline float smxSmooth(float t) {
  t = smxClamp01(t);
  return t * t * (3.0f - 2.0f * t);
}
static inline float smxEaseOutCubic(float t) {
  float u = 1.0f - smxClamp01(t);
  return 1.0f - u * u * u;
}
// Overshoots the target then comes back: the entry "pop".
static inline float smxEaseOutBack(float t) {
  t = smxClamp01(t);
  float u = t - 1.0f;
  return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}
static inline float smxEaseInOutSine(float t) {
  return 0.5f - 0.5f * cosf(SMX_PI * smxClamp01(t));
}
// Smooth 0->1->0 round trip over one period, seamless.
static inline float smxWave(float t, float period) {
  return 0.5f - 0.5f * cosf(SMX_TAU * smxFract(t / period));
}
// Smooth bump centered on "center", half-width "half" (phase 0..1).
static inline float smxBump(float phase, float center, float half) {
  float d = fabsf(phase - center);
  if (d > 0.5f) d = 1.0f - d;
  if (d >= half) return 0.0f;
  float u = 1.0f - d / half;
  return u * u * (3.0f - 2.0f * u);
}
// Damped spring: a shake that dies out smoothly.
static inline float smxSpring(float t, float decay, float freqHz) {
  return expf(-decay * t) * sinf(SMX_TAU * freqHz * t);
}
// Deterministic 0..1 hash: the particles' "fixed seed".
static inline float smxHash(int i, int salt) {
  uint32_t h = (uint32_t)i * 374761393u + (uint32_t)salt * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
// Natural blinking: open almost always, closes 0.24 s
// every ~3.4 s. Returns the openness 0.08..1.
static inline float smxBlink(float t, float offset) {
  float c = fmodf(t + offset, 3.4f);
  if (c < 0.0f) c += 3.4f;
  if (c > 0.24f) return 1.0f;
  float b = sinf(SMX_PI * c / 0.24f);
  return 1.0f - 0.92f * b * b;
}
// Double heartbeat, 1.15 s period.
static inline float smxHeartbeat(float t) {
  float p = smxFract(t / 1.15f);
  return smxBump(p, 0.10f, 0.09f) + 0.65f * smxBump(p, 0.32f, 0.08f);
}
// Entry scale: easeOutBack pop over 0.45 s, from 0.55 to 1.
static inline float smxEntrance(float t) {
  return smxLerp(0.55f, 1.0f, smxEaseOutBack(t / 0.45f));
}

// Full jump: anticipation (crouch), flight, squash on
// landing. Negative dy = upward, in fractions of R.
struct SmxJump { float dy, sx, sy; };
static inline SmxJump smxJump(float t, float period, float amp) {
  float p = smxFract(t / period);
  SmxJump j; j.dy = 0.0f; j.sx = 1.0f; j.sy = 1.0f;
  float crouch = smxBump(p, 0.10f, 0.10f) + smxBump(p, 0.90f, 0.10f);
  if (p > 0.20f && p < 0.84f) {
    float air = (p - 0.20f) / 0.64f;              // 0..1 while airborne
    float h = sinf(SMX_PI * air);
    j.dy = -amp * h;
    float vel = cosf(SMX_PI * air);                // +1 rising, -1 falling
    j.sy = 1.0f + 0.09f * fabsf(vel) * h;          // stretches in flight
    j.sx = 1.0f - 0.05f * fabsf(vel) * h;
  }
  j.sy -= 0.13f * crouch;                          // squashes on the ground
  j.sx += 0.09f * crouch;
  j.dy += 0.03f * crouch;
  return j;
}

// ============================================================
// RGB565 colors
// ============================================================
static inline uint16_t smxRgb(int r, int g, int b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static inline uint16_t smxLerpCol(uint16_t c1, uint16_t c2, float t) {
  t = smxClamp01(t);
  int r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
  int r2 = (c2 >> 11) & 0x1F, g2 = (c2 >> 5) & 0x3F, b2 = c2 & 0x1F;
  int r = (int)lroundf(smxLerp((float)r1, (float)r2, t));
  int g = (int)lroundf(smxLerp((float)g1, (float)g2, t));
  int b = (int)lroundf(smxLerp((float)b1, (float)b2, t));
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static const uint16_t SMX_BLACK  = 0x0000;
static const uint16_t SMX_WHITE  = 0xFFFF;
static const uint16_t SMX_INK    = 0x2104;  // warm near-black
static const uint16_t SMX_YEL    = 0xFEA0;  // face yellow
static const uint16_t SMX_YEL_HI = 0xFFF0;  // light yellow
static const uint16_t SMX_YEL_LO = 0xFBC0;  // shadow yellow
static const uint16_t SMX_RIM    = 0xD340;  // orange-brown outline
static const uint16_t SMX_BLUSH  = 0xFC8D;
static const uint16_t SMX_MOUTH  = 0x7800;  // mouth interior
static const uint16_t SMX_TONGUE = 0xF9B0;
static const uint16_t SMX_RED    = 0xE8C4;  // fixed accent only
static const uint16_t SMX_BLUE   = 0x2B9F;  // fixed accent only
static const uint16_t SMX_TEAL   = 0x0B8F;
static const uint16_t SMX_GOLD   = 0xFE60;
static const uint16_t SMX_AMBER  = 0xFD20;
static const uint16_t SMX_PINK   = 0xF9F0;

// ============================================================
// Viewport context: everything in fractions, nothing hard-coded
// ============================================================
struct SmxCtx {
  Adafruit_GFX &g;
  float vx, vy, vw, vh;
  float t;      // seconds since the smiley appeared
  float s;      // min(vw, vh): the face size unit
  SmxCtx(Adafruit_GFX &gfx, int16_t x, int16_t y, int16_t w, int16_t h, float tt)
      : g(gfx), vx(x), vy(y), vw(w), vh(h), t(tt) {
    s = vw < vh ? vw : vh;
  }
  float cx(float fx) const { return vx + vw * fx; }
  float cy(float fy) const { return vy + vh * fy; }
};

// Elapsed time, with auto-restart if the index changes.
static inline float smxBegin(SmileyState &st, int index, uint8_t kind,
                             uint32_t nowMs) {
  if (!st.started || st.lastIndex != (int16_t)index || st.lastKind != kind) {
    st.started = true;
    st.startMs = nowMs;
    st.lastIndex = (int16_t)index;
    st.lastKind = kind;
  }
  return (float)(nowMs - st.startMs) * 0.001f;
}

// ============================================================
// Smooth primitives (float in, rounded at the end)
// ============================================================
// Filled ellipse, line by line. 1 sqrt per line.
static inline void smxEllipse(Adafruit_GFX &g, float cx, float cy,
                              float rx, float ry, uint16_t col) {
  if (rx < 0.6f || ry < 0.6f) return;
  int y0 = (int)ceilf(-ry), y1 = (int)floorf(ry);
  for (int y = y0; y <= y1; y++) {
    float f = (float)y / ry;
    float hw = rx * sqrtf(smxClamp01(1.0f - f * f));
    if (hw < 0.5f) continue;
    g.drawFastHLine(smxI(cx - hw), smxI(cy) + y, smxMax1(2.0f * hw), col);
  }
}
// Horizontal ellipse slice (winter hat, headband, open mouth).
static inline void smxEllipseSlice(Adafruit_GFX &g, float cx, float cy,
                                   float rx, float ry,
                                   float yTop, float yBot, uint16_t col) {
  if (rx < 0.6f || ry < 0.6f) return;
  int y0 = (int)ceilf(smxClamp(yTop, -ry, ry));
  int y1 = (int)floorf(smxClamp(yBot, -ry, ry));
  for (int y = y0; y <= y1; y++) {
    float f = (float)y / ry;
    float hw = rx * sqrtf(smxClamp01(1.0f - f * f));
    if (hw < 0.5f) continue;
    g.drawFastHLine(smxI(cx - hw), smxI(cy) + y, smxMax1(2.0f * hw), col);
  }
}
// Capsule: thick stroke with round ends, stamped smoothly.
static inline void smxCapsule(Adafruit_GFX &g, float x0, float y0,
                              float x1, float y1, float w, uint16_t col) {
  float dx = x1 - x0, dy = y1 - y0;
  float len = sqrtf(dx * dx + dy * dy);
  float r = w * 0.5f;
  if (len < 0.5f) { g.fillCircle(smxI(x0), smxI(y0), smxMax1(r), col); return; }
  int steps = (int)(len / (r > 1.6f ? r * 0.8f : 1.3f)) + 1;
  if (steps > 48) steps = 48;
  for (int i = 0; i <= steps; i++) {
    float u = (float)i / (float)steps;
    g.fillCircle(smxI(smxLerp(x0, x1, u)), smxI(smxLerp(y0, y1, u)),
                 smxMax1(r), col);
  }
}
// Stamped ellipse arc: smiles, happy eyes, outlines.
static inline void smxArc(Adafruit_GFX &g, float cx, float cy,
                          float rx, float ry, float a0, float a1,
                          float w, uint16_t col) {
  float sweep = fabsf(a1 - a0);
  float rAvg = 0.5f * (rx + ry);
  int steps = (int)(sweep * rAvg / (w > 3.0f ? w * 0.55f : 1.7f)) + 2;
  if (steps < 4) steps = 4;
  if (steps > 64) steps = 64;
  for (int i = 0; i <= steps; i++) {
    float a = smxLerp(a0, a1, (float)i / (float)steps);
    g.fillCircle(smxI(cx + rx * cosf(a)), smxI(cy + ry * sinf(a)),
                 smxMax1(w * 0.5f), col);
  }
}
// 4-point star (sparkle), free rotation.
static inline void smxSparkle(Adafruit_GFX &g, float cx, float cy,
                              float r, float rot, uint16_t col) {
  if (r < 1.2f) { g.fillCircle(smxI(cx), smxI(cy), 1, col); return; }
  for (int i = 0; i < 4; i++) {
    float a = rot + i * (SMX_PI * 0.5f);
    float al = a - SMX_PI * 0.25f, ar = a + SMX_PI * 0.25f;
    float ri = r * 0.22f;
    g.fillTriangle(smxI(cx), smxI(cy),
                   smxI(cx + cosf(a) * r), smxI(cy + sinf(a) * r),
                   smxI(cx + cosf(al) * ri), smxI(cy + sinf(al) * ri), col);
    g.fillTriangle(smxI(cx), smxI(cy),
                   smxI(cx + cosf(a) * r), smxI(cy + sinf(a) * r),
                   smxI(cx + cosf(ar) * ri), smxI(cy + sinf(ar) * ri), col);
  }
}
// 5-point star.
static inline void smxStar5(Adafruit_GFX &g, float cx, float cy,
                            float r, float rot, uint16_t col) {
  for (int i = 0; i < 5; i++) {
    float a = rot + i * (SMX_TAU / 5.0f);
    float al = a - SMX_PI / 5.0f, ar = a + SMX_PI / 5.0f;
    float ri = r * 0.45f;
    g.fillTriangle(smxI(cx), smxI(cy),
                   smxI(cx + cosf(a) * r), smxI(cy + sinf(a) * r),
                   smxI(cx + cosf(al) * ri), smxI(cy + sinf(al) * ri), col);
    g.fillTriangle(smxI(cx), smxI(cy),
                   smxI(cx + cosf(a) * r), smxI(cy + sinf(a) * r),
                   smxI(cx + cosf(ar) * ri), smxI(cy + sinf(ar) * ri), col);
  }
}
// Heart: two lobes + point, free scale.
static inline void smxHeart(Adafruit_GFX &g, float cx, float cy,
                            float r, uint16_t col) {
  if (r < 1.5f) { g.fillCircle(smxI(cx), smxI(cy), 1, col); return; }
  g.fillCircle(smxI(cx - r * 0.46f), smxI(cy - r * 0.24f), smxMax1(r * 0.55f), col);
  g.fillCircle(smxI(cx + r * 0.46f), smxI(cy - r * 0.24f), smxMax1(r * 0.55f), col);
  g.fillTriangle(smxI(cx - r * 0.98f), smxI(cy - r * 0.05f),
                 smxI(cx + r * 0.98f), smxI(cy - r * 0.05f),
                 smxI(cx), smxI(cy + r * 1.05f), col);
}
// Drop (tear, sweat) oriented by angle a.
static inline void smxDrop(Adafruit_GFX &g, float cx, float cy,
                           float r, float a, uint16_t col) {
  g.fillCircle(smxI(cx), smxI(cy), smxMax1(r), col);
  float px = cosf(a + SMX_PI * 0.5f), py = sinf(a + SMX_PI * 0.5f);
  g.fillTriangle(smxI(cx + px * r * 0.8f), smxI(cy + py * r * 0.8f),
                 smxI(cx - px * r * 0.8f), smxI(cy - py * r * 0.8f),
                 smxI(cx - cosf(a) * r * 2.1f), smxI(cy - sinf(a) * r * 2.1f),
                 col);
}

// ============================================================
// Subtle animated backgrounds (never the star)
// ============================================================
// Vertical gradient in 18 bands: smooth, cheap.
static inline void smxBgGradient(const SmxCtx &c, uint16_t top, uint16_t bot) {
  const int bands = 18;
  for (int i = 0; i < bands; i++) {
    float y0 = c.vy + c.vh * (float)i / bands;
    float y1 = c.vy + c.vh * (float)(i + 1) / bands;
    c.g.fillRect(smxI(c.vx), smxI(y0), smxMax1(c.vw),
                 smxMax1(y1 - y0 + 1.0f),
                 smxLerpCol(top, bot, (float)i / (bands - 1)));
  }
}
// Slow rays behind the face, low contrast.
static inline void smxBgRays(const SmxCtx &c, float cx, float cy, float rIn,
                             float rot, uint16_t col, int count) {
  float diag = sqrtf(c.vw * c.vw + c.vh * c.vh) * 0.62f;
  float halfW = SMX_PI / (float)count * 0.55f;
  for (int i = 0; i < count; i++) {
    float a = rot + i * SMX_TAU / (float)count;
    float x0 = cx + cosf(a - halfW) * rIn,  y0 = cy + sinf(a - halfW) * rIn;
    float x1 = cx + cosf(a + halfW) * rIn,  y1 = cy + sinf(a + halfW) * rIn;
    float x2 = cx + cosf(a + halfW) * diag, y2 = cy + sinf(a + halfW) * diag;
    float x3 = cx + cosf(a - halfW) * diag, y3 = cy + sinf(a - halfW) * diag;
    c.g.fillTriangle(smxI(x0), smxI(y0), smxI(x1), smxI(y1),
                     smxI(x2), smxI(y2), col);
    c.g.fillTriangle(smxI(x0), smxI(y0), smxI(x2), smxI(y2),
                     smxI(x3), smxI(y3), col);
  }
}
// Dots drifting slowly upward, recycled.
static inline void smxBgDots(const SmxCtx &c, uint16_t col, int count,
                             float speed) {
  for (int i = 0; i < count; i++) {
    float fx = smxHash(i, 11);
    float fy = smxFract(smxHash(i, 12) - c.t * speed * (0.5f + smxHash(i, 13)));
    float sway = sinf(c.t * 0.7f + i * 1.7f) * c.s * 0.008f;
    float r = c.s * (0.006f + 0.010f * smxHash(i, 14));
    c.g.fillCircle(smxI(c.vx + fx * c.vw + sway), smxI(c.vy + fy * c.vh),
                   smxMax1(r), col);
  }
}
// Ground shadow reacting to bounce height (lift 0..1).
static inline void smxGroundShadow(const SmxCtx &c, float cx, float groundY,
                                   float baseRx, float lift, uint16_t col) {
  float rx = baseRx * (1.0f - 0.38f * lift);
  smxEllipse(c.g, cx, groundY, rx, rx * 0.16f, col);
}

// ============================================================
// Deterministic particles: position = f(t), gravity included
// ============================================================
// Sparkles bursting in a cycle around a center.
static inline void smxSparkles(const SmxCtx &c, float cx, float cy,
                               float range, int count, uint16_t col,
                               uint16_t bgCol, int salt) {
  for (int i = 0; i < count; i++) {
    float life = 1.15f + 0.7f * smxHash(i, salt + 1);
    float u = smxFract(c.t / life + smxHash(i, salt));
    float ang = smxHash(i, salt + 2) * SMX_TAU;
    float dist = range * (0.62f + 0.55f * smxHash(i, salt + 3)) *
                 (0.35f + 0.65f * smxEaseOutCubic(u));
    float x = cx + cosf(ang) * dist * 1.25f;
    float y = cy + sinf(ang) * dist * 0.85f + u * u * c.s * 0.05f;
    float fade = sinf(SMX_PI * u);               // born and dies smoothly
    float r = c.s * 0.045f * fade * (0.6f + 0.7f * smxHash(i, salt + 4));
    smxSparkle(c.g, x, y, r, c.t * (1.5f + smxHash(i, salt + 5)) + i,
               smxLerpCol(bgCol, col, 0.25f + 0.75f * fade));
  }
}
// Tears of laughter: projectiles from both eyes, real gravity.
static inline void smxTears(const SmxCtx &c, float exL, float exR, float ey,
                            float R, uint16_t col) {
  for (int side = 0; side < 2; side++) {
    float ex = side == 0 ? exL : exR;
    float dir = side == 0 ? -1.0f : 1.0f;
    for (int i = 0; i < 5; i++) {
      float life = 0.85f;
      float u = smxFract(c.t / life + i * 0.2f + side * 0.37f);
      float tt = u * life;
      float vx = dir * R * (1.15f + 0.5f * smxHash(i, 21 + side));
      float vy = -R * (1.5f + 0.6f * smxHash(i, 23 + side));
      float x = ex + vx * tt;
      float y = ey + vy * tt + 2.6f * R * tt * tt;   // gravity
      float r = R * 0.075f * sinf(SMX_PI * smxClamp01(u * 1.15f));
      if (r > 0.8f)
        smxDrop(c.g, x, y, r, atan2f(vy + 5.2f * R * tt, vx), col);
    }
  }
}
// Sweat drops ejecting sideways.
static inline void smxSweat(const SmxCtx &c, float cx, float cy, float R,
                            uint16_t col, float intensity) {
  for (int i = 0; i < 6; i++) {
    float life = 0.9f + 0.4f * smxHash(i, 31);
    float u = smxFract(c.t / life + smxHash(i, 32));
    float side = (i & 1) ? 1.0f : -1.0f;
    float tt = u * life;
    float x = cx + side * (R * 0.92f + R * 0.85f * tt);
    float y = cy - R * 0.45f - R * 0.9f * tt + 2.2f * R * tt * tt;
    float r = R * 0.07f * intensity * sinf(SMX_PI * u);
    if (r > 0.8f) smxDrop(c.g, x, y, r, side > 0 ? -0.6f : SMX_PI + 0.6f, col);
  }
}
// Confetti falling while spinning (width = |cos| of spin).
static inline void smxConfetti(const SmxCtx &c, int count, float fallSpeed) {
  static const uint16_t cols[6] = {0xF81F, 0x07FF, 0xFFE0,
                                   0x07E0, 0xFD20, 0xF9F0};
  for (int i = 0; i < count; i++) {
    float sp = fallSpeed * (0.7f + 0.6f * smxHash(i, 41));
    float fy = smxFract(smxHash(i, 42) + c.t * sp);
    float fx = smxHash(i, 43) +
               0.03f * sinf(c.t * (1.2f + smxHash(i, 44)) + i * 2.3f);
    float sz = c.s * (0.030f + 0.028f * smxHash(i, 45));
    float spin = fabsf(cosf(c.t * (2.5f + 3.0f * smxHash(i, 46)) + i * 1.9f));
    float w = sz * (0.15f + 0.85f * spin);
    float fade = smxSmooth(fy / 0.06f) * smxSmooth((1.0f - fy) / 0.08f);
    if (fade < 0.05f) continue;
    c.g.fillRect(smxI(c.vx + fx * c.vw - w * 0.5f),
                 smxI(c.vy + fy * c.vh - sz * 0.5f),
                 smxMax1(w), smxMax1(sz * 0.62f), cols[i % 6]);
  }
}
// Snowflakes falling while swaying.
static inline void smxSnow(const SmxCtx &c, int count) {
  for (int i = 0; i < count; i++) {
    float sp = 0.055f + 0.05f * smxHash(i, 51);
    float fy = smxFract(smxHash(i, 52) + c.t * sp);
    float fx = smxHash(i, 53) +
               0.025f * sinf(c.t * (0.9f + smxHash(i, 54)) + i * 2.7f);
    float r = c.s * (0.008f + 0.014f * smxHash(i, 55));
    float x = c.vx + fx * c.vw, y = c.vy + fy * c.vh;
    if (r > c.s * 0.016f) {   // big flake: thin cross
      float a = c.t * 0.6f + i;
      for (int k = 0; k < 3; k++) {
        float aa = a + k * SMX_PI / 3.0f;
        c.g.drawLine(smxI(x - cosf(aa) * r * 1.7f), smxI(y - sinf(aa) * r * 1.7f),
                     smxI(x + cosf(aa) * r * 1.7f), smxI(y + sinf(aa) * r * 1.7f),
                     SMX_WHITE);
      }
    } else {
      c.g.fillCircle(smxI(x), smxI(y), smxMax1(r), SMX_WHITE);
    }
  }
}
// Hearts rising while swaying, born and dying smoothly.
static inline void smxFloatingHearts(const SmxCtx &c, float cx, float cy,
                                     float R, int count) {
  for (int i = 0; i < count; i++) {
    float life = 2.2f + 1.2f * smxHash(i, 61);
    float u = smxFract(c.t / life + smxHash(i, 62));
    float side = smxHash(i, 63) * 2.0f - 1.0f;
    float x = cx + side * R * 1.25f +
              sinf(c.t * 1.8f + i * 2.1f) * R * 0.10f;
    float y = cy + R * 0.55f - u * R * 2.1f;
    float fade = sinf(SMX_PI * u);
    float r = R * 0.16f * fade * (0.7f + 0.6f * smxHash(i, 64));
    if (r > 1.0f)
      smxHeart(c.g, x, y, r, smxLerpCol(SMX_PINK, SMX_RED, smxHash(i, 65)));
  }
}
// Horizontal speed lines (GO), scrolling left.
static inline void smxSpeedLines(const SmxCtx &c, uint16_t col, int count) {
  for (int i = 0; i < count; i++) {
    float sp = 0.55f + 0.5f * smxHash(i, 71);
    float fx = 1.15f - smxFract(smxHash(i, 72) + c.t * sp) * 1.3f;
    float fy = 0.08f + 0.84f * smxHash(i, 73);
    float len = c.vw * (0.10f + 0.16f * smxHash(i, 74));
    float x = c.vx + fx * c.vw, y = c.vy + fy * c.vh;
    smxCapsule(c.g, x, y, x + len, y, c.s * 0.018f, col);
  }
}
// Floating music notes (CHILL).
static inline void smxMusicNotes(const SmxCtx &c, float cx, float cy,
                                 float R, uint16_t col) {
  for (int i = 0; i < 4; i++) {
    float life = 2.6f + smxHash(i, 81);
    float u = smxFract(c.t / life + smxHash(i, 82));
    float side = (i & 1) ? 1.0f : -1.0f;
    float x = cx + side * R * (1.05f + 0.25f * smxHash(i, 83)) +
              sinf(c.t * 1.4f + i * 1.8f) * R * 0.08f;
    float y = cy + R * 0.3f - u * R * 1.7f;
    float fade = sinf(SMX_PI * u);
    float r = R * 0.11f * fade;
    if (r < 1.2f) continue;
    smxEllipse(c.g, x, y, r, r * 0.78f, col);
    smxCapsule(c.g, x + r * 0.85f, y, x + r * 0.85f, y - r * 2.6f,
               r * 0.34f, col);
    c.g.fillTriangle(smxI(x + r * 0.85f), smxI(y - r * 2.6f),
                     smxI(x + r * 2.1f), smxI(y - r * 2.1f),
                     smxI(x + r * 0.85f), smxI(y - r * 1.5f), col);
  }
}

// ============================================================
// Face: 2D base, 3D sphere, eyes, brows, mouths
// ============================================================
// Parameters of a face at a given instant. Each smiley
// choreographs these values as continuous functions of time.
enum SmxEye { SMX_EYE_NORMAL, SMX_EYE_WIDE, SMX_EYE_HAPPY,
              SMX_EYE_HEART, SMX_EYE_SPIRAL, SMX_EYE_STAR };
enum SmxMouth { SMX_M_SMILE, SMX_M_GRIN, SMX_M_O, SMX_M_FLAT,
                SMX_M_WAVY, SMX_M_GRIMACE, SMX_M_ASYM, SMX_M_SMALL };

struct SmxFace {
  float cx, cy, rx, ry;        // center and radii (squash included)
  float tilt = 0.0f;           // -1..1, shifts features vertically
  float gazeX = 0.0f, gazeY = 0.0f;
  float blink = 1.0f;          // openness of both eyes
  float winkR = 0.0f;          // 0..1 right-eye closure (wink)
  float browLift = 0.0f;       // -1 frowned .. 1 raised
  float browAngle = 0.0f;      // + = inner side low (determined/mild anger)
  float mouthOpen = 0.5f;      // 0..1
  float blush = 0.5f;          // 0..1
  float pupilScale = 1.0f;
  float eyeScale = 1.0f;
  SmxEye eye = SMX_EYE_NORMAL;
  SmxMouth mouth = SMX_M_SMILE;
  uint16_t base = SMX_YEL;
  uint16_t baseHi = SMX_YEL_HI;
  uint16_t baseLo = SMX_YEL_LO;
  uint16_t rim = SMX_RIM;
};

// 2D base: outline, smooth sliced gradient, highlight, cheeks.
static inline void smxFaceBase2D(const SmxCtx &c, const SmxFace &f) {
  float rimW = f.rx * 0.055f + 1.2f;
  smxArc(c.g, f.cx, f.cy, f.rx + rimW * 0.45f, f.ry + rimW * 0.45f,
         0.0f, SMX_TAU, rimW * 2.1f, f.rim);
  // Vertical gradient in 9 interpolated slices (not per pixel).
  const int slices = 14;
  for (int i = 0; i < slices; i++) {
    float yTop = -f.ry + 2.0f * f.ry * i / slices;
    float yBot = -f.ry + 2.0f * f.ry * (i + 1) / slices;
    float u = (float)i / (slices - 1);
    uint16_t col = u < 0.5f ? smxLerpCol(f.baseHi, f.base, u * 2.0f)
                            : smxLerpCol(f.base, f.baseLo, (u - 0.5f) * 2.0f);
    smxEllipseSlice(c.g, f.cx, f.cy, f.rx, f.ry, yTop, yBot + 1.0f, col);
  }
  // Soft highlight top-left.
  smxEllipse(c.g, f.cx - f.rx * 0.38f, f.cy - f.ry * 0.52f,
             f.rx * 0.30f, f.ry * 0.17f,
             smxLerpCol(f.baseHi, SMX_WHITE, 0.28f));
  // Cheeks.
  if (f.blush > 0.03f) {
    uint16_t bc = smxLerpCol(f.base, SMX_BLUSH, 0.16f + 0.42f * f.blush);
    smxEllipse(c.g, f.cx - f.rx * 0.58f, f.cy + f.ry * 0.30f,
               f.rx * 0.20f, f.ry * 0.11f, bc);
    smxEllipse(c.g, f.cx + f.rx * 0.58f, f.cy + f.ry * 0.30f,
               f.rx * 0.20f, f.ry * 0.11f, bc);
  }
}

// 3D sphere: 2 px horizontal bands, 9 color segments per
// band from the approximate normal (light top-left).
// Specular highlight sliding with the movement
// (specShift), rim light bottom-right.
static inline void smxSphere(const SmxCtx &c, const SmxFace &f,
                             float specShift) {
  static const float seg[10] = {-1.0f, -0.78f, -0.56f, -0.34f, -0.12f,
                                0.12f, 0.36f, 0.60f, 0.82f, 1.0f};
  float rimW = f.rx * 0.045f + 1.0f;
  smxArc(c.g, f.cx, f.cy, f.rx + rimW * 0.45f, f.ry + rimW * 0.45f,
         0.0f, SMX_TAU, rimW * 2.1f, smxLerpCol(f.rim, SMX_BLACK, 0.25f));
  float step = f.ry > 70.0f ? 3.0f : 2.0f;
  for (float y = -f.ry; y < f.ry; y += step) {
    float ny = (y + step * 0.5f) / f.ry;
    float hw = f.rx * sqrtf(smxClamp01(1.0f - ny * ny));
    if (hw < 1.0f) continue;
    for (int k = 0; k < 9; k++) {
      float nx = (seg[k] + seg[k + 1]) * 0.5f;
      // Approximate diffuse lighting, light direction (-0.45, -0.65).
      float light = 0.62f - nx * 0.34f - ny * 0.42f;
      light = smxClamp01(light);
      uint16_t col = light < 0.5f
          ? smxLerpCol(f.baseLo, f.base, light * 2.0f)
          : smxLerpCol(f.base, f.baseHi, (light - 0.5f) * 2.0f);
      float x0 = f.cx + seg[k] * hw, x1 = f.cx + seg[k + 1] * hw;
      c.g.fillRect(smxI(x0), smxI(f.cy + y), smxMax1(x1 - x0 + 1.0f),
                   smxMax1(step + 0.6f), col);
    }
  }
  // Rim light bottom-right.
  smxArc(c.g, f.cx, f.cy, f.rx * 0.94f, f.ry * 0.94f,
         0.25f, 1.25f, f.rx * 0.07f, smxLerpCol(f.baseHi, SMX_WHITE, 0.35f));
  // Specular highlight: soft halo + bright point, moves with specShift.
  float sx = f.cx - f.rx * (0.40f - 0.10f * specShift);
  float sy = f.cy - f.ry * (0.50f - 0.06f * specShift);
  smxEllipse(c.g, sx, sy, f.rx * 0.26f, f.ry * 0.15f,
             smxLerpCol(f.baseHi, SMX_WHITE, 0.55f));
  smxEllipse(c.g, sx - f.rx * 0.05f, sy - f.ry * 0.03f,
             f.rx * 0.11f, f.ry * 0.06f, SMX_WHITE);
  if (f.blush > 0.03f) {
    uint16_t bc = smxLerpCol(f.base, SMX_BLUSH, 0.14f + 0.42f * f.blush);
    smxEllipse(c.g, f.cx - f.rx * 0.58f, f.cy + f.ry * 0.30f,
               f.rx * 0.19f, f.ry * 0.10f, bc);
    smxEllipse(c.g, f.cx + f.rx * 0.58f, f.cy + f.ry * 0.30f,
               f.rx * 0.19f, f.ry * 0.10f, bc);
  }
}

// One eye per style. open01 = openness (blink/wink).
static inline void smxOneEye(const SmxCtx &c, const SmxFace &f,
                             float ex, float ey, float open01, int side) {
  float erx = f.rx * 0.165f * f.eyeScale;
  float ery = f.ry * 0.205f * f.eyeScale;
  float w = f.rx * 0.075f + 1.0f;
  switch (f.eye) {
    case SMX_EYE_HAPPY: {  // ^ ^ arc tightening with laughter
      float lift = 0.75f + 0.45f * (1.0f - open01);
      smxArc(c.g, ex, ey + ery * 0.35f, erx, ery * lift,
             SMX_PI * 1.08f, SMX_PI * 1.92f, w, SMX_INK);
      break;
    }
    case SMX_EYE_HEART: {
      float pulse = 1.0f + 0.28f * smxHeartbeat(c.t);
      smxHeart(c.g, ex, ey, erx * 1.25f * pulse, SMX_RED);
      c.g.fillCircle(smxI(ex - erx * 0.35f), smxI(ey - ery * 0.42f),
                     smxMax1(erx * 0.20f), SMX_WHITE);
      break;
    }
    case SMX_EYE_SPIRAL: {  // rotating Archimedean spiral
      float dir = side == 0 ? 1.0f : -1.0f;
      float rot = dir * c.t * 5.2f + side * 1.3f;
      float prevX = ex, prevY = ey;
      for (int i = 1; i <= 26; i++) {
        float u = (float)i / 26.0f;
        float a = rot + u * SMX_TAU * 1.55f;
        float r = erx * 1.05f * u;
        float x = ex + cosf(a) * r, y = ey + sinf(a) * r * 1.1f;
        smxCapsule(c.g, prevX, prevY, x, y, w * 0.52f, SMX_INK);
        prevX = x; prevY = y;
      }
      break;
    }
    case SMX_EYE_STAR: {
      float pulse = 1.0f + 0.16f * sinf(c.t * 4.2f + side * 2.0f);
      smxStar5(c.g, ex, ey, erx * 1.45f * pulse,
               -SMX_PI * 0.5f + 0.18f * sinf(c.t * 2.1f + side),
               smxRgb(255, 170, 0));
      break;
    }
    default: {  // NORMAL or WIDE: white, iris, pupil, highlight
      float wide = f.eye == SMX_EYE_WIDE ? 1.28f : 1.0f;
      float o = smxClamp(open01, 0.06f, 1.0f);
      smxEllipse(c.g, ex, ey, erx * wide + 1.2f, ery * wide * o + 1.2f, SMX_INK);
      smxEllipse(c.g, ex, ey, erx * wide, ery * wide * o, SMX_WHITE);
      if (o > 0.22f) {
        float pr = erx * 0.52f * f.pupilScale *
                   (f.eye == SMX_EYE_WIDE ? 0.62f : 1.0f);
        float px = ex + f.gazeX * erx * 0.42f;
        float py = ey + f.gazeY * ery * 0.38f * o;
        c.g.fillCircle(smxI(px), smxI(py), smxMax1(pr),
                       smxRgb(70, 45, 20));
        c.g.fillCircle(smxI(px), smxI(py), smxMax1(pr * 0.62f), SMX_INK);
        c.g.fillCircle(smxI(px - pr * 0.34f), smxI(py - pr * 0.36f),
                       smxMax1(pr * 0.30f), SMX_WHITE);
        c.g.fillCircle(smxI(px + pr * 0.28f), smxI(py + pr * 0.32f),
                       smxMax1(pr * 0.13f), smxRgb(200, 200, 210));
      } else {  // almost closed: eyelid line
        smxArc(c.g, ex, ey - ery * 0.1f, erx * wide, ery * 0.35f,
               SMX_PI * 0.12f, SMX_PI * 0.88f, w * 0.8f, SMX_INK);
      }
      break;
    }
  }
}

static inline void smxEyes(const SmxCtx &c, const SmxFace &f) {
  float ex = f.rx * 0.37f;
  float ey = f.cy - f.ry * 0.14f;
  float tiltY = f.tilt * f.ry * 0.10f;
  smxOneEye(c, f, f.cx - ex, ey - tiltY, f.blink, 0);
  float openR = f.blink * (1.0f - 0.94f * f.winkR);
  smxOneEye(c, f, f.cx + ex, ey + tiltY, openR, 1);
}

// Brows: raised, frowned, asymmetric per parameters.
static inline void smxBrows(const SmxCtx &c, const SmxFace &f) {
  float ex = f.rx * 0.37f;
  float by = f.cy - f.ry * (0.44f + 0.10f * f.browLift);
  float half = f.rx * 0.185f;
  float w = f.rx * 0.062f + 0.8f;
  float inner = f.browAngle * f.ry * 0.13f;   // + inner side goes down
  float outer = -f.browAngle * f.ry * 0.05f - f.browLift * f.ry * 0.04f;
  float tiltY = f.tilt * f.ry * 0.10f;
  float arch = f.ry * (0.035f + 0.05f * smxClamp01(f.browLift));
  // Left: outer -> arched middle -> inner
  smxCapsule(c.g, f.cx - ex - half, by + outer - tiltY,
             f.cx - ex, by - arch - tiltY, w, SMX_INK);
  smxCapsule(c.g, f.cx - ex, by - arch - tiltY,
             f.cx - ex + half, by + inner - tiltY, w, SMX_INK);
  // Right (rises a little during the wink)
  float winkLift = f.winkR * f.ry * 0.05f;
  smxCapsule(c.g, f.cx + ex - half, by + inner + tiltY - winkLift,
             f.cx + ex, by - arch + tiltY - winkLift, w, SMX_INK);
  smxCapsule(c.g, f.cx + ex, by - arch + tiltY - winkLift,
             f.cx + ex + half, by + outer + tiltY - winkLift, w, SMX_INK);
}

// Mouths. my = center, mw = reference half-width.
static inline void smxMouthDraw(const SmxCtx &c, const SmxFace &f) {
  float my = f.cy + f.ry * 0.40f;
  float mw = f.rx * 0.40f;
  float w = f.rx * 0.085f + 1.0f;
  float o = smxClamp01(f.mouthOpen);
  switch (f.mouth) {
    case SMX_M_SMILE:
      smxArc(c.g, f.cx, my - f.ry * 0.16f, mw, f.ry * (0.20f + 0.14f * o),
             SMX_PI * 0.14f, SMX_PI * 0.86f, w, SMX_INK);
      break;
    case SMX_M_SMALL:
      smxArc(c.g, f.cx, my - f.ry * 0.10f, mw * 0.55f, f.ry * 0.16f,
             SMX_PI * 0.16f, SMX_PI * 0.84f, w, SMX_INK);
      break;
    case SMX_M_ASYM:  // boss smile, right corner raised
      smxArc(c.g, f.cx + mw * 0.12f, my - f.ry * 0.20f, mw * 0.92f,
             f.ry * 0.26f, SMX_PI * 0.10f, SMX_PI * 0.78f, w, SMX_INK);
      smxCapsule(c.g, f.cx + mw * 0.98f, my - f.ry * 0.02f,
                 f.cx + mw * 1.10f, my - f.ry * 0.12f, w * 0.8f, SMX_INK);
      break;
    case SMX_M_FLAT: {
      float dip = f.ry * 0.012f * sinf(c.t * 0.9f);  // almost nothing: poker
      smxCapsule(c.g, f.cx - mw * 0.72f, my + dip,
                 f.cx + mw * 0.72f, my - dip, w * 0.9f, SMX_INK);
      break;
    }
    case SMX_M_O: {
      float orx = mw * (0.34f + 0.30f * o);
      float ory = f.ry * (0.10f + 0.24f * o);
      smxEllipse(c.g, f.cx, my, orx + 1.4f, ory + 1.4f, SMX_INK);
      smxEllipse(c.g, f.cx, my, orx, ory, SMX_MOUTH);
      smxEllipse(c.g, f.cx, my + ory * 0.48f, orx * 0.62f, ory * 0.42f,
                 SMX_TONGUE);
      break;
    }
    case SMX_M_GRIN: {  // big open laugh, teeth + tongue
      float gw = mw * (0.85f + 0.35f * o);
      float gh = f.ry * (0.16f + 0.34f * o);
      float top = my - gh * 0.42f;
      smxEllipseSlice(c.g, f.cx, top, gw + 1.6f, gh + 1.6f, 0.0f, gh, SMX_INK);
      smxEllipseSlice(c.g, f.cx, top, gw, gh, 0.0f, gh, SMX_MOUTH);
      // Upper teeth
      smxEllipseSlice(c.g, f.cx, top, gw * 0.94f, gh, 0.0f, gh * 0.27f,
                      SMX_WHITE);
      smxCapsule(c.g, f.cx - gw * 0.92f, top + gh * 0.27f,
                 f.cx + gw * 0.92f, top + gh * 0.27f, 1.6f,
                 smxRgb(210, 210, 210));
      // Tongue bouncing to the laugh rhythm
      float tongueBounce = 1.0f + 0.10f * sinf(c.t * 9.0f);
      smxEllipse(c.g, f.cx, top + gh * 0.82f, gw * 0.52f,
                 gh * 0.30f * tongueBounce, SMX_TONGUE);
      break;
    }
    case SMX_M_WAVY: {  // wavy mouth (dizzy, shock)
      float prevX = f.cx - mw * 0.8f, prevY = my;
      for (int i = 1; i <= 20; i++) {
        float u = (float)i / 20.0f;
        float x = f.cx - mw * 0.8f + u * mw * 1.6f;
        float y = my + sinf(u * SMX_TAU * 1.6f + c.t * 6.0f) * f.ry * 0.045f;
        smxCapsule(c.g, prevX, prevY, x, y, w * 0.85f, SMX_INK);
        prevX = x; prevY = y;
      }
      break;
    }
    case SMX_M_GRIMACE: {  // clenched teeth (cold, GO)
      float gw = mw * 0.95f, gh = f.ry * (0.13f + 0.07f * o);
      float jitter = f.ry * 0.012f * sinf(c.t * 38.0f);  // chattering
      c.g.fillRoundRect(smxI(f.cx - gw), smxI(my - gh + jitter),
                        smxMax1(gw * 2.0f), smxMax1(gh * 2.0f),
                        smxMax1(gh * 0.7f), SMX_INK);
      c.g.fillRoundRect(smxI(f.cx - gw + 1.6f), smxI(my - gh + 1.6f + jitter),
                        smxMax1(gw * 2.0f - 3.2f), smxMax1(gh * 2.0f - 3.2f),
                        smxMax1(gh * 0.55f), SMX_WHITE);
      for (int i = -2; i <= 2; i++) {
        float x = f.cx + i * gw * 0.36f;
        c.g.drawLine(smxI(x), smxI(my - gh + 2.0f + jitter),
                     smxI(x), smxI(my + gh - 2.0f + jitter),
                     smxRgb(190, 190, 190));
      }
      c.g.drawLine(smxI(f.cx - gw + 2.0f), smxI(my + jitter),
                   smxI(f.cx + gw - 2.0f), smxI(my + jitter),
                   smxRgb(190, 190, 190));
      break;
    }
  }
}

// Full 2D or 3D face depending on the flag.
static inline void smxDrawFace(const SmxCtx &c, const SmxFace &f,
                               bool is3D, float specShift) {
  if (is3D) smxSphere(c, f, specShift);
  else smxFaceBase2D(c, f);
  smxBrows(c, f);
  smxEyes(c, f);
  smxMouthDraw(c, f);
}

// Prepares a centered face with pop entry + breathing.
// fx, fy = center in viewport fractions, rFrac = radius / s.
static inline SmxFace smxMakeFace(const SmxCtx &c, float fx, float fy,
                                  float rFrac) {
  SmxFace f;
  float pop = smxEntrance(c.t);
  float breathe = 1.0f + 0.012f * sinf(c.t * 1.9f);
  float R = c.s * rFrac * pop * breathe;
  f.cx = c.cx(fx);
  f.cy = c.cy(fy);
  f.rx = R;
  f.ry = R * 0.96f;
  f.blink = smxBlink(c.t, 2.55f);   // first blink around 0.85 s
  // Smooth Lissajous gaze, never jerky.
  f.gazeX = 0.55f * sinf(c.t * 0.83f) + 0.25f * sinf(c.t * 0.31f + 1.7f);
  f.gazeY = 0.45f * sinf(c.t * 1.13f + 0.6f);
  return f;
}

// ============================================================
// Hands and accessories
// ============================================================
// Thumbs-up hand: fist + thumb, dark outline, nail.
static inline void smxHandThumb(const SmxCtx &c, float cx, float cy,
                                float R, float pump) {
  uint16_t skin = SMX_YEL, skinLo = SMX_YEL_LO;
  float squash = 1.0f - 0.06f * pump;
  // Fist (right part)
  smxEllipse(c.g, cx + R * 0.22f, cy + R * 0.22f, R * 0.62f,
             R * 0.66f * squash, SMX_RIM);
  smxEllipse(c.g, cx + R * 0.22f, cy + R * 0.22f, R * 0.54f,
             R * 0.58f * squash, skin);
  // Folded fingers stacked on the front of the fist
  for (int i = 0; i < 4; i++) {
    float fy = cy - R * 0.18f + i * R * 0.27f;
    smxCapsule(c.g, cx + R * 0.05f, fy, cx + R * 0.62f, fy,
               R * 0.24f, SMX_RIM);
    smxCapsule(c.g, cx + R * 0.05f, fy, cx + R * 0.62f, fy,
               R * 0.175f, skin);
    smxCapsule(c.g, cx + R * 0.10f, fy + R * 0.13f, cx + R * 0.58f,
               fy + R * 0.13f, R * 0.04f, skinLo);
  }
  // Thick thumb rising out of the fist, slightly tilted
  smxCapsule(c.g, cx - R * 0.28f, cy + R * 0.30f,
             cx - R * 0.42f, cy - R * (0.92f * squash), R * 0.56f, SMX_RIM);
  smxCapsule(c.g, cx - R * 0.28f, cy + R * 0.30f,
             cx - R * 0.42f, cy - R * (0.92f * squash), R * 0.45f, skin);
  // Thumb nail + highlight
  smxEllipse(c.g, cx - R * 0.43f, cy - R * 0.84f * squash,
             R * 0.14f, R * 0.18f, smxLerpCol(skin, SMX_WHITE, 0.55f));
  smxCapsule(c.g, cx - R * 0.52f, cy - R * 0.55f, cx - R * 0.44f,
             cy - R * 0.10f, R * 0.10f, smxLerpCol(skin, SMX_WHITE, 0.35f));
}
// Waving hand: palm + 5 fingers, smooth rotation (angle rad).
static inline void smxHandWave(const SmxCtx &c, float cx, float cy,
                               float R, float angle) {
  uint16_t skin = SMX_YEL;
  float ca = cosf(angle), sa = sinf(angle);
  // Fingers first (behind the palm)
  static const float spread[4] = {-0.42f, -0.15f, 0.13f, 0.40f};
  static const float flen[4] = {0.70f, 0.86f, 0.82f, 0.64f};
  for (int i = 0; i < 4; i++) {
    float bx = cx + (spread[i] * ca) * R;
    float by = cy + (spread[i] * sa) * R - R * 0.30f;
    float a = -SMX_PI * 0.5f + angle + spread[i] * 0.75f;
    float tx = bx + cosf(a) * R * flen[i];
    float ty = by + sinf(a) * R * flen[i];
    smxCapsule(c.g, bx, by, tx, ty, R * 0.34f, SMX_RIM);
    smxCapsule(c.g, bx, by, tx, ty, R * 0.26f, skin);
  }
  // Thumb on the side
  float ta = angle + SMX_PI * 0.78f;
  smxCapsule(c.g, cx - R * 0.45f, cy + R * 0.05f,
             cx - R * 0.45f + cosf(ta) * R * 0.62f,
             cy + R * 0.05f + sinf(ta) * R * 0.62f, R * 0.32f, SMX_RIM);
  smxCapsule(c.g, cx - R * 0.45f, cy + R * 0.05f,
             cx - R * 0.45f + cosf(ta) * R * 0.62f,
             cy + R * 0.05f + sinf(ta) * R * 0.62f, R * 0.24f, skin);
  // Palm
  smxEllipse(c.g, cx, cy + R * 0.14f, R * 0.66f, R * 0.72f, SMX_RIM);
  smxEllipse(c.g, cx, cy + R * 0.14f, R * 0.58f, R * 0.64f, skin);
  smxEllipse(c.g, cx - R * 0.18f, cy - R * 0.08f, R * 0.18f, R * 0.24f,
             smxLerpCol(skin, SMX_WHITE, 0.4f));
  // Discreet palm line
  smxArc(c.g, cx - R * 0.05f, cy + R * 0.28f, R * 0.30f, R * 0.26f,
         SMX_PI * 1.15f, SMX_PI * 1.70f, R * 0.04f, SMX_YEL_LO);
}
// Facepalm hand covering half the face (slide = 0..1).
static inline void smxHandFacepalm(const SmxCtx &c, const SmxFace &f,
                                   float slide) {
  float R = f.rx;
  float hx = f.cx + R * smxLerp(1.55f, 0.44f, slide);
  float hy = f.cy + R * smxLerp(1.25f, 0.16f, slide);
  uint16_t skin = SMX_YEL;
  // Fingers pointing up, slightly fanned
  for (int i = 0; i < 4; i++) {
    float bx = hx - R * 0.42f + i * R * 0.27f;
    float lean = -0.16f + i * 0.10f;
    float tx = bx + lean * R;
    float ty = hy - R * (0.84f - fabsf(i - 1.5f) * 0.09f);
    smxCapsule(c.g, bx, hy - R * 0.25f, tx, ty, R * 0.30f, SMX_RIM);
    smxCapsule(c.g, bx, hy - R * 0.25f, tx, ty, R * 0.225f, skin);
  }
  // Palm
  smxEllipse(c.g, hx, hy + R * 0.22f, R * 0.60f, R * 0.66f, SMX_RIM);
  smxEllipse(c.g, hx, hy + R * 0.22f, R * 0.52f, R * 0.58f, skin);
  smxEllipse(c.g, hx - R * 0.18f, hy + R * 0.04f, R * 0.13f, R * 0.19f,
             smxLerpCol(skin, SMX_WHITE, 0.38f));
  // Thumb folded on the side
  smxCapsule(c.g, hx + R * 0.52f, hy + R * 0.30f,
             hx + R * 0.72f, hy - R * 0.12f, R * 0.30f, SMX_RIM);
  smxCapsule(c.g, hx + R * 0.52f, hy + R * 0.30f,
             hx + R * 0.72f, hy - R * 0.12f, R * 0.225f, skin);
}

// Winter hat: dome, striped band, pompom bouncing with lag,
// ear flaps. pomLag = shifted pompom phase.
static inline void smxWinterHat(const SmxCtx &c, const SmxFace &f, float pomLag) {
  float R = f.rx;
  uint16_t main = SMX_TEAL, dark = smxLerpCol(SMX_TEAL, SMX_BLACK, 0.35f);
  // Ear flaps
  smxEllipse(c.g, f.cx - R * 0.96f, f.cy - R * 0.18f, R * 0.20f, R * 0.34f, dark);
  smxEllipse(c.g, f.cx + R * 0.96f, f.cy - R * 0.18f, R * 0.20f, R * 0.34f, dark);
  // Dome
  smxEllipseSlice(c.g, f.cx, f.cy - R * 0.10f, R * 1.04f, f.ry * 1.02f,
                  -f.ry * 1.02f, -R * 0.54f, main);
  smxEllipseSlice(c.g, f.cx - R * 0.30f, f.cy - R * 0.10f, R * 0.55f,
                  f.ry * 1.02f, -f.ry * 0.98f, -R * 0.54f,
                  smxLerpCol(main, SMX_WHITE, 0.22f));
  // Band
  float bandY = f.cy - R * 0.64f;
  c.g.fillRoundRect(smxI(f.cx - R * 1.02f), smxI(bandY),
                    smxMax1(R * 2.04f), smxMax1(R * 0.30f),
                    smxMax1(R * 0.13f), dark);
  for (int i = -4; i <= 4; i++) {   // vertical stripes on the band
    float x = f.cx + i * R * 0.22f;
    c.g.fillRect(smxI(x), smxI(bandY + R * 0.03f), smxMax1(R * 0.07f),
                 smxMax1(R * 0.24f), i % 2 == 0 ? SMX_RED : SMX_WHITE);
  }
  // Pompom: cloud of circles, elastic lag
  float px = f.cx + sinf(pomLag) * R * 0.10f;
  float py = f.cy - f.ry * 1.10f + cosf(pomLag * 1.3f) * R * 0.05f;
  for (int i = 0; i < 7; i++) {
    float a = i * SMX_TAU / 7.0f + c.t * 0.4f;
    c.g.fillCircle(smxI(px + cosf(a) * R * 0.13f),
                   smxI(py + sinf(a) * R * 0.11f),
                   smxMax1(R * 0.14f), SMX_WHITE);
  }
  c.g.fillCircle(smxI(px), smxI(py), smxMax1(R * 0.17f), SMX_WHITE);
}

// Tilted golden crown, gems, spikes.
static inline void smxCrown(const SmxCtx &c, const SmxFace &f, float tilt) {
  float R = f.rx;
  float cx = f.cx + tilt * R * 0.12f;
  float baseY = f.cy - f.ry * 0.78f;
  float wHalf = R * 0.72f, hgt = R * 0.52f;
  float lean = tilt * R * 0.10f;
  // Spikes
  for (int i = 0; i < 3; i++) {
    float u = (float)i / 2.0f;                    // 0, 0.5, 1
    float px = cx - wHalf + u * wHalf * 2.0f;
    float peak = hgt * (i == 1 ? 1.15f : 0.85f);
    c.g.fillTriangle(smxI(px - wHalf * 0.46f), smxI(baseY),
                     smxI(px + wHalf * 0.46f), smxI(baseY),
                     smxI(px + lean), smxI(baseY - peak), SMX_GOLD);
    c.g.fillCircle(smxI(px + lean), smxI(baseY - peak),
                   smxMax1(R * 0.075f), SMX_GOLD);
  }
  // Band
  c.g.fillRoundRect(smxI(cx - wHalf), smxI(baseY - R * 0.10f),
                    smxMax1(wHalf * 2.0f), smxMax1(R * 0.30f),
                    smxMax1(R * 0.09f), smxLerpCol(SMX_GOLD, SMX_RIM, 0.35f));
  c.g.fillRoundRect(smxI(cx - wHalf), smxI(baseY - R * 0.10f),
                    smxMax1(wHalf * 2.0f), smxMax1(R * 0.13f),
                    smxMax1(R * 0.06f), smxLerpCol(SMX_GOLD, SMX_WHITE, 0.35f));
  // Gems (fixed accent)
  static const uint16_t gems[3] = {SMX_RED, SMX_BLUE, SMX_TEAL};
  for (int i = 0; i < 3; i++) {
    float px = cx + (i - 1) * wHalf * 0.55f;
    c.g.fillCircle(smxI(px), smxI(baseY + R * 0.05f),
                   smxMax1(R * 0.085f), gems[i]);
    c.g.fillCircle(smxI(px - R * 0.03f), smxI(baseY + R * 0.02f),
                   smxMax1(R * 0.03f), SMX_WHITE);
  }
}

// Sunglasses: lenses, bridge, arms, sweeping highlight.
static inline void smxSunglasses(const SmxCtx &c, const SmxFace &f,
                                 float bob) {
  float R = f.rx;
  float ey = f.cy - f.ry * 0.16f + bob;
  float lensW = R * 0.62f, lensH = R * 0.46f;
  uint16_t frame = smxRgb(25, 25, 35);
  uint16_t glass = smxRgb(18, 32, 58);
  // Arms toward the ears
  smxCapsule(c.g, f.cx - R * 0.62f, ey - lensH * 0.25f,
             f.cx - R * 1.02f, ey - lensH * 0.45f, R * 0.09f, frame);
  smxCapsule(c.g, f.cx + R * 0.62f, ey - lensH * 0.25f,
             f.cx + R * 1.02f, ey - lensH * 0.45f, R * 0.09f, frame);
  for (int side = 0; side < 2; side++) {
    float lx = f.cx + (side == 0 ? -1.0f : 1.0f) * R * 0.38f;
    float tiltY = (side == 0 ? -1.0f : 1.0f) * f.tilt * R * 0.05f;
    c.g.fillRoundRect(smxI(lx - lensW * 0.5f), smxI(ey - lensH * 0.5f + tiltY),
                      smxMax1(lensW), smxMax1(lensH),
                      smxMax1(R * 0.16f), frame);
    c.g.fillRoundRect(smxI(lx - lensW * 0.5f + R * 0.045f),
                      smxI(ey - lensH * 0.5f + R * 0.045f + tiltY),
                      smxMax1(lensW - R * 0.09f), smxMax1(lensH - R * 0.09f),
                      smxMax1(R * 0.13f), glass);
    // Diagonal highlight slowly sweeping the lens
    float sweep = smxFract(c.t * 0.22f + side * 0.5f);
    float sx = lx - lensW * 0.42f + sweep * lensW * 0.84f;
    float shine = sinf(SMX_PI * sweep);
    if (shine > 0.15f) {
      uint16_t sc = smxLerpCol(glass, SMX_WHITE, 0.55f * shine);
      smxCapsule(c.g, sx - lensW * 0.16f, ey + lensH * 0.34f + tiltY,
                 sx + lensW * 0.10f, ey - lensH * 0.34f + tiltY,
                 R * 0.07f, sc);
    }
  }
  // Bridge
  smxCapsule(c.g, f.cx - R * 0.10f, ey - lensH * 0.28f,
             f.cx + R * 0.10f, ey - lensH * 0.28f, R * 0.09f, frame);
}

// Party hat: tilted striped cone + pompom.
static inline void smxPartyHat(const SmxCtx &c, const SmxFace &f, float sway) {
  float R = f.rx;
  float bx = f.cx + R * 0.30f, by = f.cy - f.ry * 0.72f;
  float tipX = bx + R * (0.34f + 0.10f * sway);
  float tipY = by - R * 0.68f;
  float half = R * 0.42f;
  c.g.fillTriangle(smxI(bx - half), smxI(by), smxI(bx + half), smxI(by),
                   smxI(tipX), smxI(tipY), smxRgb(240, 90, 170));
  // Stripes: bands interpolated between base and tip
  for (int i = 1; i <= 3; i++) {
    float u0 = i * 0.24f, u1 = u0 + 0.11f;
    float y0 = smxLerp(by, tipY, u0), y1 = smxLerp(by, tipY, u1);
    float cx0 = smxLerp(bx, tipX, u0), cx1 = smxLerp(bx, tipX, u1);
    float h0 = half * (1.0f - u0), h1 = half * (1.0f - u1);
    c.g.fillTriangle(smxI(cx0 - h0), smxI(y0), smxI(cx0 + h0), smxI(y0),
                     smxI(cx1 + h1), smxI(y1), SMX_TEAL);
    c.g.fillTriangle(smxI(cx0 - h0), smxI(y0), smxI(cx1 - h1), smxI(y1),
                     smxI(cx1 + h1), smxI(y1), SMX_TEAL);
  }
  // Rim and pompom
  smxEllipse(c.g, bx, by, half * 1.08f, R * 0.10f, SMX_GOLD);
  float px = tipX + sinf(c.t * 3.1f) * R * 0.04f;
  c.g.fillCircle(smxI(px), smxI(tipY), smxMax1(R * 0.15f), SMX_WHITE);
  c.g.fillCircle(smxI(px - R * 0.05f), smxI(tipY - R * 0.05f),
                 smxMax1(R * 0.08f), SMX_WHITE);
}

// GO headband: red band, knot, tails floating in the wind.
static inline void smxHeadband(const SmxCtx &c, const SmxFace &f) {
  float R = f.rx;
  // Tails behind (sine undulation along the tail)
  for (int tail = 0; tail < 2; tail++) {
    float prevX = f.cx + R * 0.98f, prevY = f.cy - f.ry * 0.42f;
    for (int i = 1; i <= 8; i++) {
      float u = (float)i / 8.0f;
      float x = f.cx + R * (0.98f + 0.55f * u);
      float y = f.cy - f.ry * 0.42f + R * 0.30f * u +
                sinf(c.t * 7.0f - u * 5.0f + tail * 1.9f) * R * 0.09f * u +
                tail * R * 0.16f;
      smxCapsule(c.g, prevX, prevY, x, y, R * (0.17f - 0.06f * u),
                 tail == 0 ? SMX_RED : smxLerpCol(SMX_RED, SMX_BLACK, 0.3f));
      prevX = x; prevY = y;
    }
  }
  // Band on the forehead
  smxEllipseSlice(c.g, f.cx, f.cy, f.rx * 1.03f, f.ry * 1.03f,
                  -f.ry * 0.86f, -f.ry * 0.50f, SMX_RED);
  smxEllipseSlice(c.g, f.cx, f.cy, f.rx * 1.03f, f.ry * 1.03f,
                  -f.ry * 0.86f, -f.ry * 0.76f,
                  smxLerpCol(SMX_RED, SMX_WHITE, 0.30f));
  // White medallion in the center
  c.g.fillCircle(smxI(f.cx), smxI(f.cy - f.ry * 0.68f),
                 smxMax1(R * 0.15f), SMX_WHITE);
  c.g.fillCircle(smxI(f.cx), smxI(f.cy - f.ry * 0.68f),
                 smxMax1(R * 0.09f), SMX_RED);
  // Knot on the side
  c.g.fillCircle(smxI(f.cx + R * 0.98f), smxI(f.cy - f.ry * 0.42f),
                 smxMax1(R * 0.15f), smxLerpCol(SMX_RED, SMX_BLACK, 0.2f));
}

// ============================================================
// 2D smileys: every choreography is a continuous function of t
// ============================================================

// 2D-0 WOW: jump with anticipation, wide eyes, sparkles.
static inline void smx2D_Wow(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(26, 18, 72), bgBot = smxRgb(74, 28, 104);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.5f), c.s * 0.40f, c.t * 0.16f,
            smxLerpCol(bgBot, SMX_TEAL, 0.20f), 12);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.35f), 16, 0.020f);
  SmxJump j = smxJump(c.t, 1.7f, 0.17f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.52f, 0.415f);
  float R = f.rx;
  f.cy += j.dy * R;
  f.rx *= j.sx; f.ry *= j.sy;
  f.eye = SMX_EYE_WIDE; f.eyeScale = 1.12f; f.pupilScale = 1.45f;
  f.gazeY = -0.55f + 0.20f * sinf(c.t * 2.2f);
  f.gazeX = 0.30f * sinf(c.t * 1.7f);
  f.browLift = 1.0f; f.blush = 0.75f;
  f.mouth = SMX_M_O;
  f.mouthOpen = 0.55f + 0.45f * smxWave(c.t + 0.42f, 1.7f);
  smxGroundShadow(c, f.cx, c.cy(0.95f), R * 0.85f,
                  smxClamp01(-j.dy / 0.17f), smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, false, 0.0f);
  smxSparkles(c, f.cx, f.cy, R * 1.05f, 11, SMX_GOLD, bgBot, 101);
}

// 2D-1 SHOCK: damped-spring entry, burst shaking, tiny
// darting pupils, sweat, exclamation marks.
static inline void smx2D_Shock(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(16, 22, 44), bgBot = smxRgb(40, 34, 66);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.22f), 12, 0.012f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.53f, 0.42f);
  float R = f.rx;
  float burst = smxBump(smxFract(c.t / 2.3f), 0.16f, 0.16f);
  f.cx += smxSpring(c.t, 2.1f, 6.5f) * R * 0.075f +
          burst * sinf(c.t * 54.0f) * R * 0.013f;
  f.cy += smxSpring(c.t, 2.4f, 8.0f) * R * 0.045f +
          burst * cosf(c.t * 47.0f) * R * 0.010f;
  f.base = smxLerpCol(SMX_YEL, SMX_WHITE, 0.42f);   // pale face
  f.baseHi = smxLerpCol(SMX_YEL_HI, SMX_WHITE, 0.55f);
  f.baseLo = smxLerpCol(SMX_YEL_LO, SMX_WHITE, 0.30f);
  f.eye = SMX_EYE_WIDE; f.eyeScale = 1.18f; f.pupilScale = 0.85f;
  float dart = sinf(c.t * 2.9f);
  f.gazeX = dart * (1.5f - 0.5f * dart * dart);    // dwell at the extremes
  f.gazeY = -0.35f + 0.30f * sinf(c.t * 4.3f);
  f.browLift = 0.9f; f.browAngle = -0.75f;          // roof-shaped brows
  f.blush = 0.12f;
  f.mouth = SMX_M_O;
  f.mouthOpen = 0.34f + 0.16f * sinf(c.t * 11.0f) * (0.4f + burst);
  smxDrawFace(c, f, false, 0.0f);
  smxSweat(c, f.cx, f.cy, R, smxRgb(150, 220, 255), 0.7f + 0.5f * burst);
  // Exclamation marks bouncing in opposite phase.
  for (int side = 0; side < 2; side++) {
    float x = c.cx(side == 0 ? 0.10f : 0.90f);
    float bob = fabsf(sinf(c.t * 3.6f + side * SMX_PI)) * c.s * 0.035f;
    float y = c.cy(0.34f) - bob;
    uint16_t col = side == 0 ? SMX_AMBER : SMX_WHITE;
    smxCapsule(c.g, x, y, x, y + c.s * 0.17f, c.s * 0.045f, col);
    c.g.fillCircle(smxI(x), smxI(y + c.s * 0.255f), smxMax1(c.s * 0.030f), col);
  }
}

// 2D-2 LOL: laughing tilt, rhythmic squash, tear projectiles.
static inline void smx2D_Lol(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(58, 26, 12), bgBot = smxRgb(104, 52, 16);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.52f), c.s * 0.40f, -c.t * 0.11f,
            smxLerpCol(bgBot, SMX_AMBER, 0.16f), 12);
  SmxJump j = smxJump(c.t, 0.92f, 0.10f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.53f, 0.415f);
  float R = f.rx;
  float rock = sinf(SMX_TAU * c.t / 0.92f);
  f.cx += rock * R * 0.07f;
  f.cy += j.dy * R;
  f.rx *= j.sx; f.ry *= j.sy;
  f.tilt = rock * 0.85f;
  f.eye = SMX_EYE_HAPPY; f.eyeScale = 1.15f;
  f.blink = 0.30f + 0.70f * smxWave(c.t, 0.92f);   // eyes squeezing shut
  f.browLift = 0.45f; f.blush = 0.95f;
  f.mouth = SMX_M_GRIN;
  f.mouthOpen = 0.72f + 0.28f * smxWave(c.t + 0.23f, 0.92f);
  smxGroundShadow(c, f.cx, c.cy(0.95f), R * 0.85f,
                  smxClamp01(-j.dy / 0.10f), smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, false, 0.0f);
  float ex = f.rx * 0.37f;
  smxTears(c, f.cx - ex, f.cx + ex, f.cy - f.ry * 0.10f, R,
           smxRgb(140, 215, 255));
}

// 2D-3 OOPS: facepalm sliding in with overshoot, eye peeking
// when the hand lifts a little.
static inline void smx2D_Oops(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(30, 40, 66), bgBot = smxRgb(56, 62, 92);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.25f), 14, 0.014f);
  SmxFace f = smxMakeFace(c, 0.47f, 0.53f, 0.42f);
  float R = f.rx;
  f.cy += R * 0.035f * smxWave(c.t, 2.6f);         // head drooping
  f.tilt = 0.38f * sinf(c.t * 1.1f);
  f.gazeX = -0.65f; f.gazeY = 0.55f;                // looks down, embarrassed
  f.browLift = 0.25f; f.browAngle = -0.55f;
  f.blush = 1.0f;
  f.mouth = SMX_M_WAVY;
  smxDrawFace(c, f, false, 0.0f);
  float slide = smxEaseOutBack((c.t - 0.28f) / 0.65f);
  slide = smxClamp(slide, 0.0f, 1.06f);
  // Small periodic lift: it peeks out.
  slide *= 1.0f - 0.30f * smxBump(smxFract(c.t / 3.4f), 0.78f, 0.13f);
  slide += 0.015f * sinf(c.t * 2.0f);
  smxHandFacepalm(c, f, smxClamp01(slide));
  smxSweat(c, f.cx - R * 0.25f, f.cy, R * 0.9f, smxRgb(150, 220, 255), 0.55f);
}

// 2D-4 POKER: the comic contrast, almost still. Gaze sliding
// slowly with dwell, ellipsis dots, one brow.
static inline void smx2D_Poker(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(34, 44, 42), bgBot = smxRgb(52, 62, 56);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.16f), 10, 0.006f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.56f, 0.40f);
  float R = f.rx;
  float slide = sinf(c.t * 0.42f);
  f.gazeX = slide * (1.5f - 0.5f * slide * slide);  // slow, dwell at the ends
  f.gazeY = 0.12f;
  f.blink = smxBlink(c.t, 1.2f);
  f.browLift = 0.55f * smxBump(smxFract(c.t / 4.2f), 0.82f, 0.09f);
  f.blush = 0.15f;
  f.mouth = SMX_M_FLAT;
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.85f, 0.0f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.40f));
  smxDrawFace(c, f, false, 0.0f);
  // Ellipsis dots pulsing one by one.
  for (int i = 0; i < 3; i++) {
    float pulse = smxBump(smxFract(c.t / 1.8f), 0.18f + i * 0.22f, 0.16f);
    float x = c.cx(0.5f) + (i - 1) * c.s * 0.11f;
    float y = c.cy(0.10f) - pulse * c.s * 0.018f;
    uint16_t col = smxLerpCol(smxRgb(165, 178, 165), SMX_WHITE, pulse);
    c.g.fillCircle(smxI(x), smxI(y), smxMax1(c.s * (0.027f + 0.014f * pulse)),
                   col);
  }
}

// 2D-5 BOSS: periodic wink, asymmetric smile, gold chain,
// sparkle on the smile.
static inline void smx2D_Boss(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(10, 34, 44), bgBot = smxRgb(18, 58, 66);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.52f), c.s * 0.40f, c.t * 0.09f,
            smxLerpCol(bgBot, SMX_GOLD, 0.13f), 12);
  SmxFace f = smxMakeFace(c, 0.5f, 0.51f, 0.415f);
  float R = f.rx;
  f.tilt = 0.45f * sinf(SMX_TAU * c.t / 2.2f);
  f.cy += R * 0.025f * sinf(SMX_TAU * c.t / 2.2f + 1.2f);
  f.winkR = smxBump(smxFract(c.t / 2.4f), 0.55f, 0.11f);
  f.gazeX = 0.18f * sinf(c.t * 0.8f); f.gazeY = -0.08f;
  f.browLift = 0.35f; f.blush = 0.5f;
  f.mouth = SMX_M_ASYM;
  smxDrawFace(c, f, false, 0.0f);
  // Gold chain + swinging star pendant.
  for (int i = 0; i <= 14; i++) {
    float a = smxLerp(0.18f, SMX_PI - 0.18f, (float)i / 14.0f);
    float x = f.cx + cosf(a) * f.rx * 0.90f;
    float y = f.cy + sinf(a) * f.ry * 0.97f;
    c.g.fillCircle(smxI(x), smxI(y), smxMax1(R * 0.045f), SMX_GOLD);
  }
  float swing = sinf(c.t * 2.85f) * R * 0.05f;
  smxStar5(c.g, f.cx + swing, f.cy + f.ry * 1.04f, R * 0.13f,
           -SMX_PI * 0.5f + swing / R, SMX_GOLD);
  // Sparkle at the smile corner, stronger during the wink.
  float tw = 0.5f + 0.5f * sinf(c.t * 5.2f);
  smxSparkle(c.g, f.cx + f.rx * 0.46f, f.cy + f.ry * 0.30f,
             R * (0.10f + 0.10f * tw + 0.12f * f.winkR), c.t * 2.4f, SMX_WHITE);
  smxSparkles(c, f.cx, f.cy, R * 1.02f, 7, SMX_GOLD, bgBot, 111);
}

// 2D-6 THUMB: happy face on the left, big pumping thumb,
// approval rings expanding smoothly.
static inline void smx2D_Thumb(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(12, 52, 44), bgBot = smxRgb(20, 84, 62);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.28f), 14, 0.018f);
  float pumpPh = smxFract(c.t / 1.7f);
  float pump = pumpPh < 0.5f ? smxEaseInOutSine(pumpPh * 2.0f)
                             : smxEaseInOutSine((1.0f - pumpPh) * 2.0f);
  float handX = c.cx(0.74f);
  float handY = c.cy(0.58f) - pump * c.s * 0.045f;
  float handR = c.s * 0.295f * smxEntrance(c.t);
  // Approval rings (slow, low contrast, not a strobe)
  for (int i = 0; i < 2; i++) {
    float u = smxFract(c.t / 1.7f + i * 0.5f);
    float rr = handR * (1.15f + 0.42f * smxEaseOutCubic(u));
    uint16_t col = smxLerpCol(bgBot, SMX_WHITE, 0.38f * sinf(SMX_PI * u));
    smxArc(c.g, handX, handY - handR * 0.25f, rr, rr * 0.92f,
           0.0f, SMX_TAU, c.s * 0.020f, col);
  }
  // Fixed blue sleeve + cuff
  smxCapsule(c.g, c.cx(0.92f), c.cy(1.02f), handX + handR * 0.25f,
             handY + handR * 0.62f, handR * 0.78f, SMX_BLUE);
  smxCapsule(c.g, handX + handR * 0.38f, handY + handR * 0.78f,
             handX + handR * 0.10f, handY + handR * 0.42f,
             handR * 0.72f, SMX_WHITE);
  SmxFace f = smxMakeFace(c, 0.33f, 0.53f, 0.365f);
  f.tilt = -0.35f + 0.18f * sinf(SMX_TAU * c.t / 1.7f);
  f.cy += f.rx * 0.03f * sinf(SMX_TAU * c.t / 0.85f);
  f.eye = SMX_EYE_HAPPY; f.eyeScale = 1.05f;
  f.blink = 0.45f + 0.55f * smxWave(c.t, 0.85f);
  f.browLift = 0.4f; f.blush = 0.8f;
  f.mouth = SMX_M_GRIN; f.mouthOpen = 0.45f + 0.20f * pump;
  smxDrawFace(c, f, false, 0.0f);
  smxHandThumb(c, handX, handY, handR, pump);
  smxSparkles(c, handX, handY - handR * 0.4f, handR * 1.25f, 8,
              SMX_WHITE, bgBot, 121);
}

// 2D-7 WAVE: hand waving in sinusoidal rotation, motion
// arcs, face turned toward the hand.
static inline void smx2D_Wave(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(24, 62, 104), bgBot = smxRgb(52, 116, 150);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.35f), 16, 0.016f);
  float wavePhase = SMX_TAU * c.t / 1.1f;
  float handX = c.cx(0.75f) + sinf(wavePhase) * c.s * 0.028f;
  float handY = c.cy(0.40f) + cosf(wavePhase) * c.s * 0.014f;
  float handR = c.s * 0.255f * smxEntrance(c.t);
  // Motion arcs breathing with the wave
  for (int i = 0; i < 2; i++) {
    float pulse = 0.5f + 0.5f * sinf(wavePhase - i * 1.4f);
    float rr = handR * (1.45f + 0.30f * i);
    uint16_t col = smxLerpCol(bgBot, SMX_WHITE, 0.16f + 0.30f * pulse);
    smxArc(c.g, handX, handY, rr, rr, -SMX_PI * 0.85f, -SMX_PI * 0.15f,
           c.s * 0.018f, col);
  }
  // Arm + sleeve
  smxCapsule(c.g, c.cx(0.94f), c.cy(1.0f), handX + handR * 0.30f,
             handY + handR * 0.85f, handR * 0.62f, SMX_BLUE);
  smxCapsule(c.g, handX + handR * 0.42f, handY + handR * 1.05f,
             handX + handR * 0.18f, handY + handR * 0.62f,
             handR * 0.56f, SMX_YEL);
  SmxFace f = smxMakeFace(c, 0.35f, 0.55f, 0.375f);
  f.tilt = 0.30f * sinf(wavePhase * 0.5f);
  f.gazeX = 0.65f; f.gazeY = -0.25f;
  f.browLift = 0.5f; f.blush = 0.75f;
  f.mouth = SMX_M_GRIN;
  f.mouthOpen = 0.40f + 0.18f * smxWave(c.t, 1.1f);
  smxDrawFace(c, f, false, 0.0f);
  smxHandWave(c, handX, handY, handR, sinf(wavePhase) * 0.44f);
}

// 2D-8 COLD: winter hat, scarf, modulated high-frequency
// shivering, chattering teeth, snow, breath fog.
static inline void smx2D_Cold(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(18, 38, 78), bgBot = smxRgb(70, 118, 168);
  smxBgGradient(c, bgTop, bgBot);
  smxSnow(c, 26);
  smxEllipse(c.g, c.cx(0.5f), c.cy(1.04f), c.vw * 0.62f, c.vh * 0.13f,
             smxRgb(225, 240, 252));   // snowy ground
  SmxFace f = smxMakeFace(c, 0.5f, 0.55f, 0.40f);
  float R = f.rx;
  float shiverEnv = 0.55f + 0.45f * sinf(c.t * 1.35f);
  f.cx += sinf(c.t * 47.0f) * R * 0.009f * shiverEnv;
  f.cy += cosf(c.t * 39.0f) * R * 0.007f * shiverEnv;
  f.base = smxLerpCol(SMX_YEL, smxRgb(185, 222, 255), 0.34f);
  f.baseHi = smxLerpCol(SMX_YEL_HI, SMX_WHITE, 0.45f);
  f.baseLo = smxLerpCol(SMX_YEL_LO, smxRgb(140, 185, 235), 0.35f);
  f.pupilScale = 0.8f;
  f.gazeX = 0.25f * sinf(c.t * 1.6f); f.gazeY = 0.35f;
  f.browLift = 0.5f; f.browAngle = -0.45f;
  f.blush = 1.0f;
  f.mouth = SMX_M_GRIMACE;
  f.mouthOpen = 0.35f + 0.30f * shiverEnv;
  smxDrawFace(c, f, false, 0.0f);
  // Fixed red scarf over the lower face + floating tail
  smxEllipseSlice(c.g, f.cx, f.cy, f.rx * 1.01f, f.ry * 1.01f,
                  f.ry * 0.70f, f.ry * 1.01f, SMX_RED);
  for (int i = -3; i <= 3; i++) {
    float x = f.cx + i * R * 0.24f;
    c.g.fillRect(smxI(x), smxI(f.cy + f.ry * 0.76f), smxMax1(R * 0.08f),
                 smxMax1(R * 0.20f), i % 2 == 0 ? SMX_WHITE : SMX_TEAL);
  }
  float prevX = f.cx + R * 0.78f, prevY = f.cy + f.ry * 0.85f;
  for (int i = 1; i <= 6; i++) {
    float u = (float)i / 6.0f;
    float x = f.cx + R * (0.78f + 0.22f * u) +
              sinf(c.t * 4.6f - u * 4.0f) * R * 0.06f * u;
    float y = f.cy + f.ry * 0.85f + R * 0.42f * u;
    smxCapsule(c.g, prevX, prevY, x, y, R * 0.24f, SMX_RED);
    prevX = x; prevY = y;
  }
  smxWinterHat(c, f, c.t * 5.5f);
  // Fog: clouds growing and blending into the background.
  for (int i = 0; i < 3; i++) {
    float u = smxFract(c.t / 2.2f + i / 3.0f);
    float fade = sinf(SMX_PI * u);
    float x = f.cx - R * (0.55f + 0.75f * u);
    float y = f.cy + f.ry * 0.52f - u * R * 0.22f;
    uint16_t col = smxLerpCol(bgBot, SMX_WHITE, 0.55f * fade);
    smxEllipse(c.g, x, y, R * (0.10f + 0.22f * u), R * (0.07f + 0.13f * u), col);
    smxEllipse(c.g, x - R * 0.10f * u, y - R * 0.05f,
               R * (0.07f + 0.14f * u), R * (0.05f + 0.09f * u), col);
  }
}

// 2D-9 ALERT: big amber triangle with rounded corners, slow
// soft pulse (2.2 s, +-2.5%), breathing halo, exclamation
// mark bouncing with squash. No strobe.
static inline void smx2D_Alert(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(42, 26, 8), bgBot = smxRgb(74, 44, 12);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_AMBER, 0.30f), 12, 0.010f);
  float cx = c.cx(0.5f), cy = c.cy(0.53f);
  float pulse = 1.0f + 0.025f * sinf(SMX_TAU * c.t / 2.2f);
  float Rt = c.s * 0.455f * smxEntrance(c.t) * pulse;
  // Halo: rings expanding slowly and fading out.
  for (int i = 0; i < 2; i++) {
    float u = smxFract(c.t / 2.2f + i * 0.5f);
    float rr = Rt * (1.12f + 0.38f * smxEaseOutCubic(u));
    uint16_t col = smxLerpCol(bgBot, SMX_AMBER, 0.34f * sinf(SMX_PI * u));
    smxArc(c.g, cx, cy, rr * 1.18f, rr * 0.94f, 0.0f, SMX_TAU,
           c.s * 0.018f, col);
  }
  smxGroundShadow(c, cx, c.cy(0.94f), Rt * 0.95f, 0.0f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.5f));
  float topY = cy - Rt, botY = cy + Rt * 0.74f, halfW = Rt * 1.04f;
  float corner = Rt * 0.16f;
  // Amber body with rounded corners (triangle + capsules + circles)
  c.g.fillTriangle(smxI(cx), smxI(topY), smxI(cx - halfW), smxI(botY),
                   smxI(cx + halfW), smxI(botY), SMX_AMBER);
  smxCapsule(c.g, cx, topY, cx - halfW, botY, corner * 1.5f, SMX_AMBER);
  smxCapsule(c.g, cx, topY, cx + halfW, botY, corner * 1.5f, SMX_AMBER);
  smxCapsule(c.g, cx - halfW, botY, cx + halfW, botY, corner * 1.5f, SMX_AMBER);
  // Top-left highlight: lighter inner triangle
  float inRt = Rt * 0.80f;
  c.g.fillTriangle(smxI(cx - Rt * 0.05f), smxI(cy - inRt),
                   smxI(cx - halfW * 0.78f), smxI(cy + inRt * 0.62f),
                   smxI(cx + halfW * 0.55f), smxI(cy + inRt * 0.62f),
                   smxLerpCol(SMX_AMBER, SMX_WHITE, 0.28f));
  // Dark outline
  uint16_t edge = smxRgb(92, 52, 4);
  float ew = c.s * 0.030f;
  smxCapsule(c.g, cx, topY - corner * 0.55f, cx - halfW - corner * 0.4f,
             botY + corner * 0.35f, ew, edge);
  smxCapsule(c.g, cx, topY - corner * 0.55f, cx + halfW + corner * 0.4f,
             botY + corner * 0.35f, ew, edge);
  smxCapsule(c.g, cx - halfW - corner * 0.4f, botY + corner * 0.55f,
             cx + halfW + corner * 0.4f, botY + corner * 0.55f, ew, edge);
  // Exclamation mark bouncing gently
  float bob = fabsf(sinf(SMX_TAU * c.t / 1.1f)) * Rt * 0.05f;
  float squash = 1.0f - 0.10f * smxBump(smxFract(c.t / 1.1f), 0.0f, 0.14f);
  float exY = cy - Rt * 0.38f - bob;
  smxCapsule(c.g, cx, exY, cx, exY + Rt * 0.62f * squash,
             Rt * 0.17f, SMX_INK);
  smxEllipse(c.g, cx, cy + Rt * 0.48f - bob * 0.4f, Rt * 0.105f,
             Rt * 0.105f * (2.0f - squash), SMX_INK);
}

// ============================================================
// 3D smileys: gradient sphere, sliding highlight, ground
// shadow reacting to the bounce. Same continuous choreography as 2D.
// ============================================================

// 3D-0 WOW: jumping sphere, highlight following the flight.
static inline void smx3D_Wow(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(20, 16, 64), bgBot = smxRgb(62, 26, 96);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.5f), c.s * 0.40f, c.t * 0.14f,
            smxLerpCol(bgBot, SMX_TEAL, 0.18f), 12);
  SmxJump j = smxJump(c.t, 1.7f, 0.16f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.52f, 0.415f);
  float R = f.rx;
  f.cy += j.dy * R; f.rx *= j.sx; f.ry *= j.sy;
  f.eye = SMX_EYE_WIDE; f.eyeScale = 1.10f; f.pupilScale = 1.4f;
  f.gazeY = -0.5f + 0.2f * sinf(c.t * 2.2f);
  f.gazeX = 0.3f * sinf(c.t * 1.7f);
  f.browLift = 1.0f; f.blush = 0.7f;
  f.mouth = SMX_M_O;
  f.mouthOpen = 0.55f + 0.45f * smxWave(c.t + 0.42f, 1.7f);
  smxGroundShadow(c, f.cx, c.cy(0.95f), R * 0.85f,
                  smxClamp01(-j.dy / 0.16f), smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, j.dy * 3.0f);
  smxSparkles(c, f.cx, f.cy, R * 1.05f, 11, SMX_GOLD, bgBot, 201);
}

// 3D-1 SHOCK: pale sphere shaking on a damped spring.
static inline void smx3D_Shock(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(14, 20, 42), bgBot = smxRgb(38, 32, 62);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.20f), 12, 0.012f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.53f, 0.42f);
  float R = f.rx;
  float burst = smxBump(smxFract(c.t / 2.3f), 0.16f, 0.16f);
  float shakeX = smxSpring(c.t, 2.1f, 6.5f) * R * 0.07f +
                 burst * sinf(c.t * 54.0f) * R * 0.012f;
  f.cx += shakeX;
  f.cy += smxSpring(c.t, 2.4f, 8.0f) * R * 0.04f;
  f.base = smxLerpCol(SMX_YEL, SMX_WHITE, 0.40f);
  f.baseHi = smxLerpCol(SMX_YEL_HI, SMX_WHITE, 0.55f);
  f.baseLo = smxLerpCol(SMX_YEL_LO, SMX_WHITE, 0.28f);
  f.eye = SMX_EYE_WIDE; f.eyeScale = 1.16f; f.pupilScale = 0.85f;
  float dart = sinf(c.t * 2.9f);
  f.gazeX = dart * (1.5f - 0.5f * dart * dart);
  f.gazeY = -0.35f + 0.3f * sinf(c.t * 4.3f);
  f.browLift = 0.9f; f.browAngle = -0.75f; f.blush = 0.10f;
  f.mouth = SMX_M_O;
  f.mouthOpen = 0.34f + 0.16f * sinf(c.t * 11.0f) * (0.4f + burst);
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.85f, 0.0f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, shakeX / R * 2.0f);
  smxSweat(c, f.cx, f.cy, R, smxRgb(150, 220, 255), 0.7f + 0.5f * burst);
  for (int side = 0; side < 2; side++) {
    float x = c.cx(side == 0 ? 0.10f : 0.90f);
    float bob = fabsf(sinf(c.t * 3.6f + side * SMX_PI)) * c.s * 0.035f;
    float y = c.cy(0.34f) - bob;
    uint16_t col = side == 0 ? SMX_AMBER : SMX_WHITE;
    smxCapsule(c.g, x, y, x, y + c.s * 0.17f, c.s * 0.045f, col);
    c.g.fillCircle(smxI(x), smxI(y + c.s * 0.255f), smxMax1(c.s * 0.030f), col);
  }
}

// 3D-2 LOL: sphere tilting with laughter, tear projectiles.
static inline void smx3D_Lol(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(52, 24, 12), bgBot = smxRgb(98, 48, 16);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.52f), c.s * 0.40f, -c.t * 0.10f,
            smxLerpCol(bgBot, SMX_AMBER, 0.15f), 12);
  SmxJump j = smxJump(c.t, 0.92f, 0.10f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.53f, 0.415f);
  float R = f.rx;
  float rock = sinf(SMX_TAU * c.t / 0.92f);
  f.cx += rock * R * 0.07f;
  f.cy += j.dy * R; f.rx *= j.sx; f.ry *= j.sy;
  f.tilt = rock * 0.85f;
  f.eye = SMX_EYE_HAPPY; f.eyeScale = 1.15f;
  f.blink = 0.30f + 0.70f * smxWave(c.t, 0.92f);
  f.browLift = 0.45f; f.blush = 0.95f;
  f.mouth = SMX_M_GRIN;
  f.mouthOpen = 0.72f + 0.28f * smxWave(c.t + 0.23f, 0.92f);
  smxGroundShadow(c, f.cx, c.cy(0.95f), R * 0.85f,
                  smxClamp01(-j.dy / 0.10f), smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, rock * 0.7f);
  float ex = f.rx * 0.37f;
  smxTears(c, f.cx - ex, f.cx + ex, f.cy - f.ry * 0.10f, R,
           smxRgb(140, 215, 255));
}

// 3D-3 CHILL: sunglasses with sweeping highlight, slow
// floating, music notes, relaxed smile.
static inline void smx3D_Chill(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(10, 48, 66), bgBot = smxRgb(16, 92, 104);
  smxBgGradient(c, bgTop, bgBot);
  // Soft sun top-right, slow halo
  float sunPulse = 1.0f + 0.05f * sinf(SMX_TAU * c.t / 3.2f);
  c.g.fillCircle(smxI(c.cx(0.87f)), smxI(c.cy(0.16f)),
                 smxMax1(c.s * 0.115f * sunPulse),
                 smxLerpCol(bgTop, SMX_GOLD, 0.35f));
  c.g.fillCircle(smxI(c.cx(0.87f)), smxI(c.cy(0.16f)),
                 smxMax1(c.s * 0.082f * sunPulse), SMX_GOLD);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.30f), 14, 0.014f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.54f, 0.41f);
  float R = f.rx;
  float sway = sinf(SMX_TAU * c.t / 2.8f);
  f.cx += sway * R * 0.045f;
  f.cy += sinf(SMX_TAU * c.t / 1.4f) * R * 0.032f;  // bobbing on the beat
  f.tilt = sway * 0.55f;
  f.blush = 0.45f;
  f.mouth = SMX_M_SMALL;
  float lift = 0.5f + 0.5f * sinf(SMX_TAU * c.t / 1.4f);
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.82f, lift * 0.35f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.42f));
  smxSphere(c, f, sway * 0.8f);
  smxMouthDraw(c, f);
  smxSunglasses(c, f, sinf(SMX_TAU * c.t / 1.4f + 0.7f) * R * 0.018f);
  smxMusicNotes(c, f.cx, f.cy, R, smxLerpCol(bgBot, SMX_WHITE, 0.75f));
}

// 3D-4 HEART: heart eyes with double heartbeat, floating hearts.
static inline void smx3D_Heart(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(66, 18, 52), bgBot = smxRgb(110, 30, 72);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_PINK, 0.45f), 16, 0.016f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.54f, 0.41f);
  float R = f.rx;
  float beat = smxHeartbeat(c.t);
  float scale = 1.0f + 0.022f * beat;               // whole face pulses
  f.rx *= scale; f.ry *= scale;
  f.cy += sinf(SMX_TAU * c.t / 2.6f) * R * 0.035f;  // floating
  f.tilt = 0.35f * sinf(SMX_TAU * c.t / 2.6f + 0.9f);
  f.eye = SMX_EYE_HEART; f.eyeScale = 1.05f;
  f.browLift = 0.55f; f.blush = 1.0f;
  f.mouth = SMX_M_GRIN;
  f.mouthOpen = 0.35f + 0.20f * beat;
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.82f,
                  0.25f + 0.2f * beat, smxLerpCol(bgBot, SMX_BLACK, 0.42f));
  smxDrawFace(c, f, true, 0.3f * sinf(SMX_TAU * c.t / 2.6f));
  smxFloatingHearts(c, f.cx, f.cy, R, 7);
}

// 3D-5 BOSS: crown, wink, golden sphere, sparkles.
static inline void smx3D_Boss(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(16, 22, 48), bgBot = smxRgb(34, 40, 84);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.54f), c.s * 0.40f, c.t * 0.08f,
            smxLerpCol(bgBot, SMX_GOLD, 0.12f), 12);
  SmxFace f = smxMakeFace(c, 0.5f, 0.56f, 0.40f);
  float R = f.rx;
  f.tilt = 0.45f * sinf(SMX_TAU * c.t / 2.2f);
  f.cy += R * 0.025f * sinf(SMX_TAU * c.t / 2.2f + 1.2f);
  f.base = smxLerpCol(SMX_YEL, SMX_GOLD, 0.35f);
  f.winkR = smxBump(smxFract(c.t / 2.4f), 0.55f, 0.11f);
  f.gazeX = 0.18f * sinf(c.t * 0.8f); f.gazeY = -0.05f;
  f.browLift = 0.35f; f.blush = 0.5f;
  f.mouth = SMX_M_ASYM;
  smxGroundShadow(c, f.cx, c.cy(0.97f), R * 0.82f, 0.1f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, f.tilt * 0.6f);
  smxCrown(c, f, f.tilt);
  float tw = 0.5f + 0.5f * sinf(c.t * 5.2f);
  smxSparkle(c.g, f.cx + f.rx * 0.46f, f.cy + f.ry * 0.30f,
             R * (0.10f + 0.10f * tw + 0.12f * f.winkR), c.t * 2.4f, SMX_WHITE);
  smxSparkles(c, f.cx, f.cy - R * 0.4f, R * 1.0f, 8, SMX_GOLD, bgBot, 211);
}

// 3D-6 DIZZY: counter-rotating spiral eyes, Lissajous orbit,
// stars circling the head with depth.
static inline void smx3D_Dizzy(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(30, 20, 62), bgBot = smxRgb(56, 36, 96);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_WHITE, 0.30f), 14, 0.012f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.55f, 0.40f);
  float R = f.rx;
  f.cx += sinf(c.t * 1.9f) * R * 0.075f;            // unstable orbit
  f.cy += sinf(c.t * 2.7f + 1.1f) * R * 0.055f;
  f.tilt = 0.9f * sinf(c.t * 1.55f);
  f.eye = SMX_EYE_SPIRAL; f.eyeScale = 1.28f;
  f.browLift = 0.3f + 0.4f * sinf(c.t * 2.3f);
  f.browAngle = 0.35f * sinf(c.t * 1.8f);
  f.blush = 0.35f;
  f.mouth = SMX_M_WAVY;
  smxGroundShadow(c, c.cx(0.5f), c.cy(0.96f), R * 0.82f, 0.15f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, sinf(c.t * 1.9f) * 0.8f);
  // 3 orbiting stars, size by depth (sin)
  for (int i = 0; i < 3; i++) {
    float a = c.t * 2.6f + i * SMX_TAU / 3.0f;
    float depth = 0.5f + 0.5f * sinf(a);
    float x = f.cx + cosf(a) * R * 1.22f;
    float y = f.cy - f.ry * 0.78f + sinf(a) * R * 0.20f;
    smxStar5(c.g, x, y, R * (0.10f + 0.09f * depth),
             c.t * 3.0f + i * 2.0f,
             smxLerpCol(bgBot, SMX_GOLD, 0.45f + 0.55f * depth));
  }
}

// 3D-7 GO: headband with floating tails, determined brows,
// clenched teeth, forward lunges, speed lines.
static inline void smx3D_Go(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(44, 18, 20), bgBot = smxRgb(88, 34, 26);
  smxBgGradient(c, bgTop, bgBot);
  smxSpeedLines(c, smxLerpCol(bgBot, SMX_WHITE, 0.30f), 9);
  SmxFace f = smxMakeFace(c, 0.47f, 0.54f, 0.415f);
  float R = f.rx;
  float surge = smxWave(c.t, 1.15f);
  float push = surge * surge;                       // charging lunge
  f.cx += push * R * 0.09f;
  f.rx *= 1.0f + 0.035f * push;                     // horizontal stretch
  f.ry *= 1.0f - 0.025f * push;
  f.tilt = -0.22f * push;
  f.gazeX = 0.55f; f.gazeY = -0.05f;
  f.pupilScale = 0.9f;
  f.browLift = -0.25f; f.browAngle = 0.95f;         // determined
  f.blush = 0.55f;
  f.mouth = SMX_M_GRIMACE;
  f.mouthOpen = 0.45f + 0.35f * push;
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.85f, push * 0.2f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, push * 0.9f);
  smxHeadband(c, f);
  smxSweat(c, f.cx, f.cy, R, smxRgb(170, 225, 255), 0.45f);
}

// 3D-8 PARTY: squash dance, hat, balloons, confetti rain.
static inline void smx3D_Party(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(40, 14, 62), bgBot = smxRgb(84, 24, 92);
  smxBgGradient(c, bgTop, bgBot);
  smxBgRays(c, c.cx(0.5f), c.cy(0.54f), c.s * 0.40f, c.t * 0.20f,
            smxLerpCol(bgBot, SMX_PINK, 0.14f), 12);
  // Balloons on the sides, swaying in opposition
  for (int side = 0; side < 2; side++) {
    float bx = c.cx(side == 0 ? 0.11f : 0.89f) +
               sinf(c.t * 1.7f + side * SMX_PI) * c.s * 0.016f;
    float by = c.cy(0.30f) + sinf(c.t * 2.3f + side * 2.2f) * c.s * 0.025f;
    float br = c.s * 0.105f;
    uint16_t col = side == 0 ? SMX_TEAL : smxRgb(240, 90, 170);
    float prevX = bx, prevY = by + br * 1.25f;
    for (int i = 1; i <= 6; i++) {                  // wavy string
      float u = (float)i / 6.0f;
      float x = bx + sinf(c.t * 3.0f - u * 4.5f + side * 2.0f) * br * 0.35f * u;
      float y = by + br * 1.25f + u * c.s * 0.30f;
      c.g.drawLine(smxI(prevX), smxI(prevY), smxI(x), smxI(y),
                   smxLerpCol(bgBot, SMX_WHITE, 0.55f));
      prevX = x; prevY = y;
    }
    smxEllipse(c.g, bx, by, br, br * 1.18f, col);
    smxEllipse(c.g, bx - br * 0.34f, by - br * 0.42f, br * 0.30f, br * 0.42f,
               smxLerpCol(col, SMX_WHITE, 0.55f));
    c.g.fillTriangle(smxI(bx - br * 0.18f), smxI(by + br * 1.14f),
                     smxI(bx + br * 0.18f), smxI(by + br * 1.14f),
                     smxI(bx), smxI(by + br * 1.34f), col);
  }
  SmxJump j = smxJump(c.t, 0.82f, 0.12f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.57f, 0.385f);
  float R = f.rx;
  float dance = sinf(SMX_TAU * c.t / 0.82f);
  f.cx += dance * R * 0.055f;
  f.cy += j.dy * R; f.rx *= j.sx; f.ry *= j.sy;
  f.tilt = dance * 0.7f;
  f.eye = SMX_EYE_HAPPY; f.eyeScale = 1.12f;
  f.blink = 0.35f + 0.65f * smxWave(c.t, 0.82f);
  f.browLift = 0.55f; f.blush = 0.9f;
  f.mouth = SMX_M_GRIN;
  f.mouthOpen = 0.65f + 0.35f * smxWave(c.t + 0.2f, 0.82f);
  smxGroundShadow(c, f.cx, c.cy(0.96f), R * 0.82f,
                  smxClamp01(-j.dy / 0.12f), smxLerpCol(bgBot, SMX_BLACK, 0.45f));
  smxDrawFace(c, f, true, dance * 0.7f);
  smxPartyHat(c, f, dance);
  smxConfetti(c, 28, 0.16f);
}

// 3D-9 ALERT: volumetric amber sphere, triangle badge
// bouncing above, slow halo. No strobe, no light bar.
static inline void smx3D_Alert(const SmxCtx &c) {
  uint16_t bgTop = smxRgb(40, 24, 8), bgBot = smxRgb(70, 42, 12);
  smxBgGradient(c, bgTop, bgBot);
  smxBgDots(c, smxLerpCol(bgBot, SMX_AMBER, 0.28f), 12, 0.010f);
  SmxFace f = smxMakeFace(c, 0.5f, 0.58f, 0.395f);
  float R = f.rx;
  float pulse = 1.0f + 0.018f * sinf(SMX_TAU * c.t / 2.2f);
  f.rx *= pulse; f.ry *= pulse;
  f.base = SMX_AMBER;
  f.baseHi = smxLerpCol(SMX_AMBER, SMX_WHITE, 0.45f);
  f.baseLo = smxRgb(196, 104, 8);
  f.rim = smxRgb(120, 64, 4);
  f.eye = SMX_EYE_WIDE; f.eyeScale = 1.05f; f.pupilScale = 0.95f;
  f.gazeY = -0.55f; f.gazeX = 0.55f;                // looks at the badge
  f.gazeX += 0.15f * sinf(c.t * 1.4f);
  f.browLift = 0.75f; f.browAngle = -0.6f;
  f.blush = 0.25f;
  f.mouth = SMX_M_O;
  f.mouthOpen = 0.38f + 0.14f * sinf(SMX_TAU * c.t / 2.2f);
  // Slow halo behind the sphere
  for (int i = 0; i < 2; i++) {
    float u = smxFract(c.t / 2.2f + i * 0.5f);
    float rr = R * (1.14f + 0.34f * smxEaseOutCubic(u));
    uint16_t col = smxLerpCol(bgBot, SMX_AMBER, 0.32f * sinf(SMX_PI * u));
    smxArc(c.g, f.cx, f.cy, rr * 1.15f, rr * 0.95f, 0.0f, SMX_TAU,
           c.s * 0.016f, col);
  }
  smxGroundShadow(c, f.cx, c.cy(0.97f), R * 0.85f, 0.0f,
                  smxLerpCol(bgBot, SMX_BLACK, 0.5f));
  smxDrawFace(c, f, true, 0.2f * sinf(SMX_TAU * c.t / 2.2f));
  // Amber triangle badge bouncing gently above
  float bob = fabsf(sinf(SMX_TAU * c.t / 1.1f)) * R * 0.07f;
  float bx = f.cx + R * 1.08f, by = f.cy - f.ry * 0.92f - bob;
  float bt = R * 0.38f;
  c.g.fillTriangle(smxI(bx), smxI(by - bt), smxI(bx - bt * 1.05f),
                   smxI(by + bt * 0.74f), smxI(bx + bt * 1.05f),
                   smxI(by + bt * 0.74f), SMX_AMBER);
  smxCapsule(c.g, bx, by - bt, bx - bt * 1.05f, by + bt * 0.74f,
             bt * 0.24f, SMX_AMBER);
  smxCapsule(c.g, bx, by - bt, bx + bt * 1.05f, by + bt * 0.74f,
             bt * 0.24f, SMX_AMBER);
  smxCapsule(c.g, bx - bt * 1.05f, by + bt * 0.74f,
             bx + bt * 1.05f, by + bt * 0.74f, bt * 0.24f, SMX_AMBER);
  uint16_t edge = smxRgb(92, 52, 4);
  smxCapsule(c.g, bx, by - bt * 1.10f, bx - bt * 1.14f, by + bt * 0.82f,
             c.s * 0.016f, edge);
  smxCapsule(c.g, bx, by - bt * 1.10f, bx + bt * 1.14f, by + bt * 0.82f,
             c.s * 0.016f, edge);
  smxCapsule(c.g, bx, by - bt * 0.42f, bx, by + bt * 0.22f, bt * 0.20f, SMX_INK);
  c.g.fillCircle(smxI(bx), smxI(by + bt * 0.50f), smxMax1(bt * 0.11f), SMX_INK);
}

// ============================================================
// Public API (frozen contract)
// ============================================================
static inline void drawSmiley2D(Adafruit_GFX &gfx, int index,
                                int16_t vx, int16_t vy, int16_t vw, int16_t vh,
                                SmileyState &st, uint32_t nowMs) {
  int idx = ((index % SMILEY_COUNT) + SMILEY_COUNT) % SMILEY_COUNT;
  SmxCtx c(gfx, vx, vy, vw, vh, smxBegin(st, idx, 0, nowMs));
  switch (idx) {
    case 0: smx2D_Wow(c); break;
    case 1: smx2D_Shock(c); break;
    case 2: smx2D_Lol(c); break;
    case 3: smx2D_Oops(c); break;
    case 4: smx2D_Poker(c); break;
    case 5: smx2D_Boss(c); break;
    case 6: smx2D_Thumb(c); break;
    case 7: smx2D_Wave(c); break;
    case 8: smx2D_Cold(c); break;
    default: smx2D_Alert(c); break;
  }
}

static inline void drawSmiley3D(Adafruit_GFX &gfx, int index,
                                int16_t vx, int16_t vy, int16_t vw, int16_t vh,
                                SmileyState &st, uint32_t nowMs) {
  int idx = ((index % SMILEY_COUNT) + SMILEY_COUNT) % SMILEY_COUNT;
  SmxCtx c(gfx, vx, vy, vw, vh, smxBegin(st, idx, 1, nowMs));
  switch (idx) {
    case 0: smx3D_Wow(c); break;
    case 1: smx3D_Shock(c); break;
    case 2: smx3D_Lol(c); break;
    case 3: smx3D_Chill(c); break;
    case 4: smx3D_Heart(c); break;
    case 5: smx3D_Boss(c); break;
    case 6: smx3D_Dizzy(c); break;
    case 7: smx3D_Go(c); break;
    case 8: smx3D_Party(c); break;
    default: smx3D_Alert(c); break;
  }
}

#endif  // SMILEYS_H
