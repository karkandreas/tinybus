// The goal animation: our own drawing, made of circles, boxes, lines and triangles. No pictures and no film
#pragma once
#include "tinybus_screens.h"

namespace tinybus {

static constexpr int GOAL_MS = 11000;      // how long it lasts, before the ordinary goal picture
static constexpr int GOAL_ROUND = 16000;  // both of them. Twice for the clubs you follow, since you may look up late

namespace goal_art {
inline float ease(float t) { return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }
inline float part(int ms, int from, int to) { return ms <= from ? 0 : ms >= to ? 1 : (float) (ms - from) / (to - from); }
inline uint32_t noise(uint32_t n) { n ^= n << 13; n ^= n >> 17; n ^= n << 5; return n * 2654435761u; }
inline int r(float v) { return (int) std::lround(v); }
inline bool near(uint32_t a, uint32_t b) {
  int d = 0;
  for (int s : {0, 8, 16}) d += std::abs((int) (a >> s & 255) - (int) (b >> s & 255));
  return d < 150;
}
// An arm or a leg
template<class L> void limb(L &l, float x1, float y1, float x2, float y2, int w, uint32_t c) {
  int n = std::max(1, r(std::max(std::abs(x2 - x1), std::abs(y2 - y1)) / std::max(1, w / 2)));
  for (int i = 0; i <= n; i++) l.dot(r(x1 + (x2 - x1) * i / n), r(y1 + (y2 - y1) * i / n), w, c);
}
template<class L> void ball(L &l, float x, float y, float size, float turn) {
  l.dot(r(x), r(y), r(size), 0xFFFFFF);
  int s = std::max(1, r(size * 0.3f));
  l.dot(r(x + std::cos(turn) * size * 0.18f), r(y + std::sin(turn) * size * 0.18f), s, 0x202020);
  for (int i = 0; i < 5; i++) {
    float a = turn + i * 1.2566f;
    l.dot(r(x + std::cos(a) * size * 0.78f), r(y + std::sin(a) * size * 0.78f), std::max(1, r(size * 0.17f)), 0x202020);
  }
}
struct Man {
  uint32_t skin, hair, shirt, sleeve, shorts;
};
// Feet at x, y. k = size, arms = 0 down, 1 up in the air
template<class L> void man(L &l, float x, float y, float k, float arms, float kick, const Man &m, uint32_t edge) {
  auto one = [&](int more, bool flat) {
    auto c = [&](uint32_t v) { return flat ? edge : v; };
    float hip = y - 30 * k, neck = y - 62 * k;
    for (int s : {-1, 1}) {
      float fx = x + s * (8 + kick * 7) * k, fy = y - kick * 9 * k;
      limb(l, x + s * 6 * k, hip, fx, fy - 4 * k, r(5 * k) + more, c(m.skin));
      limb(l, (x + s * 6 * k + fx) / 2, (hip + fy) / 2 + 2 * k, fx, fy - 5 * k, r(5 * k) + more, c(m.sleeve));
      limb(l, fx, fy - 2 * k, fx + s * 4 * k, fy - 1 * k, r(4 * k) + more, c(0x202020));
    }
    for (int s : {-1, 1}) {
      float a = -0.9f + arms * 2.1f, ex = x + s * (12 + 10 * std::cos(a)) * k, ey = neck + (6 - 15 * std::sin(a)) * k;
      float hx = ex + s * (arms * 3 + 2) * k, hy = ey - (arms * 2 - 1) * 14 * k;
      limb(l, ex, ey, hx, hy, r(4 * k) + more, c(m.skin));
      limb(l, x + s * 10 * k, neck + 6 * k, ex, ey, r(5.5f * k) + more, c(m.sleeve));
    }
    l.box(r(x - 13 * k) - more, r(hip - 6 * k) - more, r(26 * k) + 2 * more, r(13 * k) + 2 * more, c(m.shorts));
    l.box(r(x - 13 * k) - more, r(neck + 3 * k) - more, r(26 * k) + 2 * more, r(25 * k) + 2 * more, c(m.shirt));
    l.dot(r(x - 7 * k), r(neck + 5 * k), r(6 * k) + more, c(m.shirt));
    l.dot(r(x + 7 * k), r(neck + 5 * k), r(6 * k) + more, c(m.shirt));
    l.dot(r(x), r(neck - 14 * k), r(14 * k) + more, c(m.hair));
    if (flat) return;
    l.dot(r(x), r(neck - 11 * k), r(12 * k), m.skin);
    for (int s : {-1, 1}) l.dot(r(x + s * 5 * k), r(neck - 13 * k), std::max(1, r(1.8f * k)), 0x202020);
    l.dot(r(x), r(neck - 5 * k), r(4.5f * k), 0x5A1414);  // shouting
    l.box(r(x - 4 * k), r(neck - 10 * k), r(8 * k), r(3 * k), 0xFFFFFF);
  };
  one(3, true);
  one(0, false);
}
}  // namespace goal_art

// ms = time since the goal came on the screen. b is the ordinary goal picture: who, the score and the colour
template<class L> void goal_show(L &l, const Picture &b, int ms) {
  using namespace goal_art;
  auto F = [&](uint32_t v) { return dim(v, b.light); };
  struct Dimmed {
    L &l;
    int light;
    void dot(int x, int y, int r, uint32_t c) { l.dot(x, y, r, dim(c, light)); }
    void fill(uint32_t c) { l.fill(dim(c, light)); }
    void box(int x, int y, int w, int h, uint32_t c) { l.box(x, y, w, h, dim(c, light)); }
    void stroke(int a, int b, int c, int d, uint32_t v) { l.stroke(a, b, c, d, dim(v, light)); }
    void wedge(int a, int b, int c, int d, int e, int f, uint32_t v) { l.wedge(a, b, c, d, e, f, dim(v, light)); }
  } p{l, b.light};
  const bool bright = ink_on(b.c5) == 0;  // a light colour needs dark text
  const uint32_t club = b.c5, other = bright ? 0x28344E : 0xFFFFFF;
  const float hx = 84, hy = 98;  // where the ball hits the net
  float wipe = part(ms, 1750, 2250);
  if (wipe < 1) {
    // The stand, the grass and the goal
    p.fill(0x0B1226);
    for (int i = 0; i < 90; i++) {
      uint32_t n = noise(i * 7919 + 13);
      int row = i / 18, x = (i % 18) * 14 + (row % 2) * 7 - 2, y = 14 + row * 13;
      if (ms > 1000) y -= std::max(0, r(4 * std::sin(ms / 70.0f + n % 7)));
      p.dot(x, y, 5, n % 3 == 0 ? dim(other, 55) : dim(club, 45 + n % 30));
    }
    p.box(0, 76, 240, 7, 0x1B2747);
    for (int i = 0; i < 4; i++) p.box(0, 168 + i * 18, 240, 18, i % 2 ? 0x1E8A3C : 0x249A46);
    float hit = part(ms, 1000, 1010), age = std::max(0, ms - 1000) / 1000.0f;
    float deep = hit * (0.62f * std::exp(-3.0f * age) * std::cos(age * 16) + 0.16f);
    auto net = [&](float x, float y, int &ox, int &oy) {
      float d = ((x - hx) * (x - hx) + (y - hy) * (y - hy)) / 1500.0f, k = deep * std::exp(-d);
      ox = r(x + (hx - x) * k + (hx < 120 ? -14 : 14) * k), oy = r(y + (hy - y) * k + 9 * k);
    };
    int nx[13][9], ny[13][9];
    for (int i = 0; i <= 12; i++)
      for (int j = 0; j <= 8; j++) net(42 + i * 13, 66 + j * 12.75f, nx[i][j], ny[i][j]);
    for (int i = 0; i <= 12; i++)
      for (int j = 0; j <= 8; j++) {
        if (i < 12) p.stroke(nx[i][j], ny[i][j], nx[i + 1][j], ny[i + 1][j], 0x8C98B4);
        if (j < 8) p.stroke(nx[i][j], ny[i][j], nx[i][j + 1], ny[i][j + 1], 0x8C98B4);
      }
    float fly = part(ms, 350, 1000), q = 1 - (1 - fly) * (1 - fly), drop = ease(part(ms, 1150, 1600));
    bool behind = fly >= 1;
    float bx = 76 + (hx - 76) * q - 24 * std::sin(q * 3.1416f), by = 214 + (hy - 226) * q - 20 * std::sin(q * 3.1416f) + drop * 62;
    if (behind) ball(p, bx - 4, by, 9, 9.0f);
    for (int x : {38, 197}) p.box(x, 62, 6, 110, 0xFFFFFF);
    p.box(38, 60, 165, 6, 0xFFFFFF);
    // The goalkeeper goes the right way, but too low
    float dive = ease(part(ms, 620, 1120));
    float kx = 124 - 22 * dive, ky = 166 - 16 * std::sin(dive * 2.2f);
    const uint32_t kit = near(club, 0xB8E03A) ? 0xFF7FB0 : 0xB8E03A;
    float lean = dive * 1.25f, sx = std::sin(lean), sy = std::cos(lean);
    for (int s : {-1, 1}) limb(p, kx + s * 4 * sy, ky - 12, kx + s * 6 + sx * 24, ky + 2 - sx * 6, 4, 0x202020);
    limb(p, kx, ky - 14, kx - sx * 20, ky - 14 - sy * 20, 9, kit);
    for (int s : {-1, 1}) {
      float ax = kx - sx * 20 + s * 5 * sy, ay = ky - 14 - sy * 20 + s * 3 * sx;
      limb(p, ax, ay, ax + s * 12 * sy - sx * 20, ay - 6 - 8 * dive, 4, kit);
      p.dot(r(ax + s * 12 * sy - sx * 20), r(ay - 6 - 8 * dive), 5, 0xFFFFFF);
    }
    p.dot(r(kx - sx * 36), r(ky - 14 - sy * 36), 9, 0xC07850);
    p.dot(r(kx - sx * 39 + sy * 1), r(ky - 15 - sy * 39), 7, 0x3A2418);
    if (!behind) {
      p.dot(r(76 + (hx - 76) * q), r(232 - 50 * q), r(14 - 9 * q), 0x17652D);  // its shadow
      ball(p, bx, by, 27 - 18 * q, ms / 90.0f);
    }
    if (wipe > 0) {
      int big = r(8 + 200 * wipe * wipe);
      p.dot(r(hx), r(hy), big + 8, 0xFFFFFF);
      p.dot(r(hx), r(hy), big, club);
    }
    if (wipe <= 0) return;
  }
  if (wipe < 1) return;
  // The party: rays, three team mates jumping, and confetti
  int t = ms - 2250;
  p.fill(club);
  uint32_t ray = dim(club, bright ? 86 : 80);
  for (int i = 0; i < 10; i++) {
    float a = i * 0.62832f + t / 2600.0f, c = a + 0.31416f;
    p.wedge(120, 128, r(120 + 190 * std::cos(a)), r(128 + 190 * std::sin(a)), r(120 + 190 * std::cos(c)), r(128 + 190 * std::sin(c)), ray);
  }
  auto jump = [&](float late) { return std::abs(std::sin((t / 1000.0f - late) * 5.2f)); };
  float in = ease(part(t, 0, 380));
  const uint32_t rim = bright ? 0x202020 : 0xFFFFFF;
  const Man men[3] = {{0xF0C4A0, 0x8A5A2C, club, other, other}, {0x7A4A30, 0x1E1410, club, other, other}, {0xC07850, 0x2A1A12, club, other, other}};
  float a = jump(0.16f), c = jump(0.32f), m = jump(0);
  man(p, 62 - 70 * (1 - in), 194 - 12 * a, 0.82f, 0.55f + 0.45f * a, a, men[0], rim);
  man(p, 178 + 70 * (1 - in), 194 - 12 * c, 0.82f, 0.55f + 0.45f * c, c, men[1], rim);
  man(p, 120, 200 + 110 * (1 - in) - 14 * m, 0.95f, 0.6f + 0.4f * m, m, men[2], rim);
  for (int i = 0; i < 46; i++) {
    uint32_t n = noise(i * 104729 + 71);
    float speed = 62 + n % 55, y = std::fmod(t * speed / 1000 + n / 977 % 270, 270.0f) - 15;
    if (t * speed / 1000 + n / 977 % 270 < 270 && t < 500 && y > 120) continue;
    int x = r(n / 31 % 240 + 7 * std::sin(t / 260.0f + i)), flat = std::abs(r(6 * std::sin(t / 150.0f + i * 1.7f)));
    static constexpr uint32_t PAPER[4] = {0xFFFFFF, 0xFFC800, 0xFF7FB0, 0x4AC8FF};
    p.box(x, r(y), 5, 2 + flat, i % 5 == 0 ? dim(club, 50) : PAPER[i % 4]);
  }
  // The text stands on a dark edge, so it can be read from across the room
    int pop = t < 130 ? 10 : t < 240 ? -4 : 0;
  auto sign = [&](int y, const std::string &s) {
    uint32_t edge = bright ? 0xFFFFFF : 0x202020;
    for (int dx : {-3, 3})
      for (int dy : {-3, 3}) l.text(120 + dx, y + dy, LARGE, F(edge), s);
    l.text(120, y, LARGE, F(bright ? 0x202020 : 0xFFFFFF), s);
  };
  sign(40 + pop, b.t3);
  // Who scored, on a dark band, since this can be any match in the league
  std::string who = b.t4;
  int f = SMALL, most = 2 * (int) std::sqrt(112.0 * 112 - 54 * 54) - 20;
  if (l.width(f, who) > most) f = TINY;
  if (l.width(f, who) > most) {
    while (!who.empty() && l.width(f, who + "…") > most) drop_last_char(who);
    who += "…";
  }
  if (!who.empty()) {
    int w = l.width(f, who) + 20;
    p.box(120 - w / 2, 66, w, 27, bright ? 0x202020 : 0xFFFFFF);
    l.text(120, 79, f, F(bright ? 0xFFFFFF : 0x202020), who);
  }
  if (t > 300) sign(208, b.t2);
}
}  // namespace tinybus
