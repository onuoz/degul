// 조각한 모양(models.h)을 게임에서 쓸 그물과 그림으로 바꾸는 도구
//   ./sculpt view <이름[:변형]|all> [크기]      모양을 바로 그려서 out/view-*.ppm 으로 본다 (빠른 확인용)
//   ./sculpt bake [옵션]                        그물을 뜨고 펼쳐서 색, 결, 그늘, 불빛을 굽는다 → out/mesh.bin, out/meta.json, out/page*-*.ppm
//      draft            거칠게 빨리 굽는다
//      cached           out/cache에 남은 그물을 다시 쓴다 (모양을 고친 모형은 그 파일을 지우고 굽는다)
//      old=<폴더>       앞서 구운 결과에서 그대로인 모형을 옮겨 온다. tpu=<장마다 배율 넷>을 같이 줘야 자리가 맞는다
//      freshlod         멀리 볼 나무만 새로 굽는다
//      charts           굽지 않고 그림 장에 다 들어가는지만 본다 (장마다 배율도 적어 준다)
#include <cstdio>
#include <cstring>
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <chrono>
#include <sys/stat.h>
#include "sdf.h"
#include "models.h"
#include "lib/meshoptimizer/src/meshoptimizer.h"
#include "lib/xatlas/source/xatlas/xatlas.h"
bool HI = false;
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
template <class F> static void par(int n, F fn) {
  int nt = std::max(1u, std::thread::hardware_concurrency()); std::atomic<int> k{0}; std::vector<std::thread> th;
  for (int t = 0; t < nt; t++) th.emplace_back([&] { for (int i; (i = k++) < n;) fn(i); });
  for (auto &t : th) t.join();
}
static V grad(const Model &m, V p, f e) {
  const V a = {1, -1, -1}, b = {-1, -1, 1}, c = {-1, 1, -1}, d = {1, 1, 1};
  return a * m.D(p + a * e) + b * m.D(p + b * e) + c * m.D(p + c * e) + d * m.D(p + d * e);
}
static f size_(const Model &m) { V d = m.hi - m.lo; return mx(d.x, mx(d.y, d.z)); }

// ----- 그늘 -----
static f occl(const Model &m, V p, V n, int N, f R, uint32_t seed) {
  V u = nrm(std::fabs(n.y) < .9f ? cross(n, V{0, 1, 0}) : cross(n, V{1, 0, 0})), w = cross(n, u);
  f rot = (hsh((int)seed, 7, 3) & 4095) / 4096.f * TAU, sum = 0, e = R * .012f;
  for (int i = 0; i < N; i++) {
    f r2 = (i + .5f) / N, a = rot + i * 2.39996323f, r = std::sqrt(r2), z = std::sqrt(1 - r2);
    V d = u * (r * std::cos(a)) + w * (r * std::sin(a)) + n * z;
    f t = e * 2, hit = 0;
    for (int s = 0; s < 22; s++) {
      f q = m.D(p + d * t);
      if (q < e * .35f) { hit = 1 - t / R; break; }
      t += mx(q * .9f, e); if (t > R) break;
    }
    if (m.open && d.y < 0) { f g = (p.y - m.lo.y) / -d.y; if (g < R) hit = mx(hit, .6f * (1 - g / R)); }
    sum += hit;
  }
  return 1 - sum / N;
}
static V spill(const Model &m, V p, V n) {                 // 전구와 창문에서 번져 나오는 빛
  V e = {0, 0, 0};
  for (const Lt &l : m.lights) {
    V d = l.p - p; f d2 = dot(d, d); if (d2 > l.r * l.r) continue;
    f dl = std::sqrt(d2); V u = d / mx(dl, 1e-5f); f nl = cl(dot(n, u) * .75f + .25f); if (nl <= 0) continue;
    f fall = sq(1 - d2 / (l.r * l.r)), t = l.r * .03f, vis = 1, end = dl * .8f - l.r * .04f;
    for (int s = 0; s < 12 && t < end; s++) { f q = m.D(p + u * t + n * (l.r * .01f)); if (q < l.r * .002f) { vis = 0; break; } vis = mn(vis, q * 9 / t); t += mx(q, l.r * .03f); }
    e = e + l.c * (l.I * fall * nl * cl(vis));
  }
  return e;
}
struct Px { V c, n, g; f ao, rough, metal; };
// 표면의 한 점을 칠한다. e: 결을 잴 간격
static void paint(const Model &m, V p, f e, V &c, V &n, V &g, f &rough, f &metal) {
  HI = true; n = nrm(grad(m, p, e)); S<true> s = m.M(p); HI = false;
  f sz = size_(m), k = sz * .011f; V sn = nrm(grad(m, p, k * .5f));
  f cvx = cl(1 + m.D(p - sn * k) / k), ccv = cl(1 - m.D(p + sn * k) / k);
  f var = 1 + .05f * fbm(p * (5 / sz), 3);
  c = s.m.c * var; if (s.m.metal < .5f) c = mix(c, c * 1.25f + V{.03f, .03f, .03f}, cvx * .35f * (1 - s.m.emit));
  c = c * (1 - .3f * ccv);
  rough = s.m.rough; metal = s.m.metal; g = s.m.c * s.m.emit;
}

// ----- 바로 보기 -----
static V aces(V c) { auto t = [](f x) { x *= .82f; return cl((x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f)); }; return {t(c.x), t(c.y), t(c.z)}; }
static void view(const Model &m, int W, std::vector<uint8_t> &out) {
  out.assign(W * W * 3, 0); V c = (m.lo + m.hi) * .5f, half = (m.hi - m.lo) * .5f; f R = len(half) * .92f, sz = size_(m);
  V dir = nrm(V{.62f, .5f, 1}), L = nrm(V{-.62f, .95f, .6f}); V rt = nrm(cross(V{0, 1, 0}, dir)), up = cross(dir, rt); f F = 5.2f;
  V eye = c + dir * (R * F);
  auto sky = [](V d) { f h = d.y; V a = hex(0x2a3c86), b = hex(0x8fa8ea); return mix(b, a, sst(-.1f, .8f, h)) * .9f; };
  par(W, [&](int y) { for (int x = 0; x < W; x++) {
    V acc = {0, 0, 0}; const int A = 2;
    for (int s = 0; s < A * A; s++) {
      f u = ((x + (s % A + .5f) / A) / W * 2 - 1) * R, w = (1 - (y + (s / A + .5f) / A) / W * 2) * R;
      V d = nrm(c + rt * u + up * w - eye), p = eye; f t = R * (F - 1.25f), T = R * (F + 1.4f), q = 0; bool hit = false;
      for (int i = 0; i < 160 && t < T; i++) { p = eye + d * t; q = m.D(p); if (p.y < m.lo.y) q = 1e9f; if (q < sz * .0005f) { hit = true; break; } t += mn(q * .85f, sz * .2f); }
      V col; f tg = d.y < 0 ? (m.lo.y - eye.y) / d.y : 1e9f;
      if (hit) {
        V al, n, g; f ro, me; paint(m, p, sz * .0022f, al, n, g, ro, me);
        f ao = occl(m, p, n, 20, m.ao, x * 7919 + y * 104729 + s), nl = mx(dot(n, L), 0), sh = 1, tt = sz * .01f;
        for (int i = 0; i < 40 && tt < sz; i++) { f h = m.D(p + n * (sz * .004f) + L * tt); if (h < sz * .0004f) { sh = 0; break; } sh = mn(sh, 14 * h / tt); tt += mx(h, sz * .008f); }
        V H = nrm(L - d); f a2 = sq(ro * ro), nh = mx(dot(n, H), 0), D = a2 / (PI * sq(nh * nh * (a2 - 1) + 1) + 1e-6f), nv = mx(-dot(n, d), .02f), fre = std::pow(1 - nv, 5.f);
        V f0 = mix(V{.04f, .04f, .04f}, al, me), dif = al * (1 - me), rf = d - n * (2 * dot(d, n));
        V sun = V{1.0f, .93f, .82f} * 2.5f, amb = mix(hex(0x8d7fb8) * .55f, hex(0xb9ccff), n.y * .5f + .5f) * .85f;
        col = (dif * (nl * sh) + f0 * mn(D * .25f * nl * sh, 6)) * sun + dif * amb * ao + (sky(rf) * mix(f0, V{1, 1, 1}, fre * (1 - ro))) * (mix(1.2f, .35f, ro) * ao) + g * 2.2f + al * spill(m, p, n);
      } else if (tg < T * 1.6f) {
        V q2 = eye + d * tg; q2.y = m.lo.y; f sh = 1, tt = sz * .01f;
        for (int i = 0; i < 40 && tt < sz * 1.2f; i++) { f h = m.D(q2 + L * tt); if (h < sz * .0004f) { sh = 0; break; } sh = mn(sh, 10 * h / tt); tt += mx(h, sz * .01f); }
        f ao = cl(m.D(q2 + V{0, sz * .03f, 0}) / (sz * .12f) + .25f);
        col = hex(0xdfe8fb) * (V{1.0f, .93f, .82f} * (1.5f * sh) + hex(0xb9ccff) * (.62f * ao));
      } else col = sky(d);
      col = aces(col); acc = acc + V{l2s(col.x), l2s(col.y), l2s(col.z)};
    }
    acc = acc * (255.f / (A * A)); uint8_t *o = &out[(y * W + x) * 3]; o[0] = (uint8_t)cl(acc.x, 0, 255); o[1] = (uint8_t)cl(acc.y, 0, 255); o[2] = (uint8_t)cl(acc.z, 0, 255);
  } });
}
static void ppm(const std::string &fn, int w, int h, const std::vector<uint8_t> &d) { FILE *o = fopen(fn.c_str(), "wb"); fprintf(o, "P6\n%d %d\n255\n", w, h); fwrite(d.data(), 1, d.size(), o); fclose(o); }

// ----- 그물 뜨기 -----
struct Mesh { std::vector<V> p, n; std::vector<uint32_t> ix; };
static Mesh extract(const Model &m) {
  V ext = m.hi - m.lo; f h = size_(m) / m.grid; int nx = (int)std::ceil(ext.x / h) + 1, ny = (int)std::ceil(ext.y / h) + 1, nz = (int)std::ceil(ext.z / h) + 1; const int B = 8;
  auto id = [&](int x, int y, int z) { return ((size_t)z * (ny + 1) + y) * (nx + 1) + x; };
  std::vector<f> g((size_t)(nx + 1) * (ny + 1) * (nz + 1), 1e3f);
  int bx = nx / B + 1, by = ny / B + 1, bz = nz / B + 1; std::vector<uint8_t> act(bx * by * bz, 0);
  par(bx * by * bz, [&](int k) {
    int x = k % bx, y = k / bx % by, z = k / bx / by; V c = m.lo + V{(x * B + B * .5f) * h, (y * B + B * .5f) * h, (z * B + B * .5f) * h};
    f d = m.D(c), r = h * B * .8660254f * 1.7f; if (std::fabs(d) > r) { if (d < 0) for (int a = 0; a <= B; a++) for (int b = 0; b <= B; b++) for (int e = 0; e <= B; e++) { int X = x * B + e, Y = y * B + b, Z = z * B + a; if (X <= nx && Y <= ny && Z <= nz) g[id(X, Y, Z)] = -1e3f; } return; }
    act[k] = 1;
  });
  par(bz * 2, [&](int zz) { int z = zz; if (z >= bz) return; for (int y = 0; y < by; y++) for (int x = 0; x < bx; x++) if (act[(z * by + y) * bx + x])
    for (int a = 0; a <= B; a++) for (int b = 0; b <= B; b++) for (int e = 0; e <= B; e++) { int X = x * B + e, Y = y * B + b, Z = z * B + a; if (X <= nx && Y <= ny && Z <= nz) g[id(X, Y, Z)] = m.D(m.lo + V{X * h, Y * h, Z * h}); } });
  std::vector<int> cell((size_t)(nx + 1) * (ny + 1) * (nz + 1), -1); Mesh M;
  static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) {
    f v[8]; int s = 0; for (int i = 0; i < 8; i++) { v[i] = g[id(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; s |= (v[i] < 0) << i; }
    if (!s || s == 255) continue;
    V c = {0, 0, 0}; int n = 0;
    for (auto &e : E) { f a = v[e[0]], b = v[e[1]]; if ((a < 0) == (b < 0)) continue; f t = std::fabs(a) > 900 || std::fabs(b) > 900 ? .5f : a / (a - b); V A = {(f)(e[0] & 1), (f)(e[0] >> 1 & 1), (f)(e[0] >> 2)}, Bv = {(f)(e[1] & 1), (f)(e[1] >> 1 & 1), (f)(e[1] >> 2)}; c = c + mix(A, Bv, t); n++; }
    c = c / (f)n; cell[id(x, y, z)] = (int)M.p.size(); M.p.push_back(m.lo + V{(x + c.x) * h, (y + c.y) * h, (z + c.z) * h});
  }
  auto quad = [&](int a, int b, int c, int d, bool flip) { if (a < 0 || b < 0 || c < 0 || d < 0) return; uint32_t q[6] = {(uint32_t)a, (uint32_t)b, (uint32_t)c, (uint32_t)a, (uint32_t)c, (uint32_t)d}; if (flip) { std::swap(q[1], q[2]); std::swap(q[4], q[5]); } for (uint32_t i : q) M.ix.push_back(i); };
  for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) {
    bool s = g[id(x, y, z)] < 0;
    if (y && z && s != (g[id(x + 1, y, z)] < 0)) quad(cell[id(x, y - 1, z - 1)], cell[id(x, y, z - 1)], cell[id(x, y, z)], cell[id(x, y - 1, z)], !s);
    if (x && z && s != (g[id(x, y + 1, z)] < 0)) quad(cell[id(x - 1, y, z - 1)], cell[id(x - 1, y, z)], cell[id(x, y, z)], cell[id(x, y, z - 1)], !s);
    if (x && y && s != (g[id(x, y, z + 1)] < 0)) quad(cell[id(x - 1, y - 1, z)], cell[id(x, y - 1, z)], cell[id(x, y, z)], cell[id(x - 1, y, z)], !s);
  }
  // 꼭짓점을 진짜 표면으로 끌어다 붙인다
  M.n.resize(M.p.size());
  par((int)(M.p.size() / 512 + 1), [&](int b) { for (size_t i = b * 512; i < std::min(M.p.size(), (size_t)(b + 1) * 512); i++) {
    V p = M.p[i], o = p; for (int k = 0; k < 4; k++) { V G = grad(m, p, h * .25f); f l = len(G) / (4 * h * .25f); if (l < 1e-4f) break; V s = nrm(G) * cl(m.D(p) / mx(l, .3f), -h * .5f, h * .5f); if (m.open && p.y < m.lo.y + h * 1.6f) s.y = 0; p = p - s; }
    if (len(p - o) > h * 1.2f) p = o; M.p[i] = p; M.n[i] = nrm(grad(m, p, h * .4f));
  } });
  return M;
}
static void keepBig(Mesh &M, f frac) {                      // 떨어져 나온 부스러기를 지운다
  std::vector<int> P(M.p.size()); for (size_t i = 0; i < P.size(); i++) P[i] = (int)i;
  std::function<int(int)> F = [&](int a) { while (P[a] != a) a = P[a] = P[P[a]]; return a; };
  for (size_t i = 0; i < M.ix.size(); i += 3) { P[F(M.ix[i])] = F(M.ix[i + 1]); P[F(M.ix[i + 1])] = F(M.ix[i + 2]); }
  std::vector<int> c(P.size(), 0); for (size_t i = 0; i < M.ix.size(); i += 3) c[F(M.ix[i])]++;
  std::vector<uint32_t> o; for (size_t i = 0; i < M.ix.size(); i += 3) if (c[F(M.ix[i])] > frac * M.ix.size() / 3) o.insert(o.end(), &M.ix[i], &M.ix[i] + 3);
  M.ix.swap(o);
}
static void dropTiny(Mesh &M, f ext_) {                      // 멀리서 볼 그물에서는 전구나 구슬처럼 작은 조각을 뺀다 (색은 겉면에 그대로 구워진다)
  std::vector<int> P(M.p.size()); for (size_t i = 0; i < P.size(); i++) P[i] = (int)i; auto F = [&](int a) { while (P[a] != a) a = P[a] = P[P[a]]; return a; };
  for (size_t i = 0; i < M.ix.size(); i += 3) { P[F(M.ix[i])] = F(M.ix[i + 1]); P[F(M.ix[i + 1])] = F(M.ix[i + 2]); }
  std::vector<V> lo(P.size(), V{1e9f, 1e9f, 1e9f}), hi(P.size(), V{-1e9f, -1e9f, -1e9f}); f big = 0; for (uint32_t i : M.ix) { int k = F(i); V p = M.p[i]; lo[k] = {mn(lo[k].x, p.x), mn(lo[k].y, p.y), mn(lo[k].z, p.z)}; hi[k] = {mx(hi[k].x, p.x), mx(hi[k].y, p.y), mx(hi[k].z, p.z)}; big = mx(big, len(hi[k] - lo[k])); }
  std::vector<uint32_t> o; for (size_t i = 0; i < M.ix.size(); i += 3) { int k = F(M.ix[i]); if (len(hi[k] - lo[k]) > mn(ext_, big * .6f)) o.insert(o.end(), &M.ix[i], &M.ix[i] + 3); } M.ix.swap(o);
}
static void compact(Mesh &M) {
  std::vector<int> r(M.p.size(), -1); Mesh o; for (uint32_t i : M.ix) { if (r[i] < 0) { r[i] = (int)o.p.size(); o.p.push_back(M.p[i]); o.n.push_back(M.n[i]); } o.ix.push_back(r[i]); } M = std::move(o);
}
static std::vector<uint32_t> simplify(const std::vector<V> &p, const std::vector<uint32_t> &ix, size_t tris, f err) {
  std::vector<uint32_t> o(ix.size()); f e = 0;
  size_t n = meshopt_simplify(o.data(), ix.data(), ix.size(), &p[0].x, p.size(), sizeof(V), tris * 3, err, 0, &e); o.resize(n);
  if (n > tris * 3 * 1.35f) { std::vector<uint32_t> q(ix.size()); size_t k = meshopt_simplifySloppy(q.data(), o.data(), o.size(), &p[0].x, p.size(), sizeof(V), tris * 3, 1e9f, &e); if (k >= 12) { q.resize(k); return q; } }
  return o;
}

// ----- 앞서 구운 결과 다시 쓰기 -----
// 그물도 펼친 모양도 그대로인 모형은 예전 그림에서 네모째 옮겨 온다. 고친 모형만 새로 굽게 되어 훨씬 빠르다
struct Old {
  struct E { std::string n; int v, l, pg; size_t vo, vc, io, ic; }; std::vector<E> e; std::vector<uint16_t> raw; std::vector<uint8_t> im[8][4]; bool on = false;
  static bool rd(const std::string &fn, std::vector<uint8_t> &d) { FILE *f0 = fopen(fn.c_str(), "rb"); if (!f0) return false; int w = 0, h = 0, mxv = 0; if (fscanf(f0, "P6 %d %d %d", &w, &h, &mxv) != 3) { fclose(f0); return false; } fgetc(f0); d.resize((size_t)w * h * 3); size_t k = fread(d.data(), 1, d.size(), f0); fclose(f0); return k == d.size(); }
  void load(const std::string &dir, int pages) {
    FILE *f0 = fopen((dir + "/meta.json").c_str(), "rb"); if (!f0) { puts("no old bake"); return; } char ln[1024];
    while (fgets(ln, sizeof ln, f0)) { char nm[64]; E q; f a[6]; if (sscanf(ln, "{\"n\":\"%63[^\"]\",\"v\":%d,\"l\":%d,\"pg\":%d,\"lo\":[%f,%f,%f],\"hi\":[%f,%f,%f],\"vo\":%zu,\"vc\":%zu,\"io\":%zu,\"ic\":%zu", nm, &q.v, &q.l, &q.pg, a, a + 1, a + 2, a + 3, a + 4, a + 5, &q.vo, &q.vc, &q.io, &q.ic) == 14) { q.n = nm; e.push_back(q); } } fclose(f0);
    f0 = fopen((dir + "/mesh.bin").c_str(), "rb"); fseek(f0, 0, SEEK_END); raw.resize(ftell(f0) / 2); fseek(f0, 0, SEEK_SET); size_t k = fread(raw.data(), 2, raw.size(), f0); (void)k; fclose(f0); on = true;
    const char *s[4] = {"color", "normal", "orm", "glow"}; for (int p = 0; p < pages; p++) for (int j = 0; j < 4; j++) on &= rd(dir + "/page" + std::to_string(p) + "-" + s[j] + ".ppm", im[p][j]); printf("old bake: %zu parts%s\n", e.size(), on ? "" : " (images missing)");
  }
};
static std::vector<int> order(std::vector<uint32_t> &ix, size_t nv) { meshopt_optimizeVertexCache(ix.data(), ix.data(), ix.size(), nv); std::vector<int> r(nv, -1), ord; for (uint32_t &k : ix) { if (r[k] < 0) { r[k] = (int)ord.size(); ord.push_back((int)k); } k = r[k]; } return ord; }

// ----- 굽기 -----
static const int PW = 2048;
struct Page { std::vector<Px> px; std::vector<uint8_t> on; };
int main(int argc, char **argv) {
  std::vector<Model> all = models(); std::string cmd = argc > 1 ? argv[1] : ""; mkdir("out", 0755); mkdir("out/cache", 0755);
  if (cmd == "view") {
    std::string want = argc > 2 ? argv[2] : "all"; int W = argc > 3 ? atoi(argv[3]) : 320;
    for (auto &m : all) {
      std::string nm = std::string(m.name) + ":" + std::to_string(m.var); bool ok = want == "all" || ("," + want + ",").find("," + nm + ",") != std::string::npos || ("," + want + ",").find("," + std::string(m.name) + ",") != std::string::npos;
      if (!ok) continue; double t = now(); std::vector<uint8_t> im; view(m, W, im); ppm("out/view-" + std::string(m.name) + "-" + std::to_string(m.var) + ".ppm", W, W, im); printf("%s %.1fs\n", nm.c_str(), now() - t); fflush(stdout);
    }
    return 0;
  }
  if (cmd != "bake") { puts("usage: sculpt view|bake"); return 1; }
  bool draft = false, cached = false, only = false, fresh = false; std::string oldDir; f fix[8] = {0}; for (int i = 2; i < argc; i++) { if (!strncmp(argv[i], "old=", 4)) oldDir = argv[i] + 4; if (!strncmp(argv[i], "tpu=", 4)) { double t[8] = {0}; sscanf(argv[i] + 4, "%lf,%lf,%lf,%lf", t, t + 1, t + 2, t + 3); for (int k = 0; k < 8; k++) fix[k] = (f)t[k]; } draft |= !strcmp(argv[i], "draft"); cached |= !strcmp(argv[i], "cached"); only |= !strcmp(argv[i], "charts"); fresh |= !strcmp(argv[i], "freshlod"); } double t0 = now();
  std::vector<Mesh> L0(all.size());
  for (size_t i = 0; i < all.size(); i++) {
    const Model &m = all[i]; double t = now(); std::string cf = "out/cache/" + std::string(m.name) + "-" + std::to_string(m.var) + ".msh";
    if (cached) if (FILE *f0 = fopen(cf.c_str(), "rb")) { uint32_t h[2]; if (fread(h, 4, 2, f0) == 2) { L0[i].p.resize(h[0]); L0[i].n.resize(h[0]); L0[i].ix.resize(h[1]); size_t k = fread(L0[i].p.data(), 12, h[0], f0) + fread(L0[i].n.data(), 12, h[0], f0) + fread(L0[i].ix.data(), 4, h[1], f0); (void)k; } fclose(f0); continue; }
    Mesh M = extract(m); size_t raw = M.ix.size() / 3; keepBig(M, .0025f); compact(M);
    std::vector<uint32_t> s = simplify(M.p, M.ix, m.tri, .02f); M.ix = s; compact(M); L0[i] = std::move(M); if (FILE *f1 = fopen(cf.c_str(), "wb")) { uint32_t h[2] = {(uint32_t)L0[i].p.size(), (uint32_t)L0[i].ix.size()}; fwrite(h, 4, 2, f1); fwrite(L0[i].p.data(), 12, h[0], f1); fwrite(L0[i].n.data(), 12, h[0], f1); fwrite(L0[i].ix.data(), 4, h[1], f1); fclose(f1); }
    f lo = 1e9, hi = -1e9; for (V p : L0[i].p) { lo = mn(lo, p.y); hi = mx(hi, p.y); }
    printf("mesh %-11s:%d  raw %7zu → %5zu tris  y %.2f..%.2f  %.1fs\n", m.name, m.var, raw, L0[i].ix.size() / 3, lo, hi, now() - t); fflush(stdout);
  }
  // 굽는 단위. 가까이 볼 그물은 묶음별 장에, 중간과 멀리 볼 그물은 따로 한 장에 모은다
  struct Part { int m, lod, page; Mesh M; f tex; std::vector<V2> uv; }; std::vector<Part> parts; int lodPage = 0; for (auto &m : all) lodPage = std::max(lodPage, m.page + 1);
  for (size_t i = 0; i < all.size(); i++) { Part a{(int)i, 0, all[i].page, L0[i], all[i].tex, {}}; parts.push_back(a);
    for (int l = 1; l < 3; l++) { Part b = a; b.lod = l; b.page = lodPage; b.tex = all[i].tex * (l == 1 ? .52f : .19f); size_t want = l == 1 ? std::max(70, (int)(all[i].tri * .24f)) : std::max(26, (int)(all[i].tri * .045f)); dropTiny(b.M, size_(all[i]) * (l == 1 ? .035f : .10f)); compact(b.M); b.M.ix = simplify(b.M.p, b.M.ix, want, l == 1 ? .06f : .16f); compact(b.M); parts.push_back(b); } }
  { size_t t[3] = {0, 0, 0}; for (auto &q : parts) t[q.lod] += q.M.ix.size() / 3; printf("triangles: near %zu, mid %zu, far %zu\n", t[0], t[1], t[2]); }
  int pages = lodPage + 1; Old old; if (!oldDir.empty()) old.load(oldDir, pages);
  for (int pg = 0; pg < pages; pg++) {
    double t = now(); std::vector<int> who; for (size_t i = 0; i < parts.size(); i++) if (parts[i].page == pg) who.push_back((int)i);
    // 모형마다 따로 펼쳐서 네모 하나에 담고, 그 네모들을 한 장에 채운다 (멀리서 작게 볼 때 옆 모형의 색이 섞이지 않게)
    std::vector<xatlas::Atlas *> ats(who.size()); std::vector<f> base(who.size());
    par((int)who.size(), [&](int w) {
      Mesh &M = parts[who[w]].M; double ar = 0; for (size_t k = 0; k < M.ix.size(); k += 3) ar += .5 * len(cross(M.p[M.ix[k + 1]] - M.p[M.ix[k]], M.p[M.ix[k + 2]] - M.p[M.ix[k]])); base[w] = parts[who[w]].tex / (f)std::sqrt(ar);
      std::vector<V> q(M.p.size()); f sc = 100.f / size_(all[parts[who[w]].m]); for (size_t k = 0; k < q.size(); k++) q[k] = M.p[k] * sc; base[w] /= sc;
      xatlas::Atlas *at = ats[w] = xatlas::Create(); xatlas::MeshDecl d; d.vertexCount = (uint32_t)q.size(); d.vertexPositionData = q.data(); d.vertexPositionStride = sizeof(V); d.vertexNormalData = M.n.data(); d.vertexNormalStride = sizeof(V); d.indexCount = (uint32_t)M.ix.size(); d.indexData = M.ix.data(); d.indexFormat = xatlas::IndexFormat::UInt32;
      auto e = xatlas::AddMesh(at, d); if (e != xatlas::AddMeshError::Success) printf("xatlas %s: %s\n", all[parts[who[w]].m].name, xatlas::StringForEnum(e)); xatlas::ChartOptions co; co.maxCost = 8; co.normalDeviationWeight = 1.2f; co.normalSeamWeight = 0; co.maxIterations = 3; xatlas::ComputeCharts(at, co);
    });
    f lo_ = .3f, hi_ = 4.f, tpu = 0; std::vector<V2> at0(who.size()); std::vector<V2> wh(who.size());
    auto tryPack = [&](f k) {
      par((int)who.size(), [&](int w) { xatlas::PackOptions po; po.padding = 2; po.bilinear = true; po.rotateCharts = true; po.texelsPerUnit = base[w] * k; po.resolution = 0; xatlas::PackCharts(ats[w], po); wh[w] = {(f)ats[w]->width + 4, (f)ats[w]->height + 4}; });
      std::vector<int> o(who.size()); for (size_t i = 0; i < o.size(); i++) o[i] = (int)i; std::sort(o.begin(), o.end(), [&](int a, int b) { return wh[a].y > wh[b].y; });
      std::vector<int> sky(PW, 0); for (int w : o) { int W = (int)wh[w].x, Hh = (int)wh[w].y, bx = -1, by = 1 << 30; if (W > PW) return false; for (int x = 0; x + W <= PW; x += 2) { int y = 0; for (int i = x; i < x + W; i += 2) y = std::max(y, sky[i]); if (y < by) { by = y; bx = x; } } if (bx < 0 || by + Hh > PW) return false; for (int i = bx; i < bx + W; i++) sky[i] = by + Hh; at0[w] = {(f)bx + 2, (f)by + 2}; } return true; };
    if (fix[pg] > 0) { f k = fix[pg]; if (!tryPack(k)) { printf("page %d does not fit at %.9g\n", pg, k); if (!only) return 1; } tpu = k; } else { for (int it = 0; it < 9; it++) { f k = (lo_ + hi_) * .5f; if (tryPack(k)) { lo_ = k; tpu = k; } else hi_ = k; } tryPack(tpu = lo_); }
    { double us = 0; uint32_t ch = 0; for (size_t w = 0; w < who.size(); w++) { us += wh[w].x * wh[w].y; ch += ats[w]->chartCount; } printf("page %d: %zu models, %u charts, texel scale %.9g, boxes fill %.0f%%  %.1fs\n", pg, who.size(), ch, tpu, us / PW / PW * 100, now() - t); fflush(stdout); }
    if (only) { for (size_t w = 0; w < who.size(); w++) { printf("%s:%u(%.0fx%.0f) ", all[parts[who[w]].m].name, ats[w]->chartCount, wh[w].x, wh[w].y); xatlas::Destroy(ats[w]); } puts(""); continue; }
    Page P; P.px.resize((size_t)PW * PW); P.on.assign((size_t)PW * PW, 0); struct Cp { int pg, ox, oy, x, y, w, h; }; std::vector<Cp> cps;
    for (size_t w = 0; w < who.size(); w++) {
      double tm = now(); Part &Q = parts[who[w]]; const Model &m = all[Q.m]; Mesh &M = Q.M; struct { std::vector<V> p; std::vector<V2> uv; std::vector<uint32_t> ix[1]; } O; const xatlas::Mesh &X = ats[w]->meshes[0];
      for (uint32_t k = 0; k < X.vertexCount; k++) { auto &vx = X.vertexArray[k]; O.p.push_back(M.p[vx.xref]); O.uv.push_back({vx.uv[0] + at0[w].x, vx.uv[1] + at0[w].y}); }
      O.ix[0].assign(X.indexArray, X.indexArray + X.indexCount);
      const bool outer = Q.lod && (strstr(m.name, "tree") || !strcmp(m.name, "pine"));      // 멀리 볼 나무
      if (old.on && !(fresh && outer)) for (auto &q : old.e) if (q.n == m.name && q.v == m.var && q.l == Q.lod && q.vc == O.p.size() && q.ic == O.ix[0].size()) {
        std::vector<uint32_t> ix = O.ix[0]; std::vector<int> od = order(ix, O.p.size()); if (od.size() != q.vc) break; auto U = [&](size_t k, int j) { return old.raw[q.vo + k * 5 + 3 + j] / 65535.f * PW; };
        f dx = std::round(U(0, 0) - (O.uv[od[0]].x - at0[w].x)), dy = std::round(U(0, 1) - (O.uv[od[0]].y - at0[w].y)); bool same = true; for (size_t k = 0; k < od.size() && same; k++) same = std::fabs(U(k, 0) - dx - (O.uv[od[k]].x - at0[w].x)) < .06f && std::fabs(U(k, 1) - dy - (O.uv[od[k]].y - at0[w].y)) < .06f; for (size_t k = 0; k < ix.size() && same; k++) same = old.raw[q.io + k] == ix[k];
        if (!same) break; Cp c{q.pg, (int)dx - 2, (int)dy - 2, (int)at0[w].x - 2, (int)at0[w].y - 2, (int)wh[w].x, (int)wh[w].y}; cps.push_back(c); for (int y = c.y; y < std::min(PW, c.y + c.h); y++) for (int x = c.x; x < std::min(PW, c.x + c.w); x++) P.on[(size_t)y * PW + x] = 2;
        M.p = O.p; M.ix = O.ix[0]; Q.uv = O.uv; break; }
      if (!Q.uv.empty()) continue;
      f sz = size_(m); int NA = draft ? 10 : 44; std::atomic<long> cnt{0};
      std::vector<V> gn; if (outer) { std::vector<V> t(M.p.size(), V{0, 0, 0}); for (size_t k = 0; k < M.ix.size(); k += 3) { V g = cross(M.p[M.ix[k + 1]] - M.p[M.ix[k]], M.p[M.ix[k + 2]] - M.p[M.ix[k]]); for (int j = 0; j < 3; j++) t[M.ix[k + j]] = t[M.ix[k + j]] + g; } for (uint32_t k = 0; k < X.vertexCount; k++) gn.push_back(nrm(t[X.vertexArray[k].xref])); }
      par((int)X.indexCount / 3, [&](int k) {
        uint32_t a = O.ix[0][k * 3], b = O.ix[0][k * 3 + 1], c = O.ix[0][k * 3 + 2]; V2 A = O.uv[a], B = O.uv[b], C = O.uv[c]; f ar = (B.x - A.x) * (C.y - A.y) - (C.x - A.x) * (B.y - A.y); if (std::fabs(ar) < 1e-6f) return;
        f wt = std::sqrt(len(cross(O.p[b] - O.p[a], O.p[c] - O.p[a])) / std::fabs(ar));      // 그림 한 칸이 실제로 차지하는 길이
        int x0 = std::max(0, (int)std::floor(mn(A.x, mn(B.x, C.x)) - .5f)), x1 = std::min(PW - 1, (int)std::ceil(mx(A.x, mx(B.x, C.x)) + .5f)), y0 = std::max(0, (int)std::floor(mn(A.y, mn(B.y, C.y)) - .5f)), y1 = std::min(PW - 1, (int)std::ceil(mx(A.y, mx(B.y, C.y)) + .5f));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
          auto bary = [&](f px, f py, f &u, f &v) { u = ((px - A.x) * (C.y - A.y) - (C.x - A.x) * (py - A.y)) / ar; v = ((B.x - A.x) * (py - A.y) - (px - A.x) * (B.y - A.y)) / ar; };
          f u, v; bary(x + .5f, y + .5f, u, v); if (u < -.0005f || v < -.0005f || u + v > 1.0005f) continue;
          Px q{}; const int SS = draft ? 1 : 2; V pc = {0, 0, 0}, nc = {0, 0, 0};
          for (int s = 0; s < SS * SS; s++) {
            f uu, vv; bary(x + (s % SS + .5f) / SS, y + (s / SS + .5f) / SS, uu, vv); V p = O.p[a] * (1 - uu - vv) + O.p[b] * uu + O.p[c] * vv, o = p;
            // 멀리 볼 나무는 바깥에서 들여다본 색으로 칠한다. 가장 가까운 면을 찾으면 가지 밑의 어두운 속이 묻어 나와서 눈이 사라진다
            bool seen = false; if (outer) { V g = nrm(gn[a] * (1 - uu - vv) + gn[b] * uu + gn[c] * vv); for (f dk : {1.f, .55f, .3f, .15f}) { f del = sz * (Q.lod == 1 ? .05f : .12f) * dk; V s0 = p + g * del; if (m.D(s0) < sz * .002f) continue; f t = 0; for (int i = 0; i < 56 && t < del * 2.3f; i++) { f h = m.D(s0 - g * t); if (h < sz * 3e-4f) { p = o = s0 - g * t; seen = true; break; } t += mx(h * .9f, sz * 2e-4f); } if (seen) break; } }
            if (!seen) for (int it = 0; it < 5; it++) { f d = m.D(p); if (std::fabs(d) < sz * 1e-4f) break; V G = grad(m, p, sz * .001f); f l = len(G) / (4 * sz * .001f); if (l < .02f) break; p = p - nrm(G) * cl(d / mx(l, .3f), -sz * .03f, sz * .03f); }
            if (len(p - o) > sz * .06f) p = o;
            V cc, n, g; f ro, me; paint(m, p, mx(wt * .45f, sz * .0004f), cc, n, g, ro, me); f iw = 1.f / (SS * SS);
            q.c = q.c + cc * iw; q.n = q.n + n * iw; q.g = q.g + g * iw; q.rough += ro * iw; q.metal += me * iw; pc = pc + p * iw;
          }
          q.n = nrm(q.n); nc = nrm(grad(m, pc, mx(wt, sz * .002f))); q.ao = occl(m, pc + nc * (sz * .0015f), nc, NA, m.ao, x * 7919u + y * 104729u);
          if (!m.lights.empty()) q.g = q.g + q.c * spill(m, pc, nc);
          P.px[(size_t)y * PW + x] = q; P.on[(size_t)y * PW + x] = 1; cnt++;
        }
      });
      printf("bake %-11s:%d/%d  %ld texels  %.1fs\n", m.name, m.var, Q.lod, cnt.load(), now() - tm); fflush(stdout); M.p = O.p; M.ix = O.ix[0]; Q.uv = O.uv;
    }
    // 그늘의 잔 얼룩을 고르고, 조각 바깥으로 색을 번지게 해서 이음매가 안 보이게 한다
    { std::vector<f> ao((size_t)PW * PW); for (int y = 0; y < PW; y++) for (int x = 0; x < PW; x++) { size_t i = (size_t)y * PW + x; if (P.on[i] != 1) continue; f s = 0, w = 0; for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= PW || Y >= PW) continue; size_t j = (size_t)Y * PW + X; if (P.on[j] != 1) continue; f k = std::exp(-(dx * dx + dy * dy) * .3f) * mx(0, dot(P.px[i].n, P.px[j].n)); s += P.px[j].ao * k; w += k; } ao[i] = w > 0 ? s / w : P.px[i].ao; } for (size_t i = 0; i < ao.size(); i++) if (P.on[i] == 1) P.px[i].ao = ao[i]; }
    for (int it = 0; it < 10; it++) { std::vector<uint8_t> on2 = P.on; std::vector<std::pair<size_t, Px>> add; for (int y = 0; y < PW; y++) for (int x = 0; x < PW; x++) { size_t i = (size_t)y * PW + x; if (P.on[i]) continue; Px s{}; int n = 0; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= PW || Y >= PW) continue; size_t j = (size_t)Y * PW + X; if (P.on[j] != 1) continue; const Px &q = P.px[j]; s.c = s.c + q.c; s.n = s.n + q.n; s.g = s.g + q.g; s.ao += q.ao; s.rough += q.rough; s.metal += q.metal; n++; } if (n) { f k = 1.f / n; s.c = s.c * k; s.n = nrm(s.n); s.g = s.g * k; s.ao *= k; s.rough *= k; s.metal *= k; add.push_back({i, s}); on2[i] = 1; } } for (auto &a : add) P.px[a.first] = a.second; P.on.swap(on2); }
    std::vector<uint8_t> col((size_t)PW * PW * 3, 128), nor((size_t)PW * PW * 3, 128), orm((size_t)PW * PW * 3, 200), glo((size_t)PW * PW * 3, 0);
    auto b8 = [](f x) { return (uint8_t)cl(x * 255 + .5f, 0, 255); };
    for (size_t i = 0; i < P.px.size(); i++) if (P.on[i] == 1) { const Px &q = P.px[i]; f k = mix(1, q.ao, .45f); V c = q.c * k;      // 그늘의 절반쯤은 색에 바로 섞고 나머지는 하늘빛에만 건다
      col[i * 3] = b8(l2s(cl(c.x))); col[i * 3 + 1] = b8(l2s(cl(c.y))); col[i * 3 + 2] = b8(l2s(cl(c.z))); nor[i * 3] = b8(q.n.x * .5f + .5f); nor[i * 3 + 1] = b8(q.n.y * .5f + .5f); nor[i * 3 + 2] = b8(q.n.z * .5f + .5f);
      orm[i * 3] = b8(q.ao); orm[i * 3 + 1] = b8(q.rough); orm[i * 3 + 2] = b8(q.metal); glo[i * 3] = b8(l2s(cl(q.g.x))); glo[i * 3 + 1] = b8(l2s(cl(q.g.y))); glo[i * 3 + 2] = b8(l2s(cl(q.g.z))); }
    for (auto &c : cps) for (int y = 0; y < c.h; y++) for (int x = 0; x < c.w; x++) { int X = c.x + x, Y = c.y + y, OX = c.ox + x, OY = c.oy + y; if (X >= PW || Y >= PW || OX >= PW || OY >= PW || OX < 0 || OY < 0) continue; size_t a = ((size_t)Y * PW + X) * 3, b_ = ((size_t)OY * PW + OX) * 3; for (int j = 0; j < 3; j++) { col[a + j] = old.im[c.pg][0][b_ + j]; nor[a + j] = old.im[c.pg][1][b_ + j]; orm[a + j] = old.im[c.pg][2][b_ + j]; glo[a + j] = old.im[c.pg][3][b_ + j]; } }
    if (!cps.empty()) printf("page %d: %zu of %zu parts reused\n", pg, cps.size(), who.size());
    std::string b = "out/page" + std::to_string(pg); ppm(b + "-color.ppm", PW, PW, col); ppm(b + "-normal.ppm", PW, PW, nor); ppm(b + "-orm.ppm", PW, PW, orm); ppm(b + "-glow.ppm", PW, PW, glo); for (auto *a : ats) xatlas::Destroy(a);
  }
  if (only) return 0;
  // 그물 묶음: 꼭짓점은 0..65535 정수로 눌러 담는다
  FILE *bin = fopen("out/mesh.bin", "wb"), *js = fopen("out/meta.json", "wb"); size_t off = 0; fprintf(js, "[");
  for (size_t i = 0; i < parts.size(); i++) {
    Part &Q = parts[i]; Mesh &M = Q.M; V lo = {1e9f, 1e9f, 1e9f}, hi = -lo; for (V p : M.p) { lo = {mn(lo.x, p.x), mn(lo.y, p.y), mn(lo.z, p.z)}; hi = {mx(hi.x, p.x), mx(hi.y, p.y), mx(hi.z, p.z)}; }
    std::vector<int> ord = order(M.ix, M.p.size());
    std::vector<uint16_t> vb, ib(M.ix.begin(), M.ix.end()); auto q = [](f v, f a, f b) { return (uint16_t)cl((v - a) / mx(b - a, 1e-9f) * 65535 + .5f, 0, 65535); };
    for (int k : ord) { V p = M.p[k]; vb.push_back(q(p.x, lo.x, hi.x)); vb.push_back(q(p.y, lo.y, hi.y)); vb.push_back(q(p.z, lo.z, hi.z)); vb.push_back((uint16_t)cl(Q.uv[k].x / PW * 65535 + .5f, 0, 65535)); vb.push_back((uint16_t)cl(Q.uv[k].y / PW * 65535 + .5f, 0, 65535)); }
    fprintf(js, "%s\n{\"n\":\"%s\",\"v\":%d,\"l\":%d,\"pg\":%d,\"lo\":[%.4f,%.4f,%.4f],\"hi\":[%.4f,%.4f,%.4f],\"vo\":%zu,\"vc\":%zu,\"io\":%zu,\"ic\":%zu}", i ? "," : "", all[Q.m].name, all[Q.m].var, Q.lod, Q.page, lo.x, lo.y, lo.z, hi.x, hi.y, hi.z, off, ord.size(), off + vb.size(), ib.size());
    fwrite(vb.data(), 2, vb.size(), bin); fwrite(ib.data(), 2, ib.size(), bin); off += vb.size() + ib.size();
  }
  { FILE *dj = fopen("out/deco.json", "wb"); fprintf(dj, "["); for (size_t i = 0; i < DGb.p.size(); i++) fprintf(dj, "%s[%.3f,%.3f,%.3f,%.3f,%d]", i ? "," : "", DGb.p[i].x, DGb.p[i].y, DGb.p[i].z, DGb.r[i], DGb.c[i]); fprintf(dj, "]\n"); fclose(dj); }      // 대왕 트리에 매달 방울 자리
  fprintf(js, "\n]\n"); fclose(bin); fclose(js); printf("done: %.2f MB mesh, %.0fs\n", off * 2 / 1e6, now() - t0); return 0;
}
