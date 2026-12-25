// 게임에 나오는 모든 모형. 이름과 크기는 게임 코드의 물건 표와 짝이 맞는다
#pragma once
#include <cstring>
struct Model { const char *name; int var; V lo, hi; int tri; f tex; int page, grid; f ao; bool open; f (*D)(V); S<true> (*M)(V); std::vector<Lt> lights; };
#include "m1.h"
#include "m2.h"
#include "m3.h"
#include "m4.h"
#include "m5.h"
#define ADD(fn, nm, vr, LX, LY, LZ, HX, HY, HZ, tri, tex, pg, grid, ao, open) L.push_back(Model{nm, vr, V{LX, LY, LZ}, V{HX, HY, HZ}, tri, tex, pg, grid, ao, open, [](V p) -> f { return fn<false>(p, vr).d; }, [](V p) -> S<true> { return fn<true>(p, vr); }, {}});
static std::vector<Model> models() {
  std::vector<Model> L;
#define SM(fn, nm, v, X, Y0, Y, Z, tri, tex) ADD(fn, nm, v, -X, Y0, -Z, X, Y, Z, tri, tex, 0, 150, Y * .4f, false)
  SM(candy, "candy", 0, .33f, -.02f, .30f, .17f, 820, 112) SM(candy, "candy", 1, .33f, -.02f, .30f, .17f, 820, 112) SM(candy, "candy", 2, .33f, -.02f, .30f, .17f, 820, 112)
  SM(cookie, "cookie", 0, .2f, 0, .39f, .08f, 900, 142)
  SM(ornament, "ornament", 0, .19f, -.02f, .43f, .19f, 760, 124) SM(ornament, "ornament", 1, .19f, -.02f, .43f, .19f, 760, 124) SM(ornament, "ornament", 2, .19f, -.02f, .43f, .19f, 760, 124)
  ADD(cane, "cane", 0, -.06f, -.02f, -.06f, .23f, .56f, .06f, 640, 112, 0, 170, .2f, false)
  SM(gift, "gift", 0, .27f, -.01f, .58f, .27f, 1100, 188) SM(gift, "gift", 1, .27f, -.01f, .58f, .27f, 1100, 188) SM(gift, "gift", 2, .27f, -.01f, .58f, .27f, 1100, 188) SM(gift, "gift", 3, .27f, -.01f, .58f, .27f, 1100, 188)
  ADD(stocking, "stocking", 0, -.16f, -.02f, -.14f, .27f, .63f, .14f, 1000, 140, 0, 150, .22f, false) ADD(stocking, "stocking", 1, -.16f, -.02f, -.14f, .27f, .63f, .14f, 1000, 140, 0, 150, .22f, false)
  SM(ginger, "ginger", 0, .33f, -.01f, .66f, .11f, 1300, 160)
  SM(bell, "bell", 0, .24f, -.01f, .47f, .24f, 1000, 140)
  ADD(cocoa, "cocoa", 0, -.26f, -.01f, -.26f, .33f, .50f, .26f, 1700, 172, 0, 170, .2f, false)
  SM(post, "post", 0, .44f, 0, 1.76f, .44f, 700, 120)
  // ----- 인형과 살림살이 -----
  ADD(teddy, "teddy", 0, -.33f, -.01f, -.21f, .33f, .80f, .32f, 1500, 230, 0, 170, .28f, false)
  ADD(sled, "sled", 0, -.31f, -.01f, -.56f, .31f, .34f, .66f, 1300, 210, 0, 230, .25f, false)
  ADD(minisnow, "minisnow", 0, -.47f, 0, -.38f, .47f, 1.06f, .40f, 1500, 210, 0, 190, .35f, true) ADD(minisnow, "minisnow", 1, -.47f, 0, -.38f, .47f, 1.0f, .40f, 1500, 210, 0, 190, .35f, true)
  ADD(wreath, "wreath", 0, -.64f, -.01f, -.20f, .64f, 1.17f, .32f, 1300, 230, 0, 170, .3f, false)
  ADD(snowman, "snowman", 0, -1.0f, 0, -.78f, 1.0f, 2.45f, .80f, 1900, 270, 0, 220, .7f, true) ADD(snowman, "snowman", 1, -1.0f, 0, -.78f, 1.0f, 2.45f, .80f, 1900, 270, 0, 220, .7f, true)
  ADD(reindeer, "reindeer", 0, -.36f, -.01f, -.62f, .36f, 1.90f, .90f, 2000, 280, 0, 230, .55f, false)
  ADD(mailbox, "mailbox", 0, -.46f, 0, -.44f, .46f, 1.22f, .46f, 1000, 190, 0, 180, .4f, true)
  ADD(nutcracker, "nutcracker", 0, -.50f, -.01f, -.45f, .50f, 2.44f, .45f, 1900, 250, 0, 230, .5f, false)
  ADD(lamp, "lamp", 0, -.55f, 0, -.52f, .55f, 4.48f, .52f, 1500, 230, 0, 300, .6f, true)
  // ----- 나무와 집 -----
  ADD(stree, "stree", 0, -.88f, 0, -.88f, .88f, 2.46f, .88f, 1900, 270, 1, 220, .5f, true)
  ADD(tree, "tree", 0, -1.85f, 0, -1.85f, 1.85f, 5.05f, 1.85f, 2400, 340, 1, 260, 1.0f, true)
  ADD(pine, "pine", 0, -2.75f, 0, -2.75f, 2.75f, 8.15f, 2.75f, 1900, 330, 1, 250, 1.6f, true)
  ADD(gianttree, "gianttree", 0, -6.8f, 0, -6.8f, 6.8f, 16.7f, 6.8f, 20000, 760, 1, 380, 2.6f, true)
  ADD(cabin, "cabin", 0, -3.0f, 0, -2.9f, 3.0f, 5.15f, 3.1f, 3600, 420, 1, 260, 1.1f, true) ADD(cabin, "cabin", 1, -3.0f, 0, -2.9f, 3.0f, 5.15f, 3.1f, 3600, 420, 1, 260, 1.1f, true) ADD(cabin, "cabin", 2, -3.0f, 0, -2.9f, 3.0f, 5.15f, 3.1f, 3600, 420, 1, 260, 1.1f, true)
  ADD(igloo, "igloo", 0, -2.55f, 0, -2.45f, 2.55f, 2.05f, 3.05f, 1700, 300, 1, 230, .9f, true)
  ADD(sleigh, "sleigh", 0, -.78f, -.01f, -1.82f, .78f, 2.55f, 1.82f, 3200, 360, 1, 260, .7f, false)
  // ----- 얼음 바다 -----
  ADD(icechunk, "icechunk", 0, -3.6f, 0, -3.5f, 3.7f, 4.15f, 3.5f, 1100, 250, 2, 200, 1.1f, true)
  ADD(icehut, "icehut", 0, -2.1f, 0, -2.4f, 2.1f, 3.95f, 3.2f, 2600, 300, 2, 250, .9f, true) ADD(icehut, "icehut", 1, -2.1f, 0, -2.4f, 2.1f, 3.95f, 3.2f, 2600, 300, 2, 250, .9f, true) ADD(icehut, "icehut", 2, -2.1f, 0, -2.4f, 2.1f, 3.95f, 3.2f, 2600, 300, 2, 250, .9f, true)
  ADD(berg, "iceberg", 0, -8.6f, 0, -8.6f, 8.6f, 12.4f, 8.6f, 2200, 440, 2, 230, 3.0f, true) ADD(berg, "iceberg", 1, -8.6f, 0, -8.6f, 8.6f, 12.4f, 8.6f, 2200, 440, 2, 230, 3.0f, true)
  ADD(boat, "boat", 0, -3.6f, 0, -7.4f, 3.6f, 9.6f, 9.3f, 3600, 380, 2, 330, 1.8f, true) ADD(boat, "boat", 1, -3.6f, 0, -7.4f, 3.6f, 9.6f, 9.3f, 3600, 380, 2, 330, 1.8f, true)
  ADD(windmill, "windmill", 0, -10.4f, 0, -9.6f, 10.4f, 23.8f, 9.6f, 4200, 460, 2, 330, 3.2f, true)
  ADD(lighthouse, "lighthouse", 0, -12.2f, 0, -12.2f, 12.4f, 38.8f, 12.2f, 3800, 460, 2, 330, 4.0f, true)
  ADD(tallship, "tallship", 0, -8.6f, 0, -20.5f, 8.6f, 37.5f, 30.2f, 7000, 560, 2, 380, 5.0f, true)
  ADD(icespire, "icespire", 0, -12.6f, 0, -12.6f, 12.6f, 40.5f, 12.6f, 1500, 380, 2, 260, 5.0f, true)
  ADD(castle, "castle", 0, -36.f, 0, -36.f, 36.f, 67.f, 36.f, 7500, 700, 2, 380, 8.0f, true)
  ADD(mountain, "mountain", 0, -140.f, 0, -140.f, 140.f, 160.f, 140.f, 1800, 460, 2, 230, 34.f, true) ADD(mountain, "mountain", 1, -160.f, 0, -160.f, 160.f, 196.f, 160.f, 1800, 460, 2, 230, 34.f, true) ADD(mountain, "mountain", 2, -128.f, 0, -128.f, 128.f, 134.f, 128.f, 1800, 460, 2, 230, 34.f, true)
  // ----- 배우 -----
  ADD(pbody, "pbody", 0, -.42f, -.01f, -.46f, .46f, 1.42f, .46f, 2200, 330, 0, 220, .4f, false) ADD(pflip, "pflip", 0, -.07f, -.40f, -.13f, .07f, .05f, .13f, 160, 70, 0, 90, .1f, false) ADD(pfoot, "pfoot", 0, -.12f, -.01f, -.10f, .12f, .10f, .20f, 200, 70, 0, 90, .08f, false)
  ADD(santa, "santa", 0, -.70f, .82f, -.30f, .70f, 2.96f, 1.52f, 2600, 330, 0, 240, .45f, false)
  ADD(smhead, "smhead", 0, -.70f, -.70f, -.70f, .70f, .70f, .70f, 700, 230, 0, 120, .5f, false) ADD(smface, "smface", 0, -.32f, -.32f, .40f, .32f, .26f, .70f, 500, 90, 0, 150, .15f, false) ADD(smnose, "smnose", 0, -.13f, -.16f, .46f, .16f, .10f, 1.18f, 240, 90, 0, 130, .2f, false)
  ADD(smhat, "smhat", 0, -.68f, -.17f, -.68f, .72f, 1.02f, .68f, 1400, 260, 0, 200, .4f, false) ADD(smscarf, "smscarf", 0, -.72f, -1.02f, -.72f, .86f, .22f, 1.16f, 1300, 260, 0, 200, .3f, false) ADD(smarm, "smarm", 0, -.18f, -.12f, -.14f, .28f, 1.32f, .14f, 700, 150, 0, 200, .2f, false)
  auto lit = [&](const char *n, int v, V q, V c, f r, f I) { for (auto &m : L) if (!strcmp(m.name, n) && (v < 0 || m.var == v)) m.lights.push_back({q, c, r, I}); };
  lit("lamp", -1, {0, 3.62f, 0}, hex(0xffb45a), 1.7f, 1.6f); for (int j = 0; j < 16; j++) { f A = (j - .3f) / 16.f * TAU; lit("wreath", -1, {std::cos(A) * (.395f + (j & 1 ? .075f : -.065f)), .585f + std::sin(A) * (.395f + (j & 1 ? .075f : -.065f)), .150f}, hex(0xffb45a), .16f, .9f); }
  auto deco = [&](const char *n, const Deco &D, f r, f I) { static const V C[5] = {hex(0xffb95a), hex(0xff6a48), hex(0xffb95a), hex(0x6cc6ff), hex(0xffb95a)}; for (size_t i = 0; i < D.p.size(); i++) lit(n, -1, D.p[i] + nrm(V{D.p[i].x, .3f, D.p[i].z}) * (D.r[i] * 1.6f), C[D.c[i] % 5], r, I); };
  deco("stree", DSl, .24f, .6f); deco("tree", DMl, .44f, .55f); deco("gianttree", DGl, 1.1f, .5f); lit("stree", 0, {0, 2.26f, .1f}, hex(0xffb95a), .6f, .9f); lit("tree", 0, {0, 4.7f, .15f}, hex(0xffb95a), 1.1f, .9f); lit("gianttree", 0, {0, 15.6f, .5f}, hex(0xffb95a), 4.0f, 1.0f);
  for (int s : {-1, 1}) { lit("cabin", -1, {s * 1.28f, 1.52f, 2.12f}, hex(0xff9c40), 1.5f, 1.1f); lit("cabin", -1, {s * 2.28f, 1.52f, .1f}, hex(0xff9c40), 1.5f, 1.1f); for (int k = 0; k <= 7; k++) { f x = k / 7.f * 2.32f; static const V bc[4] = {hex(0xffb95a), hex(0xff5a40), hex(0xffb95a), hex(0x5cc0ff)}; if (s > 0 || k) lit("cabin", -1, {s * x, 4.55f - x * 2.25f / 2.04f - .20f, 2.42f}, bc[k & 3], .55f, 1.0f); } }
  lit("cabin", -1, {0, 3.12f, 2.1f}, hex(0xff9c40), 1.2f, 1.0f); lit("igloo", 0, {0, .3f, 1.75f}, hex(0xff9c40), 1.9f, 1.7f); lit("igloo", 0, {1.22f, .22f, 2.66f}, hex(0xffb050), 1.1f, 1.3f);
  lit("icehut", -1, {.60f, 1.42f, 1.55f}, hex(0xff9c40), 1.1f, 1.1f); for (int k : {-1, 1}) lit("icehut", -1, {k * 1.42f, 1.42f, .1f}, hex(0xff9c40), 1.1f, 1.0f);
  { V T = {0, 9.25f, 1.15f}, A = {0, 3.95f, 7.55f}, B = {0, 5.25f, -4.6f}; static const V bc[4] = {hex(0xffb95a), hex(0xff5a40), hex(0xffb95a), hex(0x5cc0ff)}; auto rl = [&](V a, V b, int n) { for (int i = 0; i < n; i++) { f t = (i + .5f) / n, u = 1 - t; V k = (a + b) * .5f + V{0, -.55f, 0}; lit("boat", -1, a * (u * u) + k * (2 * u * t) + b * (t * t) + V{0, -.3f, 0}, bc[i & 3], 1.5f, .7f); } }; rl(T, A, 9); rl(T, B, 8); for (int k : {-1, 1}) { lit("boat", -1, {k * .62f, 3.75f, -1.2f}, hex(0xff9c40), 1.5f, .8f); lit("boat", -1, {k * 1.7f, 3.75f, -2.8f}, hex(0xff9c40), 1.5f, .8f); } }
  for (f y : {7.0f, 11.2f}) lit("windmill", 0, {0, y, 5.0f}, hex(0xff9c40), 2.6f, 1.0f); for (int a = 0; a < 4; a++) for (int k = 2; k <= 8; k++) { f A = a * PI / 2 + .52f, l = k * 1.15f; lit("windmill", 0, {std::cos(A) * l, 13.9f + std::sin(A) * l, 4.95f}, k & 1 ? hex(0xffb95a) : hex(0xff6a48), 1.4f, .8f); }
  for (f y : {11.4f, 18.0f, 24.4f}) lit("lighthouse", 0, {0, y, 5.2f}, hex(0xff9c40), 2.8f, .9f); for (int k = 0; k < 6; k++) lit("lighthouse", 0, {std::sin(k * PI / 3) * 3.3f, 32.0f, std::cos(k * PI / 3) * 3.3f}, hex(0xffb95a), 4.5f, .55f);
  lit("tallship", 0, {0, 11.7f, -18.0f}, hex(0xffb050), 5.f, 1.0f); for (int k : {-1, 0, 1}) lit("tallship", 0, {k * 2.35f, 8.0f, -17.9f}, hex(0xff9c40), 2.4f, .9f);
  lit("castle", 0, {0, 4.5f, 23.6f}, hex(0xff9c40), 11.f, 1.3f); for (int s4 = 0; s4 < 4; s4++) for (int k = -1; k <= 1; k++) for (f y : {9.3f, 16.3f, 23.2f}) { V q = ry(V{k * 4.9f, y, 10.6f}, s4 * PI / 2); lit("castle", 0, q, hex(0xff9c40), 4.4f, .6f); }
  lit("santa", 0, {0, 1.42f, 1.48f}, hex(0xffb050), .9f, 1.0f);
  return L;
}
