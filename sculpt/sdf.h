// 거리 함수(SDF)로 모양을 빚는 도구 모음. 모든 모양은 "표면까지의 거리"를 돌려주는 함수로 만든다.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
typedef float f;
static const f PI = 3.14159265f, TAU = 6.2831853f;
struct V2 { f x, y; };
struct V { f x, y, z; };
static inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V operator-(V a) { return {-a.x, -a.y, -a.z}; }
static inline V operator*(V a, f s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V operator*(f s, V a) { return a * s; }
static inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline V operator/(V a, f s) { return a * (1.f / s); }
static inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
static inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
static inline V2 operator*(V2 a, f s) { return {a.x * s, a.y * s}; }
static inline f dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline f dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline f len(V a) { return std::sqrt(dot(a, a)); }
static inline f len(V2 a) { return std::sqrt(dot(a, a)); }
static inline f len(f x, f y) { return std::sqrt(x * x + y * y); }
static inline V nrm(V a) { f l = len(a); return l > 1e-12f ? a / l : V{0, 1, 0}; }
static inline f mn(f a, f b) { return a < b ? a : b; }
static inline f mx(f a, f b) { return a > b ? a : b; }
static inline f cl(f v, f a = 0, f b = 1) { return v < a ? a : v > b ? b : v; }
static inline f mix(f a, f b, f t) { return a + (b - a) * t; }
static inline V mix(V a, V b, f t) { return a + (b - a) * t; }
static inline f sst(f a, f b, f x) { f t = cl((x - a) / (b - a)); return t * t * (3 - 2 * t); }
static inline f fr(f x) { return x - std::floor(x); }
static inline f sq(f x) { return x * x; }
static inline f sgn(f x) { return x < 0 ? -1.f : 1.f; }
static inline f tri(f x) { return std::fabs(fr(x) * 2 - 1); }               // 0..1 세모 물결
static inline V rx(V p, f a) { f c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
static inline V ry(V p, f a) { f c = std::cos(a), s = std::sin(a); return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z}; }
static inline V rz(V p, f a) { f c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }
static inline V mirx(V p) { return {std::fabs(p.x), p.y, p.z}; }

// ----- 색 ----- (계산은 전부 빛의 선형 공간에서 한다)
static inline f s2l(f c) { return c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f); }
static inline f l2s(f c) { return c <= .0031308f ? c * 12.92f : 1.055f * std::pow(c, 1 / 2.4f) - .055f; }
struct LUT8 { f t[256]; LUT8() { for (int i = 0; i < 256; i++) t[i] = s2l(i / 255.f); } };
static const LUT8 LU;
static inline V hex(uint32_t h) { return {LU.t[h >> 16 & 255], LU.t[h >> 8 & 255], LU.t[h & 255]}; }

// ----- 잡음 -----
static inline uint32_t hsh(int x, int y, int z) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13); }
static inline f h01(int x, int y = 0, int z = 0) { return (hsh(x, y, z) & 0xffffff) / 16777216.f; }
static inline f vnoise(V p) {
  int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
  f u = p.x - x, v = p.y - y, w = p.z - z;
  u = u * u * u * (u * (u * 6 - 15) + 10); v = v * v * v * (v * (v * 6 - 15) + 10); w = w * w * w * (w * (w * 6 - 15) + 10);
  f a = mix(mix(h01(x, y, z), h01(x + 1, y, z), u), mix(h01(x, y + 1, z), h01(x + 1, y + 1, z), u), v);
  f b = mix(mix(h01(x, y, z + 1), h01(x + 1, y, z + 1), u), mix(h01(x, y + 1, z + 1), h01(x + 1, y + 1, z + 1), u), v);
  return mix(a, b, w) * 2 - 1;
}
static inline f fbm(V p, int o = 4) { f a = .5f, s = 0; for (int i = 0; i < o; i++) { s += a * vnoise(p); p = V{p.x * 2.03f + 17.3f, p.y * 2.01f - 9.1f, p.z * 2.02f + 4.7f}; a *= .5f; } return s; }
static inline f ridged(V p, int o = 5) { f a = .5f, s = 0, w = 1; for (int i = 0; i < o; i++) { f n = 1 - std::fabs(vnoise(p)); n *= n; s += a * n * w; w = cl(n * 1.6f); p = V{p.x * 2.03f + 31.3f, p.y * 2.01f - 7.1f, p.z * 2.02f + 11.7f}; a *= .5f; } return s; }
// 가장 가까운 점까지 거리(F1), 둘째 점과의 차이(F2-F1)
static inline V2 worley(V p) {
  int X = (int)std::floor(p.x), Y = (int)std::floor(p.y), Z = (int)std::floor(p.z); f a = 9, b = 9;
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) {
    uint32_t h = hsh(X + i, Y + j, Z + k);
    V q = {X + i + (h & 1023) / 1024.f - p.x, Y + j + (h >> 10 & 1023) / 1024.f - p.y, Z + k + (h >> 20 & 1023) / 1024.f - p.z};
    f d = dot(q, q); if (d < a) { b = a; a = d; } else if (d < b) b = d;
  }
  a = std::sqrt(a); b = std::sqrt(b); return {a, b - a};
}

// ----- 기본 모양 -----
static inline f sph(V p, f r) { return len(p) - r; }
static inline f ell(V p, f a, f b, f c) { f k0 = len(V{p.x / a, p.y / b, p.z / c}), k1 = len(V{p.x / (a * a), p.y / (b * b), p.z / (c * c)}); return k1 > 1e-9f ? k0 * (k0 - 1) / k1 : -mn(a, mn(b, c)); }
static inline f box(V p, f a, f b, f c, f r = 0) { f x = std::fabs(p.x) - a + r, y = std::fabs(p.y) - b + r, z = std::fabs(p.z) - c + r; return len(V{mx(x, 0), mx(y, 0), mx(z, 0)}) + mn(mx(x, mx(y, z)), 0) - r; }
static inline f box2(V2 p, f a, f b, f r = 0) { f x = std::fabs(p.x) - a + r, y = std::fabs(p.y) - b + r; return len(mx(x, 0), mx(y, 0)) + mn(mx(x, y), 0) - r; }
static inline f cap(V p, V a, V b, f r) { V q = p - a, d = b - a; f h = cl(dot(q, d) / dot(d, d)); return len(q - d * h) - r; }
static inline f capt(V p, V a, V b, f r1, f r2) {          // 굵기가 달라지는 둥근 막대
  V ba = b - a, pa = p - a; f l2 = dot(ba, ba), rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1 / l2, y = dot(pa, ba), z = y - l2;
  V q = pa * l2 - ba * y; f x2 = dot(q, q), y2 = y * y * l2, z2 = z * z * l2, k = sgn(rr) * rr * rr * x2;
  if (sgn(z) * a2 * z2 > k) return std::sqrt(x2 + z2) * il2 - r2;
  if (sgn(y) * a2 * y2 < k) return std::sqrt(x2 + y2) * il2 - r1;
  return (std::sqrt(x2 * a2 * il2) + y * rr) * il2 - r1;
}
static inline f cyl(V p, f r, f h, f k = 0) { f a = len(p.x, p.z) - r + k, b = std::fabs(p.y) - h + k; return mn(mx(a, b), 0) + len(mx(a, 0), mx(b, 0)) - k; }      // 세로 원기둥 (h: 반높이)
static inline f cylz(V p, f r, f h, f k = 0) { return cyl({p.x, p.z, p.y}, r, h, k); }
static inline f cylx(V p, f r, f h, f k = 0) { return cyl({p.y, p.x, p.z}, r, h, k); }
static inline f tor(V p, f R, f r) { return len(len(p.x, p.z) - R, p.y) - r; }             // 눕힌 고리
static inline f torz(V p, f R, f r) { return len(len(p.x, p.y) - R, p.z) - r; }            // 세운 고리
static inline f seg2(V2 p, V2 a, V2 b) { V2 q = p - a, d = b - a; f h = cl(dot(q, d) / dot(d, d)); return len(q - d * h); }
static inline f cone(V p, f r1, f r2, f h, f k = 0) {      // y=0 에서 r1, y=h 에서 r2 인 잘린 원뿔
  V2 q = {len(p.x, p.z), p.y - h * .5f}; f hh = h * .5f - k; r1 = mx(r1 - k, 0); r2 = mx(r2 - k, 0);
  V2 k1 = {r2, hh}, k2 = {r2 - r1, 2 * hh}, ca = {q.x - mn(q.x, q.y < 0 ? r1 : r2), std::fabs(q.y) - hh};
  V2 cb = q - k1 + k2 * cl(dot(k1 - q, k2) / dot(k2, k2)); f s = (cb.x < 0 && ca.y < 0) ? -1.f : 1.f;
  return s * std::sqrt(mn(dot(ca, ca), dot(cb, cb))) - k;
}
static inline f ext(f d2, f z, f h, f k = 0) { f a = d2 + k, b = std::fabs(z) - h + k; return mn(mx(a, b), 0) + len(mx(a, 0), mx(b, 0)) - k; }      // 평면 도형을 두께 있게 뽑기
static inline f hexp(V p, f r, f h, f k = 0) { f x = std::fabs(p.x), z = std::fabs(p.z); return ext(mx(x * .8660254f + z * .5f, z) - r, p.y, h, k); }
static inline f star2(V2 p, int n, f R, f r) {             // 별 모양 (꼭지 n개)
  f a = std::atan2(p.x, p.y), an = PI / n, l = len(p); a = std::fabs(std::fmod(a + TAU * 4 + an, 2 * an) - an);
  V2 q = {l * std::sin(a), l * std::cos(a)}, A = {0, R}, B = {r * std::sin(an), r * std::cos(an)}, e = B - A, w = q - A;
  V2 b = w - e * cl(dot(w, e) / dot(e, e)); return len(b) * sgn(e.x * w.y - e.y * w.x);
}
// 이차 곡선을 따라가는 관. t: 곡선 위의 자리(0..1)
static inline f bez(V p, V a, V b, V c, f r1, f r2, f *tt = nullptr) {
  f best = 1e9f, bt = 0; const int N = 10; V q0 = a;
  for (int i = 1; i <= N; i++) { f t = (f)i / N, u = 1 - t; V q1 = a * (u * u) + b * (2 * u * t) + c * (t * t), d = q1 - q0, w = p - q0; f h = cl(dot(w, d) / mx(dot(d, d), 1e-12f)); f l = len(w - d * h) - mix(r1, r2, (i - 1 + h) / N); if (l < best) { best = l; bt = (i - 1 + h) / N; } q0 = q1; }
  if (tt) *tt = bt; return best;
}
// 부드럽게 잇기
static inline f smin(f a, f b, f k) { f h = mx(k - std::fabs(a - b), 0) / k; return mn(a, b) - h * h * k * .25f; }
static inline f smax(f a, f b, f k) { return -smin(-a, -b, k); }
// 둘레로 n번 되풀이. id: 몇 번째 조각인지
static inline V polar(V p, int n, int *id = nullptr, f off = 0) { f a = std::atan2(p.x, p.z) + off, s = TAU / n; int k = (int)std::floor(a / s + .5f); if (id) *id = ((k % n) + n) % n; f b = a - k * s, l = len(p.x, p.z); return {l * std::sin(b), p.y, l * std::cos(b)}; }

// ----- 재질이 달린 모양 -----
struct Mat { V c; f rough, metal, emit; };
template <bool M> struct S { f d; };
template <> struct S<true> { f d; Mat m; };
extern bool HI;                                            // 참이면 결, 바늘잎, 뜨개 무늬 같은 잔결까지 넣는다 (무늬를 구울 때만)
template <bool M, class F> static inline S<M> mk(f d, F fn) { if constexpr (M) return {d, fn()}; else return {d}; }
template <bool M> static inline S<M> un(S<M> a, S<M> b) { return a.d < b.d ? a : b; }
template <bool M> static inline S<M> su(S<M> a, S<M> b, f k) { S<M> r = a.d < b.d ? a : b; r.d = smin(a.d, b.d, k); return r; }
template <bool M> static inline S<M> sb(S<M> a, S<M> b, f k) {      // 색까지 섞어서 잇기
  S<M> r = a.d < b.d ? a : b;
  if constexpr (M) { f h = cl(.5f + .5f * (b.d - a.d) / k); r.m.c = mix(b.m.c, a.m.c, h); r.m.rough = mix(b.m.rough, a.m.rough, h); }
  r.d = smin(a.d, b.d, k); return r;
}
template <bool M> static inline S<M> cut(S<M> a, f d, f k = 0) { a.d = k > 0 ? smax(a.d, -d, k) : mx(a.d, -d); return a; }
#define MK(D, ...) mk<M>((D), [&]() -> Mat { return Mat{__VA_ARGS__}; })
#define MF(D, ...) mk<M>((D), [&]() -> Mat __VA_ARGS__)

// ----- 자주 쓰는 색과 재질 -----
static const V SNOW = hex(0xf4f7fc), SNOWB = hex(0xd5e2f6), RED = hex(0xc4202f), REDD = hex(0x8c1322), GRN = hex(0x2c6b48), GRNL = hex(0x6ba36a), GRND = hex(0x173f2f),
  GOLD = hex(0xe3b04b), GOLDD = hex(0xb27c2a), CREAM = hex(0xf6ead2), WOOD = hex(0xb27a48), WOODD = hex(0x6d452a), WOODL = hex(0xd7a56c), INK = hex(0x242b45), COAL = hex(0x22242e),
  PINK = hex(0xf08fa0), SKY = hex(0x4f9fd0), TEAL = hex(0x2f8f8b), PLUM = hex(0x6d4488), ORNG = hex(0xe8792c), GING = hex(0xb9713a), CARA = hex(0xb07a48), WARM = hex(0xffc56b), ICEC = hex(0xbfe0f2), ICED = hex(0x5fa8d3), STONE = hex(0x8b8f9c);
static inline Mat mSnow(V p, f s = 1) { f n = fbm(p * (2.2f / s), 3); return {mix(SNOW, SNOWB, cl(.18f - n * .5f)), .86f, 0, 0}; }
static inline f bSnow(V p, f s) { return HI ? s * (.010f * fbm(p * (9 / s), 3) + .0035f * vnoise(p * (42 / s))) : 0; }
static inline f knit(f u, f vv) { f a = std::fabs(fr(u) - .5f), y = fr(vv + a * .9f); return (1 - std::fabs(2 * y - 1)) * (1 - sq(sq(2 * a))) ; }      // 뜨개코 한 칸: 0(골)..1(마루)
static inline Mat mKnit(V c, f k) { return {c * mix(.55f, 1.08f, k), .95f, 0, 0}; }
static inline f grain(V p, f len_, f fine) { return fbm(V{p.x / len_, p.y * fine, p.z * fine}, 4); }                                              // x 방향으로 길게 흐르는 나뭇결
static inline Mat mWood(V c, V p, f sc) { f g = grain(p * (1 / sc), .9f, 7), r = fr(fbm(V{p.x / sc * .35f, p.y / sc * 2.2f, p.z / sc * 2.2f}, 2) * 5); return {c * (1 + .34f * g - .16f * sst(.7f, 1, r)), .72f, 0, 0}; }
static inline Mat mGold(f rough = .28f) { return {GOLD, rough, 1, 0}; }
static inline Mat mGlass(V c) { return {c, .12f, .35f, 0}; }

struct Lt { V p, c; f r, I; };                              // 전구나 창문 불빛. 둘레에 번지는 빛을 구울 때 쓴다
