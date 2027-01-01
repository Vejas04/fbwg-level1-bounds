// lower_bound_v2.cpp - earliest-arrival solver for one character of
// "Fireboy & Watergirl: Fairy Tales", Level 1 (independent, unofficial).
// Second version, used for paper/certificates.pdf.  src/lower_bound.cpp is the first version and
// reproduces the numbers of paper/fbwg_level1.pdf.
//
// It computes, tick by tick (1/60 s), every state a character could be in under a model that is meant
// to be MORE generous than the game.  The first tick at which the goal (own diamond, then own door)
// is reached is therefore a LOWER BOUND under the assumptions of the papers.
//
// State per cell (column x, row y, platform level lambda, diamond flag): the largest upward speed
// the character can have there.
//   column width = V*dt/k            (k columns per tick at the assumed top speed V)
//   row height   = g*dt^2 = 5/18 px  (gravity changes the speed by exactly one row per tick)
//
// Changes from the first version:
//   * corners ("deflection"): a contact can turn sideways or falling speed v into at most
//     (v_up + |v|)/2 upwards; granted wherever the body can touch an exposed top face or its corners
//     (option nodefl switches this off);
//   * levels of one platform are no longer readable as depths of the other one after the band where
//     their ranges meet (a looseness, not an error, of the first version);
//   * profile=FILE prints "P j e": the first tick e at which the model covers state j of a recorded
//     run.  e <= j for every j is the soundness test on that run.
//
// Build:  g++ -O3 -march=native -std=c++17 src/lower_bound_v2.cpp -o lower_bound_v2
// Run (from the data directory; about 1.1 GB of memory and a few minutes per run):
//   ../lower_bound_v2 who=fb v=300 k=5 ero=1.0                 Fireboy, platforms free
//   ../lower_bound_v2 who=wg v=300 k=5 ero=1.0                 Watergirl, platforms free
//   ... gate.act=39 teal.act=178 lift.act=354 red.act=386 blue.act=596    platforms as in the best run (771 ticks)
//   ... profile=trace_fb_771.txt   (or trace_wg_771.txt)
//
// Bound on the level:  T* >= max(door_fb, door_wg) + 50 ticks  (50 ticks: the door rises).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
using std::vector;

struct P { double x, y; };
typedef vector<P> Poly;

const double UY = 5.0 / 18.0, Y0 = 1000.0;
const int R = 3488;
const int8_t NONE = -128;
static int JUMPV = 32;
// A jump is allowed with a surface this close to the foot circle (and this far to the side). The game can
// apply a jump again in the frame after leaving the floor, so the reach exceeds one frame of jump travel.
const double GROW = 12.0, SIDE = 14.0;
const int SLIDEV = 10, VFALL = -77;
const int LP = 48;          // level slots (padded for vector code)
const int PER = 4;          // ticks per level bucket
const double BUCKET = PER * 64.0 / 60.0;

static double VMAX = 330, WX, ERO = 1.2;
static int NX, K = 3;       // K columns per tick = VMAX
static inline double yOf(int r) { return Y0 - r * UY; }
static inline double xOf(int i) { return i * WX; }

const double R1 = 15.36, R2 = 6.4, C1Y = -6.4, C2Y = 28.8;
static const P TRAP[4] = {{14.4, -6.4}, {-14.4, -6.4}, {-5.44, 28.8}, {5.44, 28.8}};
static double cross(P o, P a, P b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }
static Poly hull(vector<P> p) {
    std::sort(p.begin(), p.end(), [](P a, P b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    int n = p.size(), k = 0;
    Poly h(2 * n);
    for (int i = 0; i < n; i++) { while (k >= 2 && cross(h[k-2], h[k-1], p[i]) <= 0) k--; h[k++] = p[i]; }
    for (int i = n - 2, t = k + 1; i >= 0; i--) { while (k >= t && cross(h[k-2], h[k-1], p[i]) <= 0) k--; h[k++] = p[i]; }
    h.resize(k - 1);
    return h;
}
static bool inside(const Poly &h, P p) {
    for (size_t i = 0; i < h.size(); i++)
        if (cross(h[i], h[(i + 1) % h.size()], p) <= 0) return false;
    return true;
}
static double segDist(P a, P b, P p) {
    double dx = b.x - a.x, dy = b.y - a.y, L = dx * dx + dy * dy;
    double t = L > 0 ? std::max(0.0, std::min(1.0, ((p.x - a.x) * dx + (p.y - a.y) * dy) / L)) : 0;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}
static double polyDist(const Poly &h, P p) {
    if (inside(h, p)) return 0;
    double d = 1e18;
    for (size_t i = 0; i < h.size(); i++) d = std::min(d, segDist(h[i], h[(i + 1) % h.size()], p));
    return d;
}
static Poly offsetTrap(double e) {
    Poly q = hull(vector<P>(TRAP, TRAP + 4));
    int n = q.size();
    vector<P> a(n), d(n);
    for (int i = 0; i < n; i++) {
        P u = q[i], v = q[(i + 1) % n];
        double dx = v.x - u.x, dy = v.y - u.y, L = std::hypot(dx, dy);
        P nin = {-dy / L, dx / L};
        a[i] = {u.x + e * nin.x, u.y + e * nin.y};
        d[i] = {dx, dy};
    }
    vector<P> out;
    for (int i = 0; i < n; i++) {
        int j = (i + n - 1) % n;
        double den = d[j].x * d[i].y - d[j].y * d[i].x;
        double t = ((a[i].x - a[j].x) * d[i].y - (a[i].y - a[j].y) * d[i].x) / den;
        out.push_back({a[j].x + t * d[j].x, a[j].y + t * d[j].y});
    }
    return hull(out);
}
static Poly box(double x1, double y1, double x2, double y2) { return hull({{x1, y1}, {x2, y1}, {x2, y2}, {x1, y2}}); }

template <class F> static void forBodyCells(const Poly &S, double e, F f) {
    double x1 = 1e9, x2 = -1e9, y1 = 1e9, y2 = -1e9;
    for (P p : S) { x1 = std::min(x1, p.x); x2 = std::max(x2, p.x); y1 = std::min(y1, p.y); y2 = std::max(y2, p.y); }
    Poly q = offsetTrap(e);
    vector<P> m;
    for (P v : S) for (P w : q) m.push_back({v.x - w.x, v.y - w.y});
    Poly h = hull(m);
    double r1 = R1 - e, r2 = R2 - e;
    int i1 = std::max(0, (int)std::floor((x1 - 20) / WX)), i2 = std::min(NX - 1, (int)std::ceil((x2 + 20) / WX));
    int ra = std::max(0, (int)std::floor((Y0 - (y2 + 26)) / UY)), rb = std::min(R - 1, (int)std::ceil((Y0 - (y1 - 40)) / UY));
    for (int i = i1; i <= i2; i++) {
        double X = xOf(i);
        for (int r = ra; r <= rb; r++) {
            double Y = yOf(r);
            P c2 = {X, Y + C2Y}, c1 = {X, Y + C1Y};
            if (inside(h, {X, Y}) || polyDist(S, c1) < r1 || polyDist(S, c2) < r2) f((size_t)i * R + r);
        }
    }
}
template <class F> static void forFootCells(const Poly &S, double grow, F f) {
    double x1 = 1e9, x2 = -1e9, y1 = 1e9, y2 = -1e9;
    for (P p : S) { x1 = std::min(x1, p.x); x2 = std::max(x2, p.x); y1 = std::min(y1, p.y); y2 = std::max(y2, p.y); }
    double rr = R2 + grow;
    int i1 = std::max(0, (int)std::floor((x1 - rr) / WX)), i2 = std::min(NX - 1, (int)std::ceil((x2 + rr) / WX));
    int ra = std::max(0, (int)std::floor((Y0 - (y2 + rr - C2Y)) / UY)), rb = std::min(R - 1, (int)std::ceil((Y0 - (y1 - rr - C2Y)) / UY));
    for (int i = i1; i <= i2; i++) {
        double X = xOf(i);
        for (int r = ra; r <= rb; r++)
            if (polyDist(S, {X, yOf(r) + C2Y}) < rr) f((size_t)i * R + r);
    }
}


// A jump in the game needs a feet contact whose normal points upward (or two feet contacts).  The feet
// circle is narrower than the body, so it can never touch a flat vertical face.  TIGHT therefore gives
// support only from EXPOSED, UPWARD-FACING surface points lying below the foot circle.
static double TAU = 0.05;   // minimum upward component of the direction surface point -> foot circle centre
static bool TIGHT = true;
static bool DEFL = true;
// true if p is inside h or on its boundary (within tol px)
static bool insideTol(const Poly &h, P p, double tol) {
    for (size_t i = 0; i < h.size(); i++) {
        P a = h[i], b = h[(i + 1) % h.size()];
        if (cross(a, b, p) < -tol * std::hypot(b.x - a.x, b.y - a.y)) return false;
    }
    return true;
}
static void topSamples(const Poly &g, const vector<Poly> &all, vector<P> &out) {
    size_t n = g.size();
    for (size_t i = 0; i < n; i++) {
        P a = g[i], b = g[(i + 1) % n];
        double dx = b.x - a.x, dy = b.y - a.y, L = std::hypot(dx, dy);
        if (L <= 0) continue;
        P nr = {dy / L, -dx / L};            // outward normal of a hull() polygon
        if (!(nr.y < -0.1)) continue;        // screen coordinates: up is negative y
        int m = std::max(1, (int)std::ceil(L / 0.4));
        for (int k = 0; k <= m; k++) {
            P q = {a.x + dx * k / m, a.y + dy * k / m};
            P probe = {q.x + 0.3 * nr.x, q.y + 0.3 * nr.y};
            bool covered = false;
            for (auto &h : all) if (insideTol(h, probe, 0.05)) { covered = true; break; }
            if (!covered) out.push_back(q);
        }
    }
}
template <class F> static void forSupportPoint(P q, double rr, F f) {
    int i1 = std::max(0, (int)std::floor((q.x - rr) / WX)), i2 = std::min(NX - 1, (int)std::ceil((q.x + rr) / WX));
    for (int i = i1; i <= i2; i++) {
        double X = xOf(i), ddx = X - q.x;
        if (std::fabs(ddx) >= rr) continue;
        double hmax = std::sqrt(rr * rr - ddx * ddx), hmin = TAU / std::sqrt(1 - TAU * TAU) * std::fabs(ddx);
        if (hmin > hmax) continue;
        // foot circle centre is h above q:  yOf(r) + C2Y = q.y - h
        int ra = std::max(0, (int)std::floor((Y0 - (q.y - hmin - C2Y)) / UY)), rb = std::min(R - 1, (int)std::ceil((Y0 - (q.y - hmax - C2Y)) / UY));
        for (int r = ra; r <= rb; r++) {
            double h = q.y - (yOf(r) + C2Y);
            if (h >= hmin - 1e-9 && h <= hmax) f((size_t)i * R + r);
        }
    }
}
// support from a horizontal top face at x in [x1,x2], height anywhere in [ylo,yhi]
template <class F> static void forSupportSlab(double x1, double x2, double ylo, double yhi, double rr, F f) {
    int i1 = std::max(0, (int)std::floor((x1 - rr) / WX)), i2 = std::min(NX - 1, (int)std::ceil((x2 + rr) / WX));
    for (int i = i1; i <= i2; i++) {
        double X = xOf(i), ddx = std::max(0.0, std::max(x1 - X, X - x2));
        if (ddx >= rr) continue;
        double hmax = std::sqrt(rr * rr - ddx * ddx), hmin = TAU / std::sqrt(1 - TAU * TAU) * ddx;
        if (hmin > hmax) continue;
        int ra = std::max(0, (int)std::floor((Y0 - (yhi - hmin - C2Y)) / UY)), rb = std::min(R - 1, (int)std::ceil((Y0 - (ylo - hmax - C2Y)) / UY));
        for (int r = ra; r <= rb; r++) {
            double pc = yOf(r) + C2Y;
            double lo = std::max(ylo - pc, hmin), hi = std::min(yhi - pc, hmax);
            if (lo <= hi + 1e-9) f((size_t)i * R + r);
        }
    }
}

// Contact with a surface inside one tick. A frictionless inelastic contact with unit normal n turns the
// velocity v into v - (v.n)n, so the upward speed afterwards is at most (v_up + |v|)/2. It acts wherever the
// body, moved sideways by at most one tick of travel, can touch an exposed top face or its corners from a
// position in which the touched point lies below the centre of the upper circle.
static double REACH = 5.0;
static double halfWidth(double h) {     // body half width at height h below the character's position
    double w = -1;
    double a = h - C1Y; if (a >= 0 && a <= R1) w = std::max(w, std::sqrt(R1 * R1 - a * a));
    if (h >= C1Y && h <= C2Y) w = std::max(w, 14.4 + (h - C1Y) / (C2Y - C1Y) * (5.44 - 14.4));
    double b = h - C2Y; if (std::fabs(b) <= R2) w = std::max(w, std::sqrt(R2 * R2 - b * b));
    return w;
}
template <class F> static void forContactSlab(double x1, double x2, double ylo, double yhi, F f) {
    const double side = REACH + 0.5, hlo = C1Y, hhi = C2Y + R2 + 0.5;
    // prefix table of the largest half width over a range of heights, sampled every 0.25 px
    int i1 = std::max(0, (int)std::floor((x1 - R1 - side) / WX)), i2 = std::min(NX - 1, (int)std::ceil((x2 + R1 + side) / WX));
    int ra = std::max(0, (int)std::floor((Y0 - (yhi - hlo)) / UY)), rb = std::min(R - 1, (int)std::ceil((Y0 - (ylo - hhi)) / UY));
    vector<double> best(rb >= ra ? rb - ra + 1 : 0, -1);
    for (int r = ra; r <= rb; r++) {
        double Y = yOf(r), a = std::max(ylo - Y, hlo), b = std::min(yhi - Y, hhi);
        if (a > b + 1e-9) continue;
        double w = std::max(halfWidth(a), halfWidth(std::min(b, hhi)));
        if (a <= C1Y && b >= C1Y) w = std::max(w, R1);
        for (double h = a; h <= b; h += 0.25) w = std::max(w, halfWidth(h));
        best[r - ra] = w;
    }
    for (int i = i1; i <= i2; i++) {
        double X = xOf(i), ddx = std::max(0.0, std::max(x1 - X, X - x2));
        for (int r = ra; r <= rb; r++)
            if (best[r - ra] >= 0 && ddx <= best[r - ra] + side) f((size_t)i * R + r);
    }
}

struct Mover {
    const char *name;
    double x1, x2, top0, height, travel;  // +down / -up
    int tAct;
    double maxDepth;
    bool on;
};

int main(int argc, char **argv) {
    std::string who = "wg", geomFile = "geom.txt", track = "";
    int tmax = 2400, gateAct = 6;
    bool buttonWaypoint = false, verbose = false;
    struct Box { double x1, y1, x2, y2; };
    vector<Box> goals;                      // report the earliest tick the centre enters each box
    std::string check = "", profile = ""; vector<double> tx, ty, tv; vector<int> tg; vector<int> first;
    vector<Mover> movers = {
        {"teal", 64, 160, 833.9, 28.2, +96, 4, 1e9, true},
        {"lift", 896, 992, 705.9, 28.2, -160, 4, 1e9, true},
        {"red", 672, 768, 193.9, 28.2, +160, 7, 1e9, true},
        {"blue", 256, 352, 193.9, 28.2, +160, 7, 1e9, true},
        {"green", 130, 158, 480.0, 96.0, -96, 7, 1e9, true},
    };
    for (int a = 1; a < argc; a++) {
        std::string s = argv[a];
        auto val = [&](const char *k) -> const char * { size_t n = strlen(k); return s.compare(0, n, k) == 0 ? s.c_str() + n : nullptr; };
        if (auto v = val("who=")) who = v;
        else if (auto v = val("v=")) VMAX = atof(v);
        else if (auto v = val("k=")) K = atoi(v);
        else if (auto v = val("ero=")) ERO = atof(v);
        else if (auto v = val("tmax=")) tmax = atoi(v);
        else if (auto v = val("track=")) track = v;             // own top platform: red or blue
        else if (auto v = val("jumpv=")) JUMPV = atoi(v);
        else if (auto v = val("profile=")) profile = v;       // trace file: first relaxed tick covering each run state
        else if (auto v = val("check=")) check = v;          // trace file "x y vy g" per tick: is the run inside the model?
        else if (auto v = val("gate.act=")) gateAct = atoi(v);    // tick at which the gate cup is switched on
        else if (s == "nodefl") DEFL = false;                   // switch the deflection rule off
        else if (auto v = val("reach=")) REACH = atof(v);
        else if (s == "loose") TIGHT = false;                    // the original support rule (allows wall jumps)
        else if (auto v = val("tau=")) TAU = atof(v);
        else if (auto v = val("goal=")) { double a, b, c, d; if (sscanf(v, "%lf,%lf,%lf,%lf", &a, &b, &c, &d) != 4) return 1; goals.push_back({a, b, c, d}); }
        else if (s == "button") buttonWaypoint = true;          // must touch the green button first
        else if (s == "verbose") verbose = true;
        else {
            bool ok = false;
            for (auto &m : movers) {
                if (s == std::string(m.name) + ".off") { m.on = false; ok = true; }
                if (auto v = val((std::string(m.name) + ".act=").c_str())) { m.tAct = atoi(v); ok = true; }
                if (auto v = val((std::string(m.name) + ".cap=").c_str())) { m.maxDepth = atof(v); ok = true; }
            }
            if (!ok) { fprintf(stderr, "unknown argument %s\n", s.c_str()); return 1; }
        }
    }
    if (!check.empty() || !profile.empty()) { std::ifstream f(check.empty() ? profile : check); double a, b, c; int gg; while (f >> a >> b >> c >> gg) { tx.push_back(a); ty.push_back(b); tv.push_back(c); tg.push_back(gg); } tmax = (int)tx.size(); first.assign(tx.size(), -1); }
    int nOut = 0, firstOut = -1; double worst = 0;
    int nStrict = 0; vector<int> strictList;  // ticks failing the exact test
    bool fb = who == "fb";
    if (track.empty()) track = fb ? "red" : "blue";
    WX = VMAX / (60.0 * K);
    NX = (int)std::ceil(1024 / WX) + 1;
    const size_t N = (size_t)NX * R;

    vector<Poly> ground;
    {
        std::ifstream f(geomFile);
        int n;
        while (f >> n) { vector<P> p(n); for (auto &q : p) f >> q.x >> q.y; ground.push_back(hull(p)); }
        if (ground.empty()) { fprintf(stderr, "no geometry\n"); return 1; }
    }
    vector<Poly> dev = {
        box(258, 760, 320, 808),
        hull({{250, 582}, {250, 576}, {272, 557}, {304, 557}, {326, 576}, {326, 582}}),
        hull({{869, 880}, {923, 880}, {915, 896}, {877, 896}}),
        box(757, 478, 811, 496), box(901, 190, 955, 208), box(69, 190, 123, 208),
    };
    vector<uint8_t> solid(N, 0), sup(N, 0), slide(N, 0);
    vector<uint16_t> supFrom(N, 0xFFFF);
    vector<uint64_t> supB(N, 0), conB(N, 0);
    vector<uint8_t> con(N, 0);
    vector<uint16_t> conFrom(N, 0xFFFF);
    for (auto &g : ground) forBodyCells(g, ERO, [&](size_t c) { solid[c] = 1; });
    {
        vector<uint8_t> raw(N, 0);
        if (TIGHT) {
            vector<Poly> all = ground; all.insert(all.end(), dev.begin(), dev.end());
            vector<P> pts;
            for (auto &g : all) topSamples(g, all, pts);
            for (P q : pts) forSupportPoint(q, R2 + GROW, [&](size_t c) { raw[c] = 1; });
        } else {
            for (auto &g : ground) forFootCells(g, GROW, [&](size_t c) { raw[c] = 1; });
            for (auto &g : dev) forFootCells(g, GROW, [&](size_t c) { raw[c] = 1; });
        }
        int k = (int)std::ceil(SIDE / WX);
        for (int i = 0; i < NX; i++)
            for (int r = 0; r < R; r++)
                if (raw[(size_t)i * R + r])
                    for (int d = -k; d <= k; d++)
                        if (i + d >= 0 && i + d < NX) sup[(size_t)(i + d) * R + r] = 1;
    }
    if (DEFL) {
        vector<Poly> all = ground; all.insert(all.end(), dev.begin(), dev.end());
        vector<P> pts;
        for (auto &g : all) topSamples(g, all, pts);
        for (P q : pts) forContactSlab(q.x, q.x, q.y, q.y, [&](size_t c) { con[c] = 1; });
    }
    for (int i = 0; i < NX; i++)
        for (int r = 6; r < R; r++) slide[(size_t)i * R + r] = !solid[(size_t)i * R + r] && solid[(size_t)i * R + r - 6];

    int liftAct = 4, ownAct = 7, levels = 1;
    for (auto &m : movers) {
        bool isLift = std::string(m.name) == "lift", isOwn = track == m.name;
        if (!m.on) continue;
        double travel = std::min(std::fabs(m.travel), m.maxDepth);
        if (isLift || isOwn) {  // tracked: support depends on the level index
            (isLift ? liftAct : ownAct) = m.tAct;
            int nb = (int)std::ceil(travel / BUCKET - 1e-9) + 1;
            if (nb > LP) { fprintf(stderr, "too many levels\n"); return 1; }
            levels = std::max(levels, nb);
            for (int b = 0; b < nb; b++) {
                double lo = std::max(0.0, (b - 1) * BUCKET), hi = std::min(travel, (b + 1) * BUCKET);
                double top = m.travel > 0 ? m.top0 + lo : m.top0 - hi;
                double bot = (m.travel > 0 ? m.top0 + hi : m.top0 - lo) + m.height;
                if (TIGHT) forSupportSlab(m.x1 - SIDE, m.x2 + SIDE, top, bot - m.height, R2 + GROW, [&](size_t c) { supB[c] |= 1ull << b; });
                else forFootCells(box(m.x1 - SIDE, top, m.x2 + SIDE, bot), GROW, [&](size_t c) { supB[c] |= 1ull << b; });
                if (DEFL) forContactSlab(m.x1, m.x2, top, bot - m.height, [&](size_t c) { conB[c] |= 1ull << b; });
            }
            // buckets beyond this platform's travel repeat its last position
            for (size_t c = 0; c < N; c++)
                if (supB[c] >> (nb - 1) & 1) {
                    double feet = yOf((int)(c % R)) + 35.2;
                    bool mine = isLift ? feet > 455 : feet <= 455;
                    if (mine) for (int b = nb; b < LP; b++) supB[c] |= 1ull << b;
                }
            for (size_t c = 0; c < N; c++)
                if (conB[c] >> (nb - 1) & 1) {
                    double feet = yOf((int)(c % R)) + 35.2;
                    bool mine = isLift ? feet > 455 : feet <= 455;
                    if (mine) for (int b = nb; b < LP; b++) conB[c] |= 1ull << b;
                }
        } else {
            int steps = (int)std::ceil(travel / (64.0 / 60.0));
            for (int s = steps; s >= 0; s--) {
                double off = std::min(travel, s * 64.0 / 60.0);
                double top = m.travel > 0 ? m.top0 : m.top0 - off;
                double bot = (m.travel > 0 ? m.top0 + off : m.top0) + m.height;
                uint16_t tk = s == 0 ? 0 : (uint16_t)(m.tAct + s);
                if (DEFL) {
                    double ylo = m.travel > 0 ? m.top0 : m.top0 - off, yhi = m.travel > 0 ? m.top0 + off : m.top0;
                    forContactSlab(m.x1, m.x2, ylo, yhi, [&](size_t c) { conFrom[c] = std::min(conFrom[c], tk); });
                }
                if (TIGHT) {
                    double ylo = m.travel > 0 ? m.top0 : m.top0 - off, yhi = m.travel > 0 ? m.top0 + off : m.top0;
                    forSupportSlab(m.x1 - SIDE, m.x2 + SIDE, ylo, yhi, R2 + GROW, [&](size_t c) { supFrom[c] = std::min(supFrom[c], tk); });
                } else
                forFootCells(box(m.x1 - SIDE, top, m.x2 + SIDE, bot), GROW, [&](size_t c) { supFrom[c] = std::min(supFrom[c], tk); });
            }
        }
    }
    // rows of the merge band (feet between 405 and 505), and the lift/top split
    int bandLo = (int)std::floor((Y0 - (505 - 35.2)) / UY), bandHi = (int)std::ceil((Y0 - (405 - 35.2)) / UY);

    // waypoints in order, then the door
    vector<vector<uint8_t>> way;
    auto region = [&](const Poly &S) { vector<uint8_t> m(N, 0); forBodyCells(S, -1.5, [&](size_t c) { m[c] = 1; }); return m; };
    if (buttonWaypoint) way.push_back(region(box(250, 557, 326, 576)));
    way.push_back(region(fb ? box(709, 133, 731, 155) : box(293, 133, 315, 155)));
    vector<uint8_t> doorc = region(fb ? box(896, 160, 960, 168) : box(64, 160, 128, 168));
    const int NL = way.size() + 1;

    vector<uint8_t> baseSolid = solid, gateSup(N, 0), gateCon(N, 0);
    const int gi1 = std::max(0, (int)std::floor((770 - 30) / WX)), gi2 = (int)std::ceil((798 + 30) / WX);
    double lastGate = -1;
    vector<int> floorR(N, 0);  // lowest free row of the free segment a cell is in
    auto segments = [&](int i) {
        const size_t o = (size_t)i * R;
        for (int r = 0, lo = -1; r < R; r++) { if (solid[o + r]) lo = -1; else { if (lo < 0) lo = r; floorR[o + r] = lo; } }
    };
    for (int i = 0; i < NX; i++) segments(i);
    auto setGate = [&](double off) {
        if (off == lastGate) return;
        lastGate = off;
        for (int i = gi1; i <= gi2; i++) { std::memcpy(&solid[(size_t)i * R], &baseSolid[(size_t)i * R], R); std::memset(&gateSup[(size_t)i * R], 0, R); std::memset(&gateCon[(size_t)i * R], 0, R); }
        if (DEFL) forContactSlab(770, 798, 928, 928 + off + 1.1, [&](size_t c) { gateCon[c] = 1; });
        Poly g = box(770, 928 + off, 798, 1024 + off);
        forBodyCells(g, ERO, [&](size_t c) { solid[c] = 1; });
        // swept support: a gate opened later, or released, can sit anywhere between closed and "off"
        if (TIGHT) forSupportSlab(770 - SIDE, 798 + SIDE, 928, 928 + off + 1.1, R2 + GROW, [&](size_t c) { gateSup[c] = 1; });
        else forFootCells(box(770 - SIDE, 928, 798 + SIDE, 1024 + off), GROW, [&](size_t c) { gateSup[c] = 1; });
        for (int i = gi1; i <= gi2; i++) segments(i);
    };

    const size_t NL8 = N * LP;
    vector<vector<int8_t>> V(NL);
    vector<vector<int>> lo(NL, vector<int>(NX, R)), hi(NL, vector<int>(NX, -1));
    for (auto &v : V) v.assign(NL8, NONE);
    {
        int i = (int)std::lround((fb ? 944.0 : 848.0) / WX), r = (int)std::ceil((Y0 - 988.8) / UY);
        V[0][((size_t)i * R + r) * LP + 0] = 0;
        lo[0][i] = hi[0][i] = r;
    }
    int8_t defl[256];
    {
        const double vr = VMAX / 60.0 / UY;               // horizontal speed bound in rows per tick
        for (int v = -128; v < 128; v++) {
            double u = v - 1, w = (u + std::sqrt(u * u + vr * vr)) / 2;
            int d = (int)std::ceil(w + 1 - 1e-9);
            defl[v + 128] = (int8_t)std::max(v, std::min(d, JUMPV));
        }
    }
    vector<int8_t> E(NL8, NONE), A(NL8, NONE), B(NL8, NONE), Nx(NL8, NONE);
    vector<int> wl(NL, -1);
    int tDoor = -1;
    vector<int> tGoal(goals.size(), -1);

    // vertical move of column i: rows [a,b] of src -> dst (max-combined)
    vector<int8_t> col((size_t)R * LP);
    int now = 0;  // current tick, for the support test inside vertical()
    auto vertical = [&](const int8_t *src, int8_t *dst, int i, int a, int b) {
        int oa = std::max(0, a + VFALL), ob = std::min(R - 1, b + JUMPV);
        std::memset(&col[(size_t)oa * LP], 0x80, (size_t)(ob - oa + 1) * LP);
        const int8_t *s = src + (size_t)i * R * LP;
        for (int r = a; r <= b; r++) {
            const int8_t *v = s + (size_t)r * LP;
            int8_t mx = NONE;
            for (int l = 0; l < LP; l++) mx = v[l] > mx ? v[l] : mx;
            if (mx == NONE) continue;
            int bad = 0;
            for (int l = 0; l < LP; l++) bad |= (v[l] != mx) & (v[l] != NONE);
            if (!bad) {
                int nv = std::max(VFALL, mx - 1), tr = r + nv;
                const int fl = floorR[(size_t)i * R + r];
                if (nv < 0 && tr < fl && !solid[(size_t)i * R + r]) { tr = fl; nv = 0; }  // land
                if (tr < oa || tr > ob) continue;
                for (int z = 0; z < 2 && tr - z >= oa; z++) {
                    int8_t *d = &col[(size_t)(tr - z) * LP];
                    for (int l = 0; l < LP; l++) { int8_t c = v[l] == NONE ? NONE : (int8_t)nv; d[l] = d[l] > c ? d[l] : c; }
                }
            } else {
                for (int l = 0; l < LP; l++) {
                    if (v[l] == NONE) continue;
                    int nv = std::max(VFALL, v[l] - 1), tr = r + nv;
                    const int fl = floorR[(size_t)i * R + r];
                    if (nv < 0 && tr < fl && !solid[(size_t)i * R + r]) { tr = fl; nv = 0; }  // land
                    if (tr < oa || tr > ob) continue;
                    for (int z = 0; z < 2 && tr - z >= oa; z++) {
                        int8_t &d = col[(size_t)(tr - z) * LP + l];
                        if (nv > d) d = (int8_t)nv;
                    }
                }
            }
        }
        for (int r = ob; r > oa; r--) {  // lower speeds reach every row below, down to the fall limit
            const int8_t *h = &col[(size_t)r * LP];
            int8_t *d = &col[(size_t)(r - 1) * LP];
            for (int l = 0; l < LP; l++) {
                int8_t c = h[l] > VFALL ? (int8_t)(h[l] - 1) : NONE;
                d[l] = d[l] > c ? d[l] : c;
            }
        }
        // A fall may be cut short by anything that can support a jump (a platform, or a floor that the
        // shrunken body would otherwise sink into): offer every such row passed during this tick.
        {
            int lowest[LP];  // lowest row reached by falling states at or above the current row
            for (int l = 0; l < LP; l++) lowest[l] = 1 << 20;
            bool falling = false;
            for (int r = b; r >= oa; r--) {
                const size_t c = (size_t)i * R + r;
                if (solid[c]) { for (int l = 0; l < LP; l++) lowest[l] = 1 << 20; falling = false; continue; }
                if (r >= a) {
                    const int8_t *v = s + (size_t)r * LP;
                    for (int l = 0; l < LP; l++)
                        if (v[l] != NONE && v[l] <= 0) {
                            lowest[l] = std::min(lowest[l], r + std::max(VFALL, v[l] - 1) - 1);
                            falling = true;
                        }
                }
                if (!falling) continue;
                const bool any = sup[c] || supFrom[c] <= now + 1 || gateSup[c];
                const uint64_t bits = supB[c];
                if (!any && !bits) continue;
                int8_t *d = &col[(size_t)r * LP];
                for (int l = 0; l < LP; l++) {
                    const bool s3 = any || ((bits >> (l ? l - 1 : 0)) & (l ? 7 : 3));  // level may change by one
                    if (s3 && lowest[l] <= r && d[l] < 0) d[l] = 0;
                }
            }
        }
        int8_t *o = dst + (size_t)i * R * LP;
        const uint8_t *so = &solid[(size_t)i * R];
        for (int r = oa; r <= ob; r++) {
            if (so[r]) continue;
            int8_t *d = o + (size_t)r * LP;
            const int8_t *h = &col[(size_t)r * LP];
            for (int l = 0; l < LP; l++) d[l] = d[l] > h[l] ? d[l] : h[l];
        }
    };
    // sideways move into column i from src columns, rows [a,b]
    auto sideways = [&](const int8_t *src, int8_t *dst, int i, int a, int b, const vector<int> &sl, const vector<int> &sh) {
        const uint8_t *so = &solid[(size_t)i * R];
        for (int d = -K; d <= K; d++) {
            int j = i + d;
            if (j < 0 || j >= NX || sh[j] < 0) continue;
            int x = std::max(a, sl[j]), y = std::min(b, sh[j]);
            for (int r = x; r <= y; r++) {
                if (so[r]) continue;
                const int8_t *s = src + ((size_t)j * R + r) * LP;
                int8_t *o = dst + ((size_t)i * R + r) * LP;
                for (int l = 0; l < LP; l++) o[l] = o[l] > s[l] ? o[l] : s[l];
            }
        }
    };
    auto clearCol = [&](vector<int8_t> &arr, int i, int a, int b) {
        if (b >= a) std::memset(&arr[((size_t)i * R + a) * LP], 0x80, (size_t)(b - a + 1) * LP);
    };

    int nlevLift = 1, nlevOwn = 1;
    for (int t = 0; t < tmax; t++) {
        now = t;
        double off = std::min(96.0, std::max(0.0, (t + 1 - gateAct) * 64.0 / 60.0));
        setGate(off);
        bool levelTick = (t % PER) == PER - 1;
        if (levelTick) {
            if (t + 8 >= liftAct) nlevLift = std::min(LP, nlevLift + 1);
            if (t + 8 >= ownAct) nlevOwn = std::min(LP, nlevOwn + 1);
        }
        int nlevBand = std::max(nlevLift, nlevOwn);
        for (int g = 0; g < NL; g++) {
            bool any = false;
            for (int i = 0; i < NX; i++) any |= hi[g][i] >= 0;
            if (!any) continue;
            // E: speeds after "jump from support" / "deflect off an edge"
            vector<int> el = lo[g], eh = hi[g];
            for (int i = 0; i < NX; i++) {
                if (eh[i] < 0) continue;
                for (int r = el[i]; r <= eh[i]; r++) {
                    size_t c = (size_t)i * R + r;
                    const int8_t *v = &V[g][c * LP];
                    int8_t *e = &E[c * LP];
                    if (sup[c] || supFrom[c] <= t || gateSup[c]) {
                        for (int l = 0; l < LP; l++) e[l] = v[l] == NONE ? NONE : (int8_t)JUMPV;
                    } else {
                        if (slide[c]) for (int l = 0; l < LP; l++) e[l] = v[l] == NONE ? NONE : (v[l] < SLIDEV ? (int8_t)SLIDEV : v[l]);
                        else std::memcpy(e, v, LP);
                        if (supB[c]) for (int l = 0; l < LP; l++) if ((supB[c] >> l & 1) && v[l] != NONE) e[l] = JUMPV;
                        if (DEFL) {
                            const bool c0 = con[c] || conFrom[c] <= t + 1 || gateCon[c];
                            const uint64_t cb = conB[c];
                            if (c0 || cb)
                                for (int l = 0; l < LP; l++)
                                    if (v[l] != NONE && (c0 || ((cb >> (l ? l - 1 : 0)) & (l ? 7 : 3)))) e[l] = std::max(e[l], defl[v[l] + 128]);
                        }
                    }
                }
            }
            // row ranges reachable in this tick
            vector<int> al(NX, R), ah(NX, -1), bl(NX, R), bh(NX, -1), nl_(NX, R), nh(NX, -1);
            for (int i = 0; i < NX; i++)
                if (eh[i] >= 0) { al[i] = std::max(0, el[i] + VFALL); ah[i] = std::min(R - 1, eh[i] + JUMPV); }
            for (int i = 0; i < NX; i++)
                for (int d = -K; d <= K; d++) {
                    int j = i + d;
                    if (j < 0 || j >= NX || eh[j] < 0) continue;
                    bl[i] = std::min(bl[i], el[j]); bh[i] = std::max(bh[i], eh[j]);
                    nl_[i] = std::min(nl_[i], al[j]); nh[i] = std::max(nh[i], ah[j]);
                }
            // order 1: up/down, then sideways
            for (int i = 0; i < NX; i++) { clearCol(A, i, al[i], ah[i]); clearCol(B, i, bl[i], bh[i]); }
            for (int i = 0; i < NX; i++)
                if (nh[i] >= 0) {
                    int a = std::min(nl_[i], bh[i] >= 0 ? std::max(0, bl[i] + VFALL) : nl_[i]);
                    int b = std::max(nh[i], bh[i] >= 0 ? std::min(R - 1, bh[i] + JUMPV) : nh[i]);
                    nl_[i] = a; nh[i] = b;
                    clearCol(Nx, i, a, b);
                }
            for (int i = 0; i < NX; i++) if (eh[i] >= 0) vertical(E.data(), A.data(), i, el[i], eh[i]);
            for (int i = 0; i < NX; i++) if (nh[i] >= 0) sideways(A.data(), Nx.data(), i, nl_[i], nh[i], al, ah);
            // order 2: sideways, then up/down
            for (int i = 0; i < NX; i++) if (bh[i] >= 0) sideways(E.data(), B.data(), i, bl[i], bh[i], el, eh);
            for (int i = 0; i < NX; i++) if (bh[i] >= 0) vertical(B.data(), Nx.data(), i, bl[i], bh[i]);
            // platform may move one bucket; merge all levels in the band
            for (int i = 0; i < NX; i++) {
                if (nh[i] < 0) continue;
                for (int r = nl_[i]; r <= nh[i]; r++) {
                    int8_t *v = &Nx[((size_t)i * R + r) * LP];
                    if (r >= bandLo && r <= bandHi) {
                        int8_t mx = NONE;
                        for (int l = 0; l < LP; l++) mx = v[l] > mx ? v[l] : mx;
                        if (mx != NONE) for (int l = 0; l < nlevBand; l++) v[l] = mx;
                    } else if (levelTick) {
                        double feet = yOf(r) + 35.2;
                        int n = feet > 455 ? nlevLift : nlevOwn;
                        int8_t tmp[LP + 2];
                        tmp[0] = NONE; tmp[LP + 1] = NONE;
                        std::memcpy(tmp + 1, v, LP);
                        for (int l = 0; l < LP; l++) {
                            int8_t m = tmp[l] > tmp[l + 1] ? tmp[l] : tmp[l + 1];
                            m = m > tmp[l + 2] ? m : tmp[l + 2];
                            v[l] = l < n ? m : v[l];
                        }
                    }
                }
            }
            // above the band a level means "own platform depth", below it "lift height": states may not
            // keep levels that the respective platform cannot have reached yet (the band merge would
            // otherwise hand a free platform depth to a character coming off the lift)
            for (int i = 0; i < NX; i++) {
                if (nh[i] < 0) continue;
                for (int r = nl_[i]; r <= nh[i]; r++) {
                    if (r >= bandLo && r <= bandHi) continue;
                    double feet = yOf(r) + 35.2;
                    int n = feet > 455 ? nlevLift : nlevOwn;
                    int8_t *v = &Nx[((size_t)i * R + r) * LP];
                    for (int l = n; l < LP; l++) v[l] = NONE;
                }
            }
            // copy back, tighten the row ranges
            for (int i = 0; i < NX; i++) {
                int a = R, b = -1;
                if (nh[i] >= 0)
                    for (int r = nl_[i]; r <= nh[i]; r++) {
                        const int8_t *v = &Nx[((size_t)i * R + r) * LP];
                        int8_t mx = NONE;
                        for (int l = 0; l < LP; l++) mx = v[l] > mx ? v[l] : mx;
                        if (mx != NONE) { if (r < a) a = r; b = r; }
                    }
                clearCol(V[g], i, lo[g][i], hi[g][i]);
                if (b >= 0) std::memcpy(&V[g][((size_t)i * R + a) * LP], &Nx[((size_t)i * R + a) * LP], (size_t)(b - a + 1) * LP);
                lo[g][i] = a; hi[g][i] = b;
            }
        }
        // diamond (move to the next layer) and the door
        for (int g = 0; g < NL - 1; g++) {
            for (int i = 0; i < NX; i++) {
                if (hi[g][i] < 0) continue;
                for (int r = lo[g][i]; r <= hi[g][i]; r++) {
                    size_t c = (size_t)i * R + r;
                    if (!way[g][c]) continue;
                    bool got = false;
                    for (int l = 0; l < LP; l++)
                        if (V[g][c * LP + l] > V[g + 1][c * LP + l]) { V[g + 1][c * LP + l] = V[g][c * LP + l]; got = true; }
                    if (got) { lo[g + 1][i] = std::min(lo[g + 1][i], r); hi[g + 1][i] = std::max(hi[g + 1][i], r); if (wl[g] < 0) wl[g] = t + 1; }
                }
            }
        }
        for (int i = 0; i < NX && tDoor < 0; i++) {
            // (first arrival only)
            if (hi[NL - 1][i] < 0) continue;
            for (int r = lo[NL - 1][i]; r <= hi[NL - 1][i] && tDoor < 0; r++) {
                size_t c = (size_t)i * R + r;
                if (!doorc[c]) continue;
                for (int l = 0; l < LP; l++) if (V[NL - 1][c * LP + l] != NONE) { tDoor = t + 1; break; }
            }
        }
        for (size_t q = 0; q < goals.size(); q++) {
            if (tGoal[q] >= 0) continue;
            int i1 = std::max(0, (int)std::ceil(goals[q].x1 / WX)), i2 = std::min(NX - 1, (int)std::floor(goals[q].x2 / WX));
            int ra = std::max(0, (int)std::ceil((Y0 - goals[q].y2) / UY)), rb = std::min(R - 1, (int)std::floor((Y0 - goals[q].y1) / UY));
            for (int g = 0; g < NL && tGoal[q] < 0; g++)
                for (int i = i1; i <= i2 && tGoal[q] < 0; i++) {
                    if (hi[g][i] < 0) continue;
                    for (int r = std::max(ra, lo[g][i]); r <= std::min(rb, hi[g][i]) && tGoal[q] < 0; r++)
                        for (int l = 0; l < LP; l++) if (V[g][((size_t)i * R + r) * LP + l] != NONE) { tGoal[q] = t + 1; break; }
                }
        }
        if (verbose && t % 60 == 59) { fprintf(stderr, "t=%.0f s done\n", (t + 1) / 60.0); }
        if (!profile.empty()) {
            for (size_t j = 0; j < tx.size(); j++) {
                if (first[j] >= 0) continue;
                int ci = (int)std::lround(tx[j] / WX), cr = (int)std::lround((Y0 - ty[j]) / UY);
                double vu = -tv[j] / 60.0 / UY;
                bool hit = false;
                for (int r = std::max(0, cr - 1); r <= std::min(R - 1, cr + 1) && !hit; r++) {
                    const size_t c = (size_t)std::max(0, std::min(NX - 1, ci)) * R + r;
                    for (int l = 0; l < LP; l++) {
                        const int v = V[tg[j]][c * LP + l];
                        if (v == NONE) continue;
                        const bool supd = sup[c] || supFrom[c] <= t + 1 || gateSup[c] || ((supB[c] >> l) & 1);
                        if (supd || v >= vu - 0.5) { hit = true; break; }
                    }
                }
                if (hit) first[j] = t + 1;
            }
        }
        if (!check.empty()) {
            // does some relaxed state cover the run's state after t+1 ticks?
            int ci = (int)std::lround(tx[t] / WX), cr = (int)std::lround((Y0 - ty[t]) / UY);
            double vu = -tv[t] / 60.0 / UY;
            int found = 0;
            for (int rad = 1; rad <= 24 && !found; rad++)
                for (int g = tg[t]; g == tg[t] && !found; g++)
                    for (int i = std::max(0, ci - rad); i <= std::min(NX - 1, ci + rad) && !found; i++)
                        for (int r = std::max(0, cr - 4 * rad); r <= std::min(R - 1, cr + 4 * rad) && !found; r++)
                            for (int l = 0; l < LP; l++) if (V[g][((size_t)i * R + r) * LP + l] != NONE && V[g][((size_t)i * R + r) * LP + l] >= vu - 2.5) { found = rad; break; }
            {   // exact form of the covering lemma: nearest column, nearest row (+-1 for rounding of the trace),
                // and either the stored speed is high enough or the cell can support a jump
                bool exact = false;
                for (int r = std::max(0, cr - 1); r <= std::min(R - 1, cr + 1) && !exact; r++) {
                    const size_t c = (size_t)std::max(0, std::min(NX - 1, ci)) * R + r;
                    for (int l = 0; l < LP; l++) {
                        const int v = V[tg[t]][c * LP + l];
                        if (v == NONE) continue;
                        const bool supd = sup[c] || supFrom[c] <= t + 1 || gateSup[c] || ((supB[c] >> l) & 1);
                        if (supd || v >= vu - 0.5) { exact = true; break; }
                    }
                }
                if (!exact) { nStrict++; if (strictList.size() < 400) strictList.push_back(t + 1); }
            }
            double dist = found ? found * std::max(WX, 4 * UY) : 999;
            if (dist > worst) worst = dist;
            if (!found || found > 3) { nOut++; if (firstOut < 0) firstOut = t + 1; }
        } else if (profile.empty() && tDoor >= 0 && std::all_of(tGoal.begin(), tGoal.end(), [](int v) { return v >= 0; })) break;
    }
    if (!check.empty()) printf("check %s: %d of %d ticks outside (first %d), largest gap %.1f px\n", check.c_str(), nOut, (int)tx.size(), firstOut, worst);
    if (!check.empty()) {
        printf("exact test: %d ticks not covered", nStrict);
        for (size_t q = 0; q < strictList.size(); q++) printf("%s%d", q ? "," : ": ", strictList[q]);
        printf("\n");
    }
    if (!profile.empty()) { for (size_t j = 0; j < first.size(); j++) printf("P %zu %d\n", j + 1, first[j]); }
    printf("%s track=%s v=%g", who.c_str(), track.c_str(), VMAX);
    if (buttonWaypoint) printf("  button %.2f", wl[0] / 60.0);
    printf("  diamond %.2f  door %.2f s", wl.size() > 1 || wl[0] >= 0 ? wl[NL - 2] / 60.0 : -1.0, tDoor < 0 ? -1.0 : tDoor / 60.0);
    printf("  (ticks: diamond %d door %d)", wl[NL - 2], tDoor);
    for (size_t q = 0; q < goals.size(); q++) printf("  goal%zu %d", q, tGoal[q]);
    printf("\n");
    return 0;
}
