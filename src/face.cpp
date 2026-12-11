





#include "face.h"
#include <math.h>

namespace face {


static int CORE[3] = {205, 236, 255};               
static int GLOW[3] = {70, 165, 255};                
static const float GLOW_SIZE   = 7.0f;              
static const float GLOW_POWER  = 0.0f;              
static const int   MARGIN_PX   = 4;                 
static const int   BG_IN[3]    = {0, 0, 0};       
static const int   BG_OUT[3]   = {0, 0, 0};

static const int Q = 16;                            
static const int MARGIN_Q = MARGIN_PX * Q;
static const int CELL = 4;                          
static const int REFINE_Q = 4 * Q;                  
static const int EDGE_Q = 3 * Q;                    
static const int GW = W / CELL + 1, GH = (H + CELL - 1) / CELL + 1;
static const int BAND = 8;                          


enum Type : uint8_t { CAPSULE, DISC, RING, ARC, RBOX, RBOX_RING, HALF_DISC, HALF_DISC_UP, HEART, DROP, CRESCENT, LENS, STAR };
struct Shape {
  uint8_t type;
  int16_t x0, y0, x1, y1;   
  int32_t p[14];
  int64_t k;                
};
static const int MAX_SHAPES = 64;
static Shape shapes[MAX_SHAPES];
static int count = 0;

static inline int32_t q(float v) { return (int32_t)lroundf(v * Q); }

static Shape* add(uint8_t type, float x0, float y0, float x1, float y1) {
  if (count >= MAX_SHAPES) return nullptr;
  Shape* s = &shapes[count++];
  s->type = type; s->k = 0;
  s->x0 = (int16_t)floorf(x0) - MARGIN_PX; s->y0 = (int16_t)floorf(y0) - MARGIN_PX;
  s->x1 = (int16_t)ceilf(x1) + MARGIN_PX;  s->y1 = (int16_t)ceilf(y1) + MARGIN_PX;
  return s;
}


static void setCapsule(Shape* s, int o, float ax, float ay, float bx, float by, float r) {
  int32_t bax = q(bx) - q(ax), bay = q(by) - q(ay);
  s->p[o] = q(ax); s->p[o + 1] = q(ay); s->p[o + 2] = bax; s->p[o + 3] = bay; s->p[o + 4] = q(r);
  int32_t l = bax * bax + bay * bay;
  s->p[o + 5] = l;
  s->k = l > 0 ? ((int64_t)1 << 32) / l : 0;
}

void clear() { count = 0; }

void capsule(float ax, float ay, float bx, float by, float r) {
  if (Shape* s = add(CAPSULE, fminf(ax, bx) - r, fminf(ay, by) - r, fmaxf(ax, bx) + r, fmaxf(ay, by) + r))
    setCapsule(s, 0, ax, ay, bx, by, r);
}
void disc(float cx, float cy, float r) {
  if (Shape* s = add(DISC, cx - r, cy - r, cx + r, cy + r)) { s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r); }
}
void ring(float cx, float cy, float R, float w) {
  if (Shape* s = add(RING, cx - R - w, cy - R - w, cx + R + w, cy + R + w)) { s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(R); s->p[3] = q(w); }
}
void arc(float cx, float cy, float R, float a0, float a1, float w) {   
  Shape* s = add(ARC, cx - R - w, cy - R - w, cx + R + w, cy + R + w);
  if (!s) return;
  float r0 = a0 * (float)M_PI / 180.0f, r1 = a1 * (float)M_PI / 180.0f;
  s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(R); s->p[3] = q(w);
  s->p[4] = (int32_t)lroundf(cosf(r0) * 4096); s->p[5] = (int32_t)lroundf(sinf(r0) * 4096);   
  s->p[6] = (int32_t)lroundf(cosf(r1) * 4096); s->p[7] = (int32_t)lroundf(sinf(r1) * 4096);   
  s->p[8] = q(cx + R * cosf(r0)); s->p[9] = q(cy + R * sinf(r0));                              
  s->p[10] = q(cx + R * cosf(r1)); s->p[11] = q(cy + R * sinf(r1));
}
static void setRBox(Shape* s, float cx, float cy, float hw, float hh, float r) {
  s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(hw - r); s->p[3] = q(hh - r); s->p[4] = q(r);
}
void rbox(float cx, float cy, float hw, float hh, float r) {
  if (Shape* s = add(RBOX, cx - hw, cy - hh, cx + hw, cy + hh)) setRBox(s, cx, cy, hw, hh, r);
}
void rboxRing(float cx, float cy, float hw, float hh, float r, float w) {
  if (Shape* s = add(RBOX_RING, cx - hw - w, cy - hh - w, cx + hw + w, cy + hh + w)) { setRBox(s, cx, cy, hw, hh, r); s->p[5] = q(w); }
}
void halfDisc(float cx, float cy, float r, float rr) {
  if (Shape* s = add(HALF_DISC, cx - r, cy, cx + r, cy + r)) { s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r - rr); s->p[3] = q(rr); }
}
void halfDiscUp(float cx, float cy, float r, float rr) {
  if (Shape* s = add(HALF_DISC_UP, cx - r, cy - r, cx + r, cy)) { s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r - rr); s->p[3] = q(rr); }
}
void star(float cx, float cy, float r) {   
  if (Shape* s = add(STAR, cx - r, cy - r, cx + r, cy + r)) { s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r - 3); s->p[3] = q(3); }
}
void setColor(uint8_t cr, uint8_t cg, uint8_t cb, uint8_t gr, uint8_t gg, uint8_t gb) {
  CORE[0] = cr; CORE[1] = cg; CORE[2] = cb;
  GLOW[0] = gr; GLOW[1] = gg; GLOW[2] = gb;
}
void heart(float cx, float cy, float sz) {
  Shape* s = add(HEART, cx - sz * 0.62f, cy - sz * 0.55f, cx + sz * 0.62f, cy + sz * 0.55f);
  if (!s) return;
  s->p[0] = q(cx); s->p[1] = q(cy + sz * 0.5f); s->p[2] = q(sz);
  s->k = ((int64_t)4096 << 16) / s->p[2];          
}
void drop(float cx, float cy, float r) {
  Shape* s = add(DROP, cx - r, cy - r * 3.4f, cx + r, cy + r);
  if (!s) return;
  float r2 = r * 0.12f, h = r * 2.3f, b = (r - r2) / h, a = sqrtf(1 - b * b);
  s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r); s->p[3] = q(r2); s->p[4] = q(h);
  s->p[5] = (int32_t)lroundf(a * 4096); s->p[6] = (int32_t)lroundf(b * 4096); s->p[7] = q(a * h);
}
void crescent(float cx, float cy, float r) {
  if (Shape* s = add(CRESCENT, cx - r, cy - r, cx + r, cy + r)) {
    s->p[0] = q(cx); s->p[1] = q(cy); s->p[2] = q(r);
    s->p[3] = q(cx + r * 0.55f); s->p[4] = q(cy - r * 0.35f); s->p[5] = q(r * 0.85f);
  }
}
void lens(float cx, float cy, float hw, float hh) {
  if (Shape* s = add(LENS, cx - hw, cy - hh, cx + hw, cy + hh)) {
    setRBox(s, cx, cy, hw, hh, 12);
    setCapsule(s, 5, cx - 18, cy + 8, cx - 4, cy - 8, 2.5f);   
  }
}


static inline uint32_t isqrt(uint32_t n) {
  if (n == 0) return 0;
  uint32_t r = 0, b = 1u << ((31 - __builtin_clz(n)) & ~1u);   
  while (b) {
    if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1;
    b >>= 2;
  }
  return r;
}
static inline int32_t hyp(int32_t dx, int32_t dy) { return (int32_t)isqrt((uint32_t)(dx * dx) + (uint32_t)(dy * dy)); }
static inline int32_t imax(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t imin(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t iabs(int32_t a) { return a < 0 ? -a : a; }

static inline int32_t sdCapsule(const int32_t* p, int64_t k, int32_t x, int32_t y) {
  int32_t pax = x - p[0], pay = y - p[1];
  int32_t dot = pax * p[2] + pay * p[3], l = p[5];
  int32_t h;                                                     
  if (l == 0 || dot <= 0) h = 0;
  else if (dot >= l) h = 256;
  else h = (int32_t)(((int64_t)dot * k) >> 24);
  return hyp(pax - ((p[2] * h) >> 8), pay - ((p[3] * h) >> 8)) - p[4];
}
static inline int32_t sdRBox(const int32_t* p, int32_t x, int32_t y) {
  int32_t qx = iabs(x - p[0]) - p[2], qy = iabs(y - p[1]) - p[3];
  return hyp(imax(qx, 0), imax(qy, 0)) + imin(imax(qx, qy), 0) - p[4];
}

static IRAM_ATTR int32_t eval(const Shape& s, int32_t x, int32_t y) {
  const int32_t* p = s.p;
  switch (s.type) {
    case CAPSULE: return sdCapsule(p, s.k, x, y);
    case DISC:    return hyp(x - p[0], y - p[1]) - p[2];
    case RING:    return iabs(hyp(x - p[0], y - p[1]) - p[2]) - p[3];
    case ARC: {
      int32_t vx = x - p[0], vy = y - p[1];
      bool inside = (p[4] * vy - p[5] * vx) >= 0 && (vx * p[7] - vy * p[6]) >= 0;
      if (inside) return iabs(hyp(vx, vy) - p[2]) - p[3];
      return imin(hyp(x - p[8], y - p[9]), hyp(x - p[10], y - p[11])) - p[3];
    }
    case RBOX:      return sdRBox(p, x, y);
    case RBOX_RING: return iabs(sdRBox(p, x, y)) - p[5];
    case HALF_DISC: return imax(hyp(x - p[0], y - p[1]) - p[2], p[1] + p[3] - y) - p[3];
    case HALF_DISC_UP: return imax(hyp(x - p[0], y - p[1]) - p[2], y - (p[1] - p[3])) - p[3];
    case STAR: {     
      const int32_t K1X = 3314, K1Y = -2408, K2X = -3314, K2Y = -2408, BAX = 1204, BAY = -2439;
      const int64_t BB = (int64_t)BAX * BAX + (int64_t)BAY * BAY;
      int32_t px = iabs(x - p[0]), py = p[1] - y;
      int32_t d = imax((K1X * px + K1Y * py) >> 12, 0) * 2;
      px -= (d * K1X) >> 12; py -= (d * K1Y) >> 12;
      d = imax((K2X * px + K2Y * py) >> 12, 0) * 2;
      px -= (d * K2X) >> 12; py -= (d * K2Y) >> 12;
      px = iabs(px); py -= p[2];
      int64_t h = (((int64_t)px * BAX + (int64_t)py * BAY) << 12) / BB;
      if (h < 0) h = 0; if (h > p[2]) h = p[2];
      int32_t qx = px - (int32_t)((BAX * h) >> 12), qy = py - (int32_t)((BAY * h) >> 12);
      int32_t len = hyp(qx, qy);
      return ((py * BAX - px * BAY) < 0 ? -len : len) - p[3];
    }
    case HEART: {    
      int32_t X = (int32_t)(((int64_t)iabs(x - p[0]) * s.k) >> 16);
      int32_t Y = (int32_t)(((int64_t)(p[1] - y) * s.k) >> 16);
      int32_t dn;
      if (X + Y > 4096) dn = hyp(X - 1024, Y - 3072) - 1448;
      else {
        int32_t m = imax(X + Y, 0) / 2;
        uint32_t d1 = (uint32_t)(X * X) + (uint32_t)((Y - 4096) * (Y - 4096));
        uint32_t d2 = (uint32_t)((X - m) * (X - m)) + (uint32_t)((Y - m) * (Y - m));
        dn = (int32_t)isqrt(d1 < d2 ? d1 : d2);
        if (X < Y) dn = -dn; else if (X == Y) dn = 0;
      }
      return (int32_t)(((int64_t)dn * p[2]) >> 12);
    }
    case DROP: {
      int32_t px = iabs(x - p[0]), py = p[1] - y;
      int32_t kk = (-p[6] * px + p[5] * py) >> 12;
      if (kk < 0) return hyp(px, py) - p[2];
      if (kk > p[7]) return hyp(px, py - p[4]) - p[3];
      return ((p[5] * px + p[6] * py) >> 12) - p[2];
    }
    case CRESCENT:
      return imax(hyp(x - p[0], y - p[1]) - p[2], -(hyp(x - p[3], y - p[4]) - p[5]));
    case LENS:
      return imax(sdRBox(p, x, y), -sdCapsule(p + 5, s.k, x, y));
  }
  return MARGIN_Q;
}


static IRAM_ATTR int32_t distAt(int px, int py) {
  int32_t x = px * Q + Q / 2, y = py * Q + Q / 2, d = MARGIN_Q;
  for (int n = 0; n < count; n++) {
    const Shape& s = shapes[n];
    if (px < s.x0 || px > s.x1 || py < s.y0 || py > s.y1) continue;
    int32_t v = eval(s, x, y);
    if (v < d) d = v;
  }
  return d;
}


static int16_t grid[GH][GW];
static uint16_t lineBuf[2][W * BAND];
static uint8_t glowProf[MARGIN_Q + 1];       
static const int BG_LUT = 512;
static uint8_t bgTab[BG_LUT][3];
static uint16_t bgX[W], bgY[H];              
static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static bool useDMA = false;
static uint16_t* bgFrame = nullptr;          
static inline uint16_t shade(int32_t d, int x, int y);

void begin(TFT_eSPI& tft) {
  const float K2_MAX = 2.0f;                 
  for (int x = 0; x < W; x++) { float v = (x - W / 2.0f) / (W * 0.62f); bgX[x] = (uint16_t)(v * v * BG_LUT / K2_MAX); }
  for (int y = 0; y < H; y++) { float v = (y - H / 2.0f) / (H * 0.62f); bgY[y] = (uint16_t)(v * v * BG_LUT / K2_MAX); }
  for (int i = 0; i < BG_LUT; i++) {
    float k = sqrtf(i * K2_MAX / BG_LUT);
    float t = fminf(fmaxf((k - 0.15f) / 0.95f, 0), 1), s = t * t * (3 - 2 * t);
    for (int c = 0; c < 3; c++) bgTab[i][c] = (uint8_t)lroundf(BG_IN[c] + (BG_OUT[c] - BG_IN[c]) * s);
  }
  for (int i = 0; i <= MARGIN_Q; i++)
    glowProf[i] = (i == MARGIN_Q) ? 0 : (uint8_t)lroundf(255 * GLOW_POWER * expf(-(i / (float)Q) / GLOW_SIZE));
  uint16_t* frame = (uint16_t*)malloc(W * H * sizeof(uint16_t));
  bgFrame = nullptr;                         
  if (frame)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) frame[y * W + x] = shade(MARGIN_Q, x, y);     
  bgFrame = frame;
  tft.setSwapBytes(false);                   
  
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(CONFIG_IDF_TARGET_ESP32S3)
  useDMA = tft.initDMA();
#endif
}

static inline IRAM_ATTR uint16_t shade(int32_t d, int x, int y) {
  if (d >= MARGIN_Q && bgFrame) return bgFrame[y * W + x];          
  int gp = glowProf[d <= 0 ? 0 : (d >= MARGIN_Q ? MARGIN_Q : d)];
  int bi = bgX[x] + bgY[y]; if (bi >= BG_LUT) bi = BG_LUT - 1;
  const uint8_t* bg = bgTab[bi];
  int r = bg[0] + ((GLOW[0] * gp) >> 8), g = bg[1] + ((GLOW[1] * gp) >> 8), b = bg[2] + ((GLOW[2] * gp) >> 8);
  if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
  if (d < Q / 2) {                                                    
    int cov = d <= -Q / 2 ? 256 : (Q / 2 - d) * (256 / Q);
    r += ((CORE[0] - r) * cov) >> 8; g += ((CORE[1] - g) * cov) >> 8; b += ((CORE[2] - b) * cov) >> 8;
  }
  int dith = BAYER[(x & 3) | ((y & 3) << 2)];
  r += dith >> 1; g += dith >> 2; b += dith >> 1;
  if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
  uint16_t c565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  return (uint16_t)((c565 >> 8) | (c565 << 8));
}

void render(TFT_eSPI& tft) {
  
  for (int j = 0; j < GH; j++)
    for (int i = 0; i < GW; i++) {
      int32_t d = distAt(i * CELL, j * CELL);
      grid[j][i] = (int16_t)(d < -32000 ? -32000 : d);
    }

  
  int cur = 0;
  tft.startWrite();
  for (int by = 0; by < H; by += BAND) {
    int bh = imin(BAND, H - by);
    uint16_t* out = lineBuf[cur];
    for (int y = by; y < by + bh; y++) {
      int j = y / CELL, fy = y % CELL;
      for (int x = 0; x < W; x++) {
        int i = x / CELL, fx = x % CELL;
        int32_t d00 = grid[j][i], d10 = grid[j][i + 1], d01 = grid[j + 1][i], d11 = grid[j + 1][i + 1];
        if (bgFrame && d00 >= MARGIN_Q && d10 >= MARGIN_Q && d01 >= MARGIN_Q && d11 >= MARGIN_Q) {
          out[(y - by) * W + x] = bgFrame[y * W + x];   
          continue;
        }
        int32_t d = (d00 * (CELL - fx) * (CELL - fy) + d10 * fx * (CELL - fy) +
                     d01 * (CELL - fx) * fy + d11 * fx * fy) >> 4;     
        
        if (iabs(d) < EDGE_Q) {
          int32_t near = imin(imin(iabs(d00), iabs(d10)), imin(iabs(d01), iabs(d11)));
          if (near < REFINE_Q) d = distAt(x, y);
        }
        out[(y - by) * W + x] = shade(d, x, y);
      }
    }
    if (useDMA) { tft.pushImageDMA(X0, Y0 + by, W, bh, out); cur ^= 1; }   
    else tft.pushImage(X0, Y0 + by, W, bh, out);
  }
  if (useDMA) tft.dmaWait();
  tft.endWrite();
}

}  
