// 작은 것들. 단위는 미터, 바닥 가운데가 원점, 얼굴은 +z 쪽
// ----- 여러 모형이 같이 쓰는 부품 -----
template <bool M> static S<M> loopBow(V p, f s, V c, f ro = .38f, f me = 0) {        // 리본 매듭: 고리 둘, 꼬리 둘 (xy 평면, 크기 s)
  V q = p / s; V m = mirx(q); V a = rz(m - V{.06f, .02f, 0}, -.42f);
  f lp = std::fabs(box2({a.x - .42f, a.y}, .40f, .235f, .23f)) - .045f; f pinch = mix(.13f, .30f, sst(0, .55f, a.x)); f d = ext(lp, a.z, pinch, .03f);
  V t = rz(m - V{.04f, -.05f, -.02f}, .95f); f w = .10f + .10f * t.x; f tl = mx(std::fabs(t.y) - w, mx(-t.x, t.x - .82f + .16f * (1 - std::fabs(t.y) / mx(w, .01f)))); f d2 = ext(tl, t.z - .06f * std::sin(t.x * 5), .04f, .02f) * .8f;
  f kn = box(q - V{0, .01f, .05f}, .135f, .16f, .17f, .10f); f dd = smin(mn(d, d2), kn, .05f);
  return MF(dd * s * .92f, { f fold = .5f + .5f * std::sin(a.y * 26 + a.x * 4); return Mat{c * mix(.74f, 1.06f, fold * sst(.05f, .3f, a.x) + (1 - sst(.05f, .3f, a.x)) * .8f), ro, me, 0}; });
}
template <bool M> static S<M> puff(V p, f r, f amp = .10f) { f d = sph(p, r); if (HI) d -= r * amp * (.6f * fbm(p * (5 / r), 3) + .25f * vnoise(p * (17 / r))); return MF(d, { return Mat{mix(hex(0xfffaf2), hex(0xd8d6e6), cl(.25f - .8f * fbm(p * (4 / r), 3))), .97f, 0, 0}; }); }      // 솜방울
template <bool M> static S<M> furRing(V p, f R, f r) { f a = std::atan2(p.z, p.x), d = tor(p, R, r * (1 + .10f * std::sin(a * 11) * .5f)); if (HI) d -= r * (.16f * fbm(p * (4 / r), 3) + .05f * vnoise(p * (15 / r))); return MF(d * .9f, { return Mat{mix(hex(0xfffaf2), hex(0xd3d2e4), cl(.22f - .8f * fbm(p * (3 / r), 3))), .97f, 0, 0}; }); }
template <bool M> static S<M> scarfRing(V p, f R, f r, V a, V b, int n) {              // 뜨개 목도리 한 바퀴
  f th = std::atan2(p.x, p.z), rr = len(p.x, p.z) - R, ph = std::atan2(p.y, rr), d = len(rr, p.y * .82f) - r - r * .10f * std::sin(ph * 2 + th * 3);
  f k = HI ? knit(th * n, ph * 2.2f) : 0; return MF((d - r * .09f * k) * .85f, { V c = fr(th / TAU * 9) < .5f ? a : b; return mKnit(c, k); });
}
template <bool M> static S<M> scarfTail(V p, f w, f l, f t, V a, V b) {                // 늘어진 목도리 끝. 위쪽 끝이 원점, 아래로 내려온다
  f d = box({p.x, p.y + l * .5f, p.z}, w, l * .5f, t, t * .9f); f k = HI ? knit(p.x / w * 2.5f, p.y / w * 2.2f) : 0; d -= t * .22f * k;
  f fx = (fr(p.x / w * 2.5f) - .5f) * w / 2.5f; f fd = mx(cap({fx, p.y + l, p.z}, {0, 0, 0}, {0, -w * .55f, 0}, w * .11f), std::fabs(p.x) - w);
  return un(MF(d * .85f, { V c = fr(p.y / l * 3.2f) < .5f ? a : b; return mKnit(c, k); }), MK(fd * .8f, b * .9f, .95f, 0, 0));
}
template <bool M> static S<M> starS(V p, f R, f th, f em, V c = GOLD) {
  f s = star2({p.x, p.y}, 5, R, R * .47f), d = smax(s, (std::fabs(p.z) + s * .42f - th) * .9f, R * .06f); return MF(d, { return Mat{c, em > 0 ? .45f : .28f, em > 0 ? 0.f : 1.f, em}; });
}
template <bool M> static S<M> holly(V p, f s) {                                       // 호랑가시 잎 둘과 빨간 열매 셋
  V q = p / s, m = mirx(q); V a = rz(m - V{.08f, 0, 0}, -.35f); f w = .20f * std::sin(cl(a.x / .85f) * PI) * (1 + .35f * std::fabs(std::sin(a.x * 13))); f d = mx(ext(std::fabs(a.y) - w, a.z + .12f * a.x * a.x - .10f * std::fabs(a.y), .03f, .02f), mx(-a.x, a.x - .85f)) * .6f;
  V b1 = q - V{0, .10f, .07f}, b2 = {std::fabs(q.x) - .10f, q.y + .06f, q.z - .07f}; f b = mn(sph(b1, .10f), sph(b2, .10f));
  return un(MF(d * s, { return Mat{mix(hex(0x1f6b3f), hex(0x4f9a5a), cl(std::fabs(a.y) * 4)), .4f, 0, 0}; }), MK(b * s, RED, .2f, 0, 0));
}
static inline V stripe3(f x, V a, V b, V c) { f t = fr(x); return t < .46f ? a : t < .54f ? c : t < .93f ? b : c; }

template <bool M> S<M> candy(V p, int v) {
  static const V A[3] = {hex(0xe8486f), hex(0x1fa58c), hex(0xf2a21e)}, B[3] = {hex(0xfff0ee), hex(0xf0fff6), hex(0xfff6dc)};
  V q = p - V{0, .13f, 0}; f r = len(q.y, q.z), th = std::atan2(q.z, q.y), ax = std::fabs(q.x), sd = sgn(q.x);
  S<M> s = MF(ell(q, .152f, .126f, .126f), { f w = std::sin(th * 3 + q.x * 17); return Mat{mix(B[v], A[v], sst(-.12f, .12f, w)), .14f, 0, 0}; });
  f t = cl((ax - .135f) / .15f), pl = (.026f + .096f * t * std::sqrt(t + .02f)) * (1 + .17f * std::cos(th * 8 + sd) * t);
  f d2 = smax((r - pl) * .6f, (ax - .280f - .010f * std::cos(th * 8 + sd) * t) * .9f, .016f); d2 = mx(d2, .115f - ax);
  return su(s, MF(d2, { f w = .5f + .5f * std::cos(th * 8 + sd); return Mat{mix(A[v] * .85f, B[v], .08f + .5f * w), .26f, 0, 0}; }), .02f);
}
template <bool M> S<M> cookie(V p, int) {
  V q = p - V{0, .19f, 0}; f a = std::atan2(q.y, q.x), r = len(q.x, q.y), R = .166f + .0045f * std::sin(a * 9) + .003f * std::sin(a * 5 + 1);
  f d = ext(r - R, q.z, .034f, .024f); if (HI) d -= .005f * fbm(q * 34, 4);
  S<M> s = MF(d, { f n = fbm(q * 24, 4); V c = hex(0xc98945) * (1 + .5f * n); return Mat{mix(c, hex(0x8a5228), sst(.125f, .17f, r) * .55f), .82f, 0, 0}; });
  f di = ext(r - .134f - .010f * std::sin(a * 7 + .6f) - .005f * std::sin(a * 12), q.z - .035f, .013f, .012f); s = un(s, MK(di, hex(0xfff2ea), .25f, 0, 0));
  V e = {std::fabs(q.x) - .05f, q.y - .028f, q.z - .05f}; s = un(s, MK(ell(e, .019f, .025f, .012f), hex(0x3a2016), .15f, 0, 0));
  s = un(s, MK(bez(q, {-.052f, -.02f, .049f}, {0, -.078f, .05f}, {.052f, -.02f, .049f}, .008f, .008f), hex(0x3a2016), .2f, 0, 0)); s = un(s, MK(ell({std::fabs(q.x) - .088f, q.y + .012f, q.z - .047f}, .02f, .014f, .005f), hex(0xf58ea0), .4f, 0, 0));
  { f sa = a / TAU * 13; int k = (int)std::floor(sa + .5f); f u = (sa - k) / 13 * TAU; V w = {.112f * std::sin(u) * 1.0f, r * std::cos(u) - .112f, q.z - .049f}; f an = h01(k + 40, 3) * PI; if (q.y > .055f || q.y < -.06f) { static const V sc[4] = {hex(0xe0334a), hex(0x2f9e63), hex(0xf2b431), hex(0x4aa3dc)}; s = un(s, MK(cap(w, {-.012f * std::cos(an), -.012f * std::sin(an), 0}, {.012f * std::cos(an), .012f * std::sin(an), 0}, .006f), sc[(k + 26) & 3], .3f, 0, 0)); } }
  return s;
}
template <bool M> S<M> ornament(V p, int v) {
  static const V A[3] = {hex(0xc91f35), hex(0xe2a83a), hex(0x2f7fc4)}, B[3] = {hex(0xf3c766), hex(0xb91d33), hex(0xf4f9ff)};
  V q = p - V{0, .16f, 0}; f th = std::atan2(q.x, q.z), la = q.y / .16f;
  S<M> s = MF(sph(q, .16f), { f band = std::fabs(la) - .30f, zig = std::fabs(la - .16f * (tri(th / TAU * 9) * 2 - 1)) - .055f, ln = std::fabs(std::fabs(la) - .38f) - .025f; bool g = zig < 0 || ln < 0; f dots = len(fr(th / TAU * 18) - .5f, (std::fabs(la) - .62f) * 5) - .22f; if (dots < 0) g = true; V c = g ? B[v] : band < 0 ? A[v] * .55f : A[v]; f gl = g ? .35f + .3f * h01((int)(q.x * 900), (int)(q.y * 900), (int)(q.z * 900)) : .08f; return Mat{c, gl, g && v < 2 ? .9f : .45f, 0}; });
  f fl = .004f * std::cos(th * 12); s = un(s, MK(cyl(q - V{0, .168f, 0}, .046f + fl, .026f, .008f) * .9f, GOLD, .25f, 1, 0)); s = un(s, MK(cyl(q - V{0, .198f, 0}, .03f, .008f, .005f), GOLDD, .3f, 1, 0)); s = un(s, MK(torz(q - V{0, .228f, 0}, .026f, .0075f), GOLD, .25f, 1, 0)); return s;
}
template <bool M> S<M> cane(V p, int) {
  f d, t; if (p.y < .425f) { d = len(p.x, p.z) - .038f; d = mx(d, .037f - p.y); d = mn(d, sph(p - V{0, .038f, 0}, .038f)); t = p.y; }
  else { V q = {p.x - .085f, p.y - .425f, p.z}; f a = std::atan2(q.y, -q.x); f ac = cl(a, 0, 3.45f); V c = {-.085f * std::cos(ac), .085f * std::sin(ac), 0}; d = len(q - c) - .038f; t = .425f + ac * .085f; }
  if (p.x > .09f && p.y < .425f) { V c = {.085f - .085f * std::cos(3.45f), .425f + .085f * std::sin(3.45f), 0}; f d2 = len(p - c) - .038f; f aa = cl(std::atan2(p.y - .425f, .085f - p.x), -PI, 0); (void)aa; V q = {p.x - .17f, p.y - .425f, p.z}; f d3 = mx(len(q.x, q.z) - .038f, std::fabs(q.y) - .02f); if (mn(d2, d3) < d) { d = mn(d2, d3); t = .692f - q.y; } }
  f ph = p.y < .425f && p.x < .085f ? std::atan2(p.z, p.x) : std::atan2(p.z, len(p.x - .085f, p.y - .425f) - .085f);
  return MF(d, { f u = t * 7.2f + ph / TAU; f w = fr(u); V c = w < .40f ? hex(0xd01f36) : (w > .60f && w < .70f) ? hex(0x2f8f5c) : hex(0xfff7ef); return Mat{c, .16f, 0, 0}; });
}
// 선물 상자의 포장지 무늬
static Mat paper(V q, int v, f ny) {
  f u = std::fabs(q.x) > .2095f || std::fabs(q.z) > .2095f ? 0 : 0; (void)u; V2 a = std::fabs(ny) > .7f ? V2{q.x, q.z} : std::fabs(q.x) > std::fabs(q.z) ? V2{q.z, q.y} : V2{q.x, q.y}; f s = .115f; V2 g = {a.x / s + 9, a.y / s + 9}; int i = (int)std::floor(g.x), j = (int)std::floor(g.y); V2 c = {(g.x - i - .5f) * s, (g.y - j - .5f) * s};
  if (v == 0) { f an = std::atan2(c.y, c.x), r = len(c); f sn = std::fabs(std::fmod(an + TAU * 3 + PI / 6, PI / 3) - PI / 6) * r; bool on = r < .040f && (sn < .0045f || (std::fabs(r - .025f) < .005f && sn < .013f)); if ((i + j) & 1) on = r < .009f; return {on ? hex(0xffe2ac) : hex(0xb8182b), on ? .4f : .46f, 0, 0}; }
  if (v == 1) { f d = fr((a.x + a.y) / .085f); return {d < .42f ? hex(0xf3ead2) : d < .5f ? hex(0xd9a441) : hex(0x1f6a47), .48f, 0, 0}; }
  if (v == 2) { V2 k = (j & 1) ? V2{fr(g.x + .5f) - .5f, g.y - j - .5f} : V2{g.x - i - .5f, g.y - j - .5f}; f r = len(k); return {r < .20f ? hex(0xfff8ea) : hex(0x3a90bf), .45f, 0, 0}; }
  { f st = star2(c, 5, .034f, .015f); if ((i + j) & 1) st = len(c) - .006f; return {st < 0 ? hex(0xf0c25a) : hex(0x5c3a86), .45f, 0, 0}; }
}
template <bool M> S<M> gift(V p, int v) {
  static const V R[4] = {hex(0xe0ab45), hex(0xc41f33), hex(0xe8b04a), hex(0xf0e4f6)}; V rc = R[v]; f me = v == 1 || v == 3 ? 0 : .55f;
  f wob = .004f * std::sin(p.y * 17) * 1; S<M> s = MF(box(p - V{0, .172f, 0}, .208f + wob, .17f, .208f + wob, .018f), { f nx = std::fabs(p.x), nz = std::fabs(p.z); return paper(p, v, nx < .2f && nz < .2f ? 1 : 0); });
  s = un(s, MF(box(p - V{0, .392f, 0}, .236f, .05f, .236f, .016f), { bool top = p.y > .43f; return paper(p + V{0, .02f, 0}, v, top ? 1 : 0); }));
  auto rb = [&](f w) { f a = mn(mx(std::fabs(p.x) - w, box(p - V{0, .175f, 0}, .215f, .175f, .215f, .018f)), mx(std::fabs(p.z) - w, box(p - V{0, .175f, 0}, .215f, .175f, .215f, .018f))), b = mn(mx(std::fabs(p.x) - w, box(p - V{0, .392f, 0}, .243f, .057f, .243f, .018f)), mx(std::fabs(p.z) - w, box(p - V{0, .392f, 0}, .243f, .057f, .243f, .018f))); return mn(a, b); };
  s = un(s, MF(rb(.047f), { f e = mn(std::fabs(std::fabs(p.x) - .036f), std::fabs(std::fabs(p.z) - .036f)); return Mat{rc * (e < .0035f ? .72f : 1.f), .34f, me, 0}; }));
  V b = p - V{0, .452f, 0}; int id; V k = polar(b, 4, &id, PI / 4); V a = rx(k - V{0, .012f, .02f}, .0f); V l = {a.z * .92f + a.y * .30f - .062f, a.y * .92f - a.z * .30f - .012f, a.x}; f lp = std::fabs(box2({l.x, l.y}, .064f, .036f, .035f)) - .0065f; f lo = ext(lp, l.z, mix(.020f, .042f, sst(-.06f, .03f, l.x)), .005f);
  V k2 = polar(b, 2, &id, .55f); f w = .03f, tl = mx(std::fabs(k2.x) - w, mx(-k2.z, k2.z - .205f + .035f * (1 - std::fabs(k2.x) / w))); f t2 = ext(tl, k2.y - .004f - .012f * std::sin(k2.z * 26), .007f, .004f) * .8f;
  s = un(s, MF(mn(mn(lo, t2), ell(b - V{0, .022f, 0}, .034f, .028f, .034f)), { return Mat{rc * mix(.72f, 1.06f, .5f + .5f * std::sin(l.y * 170)), .34f, me, 0}; }));
  f sn = p.y > .40f ? smax(ell(p - V{-.10f, .435f, .10f}, .13f, .028f, .11f), -(p.y - .438f), .01f) : 1.f; (void)sn; return s;
}
template <bool M> S<M> stocking(V p, int v) {
  V c = v ? hex(0x1f6b49) : hex(0xb81c2f), c2 = hex(0xf5ead6); V q = {p.x, p.y, p.z * 1.22f};
  f leg = capt(q, {0, .43f, 0}, {0, .17f, 0}, .092f, .084f), ft = capt(q, {.0f, .118f, 0}, {.155f, .090f, 0}, .088f, .082f), d = smin(leg, ft, .09f); f ang = std::atan2(p.z, p.x), al = p.y > .16f ? p.y : .16f - (p.x + .02f) * 1.0f; f k = HI ? knit(ang * 13 / PI, al * 38) : 0; d -= .0065f * k;
  S<M> s = MF(d * .82f, { f toe = len(V{q.x - .19f, q.y - .08f, q.z}) - .082f, heel = len(V{q.x + .055f, q.y - .085f, q.z}) - .072f; V cc = toe < 0 || heel < 0 ? c2 : c; f st = p.y - .315f; if (std::fabs(st) < .055f) { f z = tri(ang / TAU * 8); if (std::fabs(st - .025f * (z * 2 - 1)) < .011f || std::fabs(std::fabs(st) - .047f) < .007f) cc = c2; } return mKnit(cc, k); });
  f fu = cyl(q - V{0, .505f, 0}, .117f, .056f, .045f); if (HI) fu -= .014f * fbm(p * 34, 3); s = un(s, MF(fu * .85f, { return Mat{mix(hex(0xfffaf2), hex(0xd6d4e6), cl(.2f - .8f * fbm(p * 26, 3))), .97f, 0, 0}; }));
  s = un(s, MK(torz(rz(p - V{-.10f, .575f, 0}, 0), .036f, .010f), c, .9f, 0, 0)); return un(s, holly<M>(ry(p - V{.03f, .515f, .098f}, 0), .085f));
}
template <bool M> S<M> ginger(V p, int) {
  V m = mirx(p); V2 q = {m.x, m.y}; f d = len(m.x, (m.y - .505f) * 1.04f) - .128f; d = smin(d, seg2(q, {0, .34f}, {0, .245f}) - .102f, .05f); d = smin(d, seg2(q, {.06f, .365f}, {.245f, .405f}) - .055f, .045f); d = smin(d, seg2(q, {.05f, .2f}, {.098f, .066f}) - .062f, .045f);
  f e = ext(d, p.z, .046f, .026f); if (HI) e -= .0035f * fbm(p * 34, 4);
  S<M> s = MF(e, { f n = fbm(p * 20, 4); V c = hex(0xb36a32) * (1 + .5f * n); return Mat{mix(c, hex(0x7a421e), sst(-.03f, 0, d) * .5f), .84f, 0, 0}; });
  f z = std::fabs(p.z - .046f); auto ice = [&](f a) { return len(a, z) - .0085f; }; V ic = hex(0xfff6ee);
  f wv = .008f * std::sin(m.y * 150); f arm = mx(std::fabs(m.x - .218f - .009f * std::sin(m.y * 120)), d + .012f), leg = mx(std::fabs(m.y - .105f - .008f * std::sin(m.x * 130)), mx(d + .012f, m.y - .2f)); (void)wv; s = un(s, MK(ice(arm), ic, .3f, 0, 0)); s = un(s, MK(ice(leg), ic, .3f, 0, 0));
  s = un(s, MK(bez(p, {-.052f, .482f, .049f}, {0, .425f, .05f}, {.052f, .482f, .049f}, .0085f, .0085f), ic, .3f, 0, 0)); s = un(s, MK(ell(m - V{.046f, .53f, .048f}, .017f, .021f, .012f), hex(0x33201a), .15f, 0, 0)); s = un(s, MK(ell(m - V{.082f, .492f, .046f}, .018f, .013f, .006f), hex(0xf08a98), .5f, 0, 0));
  for (int i = 0; i < 3; i++) { static const V bc[3] = {hex(0xcf2338), hex(0x2f9a5e), hex(0xf0b030)}; s = un(s, MK(ell(p - V{0, .345f - i * .062f, .05f}, .020f, .020f, .014f), bc[i], .15f, 0, 0)); }
  return un(s, loopBow<M>(p - V{0, .405f, .058f}, .085f, hex(0xc4202f)));
}
template <bool M> S<M> bell(V p, int) {
  f y = p.y, r = len(p.x, p.z), t = cl((y - .07f) / .27f), R = .072f + .055f * (1 - t) + .085f * std::pow(1 - t, 3.2f); f d = (r - R) * .74f; d = smax(d, y - .335f, .05f); d = smax(d, .062f - y, .012f); f in = smax((r - R + .024f) * .74f, y - .29f, .04f); d = smax(d, -in, .008f); d = smin(d, tor(p - V{0, .072f, 0}, .203f, .013f), .015f);
  f gr = mn(std::fabs(y - .125f), std::fabs(y - .285f)); d -= .004f * sst(.012f, .004f, gr); f th = std::atan2(p.x, p.z);
  S<M> s = MF(d, { bool pat = y > .15f && y < .235f && star2({(fr(th / TAU * 7) - .5f) * .12f, y - .192f}, 5, .032f, .014f) < 0; return Mat{pat ? hex(0xfff0c0) : r < R - .015f ? GOLDD * .5f : GOLD, pat ? .18f : .24f, 1, 0}; });
  s = un(s, MK(sph(p - V{0, .058f, 0}, .046f), GOLDD, .3f, 1, 0)); s = un(s, MK(torz(p - V{0, .355f, 0}, .026f, .010f), GOLD, .25f, 1, 0)); return un(s, loopBow<M>(p - V{0, .372f, .055f}, .17f, hex(0xc01d30)));
}
template <bool M> S<M> cocoa(V p, int) {
  f th = std::atan2(p.x, p.z), y = p.y - .012f, r = len(p.x, p.z), R = .172f + .022f * sst(0, .28f, y) - .02f * sst(.05f, 0, y); f d = smax((r - R) * .95f, std::fabs(y - .15f) - .15f, .02f); d = smax(d, -smax(r - R + .024f, .03f - y, .02f), .012f);
  f ha = torz(ry(p - V{.222f, .165f, 0}, 0), .074f, .024f); d = smin(d, mx(ha, .165f - r), .022f);
  S<M> s = MF(d, { V c = hex(0xb81c2f); f b = y - .155f; if (std::fabs(b) < .062f && r > .15f && p.x < .2f) { f u = fr(th / TAU * 9) - .5f; f a = std::atan2(b, u * .13f), q = len(b, u * .13f); f sn = std::fabs(std::fmod(a + TAU * 3 + PI / 6, PI / 3) - PI / 6) * q; if (q < .042f && (sn < .006f || (std::fabs(q - .025f) < .006f && sn < .013f))) c = CREAM; } if (std::fabs(std::fabs(b) - .076f) < .007f && r > .15f && p.x < .2f) c = CREAM; if (y > .288f || r < R - .02f) c = CREAM; return Mat{c, .2f, 0, 0}; });
  s = un(s, MK(cyl(p - V{0, .27f, 0}, .166f, .01f, .004f), hex(0x5a301c), .25f, 0, 0));
  { V q = p - V{-.02f, .285f, -.01f}; f a = std::atan2(q.z, q.x), h = q.y; f cr = 1e9f; for (int i = 0; i < 3; i++) { f rr = .078f - .028f * i; cr = mn(cr, len(len(q.x, q.z) - rr * (1 + .06f * std::sin(a * 6 + i)), h - .022f - .034f * i) - .034f + .004f * i); } cr = smin(cr, sph(q - V{0, .115f, 0}, .018f), .03f); s = un(s, MF(cr * .85f, { return Mat{mix(hex(0xfffaf0), hex(0xe6cdb2), cl(.1f + .7f * fbm(p * 30, 3))), .7f, 0, 0}; })); }
  auto mm = [&](V c, f a, f b, V col) { V q = rx(rz(p - c, a), b); s = un(s, MK(box(q, .030f, .026f, .030f, .012f), col, .85f, 0, 0)); }; mm({.085f, .305f, .075f}, .3f, .4f, hex(0xfff3f0)); mm({-.085f, .302f, .085f}, -.4f, .2f, hex(0xffd3da)); mm({.10f, .30f, -.06f}, .5f, -.3f, hex(0xfff3f0));
  { V q = rz(p - V{-.10f, .30f, -.05f}, -.32f); f t = q.y; f c = cap(q, {0, -.06f, 0}, {0, .13f, 0}, .013f); f hk = torz(q - V{.034f, .13f, 0}, .034f, .013f); hk = mx(hk, .13f - q.y); s = un(s, MF(mn(c, hk), { return Mat{fr(t * 17 + std::atan2(q.z, q.x) / TAU) < .5f ? RED : hex(0xfff6ee), .18f, 0, 0}; })); }
  f co = cyl(p - V{0, .006f, 0}, .235f + .006f * std::cos(th * 24), .010f, .005f); if (HI) co -= .003f * knit(th * 12, r * 40); return un(s, MF(co, { return Mat{fr(r * 14) < .5f ? hex(0xefe2c8) : hex(0x2f7a56), .95f, 0, 0}; }));
}
template <bool M> S<M> post(V p, int) {
  f th = std::atan2(p.x, p.z), r = len(p.x, p.z); f d = cyl(p - V{0, .78f, 0}, .185f, .74f, .05f);
  S<M> s = MF(d, { f u = fr(p.y * 1.35f + th / TAU); V c = u < .44f ? hex(0xc81f35) : (u > .64f && u < .74f) ? hex(0x2f8f5c) : hex(0xfff6ee); return Mat{c, .2f, 0, 0}; }); s = un(s, MK(tor(p - V{0, 1.46f, 0}, .17f, .045f), GOLD, .28f, 1, 0));
  f sn = ell(p - V{.01f, 1.50f, 0}, .27f, .20f, .26f); sn = smax(sn, 1.44f - p.y + .05f * std::sin(th * 4 + 1), .05f) - bSnow(p, .5f); s = un(s, MF(sn, { return mSnow(p, .4f); }));
  f b = ell(p, .40f, .13f, .38f) - .03f * vnoise(p * 6) - bSnow(p, .5f); (void)r; return su(s, MF(b, { return mSnow(p, .4f); }), .05f);
}
