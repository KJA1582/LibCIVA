#ifndef SIXEL_H
#define SIXEL_H

// For MSFS so IntelliSense doesn't crap out
#ifndef __INTELLISENSE__
#ifndef MODULE_EXPORT
#define MODULE_EXPORT __attribute__((visibility("default")))
#define MODULE_WASM_MODNAME(mod) __attribute__((import_module(mod)))
#endif
#else
#define MODULE_EXPORT
#define MODULE_WASM_MODNAME(mod)
#define __attribute__(x)
#define __restrict__
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include <libciva.h>

// Output size relative to the 960 unit wide design
#ifndef SIXEL_SCALE_PERCENT
#define SIXEL_SCALE_PERCENT 70
#endif

namespace sixel {

using Export = libciva::VarManager::UnitExport;

constexpr int PCT = SIXEL_SCALE_PERCENT;
constexpr int DESIGN_W = 960;
constexpr int CDU_H = 750;
constexpr int MSU_H = 300;
constexpr int CDU_Y = MSU_H + 10;
constexpr int DESIGN_H = CDU_Y + CDU_H;

constexpr int sc(const int v) { return v * PCT / 100; }

// Text pixel sizes: small, normal, large
constexpr int TS = (PCT + 20) / 35;
constexpr int TT = TS > 1 ? TS / 2 : 1;
constexpr int TL = TS + (TS + 1) / 2;

// Legend right of the panels, 28 characters wide
constexpr int LEGEND_X = DESIGN_W + 30;
constexpr int LEGEND_W = (28 * 6 * TS) * 100 / PCT + 10;

constexpr int W = sc(LEGEND_X + LEGEND_W);
constexpr int H = sc(DESIGN_H);

// Segment digit, design units
constexpr int DW = 44;
constexpr int DH = 76;
constexpr int T = 8;
constexpr int VH = (DH - 3 * T) / 2;
constexpr int PITCH = 58;

enum Col : uint8_t {
  BG,
  PANEL,
  PANEL_DARK,
  DARK,
  LIT,
  DIM,
  BTN,
  BTN_EDGE,
  AMBER,
  RED,
  GREEN,
  GREEN_OFF,
  RED_OFF,
  TEXT,
  KNOB,
  KNOB_EDGE,
  FG,
  COUNT
};

constexpr uint8_t PAL[COUNT][3] = {
    {16, 16, 18},    {184, 186, 192}, {120, 122, 128}, {26, 24, 26},    {255, 170, 0},   {52, 38, 12},
    {242, 242, 238}, {110, 100, 80},  {255, 184, 20},  {215, 30, 30},   {40, 205, 80},   {120, 170, 128},
    {172, 102, 102}, {24, 24, 24},    {240, 240, 243}, {140, 140, 148}, {200, 200, 205},
};

// a b c d e f g, then L and R
constexpr uint8_t SEG[12] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x38, 0x50};

// 5x7 font: A-Z, 0-9, slash, hyphen
constexpr uint8_t FONT[41][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
    {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}, {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00},
    {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}, {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C},
};

constexpr int glyphIndex(char ch) {
  if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 32);
  if (ch >= 'A' && ch <= 'Z') return ch - 'A';
  if (ch >= '0' && ch <= '9') return 26 + (ch - '0');
  if (ch == '/') return 36;
  if (ch == '-') return 37;
  if (ch == ':') return 38;
  if (ch == '+') return 39;
  if (ch == '.') return 40;
  return -1;
}

inline bool bit(const uint32_t v, const int n) { return ((v >> n) & 1u) != 0; }

struct Pt {
  int x, y;
};

// Degrees clockwise from up
inline Pt polar(const int cx, const int cy, const double r, const double deg) {
  const double a = deg * libciva::DEG2RAD;
  return {cx + static_cast<int>(std::lround(r * std::sin(a))), cy - static_cast<int>(std::lround(r * std::cos(a)))};
}

struct Canvas {
  std::vector<uint8_t> px = std::vector<uint8_t>(W * H, BG);
  // Vertical origin of the design space functions
  int oy = 0;

  // Pixel space
  void prect(int x, int y, int w, int h, uint8_t c) {
    for (int j = (std::max)(0, y); j < (std::min)(H, y + h); j++)
      for (int i = (std::max)(0, x); i < (std::min)(W, x + w); i++) px[j * W + i] = c;
  }

  // Design space
  void rect(int x, int y, int w, int h, uint8_t c) {
    prect(sc(x), sc(y + oy), sc(x + w) - sc(x), sc(y + oy + h) - sc(y + oy), c);
  }

  void disc(int cx, int cy, int r, uint8_t c) {
    const int X = sc(cx), Y = sc(cy + oy), R = (std::max)(1, sc(r));
    for (int j = (std::max)(0, Y - R); j <= (std::min)(H - 1, Y + R); j++)
      for (int i = (std::max)(0, X - R); i <= (std::min)(W - 1, X + R); i++)
        if ((i - X) * (i - X) + (j - Y) * (j - Y) <= R * R) px[j * W + i] = c;
  }

  void line(int x0, int y0, int x1, int y1, int r, uint8_t c) {
    const int n = (std::max)(std::abs(x1 - x0), std::abs(y1 - y0)) / (std::max)(1, r / 2) + 1;
    for (int i = 0; i <= n; i++) disc(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, c);
  }

  // Pixel space, top left
  void glyphs(int x, int y, const char *s, uint8_t c, int ps) {
    for (; *s; s++, x += 6 * ps) {
      const int g = glyphIndex(*s);
      if (g < 0) continue;
      for (int r = 0; r < 7; r++)
        for (int b = 0; b < 5; b++)
          if ((FONT[g][r] >> (4 - b)) & 1) prect(x + b * ps, y + r * ps, ps, ps, c);
    }
  }

  // Centered on the design coordinate
  void text(int cx, int cy, const char *s, uint8_t c, int ps) {
    const int n = static_cast<int>(std::strlen(s));
    glyphs(sc(cx) - (n * 6 * ps - ps) / 2, sc(cy + oy) - 7 * ps / 2, s, c, ps);
  }

  // Left aligned at design x, centered on design y
  void textLeft(int x, int cy, const char *s, uint8_t c, int ps) { glyphs(sc(x), sc(cy + oy) - 7 * ps / 2, s, c, ps); }

  void digit(int x, int y, uint8_t code) {
    const int geo[7][4] = {
        {T, 0, DW - 2 * T, T},  {DW - T, T, T, VH}, {DW - T, 2 * T + VH, T, VH}, {T, DH - T, DW - 2 * T, T},
        {0, 2 * T + VH, T, VH}, {0, T, T, VH},      {T, T + VH, DW - 2 * T, T},
    };
    const uint8_t s = code < 12 ? SEG[code] : 0;
    for (int i = 0; i < 7; i++) rect(x + geo[i][0], y + geo[i][1], geo[i][2], geo[i][3], (s >> i) & 1 ? LIT : DIM);
  }

  void mark(int x, int y, bool top, bool on) { rect(x + DW + 3, y + (top ? 4 : DH - 10), 8, 8, on ? LIT : DIM); }

  void button(int x, int y, int w, int h, uint8_t c) {
    rect(x, y, w, h, BTN_EDGE);
    rect(x + 4, y + 4, w - 8, h - 8, c);
  }

  void screw(int cx, int cy) {
    disc(cx, cy, 22, KNOB_EDGE);
    disc(cx, cy, 18, KNOB);
    rect(cx - 2, cy - 14, 4, 28, KNOB_EDGE);
  }

  // Diagonal: low left and high right only
  void frame(int y, int h, bool diagonal = false) {
    rect(0, y, DESIGN_W, h, PANEL);
    rect(0, y, 62, h, PANEL_DARK);
    rect(898, y, 62, h, PANEL_DARK);
    screw(28, y + h - 95);
    screw(930, y + 95);
    if (!diagonal) {
      screw(28, y + 95);
      screw(930, y + h - 95);
    }
  }

  void knob(int cx, int cy, double deg) {
    disc(cx, cy, 82, KNOB_EDGE);
    disc(cx, cy, 78, KNOB);
    disc(cx, cy, 50, KNOB_EDGE);
    disc(cx, cy, 46, KNOB);
    const Pt a = polar(cx, cy, 52, deg);
    const Pt b = polar(cx, cy, 72, deg);
    line(a.x, a.y, b.x, b.y, 6, TEXT);
  }
};

inline void renderCDU(Canvas &cv, const Export &u, const bool blinkOn) {
  const uint32_t l = u.displayLeft;
  const uint32_t r = u.displayRight;
  const uint32_t ind = u.indicators;

  uint8_t lc[5], rc[6];
  for (int i = 0; i < 5; i++) lc[i] = (l >> (4 * i)) & 0xF;
  rc[0] = (l >> 24) & 0xF;
  rc[1] = (l >> 28) & 0xF;
  for (int i = 2; i < 6; i++) rc[i] = (r >> (4 * (i - 2))) & 0xF;
  uint8_t from = (r >> 16) & 0xF;
  uint8_t to = (r >> 20) & 0xF;
  if (bit(ind, 9) && !blinkOn) from = 15;
  if (bit(ind, 10) && !blinkOn) to = 15;

  cv.oy = CDU_Y;
  cv.frame(0, CDU_H);

  // Main displays
  const int dy = 47;
  const int leftX = 100;
  const int rightX = 485;
  cv.rect(80, 28, 360, 114, DARK);
  cv.rect(465, 28, 420, 114, DARK);
  for (int i = 0; i < 5; i++) cv.digit(leftX + i * PITCH, dy, lc[i]);
  for (int i = 0; i < 6; i++) cv.digit(rightX + i * PITCH, dy, rc[i]);

  cv.mark(leftX + 1 * PITCH, dy, true, bit(l, 20));
  cv.mark(leftX + 2 * PITCH, dy, false, bit(l, 22));
  cv.mark(leftX + 3 * PITCH, dy, false, bit(l, 23));
  cv.mark(leftX + 4 * PITCH, dy, true, bit(l, 21));
  cv.mark(rightX + 2 * PITCH, dy, true, bit(r, 24));
  cv.mark(rightX + 4 * PITCH, dy, false, bit(r, 27));
  cv.mark(rightX + 5 * PITCH, dy, true, bit(r, 25));

  cv.text(420, 64, "N", bit(r, 28) ? LIT : DIM, TS);
  cv.text(420, 104, "S", bit(r, 29) ? LIT : DIM, TS);
  cv.text(862, 64, "E", bit(r, 30) ? LIT : DIM, TS);
  cv.text(862, 104, "W", bit(r, 31) ? LIT : DIM, TS);

  // Lamp buttons
  struct Lamp {
    int x, w;
    int bitNo;
    uint8_t color;
    const char *l1;
    const char *l2;
  };
  static const Lamp lamps[] = {
      {92, 86, 2, AMBER, "HOLD", nullptr},   {210, 87, 3, AMBER, "RE-", "MOTE"},  {362, 128, 4, AMBER, "INSERT", nullptr},
      {555, 86, 5, AMBER, "ALERT", nullptr}, {672, 86, 6, AMBER, "BAT", nullptr}, {790, 86, 7, RED, "WARN", nullptr},
  };
  for (const Lamp &b : lamps) {
    cv.button(b.x, 170, b.w, 85, bit(ind, b.bitNo) ? b.color : static_cast<uint8_t>(BTN));
    const int cx = b.x + b.w / 2;
    if (b.l2) {
      cv.text(cx, 200, b.l1, TEXT, TS);
      cv.text(cx, 224, b.l2, TEXT, TS);
    } else {
      cv.text(cx, 213, b.l1, TEXT, TS);
    }
  }

  // Waypoint thumb wheel
  cv.rect(110, 275, 175, 90, DARK);
  cv.rect(150, 316, 95, 8, PANEL_DARK);
  const char wp[2] = {static_cast<char>('0' + u.waypointSelectorPos % 10), 0};
  cv.text(198, 293, wp, BTN, TL);

  // FROM / TO
  cv.rect(358, 275, 142, 115, DARK);
  cv.digit(372, 294, from);
  cv.digit(434, 294, to);
  const char *fromTxt = "FROM";
  for (int i = 0; i < 4; i++) {
    const char s[2] = {fromTxt[i], 0};
    cv.text(337, 298 + i * 24, s, TEXT, TS);
  }
  cv.text(518, 322, "T", TEXT, TS);
  cv.text(518, 346, "O", TEXT, TS);

  // WPT CHG
  cv.button(418, 412, 87, 88, bit(ind, 8) ? AMBER : BTN);
  cv.text(461, 440, "WY PT", TEXT, TS);
  cv.text(461, 466, "CHG", TEXT, TS);

  // Keypad
  struct Key {
    int x, y, w;
    const char *main;
    const char *up;
    const char *down;
    const char *left;
    const char *right;
  };
  static const Key keys[] = {
      {555, 298, 86, "1", nullptr, nullptr, nullptr, nullptr},      {672, 298, 86, "2", "N", nullptr, nullptr, nullptr},
      {790, 298, 86, "3", nullptr, nullptr, nullptr, nullptr},      {555, 410, 86, "4", nullptr, nullptr, "W", nullptr},
      {672, 410, 86, "5", nullptr, nullptr, nullptr, nullptr},      {790, 410, 86, "6", nullptr, nullptr, nullptr, "E"},
      {555, 520, 86, "7", nullptr, "L/L", nullptr, nullptr},        {672, 520, 86, "8", nullptr, "S", nullptr, nullptr},
      {790, 520, 86, "9", nullptr, "DME", nullptr, nullptr},        {552, 632, 86, "0", nullptr, nullptr, nullptr, nullptr},
      {695, 632, 130, "CLEAR", nullptr, nullptr, nullptr, nullptr},
  };
  for (const Key &k : keys) {
    cv.button(k.x, k.y, k.w, 88, BTN);
    const int cx = k.x + k.w / 2;
    const int cy = k.y + 44;
    int mx = cx, my = cy;
    if (k.up) {
      my += 8;
      cv.text(cx, cy - 24, k.up, TEXT, TS);
    }
    if (k.down) {
      my -= 8;
      cv.text(cx, cy + 26, k.down, TEXT, TS);
    }
    if (k.left) {
      mx += 10;
      cv.text(cx - 26, cy, k.left, TEXT, TS);
    }
    if (k.right) {
      mx -= 10;
      cv.text(cx + 26, cy, k.right, TEXT, TS);
    }
    cv.text(mx, my, k.main, TEXT, std::strlen(k.main) > 1 ? TS : TL);
  }

  // Data selector
  const int kx = 175;
  const int ky = 545;
  const struct {
    int x, y;
    const char *l1;
    const char *l2;
  } sel[8] = {
      {115, 650, "TK/GS", nullptr}, {55, 576, "HDG", "DA"},           {60, 510, "XTK", "TKE"},
      {97, 463, "POS", nullptr},    {185, 418, "WAY", "PT"},          {305, 463, "DIS/TIME", nullptr},
      {318, 518, "WIND", nullptr},  {355, 580, "DSRTK/STS", nullptr},
  };
  for (int i = 0; i < 8; i++) {
    const Pt t = polar(kx, ky, 95, 216 + 36 * i);
    cv.disc(t.x, t.y, 4, TEXT);
    if (sel[i].l2) {
      cv.text(sel[i].x, sel[i].y - 12, sel[i].l1, TEXT, TS);
      cv.text(sel[i].x, sel[i].y + 12, sel[i].l2, TEXT, TS);
    } else {
      cv.text(sel[i].x, sel[i].y, sel[i].l1, TEXT, TS);
    }
  }
  cv.knob(kx, ky, 216 + 36 * (std::min)(static_cast<int>(u.dataSelectorPos), 7));
  cv.text(kx, ky, "DIM", TEXT, TS);

  // AUTO / MAN / TEST
  cv.text(258, 645, "AUTO", TEXT, TS);
  cv.text(452, 645, "MAN", TEXT, TS);
  // One switch: the handle points to AUTO or MAN, pressing it is TEST
  cv.line(365, 705, bit(u.autoManPos, 0) ? 322 : 408, 668, 8, TEXT);
  cv.disc(365, 705, 36, KNOB_EDGE);
  cv.disc(365, 705, 32, bit(u.autoManPos, 1) ? AMBER : KNOB);
  cv.text(365, 705, "TEST", TEXT, TT);
}

inline void renderMSU(Canvas &cv, const Export &u) {
  cv.oy = 0;
  const int y0 = 0;
  cv.rect(0, MSU_H, DESIGN_W, 10, DARK);
  cv.frame(y0, MSU_H, true);

  const int kx = 250;
  const int ky = y0 + 170;
  const char *names[5] = {"OFF", "STBY", "ALIGN", "NAV", "ATT"};
  for (int i = 0; i < 5; i++) {
    const double a = 280 + 40 * i;
    const Pt t = polar(kx, ky, 95, a);
    cv.disc(t.x, t.y, 4, TEXT);
    const Pt p = polar(kx, ky, 128, a);
    cv.text(p.x, p.y, names[i], TEXT, TS);
  }
  cv.knob(kx, ky, 280 + 40 * (std::min)(static_cast<int>(u.modeSelectorPos), 4));

  cv.disc(625, y0 + 165, 54, BTN_EDGE);
  cv.disc(625, y0 + 165, 50, bit(u.indicators, 1) ? GREEN : GREEN_OFF);
  cv.text(625, y0 + 235, "READY NAV", TEXT, TS);
  cv.disc(805, y0 + 165, 54, BTN_EDGE);
  cv.disc(805, y0 + 165, 50, bit(u.indicators, 0) ? RED : RED_OFF);
  cv.text(805, y0 + 235, "BAT", TEXT, TS);
}

inline std::string encode(const std::vector<uint8_t> &px) {
  std::string out = "\033Pq\"1;1;" + std::to_string(W) + ";" + std::to_string(H);
  for (int c = 0; c < COUNT; c++) {
    out += "#" + std::to_string(c) + ";2;" + std::to_string(PAL[c][0] * 100 / 255) + ";" + std::to_string(PAL[c][1] * 100 / 255) +
           ";" + std::to_string(PAL[c][2] * 100 / 255);
  }

  std::vector<uint8_t> bits(COUNT * W);
  for (int y0 = 0; y0 < H; y0 += 6) {
    std::fill(bits.begin(), bits.end(), static_cast<uint8_t>(0));
    bool used[COUNT] = {};
    for (int b = 0; b < 6 && y0 + b < H; b++) {
      for (int x = 0; x < W; x++) {
        const int c = px[(y0 + b) * W + x];
        bits[c * W + x] |= static_cast<uint8_t>(1 << b);
        used[c] = true;
      }
    }
    for (int c = 0; c < COUNT; c++) {
      if (!used[c]) continue;
      const uint8_t *row = bits.data() + c * W;
      out += "#" + std::to_string(c);
      for (int x = 0; x < W;) {
        int n = 1;
        while (x + n < W && row[x + n] == row[x]) n++;
        const char ch = static_cast<char>(63 + row[x]);
        if (n > 3) out += "!" + std::to_string(n) + ch;
        else
          out.append(n, ch);
        x += n;
      }
      out += '$';
    }
    out += '-';
  }
  out += "\033\\";
  return out;
}

inline void init() {
#ifdef _WIN32
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode = 0;
  if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
  std::fputs("\033[2J\033[?25l", stdout);
}

inline void shutdown() { std::fputs("\033[?25h", stdout); }

inline void renderLegend(Canvas &cv) {
  cv.oy = 0;
  static const struct {
    const char *key;
    const char *action;
  } rows[] = {
      {"Data Entry", "Numpad"},
      {"Mode Knob", "Arrow left/right"},
      {"Data Knob", "Arrow up/down"},
      {"WPT Sel", "Numpad +/-"},
      {"INSERT", "Numpad enter"},
      {"TEST", "T"},
      {"DME LL", "L"},
      {"DME FREQ", "F"},
      {"CLEAR", "DEL"},
      {"WPT CHG", "W"},
      {"HOLD", "H"},
      {"AUTO/MAN", "A"},
      {"REMOTE", "R"},
      {"INST ALIGN", "I"},
      {"AC POWER", "P"},
      {"SB Import", "U"},
      {"SAVE STATE", "S"},
      {"LOAD STATE", "X"},
  };

  int y = 60;
  for (const auto &r : rows) {
    std::string line = r.key;
    line.resize(10, ' ');
    line += ": ";
    line += r.action;
    cv.textLeft(LEGEND_X, y, line.c_str(), FG, TS);
    y += 28;
  }
}

// time is seconds, used for FROM/TO blink. Unchanged frames are skipped.
inline void draw(const Export &u, const double time) {
  static std::vector<uint8_t> prev;

  Canvas cv;
  renderCDU(cv, u, std::fmod(time, 1.0) < 0.5);
  renderMSU(cv, u);
  renderLegend(cv);

  if (cv.px == prev) return;
  prev = cv.px;

  const std::string s = "\033[H" + encode(cv.px);
  std::fwrite(s.data(), 1, s.size(), stdout);
  std::fflush(stdout);
}

} // namespace sixel

#endif
