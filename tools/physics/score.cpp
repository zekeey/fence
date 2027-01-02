// How good the physics is, as one table of numbers. The procedure: docs/movement/ROUND.md.
//
//   score [--seed N] [--out FILE] [--against FILE] [--where] [--mover]
//
// Every number has an aim. What it is off its aim, in units of what matters, is its `badness`; the sum of them is the score, and 0
// is perfect. Some are not to be better but to stay as they are (the game's balance): off their band they cost a great deal.
// The same seed gives the same numbers. `--where` tells of each fault where it was, to go and look.
#include "duel.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace misura;

namespace {
bool where = false;
std::mutex mu;
int workers() { const int n = static_cast<int>(std::thread::hardware_concurrency()); return std::max(2, n * 2 / 3); }
template <class F> void side_by_side(int n, F f) {
    std::vector<std::thread> t;
    const int k = std::min(n, workers());
    for (int w = 0; w < k; ++w) t.emplace_back([&, w] { for (int i = w; i < n; i += k) f(i); });
    for (auto& x : t) x.join();
}
template <class... A> void tell(const char* f, A... a) {
    if (!where) return;
    std::lock_guard<std::mutex> g(mu);
    std::printf(f, a...);
}

struct Line { V3 a, b; };
Line blade(const World& w, const Combatant& m) {
    const SwordDef& d = sword_def(m.sword);
    const Body& W = w.bodies[m.weapon];
    return {W.point(V3{} - d.com), W.point(V3{0, d.blade, d.curve} - d.com)};
}
V3 tip(const World& w, const Combatant& m) { return blade(w, m).b; }
double nearest(const Line& x, const Line& y, double& s, double& t) {
    const V3 d1 = x.b - x.a, d2 = y.b - y.a, o = x.a - y.a;
    const double A = max2(len2(d1), 1e-12), E = max2(len2(d2), 1e-12), B = dot(d1, d2), C = dot(d1, o), F = dot(d2, o), N = A * E - B * B;
    s = N > 1e-12 ? clamp((B * F - C * E) / N, 0, 1) : 0;
    t = (B * s + F) / E;
    if (t < 0) { t = 0; s = clamp(-C / A, 0, 1); }
    else if (t > 1) { t = 1; s = clamp((B - C) / A, 0, 1); }
    return len(vlerp(x.a, x.b, s) - vlerp(y.a, y.b, t));
}

// ---- The table. ----
struct Row { std::string name; double now, aim, unit; bool keep; double low, high; const char* what; double bad() const {
    if (keep) return now < low ? 3 + (low - now) / unit : now > high ? 3 + (now - high) / unit : 0;
    return max2(0, now - aim) / unit;
} };
std::vector<Row> table;
void better(const char* name, double now, double aim, double unit, const char* what) { table.push_back({name, now, aim, unit, false, 0, 0, what}); }
void keeps(const char* name, double now, double low, double high, double unit, const char* what) { table.push_back({name, now, 0, unit, true, low, high, what}); }

// ---- Whole duels between two who are good at it. ----
void duels(int seed) {
    constexpr int n = 144;
    struct Ran { double minutes = 0, arms = 0, stood = 0, slid = 0; int through = 0, him = 0, self = 0, floor = 0, thrusts = 0, jumps = 0, limbs = 0, shakes = 0, hits = -1, first = -1; double gap = 0, secs = 0, excused = 0, feet = 0, past = 0, moving = 0, fastest = 0; int falls = 0, flung = 0, snaps = 0, arm_snaps = 0; };
    std::vector<Ran> r(n);
    side_by_side(n, [&](int i) {
        Ran& R = r[i];
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 2, seed * 1000 + i);
        d->minded[0] = true;
        Line was[2];
        bool known = false, in[3][2] = {}, down[2][2] = {{true, true}, {true, true}};
        V3 p[2][5][2], dv[2][5];
        int lay[2] = {0, 0}, since[2] = {999, 999}, seen = 0, hits[2] = {0, 0}, one = -1;
        constexpr int part[4] = {HandR, HandL, Head, Pelvis};
        // Every joint but those of fingers and toes: how it stands to what it can do, and how fast it turns.
        Q axes[2][seg_count];
        V3 turns[2][seg_count];
        int whole[2] = {0, 0};
        double flies[2] = {0, 0};
        auto small = [](int s) { return (s >= FingersR && s <= ThumbtipR) || (s >= FingersL && s <= ThumbtipL) || s == ToesR || s == ToesL; };
        // A man who falls: how fast the fastest part of him goes, till he has lain a second.
        auto falling = [&](int m, int t) {
            const Combatant& A = d->man[m];
            const bool falls = A.flesh.out || (A.rise > 0 && A.lies());
            if (falls) {
                for (int s = 0; s < seg_count; ++s) flies[m] = max2(flies[m], len(d->w.bodies[A.h.first_body + s].v));
                if (lay[m] == 0) ++R.falls;
                if (lay[m] >= 0 && flies[m] > 15) { ++R.flung; lay[m] = -100000; tell("flung as he fell: duel %d tick %d man %d, %.0f m/s\n", i, t, m, flies[m]); }
                R.fastest = max2(R.fastest, flies[m]);
                ++lay[m];
            } else { lay[m] = 0; flies[m] = 0; }
        };
        for (int t = 0; t < 240 * 120 && d->over < 0; ++t) {
            d->step();
            for (const auto& e : d->events) if (e.kind == Event::Hit) { ++hits[e.who]; if (one < 0) one = 1 - e.who; }
            d->events.clear();
            if (!d->fights()) break;
            ++seen;
            R.minutes += 1 / 14400.0;
            for (int m = 0; m < 2; ++m) {
                falling(m, t);
                const Combatant& A = d->man[m];
                if (A.flesh.out || A.lies()) { whole[m] = 0; continue; }
                bool past = false, snaps = false, arm = false;
                for (int s = 1; s < seg_count; ++s) {
                    if (small(s)) continue;
                    const auto& j = A.h.plan.seg[s].j;
                    const Q q = conj(A.h.b(A.h.plan.seg[s].parent).q) * A.h.b(s).q;
                    const V3 a = joint_angles_of(q, j.twist);
                    const double over = max2(max2(max2(j.lo.x - a.x, a.x - j.hi.x), max2(j.lo.y - a.y, a.y - j.hi.y)), max2(j.lo.z - a.z, a.z - j.hi.z));
                    if (over > 0.14) { past = true; tell("past its range: %s, duel %d tick %d man %d, %.0f degrees, %s, rise %.2f\n", seg_name(s), i, t, m, over * 57.3, doing_name(A.doing), A.rise); }
                    // (Its turning from one tick to the next, as a rotation: angles by themselves leap where a limb is stretched out.)
                    const V3 w = whole[m] > 0 ? qlog(q * conj(axes[m][s])) * 240 : V3{};
                    if (whole[m] > 1) {
                        const double leaps = len(w - turns[m][s]);
                        if (leaps > 14) { snaps = true; arm = arm || s == Abdomen || s == Thorax || (s >= ClavR && s <= HandR) || (s >= ClavL && s <= HandL); tell("snap of %s: duel %d tick %d man %d, %.0f rad/s, %s, rise %.2f\n", seg_name(s), i, t, m, leaps, doing_name(A.doing), A.rise); }
                    }
                    axes[m][s] = q; turns[m][s] = w;
                }
                ++whole[m];
                R.moving += 1;
                R.past += past;
                R.snaps += snaps;
                R.arm_snaps += arm;
            }
            const Combatant* M = d->man;
            const bool both = M[0].armed() && M[1].armed();
            if (both) {
                const Line now[2] = {blade(d->w, M[0]), blade(d->w, M[1])};
                if (known) {
                    auto volume = [](const Line& x, const Line& y) { return dot(cross(x.b - x.a, y.b - y.a), y.a - x.a); };
                    const double v0 = volume(was[0], was[1]), v1 = volume(now[0], now[1]);
                    if (v0 * v1 < 0) {
                        const double u = v0 / (v0 - v1);
                        Line x[2];
                        for (int k = 0; k < 2; ++k) x[k] = {vlerp(was[k].a, now[k].a, u), vlerp(was[k].b, now[k].b, u)};
                        double s, q;
                        if (nearest(x[0], x[1], s, q) < 0.01 && s > 0.02 && s < 0.94 && q > 0.02 && q < 0.94) { ++R.through; tell("blade through blade: duel %d tick %d, %s and %s\n", i, t, doing_name(M[0].doing), doing_name(M[1].doing)); }
                    }
                }
                was[0] = now[0]; was[1] = now[1];
            }
            known = both;
            for (int m = 0; m < 2; ++m) {
                const Combatant &A = M[m], &B = M[1 - m];
                R.excused += A.flesh.out || !A.armed() || A.in_him || A.rise > 0 || !A.p.carries_sword();
                R.feet += A.rise == 0 && (A.p.planted(0) || A.p.planted(1));
                if (A.flesh.out) continue;
                // Jumps: how much the speed of a part changes in one tick.
                const V3 x[5] = {A.h.b(part[0]).x, A.h.b(part[1]).x, A.h.b(part[2]).x, A.h.b(part[3]).x, tip(d->w, A)};
                if (seen > 3 && !A.lies()) {
                    static constexpr double most[5] = {8, 8, 5, 5, 6};      // m/s in a tick. (A hand whose sword is beaten aside may well take 5.)
                    const bool sends = A.armed() && A.through() >= 0 && A.act != Act::Cut;
                    if (sends && since[m] > 0) ++R.thrusts;
                    since[m] = sends ? 0 : since[m] + 1;
                    bool limb = false, shakes = false;
                    for (int k = 0; k < 4; ++k) {
                        const V3 a = (x[k] - p[m][k][0] * 2 + p[m][k][1]) * 240;
                        const double j = len(a);
                        // (Thrown one way and at once back again: no blow does that, only a fault.)
                        if (min2(j, len(dv[m][k])) > 1 && dot(a, dv[m][k]) < -0.5 * j * len(dv[m][k])) { shakes = true; tell("shake of %s: duel %d tick %d man %d, %.1f m/s, %s, rise %.2f\n", seg_name(part[k]), i, t, m, j, doing_name(A.doing), A.rise); }
                        dv[m][k] = a;
                        if (j > most[k]) { limb = true; tell("jump of %s: duel %d tick %d man %d, %.1f m/s, %s, rise %.2f\n", seg_name(part[k]), i, t, m, j, doing_name(A.doing), A.rise); }
                    }
                    R.limbs += limb;
                    R.shakes += shakes;
                    if (since[m] < 72 && A.armed() && A.p.carries_sword()) {
                        const double j = len(x[4] - p[m][4][0] * 2 + p[m][4][1]) * 240;
                        if (j > most[4]) { ++R.jumps; tell("jump of the point: duel %d tick %d man %d, %.1f m/s, %s, %d after the thrust, caught %d, held off %d\n", i, t, m, j, doing_name(A.doing), since[m], A.caught.on, A.held_off); }
                    }
                }
                for (int k = 0; k < 5; ++k) { p[m][k][1] = p[m][k][0]; p[m][k][0] = x[k]; }
                // Feet that slide, limbs that come apart.
                if (A.rise == 0) {
                    for (int s = 0; s < 2; ++s) {
                        const V3 ball = A.h.joint_world(toes(s)), v = d->w.bodies[A.h.first_body + toes(s)].velocity_at(ball);
                        const bool stood = A.p.planted(s) && down[m][s];
                        down[m][s] = A.p.planted(s);
                        R.stood += stood;
                        R.slid += stood && len(flat(v)) > 0.05;
                    }
                    for (int s = 1; s < seg_count; ++s) R.gap = max2(R.gap, len(A.h.joint_world(s) - A.h.b(A.h.plan.seg[s].parent).point(A.h.plan.anchor_parent(s))));
                } else down[m][0] = down[m][1] = false;
                // His arms in his own body.
                bool inside = false;
                for (int s : {ForearmR, HandR, ForearmL, HandL})
                    for (int b : {Pelvis, Abdomen, Thorax, Neck, Head})
                        for (const auto& c : A.h.b(s).shapes)
                            for (const auto& q : A.h.b(b).shapes) {
                                double u, v;
                                inside = inside || nearest({A.h.b(s).point(c.a), A.h.b(s).point(c.b)}, {A.h.b(b).point(q.a), A.h.b(b).point(q.b)}, u, v) < c.r + q.r - 0.02;
                            }
                if (inside) R.arms += 1 / 240.0;
                // His sword where it cannot be. (A stroke has the right of way through the other man till it is out of him again: in_him.)
                if (!A.armed() || A.rise > 0 || !A.p.carries_sword()) { in[0][m] = in[1][m] = in[2][m] = false; continue; }
                const Line x_ = blade(d->w, A);
                for (int k = 0; k < 3; ++k) {
                    bool deep = false;
                    if (k == 2) deep = min2(x_.a.y, x_.b.y) < -0.02;
                    else if (k == 1 || !A.in_him)
                        for (int s : {Pelvis, Abdomen, Thorax, Neck, Head, ThighR, ThighL, ShinR, ShinL, UpperArmL, k ? UpperArmL : ForearmR, k ? UpperArmL : UpperArmR, ForearmL})
                            for (const auto& c : (k ? A : B).h.b(s).shapes) {
                                const Body& b = (k ? A : B).h.b(s);
                                double u, v;
                                deep = deep || nearest(x_, {b.point(c.a), b.point(c.b)}, u, v) < c.r + dressed(s) - 0.02;
                            }
                    if (deep && !in[k][m]) { ++(k == 0 ? R.him : k == 1 ? R.self : R.floor); tell("blade in %s: duel %d tick %d man %d, %s\n", k == 0 ? "the other man" : k == 1 ? "himself" : "the floor", i, t, m, doing_name(A.doing)); }
                    in[k][m] = deep;
                }
            }
        }
        for (int t = 0; t < 240; ++t) { d->step(); d->events.clear(); for (int m = 0; m < 2; ++m) falling(m, t); }      // (The last of them falls, too.)
        if (d->over >= 0 && d->winner >= 0) { R.hits = hits[1 - d->winner]; R.first = d->winner == one; }
        R.secs = seen / 240.0;
    });
    Ran a;
    std::vector<int> took;
    std::vector<double> secs;
    int won = 0;
    for (const auto& x : r) {
        a.minutes += x.minutes; a.arms += x.arms; a.stood += x.stood; a.slid += x.slid; a.through += x.through; a.him += x.him; a.self += x.self; a.floor += x.floor;
        a.thrusts += x.thrusts; a.jumps += x.jumps; a.limbs += x.limbs; a.shakes += x.shakes; secs.push_back(x.secs); a.gap = max2(a.gap, x.gap); a.excused += x.excused; a.feet += x.feet; a.past += x.past; a.moving += x.moving; a.snaps += x.snaps; a.arm_snaps += x.arm_snaps; a.falls += x.falls; a.flung += x.flung; a.fastest = max2(a.fastest, x.fastest);
        if (x.hits >= 0) { took.push_back(x.hits); won += x.first; }
    }
    std::sort(took.begin(), took.end());
    std::sort(secs.begin(), secs.end());
    better("blade_through_blade", a.through / a.minutes, 0, 0.3, "times a minute");
    better("blade_in_other", a.him / a.minutes, 0, 1.0, "times a minute, with no stroke under way");
    better("blade_in_himself", a.self / a.minutes, 0, 0.2, "times a minute");
    better("blade_in_floor", a.floor / a.minutes, 0, 0.5, "times a minute");
    better("arms_in_body", a.arms / a.minutes, 0, 0.5, "s a minute, 2 cm or more");
    better("point_jumps", 100.0 * a.jumps / max2(a.thrusts, 1), 5, 30, "ticks in 100 thrusts, over 6 m/s");
    better("limb_jumps", a.limbs / a.minutes, 0, 2, "ticks a minute, a hand over 8 m/s, head or hips over 5");
    better("limb_shakes", a.shakes / a.minutes, 0, 15, "ticks a minute, hand, head or hips thrown one way and straight back");
    better("joint_snaps", a.snaps / a.minutes, 0, 20, "ticks a minute, any joint turning 14 rad/s faster or slower than in the last");
    better("arm_snaps", a.arm_snaps / a.minutes, 0, 20, "of these, in an arm, a hand or the trunk");
    better("joints_past", 100 * a.past / max2(a.moving, 1), 0, 1, "% of the time a joint is 8 degrees or more past its range");
    better("falls_flung", 100.0 * a.flung / max2(a.falls, 1), 0, 1, "of 100 falls, in which a part of him goes over 15 m/s");
    better("feet_slide", 100 * a.slid / max2(a.stood, 1), 0, 0.3, "% of the time a foot stands");
    better("limbs_apart", 1000 * a.gap, 1, 2, "mm at the worst joint");
    keeps("first_hitter_wins", 100.0 * won / max2(static_cast<double>(took.size()), 1), 50, 69, 4, "% of duels; 60 is meant");
    keeps("hits_to_lose", took.empty() ? 0 : took[took.size() / 2], 3, 4, 1, "half of those who lose took no more");
    // What is measured above looks away in some cases: a stroke that has gone into him, a man on the floor. That must not become the rule.
    keeps("looks_away", 100 * a.excused / (a.minutes * 28800), 0, 36, 2, "% of the time the sword is let off, above");
    keeps("foot_on_floor", 100 * a.feet / (a.minutes * 28800), 85, 100, 2, "% of the time one foot at least stands");
    keeps("duel_length", secs[secs.size() / 2], 22, 45, 5, "s, half of them are shorter");
    keeps("thrusts_a_minute", a.thrusts / a.minutes, 4, 40, 2, "both together: they must go on fighting");
}

// ---- One thrust: how straight, how smooth in him, and what becomes of him. ----
void thrusts() {
    constexpr int n = 18;
    std::vector<double> off(n), jolt(n), out(n);
    side_by_side(n, [&](int i) {
        const Sword s = carried[i % 3];
        const bool lunge = i / 3 % 2;
        const double high = 0.30 * (i / 6 - 1), longer = sword_def(s).blade - 0.93;
        for (int into = 0; into < 2; ++into) {
            auto d = std::make_unique<Duel>();
            d->start(s, Sword::Sabre, 1, 5);
            d->minded[0] = d->minded[1] = false;
            const double far = into ? (lunge ? 2.3 : 1.7) + longer : 5.5;
            for (int t = 0; t < 100; ++t) { d->man[1].p.root = {0, 0, 1.6 - far}; d->order[1].guard = Guard::Low; d->step(); }
            Order o;
            o.act = lunge ? Act::Lunge : Act::Thrust;
            o.press = 1;
            o.marked = true;
            o.mark = d->man[0].p.root + V3{0, 1.35 + high, lunge ? -2.2 : -1.75};
            std::vector<V3> way;
            V3 p0, p1;
            int after = -1;
            for (int t = 0; t < 420; ++t) {
                if (into) o.mark = d->man[1].h.b(high < 0 ? Abdomen : Thorax).x + V3{0, 0.06, 0};
                d->order[0] = o;
                d->step();
                const Combatant& A = d->man[0];
                const V3 x = tip(d->w, A);
                if (!into && A.through() >= 0) way.push_back(x);
                if (into) {
                    if (after < 0 && A.caught.on) after = 0; else if (after >= 0) ++after;
                    if (after > 0 && after < 150) jolt[i] = max2(jolt[i], len(x - p0 * 2 + p1) * 240);
                    if (after >= 0 && A.in_him) out[i] = after / 240.0;
                }
                p1 = p0; p0 = x;
            }
            if (!into && !way.empty()) { const V3 line = normalize(o.mark - way.front()); for (const V3& x : way) { const V3 v = x - way.front(); off[i] = max2(off[i], len(v - line * dot(v, line))); } }
        }
    });
    better("thrust_off_line", 100 * *std::max_element(off.begin(), off.end()), 0.5, 0.5, "cm at the worst, with nobody there");
    better("thrust_jolt_in_him", *std::max_element(jolt.begin(), jolt.end()), 1.5, 1, "m/s in a tick at the worst, in and out");
}

// ---- What it costs, alone on one core, and how long a stroke takes from the button to the hit. ----
void speed() {
    std::vector<double> ms;
    for (int i = 0; i < 2; ++i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i], carried[i + 1], 2, 77 + i);
        d->minded[0] = true;
        for (int t = 0; t < 240 * 8 && d->fights(); ++t) {
            const auto a = std::chrono::steady_clock::now();
            d->step();
            ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
            d->events.clear();
        }
    }
    std::sort(ms.begin(), ms.end());
    keeps("a_tick", ms[ms.size() / 2], 0, 0.08, 0.02, "ms, half of them; there are four to a picture");
    double took[2] = {9, 9};
    for (int k = 0; k < 2; ++k) {
        auto d = std::make_unique<Duel>();
        d->start(Sword::Sabre, Sword::Sabre, 1, 5);
        d->minded[0] = d->minded[1] = false;
        d->order[1].guard = Guard::Low;
        const double way = 2 * pi * 2.3 / 12, far = k ? 1.6 : stroke_from(Sword::Sabre, way).far - 0.1;
        for (int t = 0; t < 80; ++t) { d->man[1].p.root = {0, 0, -far}; d->man[0].p.root = {0, 0, 0}; d->step(); }
        d->events.clear();
        Order& o = d->order[0];
        o.act = k ? Act::Thrust : Act::Cut; o.cut = k ? Cut::Thrust : cut_of(way); o.way = k ? -1 : way; o.press = 1; o.marked = true;
        o.mark = d->man[1].h.b(Thorax).x;
        for (int t = 0; t < 400 && took[k] == 9; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Hit) took[k] = t / 240.0; d->events.clear(); }
    }
    std::printf("(a cut lands after %.3f s, a thrust after %.3f)\n", took[0], took[1]);
    keeps("cut_lands", took[0], 0.69, 0.77, 0.02, "s from the button to the hit; the speed of the game is not to be touched");
    keeps("thrust_lands", took[1], 0.24, 0.29, 0.02, "s from the button to the hit");
}

// ---- Right parries begun 0.18 s before the blow: how many stop it. ----
void parries() {
    constexpr int n = 9 * 13 * 4;
    std::vector<int> ok(n);
    side_by_side(n, [&](int i) {
        const int A = i % 3, B = i / 3 % 3, k = i / 9 % 13, near_ = i / 117;
        const double way = 2 * pi * (k + 0.3) / 12;
        const bool cut = k < 12;
        const double far = (cut ? stroke_from(carried[A], way).far : 1.70) - 0.06 - 0.10 * near_;
        auto d = std::make_unique<Duel>();
        d->start(carried[A], carried[B], 1, 5);
        d->minded[0] = d->minded[1] = false;
        d->order[1].guard = Guard::Middle;
        for (int t = 0; t < 80; ++t) { d->man[1].p.root = {0, 0, -far}; d->man[0].p.root = {0, 0, 0}; d->step(); }
        d->events.clear();
        Order& o = d->order[0];
        o.act = cut ? Act::Cut : Act::Thrust; o.cut = cut ? cut_of(way) : Cut::Thrust; o.way = cut ? way : -1; o.press = 1; o.marked = true;
        o.mark = d->man[1].h.b(Thorax).x + (cut ? V3{dsin(way), dcos(way), 0} * 0.35 : V3{});
        for (int t = 0, r = -1; t < 500 && r < 0; ++t) {
            const Combatant& X = d->man[0];
            if (d->order[1].press == 0 && X.through() >= 0 && X.should() - X.t <= 0.18) { Order& q = d->order[1]; q.act = Act::Parry; q.cut = o.cut; q.way = o.way; q.hold = true; q.press = 1; }
            d->step();
            for (const auto& e : d->events) { if (e.kind == Event::Hit) r = 0; if (e.kind == Event::Parried || e.kind == Event::Perfect) r = 1; }
            d->events.clear();
            ok[i] = r == 1;
            if (r == 0) tell("parry too late: sword %d against %d, way %d of 12, %d cm nearer\n", A, B, k, near_ * 10);
        }
    });
    int all = 0;
    for (int x : ok) all += x;
    keeps("parry_in_time", 100.0 * all / n, 90, 100, 2, "% of right parries begun 0.18 s before");
}

// ---- Down on the floor: hands that stay where they are, and no jolts on the way up. ----
void on_the_floor() {
    constexpr int n = 24;
    std::vector<double> slide(n), jolt(n), deep(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(Sword::Epee, carried[i % 3], 1, 5);
        d->minded[0] = d->minded[1] = false;
        for (int t = 0; t < 60; ++t) d->step();
        Combatant& B = d->man[1];
        const int limb = i % 5, much = 1 + i / 5 % 3;      // (Every fifth man is sound.)
        if (limb) {
            if (limb > 2) { B.leg_hurt[limb - 3] = much; B.lame = limb - 3; }
            B.hurt[static_cast<int>(limb == 1 ? Where::SwordArm : limb == 2 ? Where::LeftArm : Where::Legs)] = much;
        }
        B.fells(d->w, V3{1.6 * dsin(i * 0.7), 0.5, -2.4 + dcos(i * 0.7)});
        V3 x0[seg_count], v0[seg_count];
        int seen = 0, turning = 0;
        double yaw = 0, turned = 0;
        for (int t = 0; t < 240 * 9 && B.rise > 0; ++t) {
            Order& o = d->order[1];
            // (On hands and knees he is turned half about, and then let up.)
            const bool turns = B.rise >= 3.05 && B.rise < 3.9 && turning < 700 && turned < 1.57;
            o.turn = turns ? (i % 2 ? 1 : -1) : 0;
            o.crouch = turns;
            bool stood[2];
            for (int s = 0; s < 2; ++s) stood[s] = B.p.fours.on && !B.p.fours.prop[s].air && B.limbs().s[s] > 0.5;
            yaw = B.p.yaw;
            d->step();
            if (turns) { ++turning; turned += absd(wrap_angle(B.p.yaw - yaw)); }
            if (B.lies()) { seen = 0; continue; }
            for (int s = 0; s < seg_count; ++s) {
                if ((s >= FingersR && s <= ThumbtipR) || (s >= FingersL && s <= ThumbtipL)) continue;
                const V3 x = B.h.b(s).x, v = (x - x0[s]) * 240;
                if (seen > 2) jolt[i] = max2(jolt[i], len(v - v0[s]));
                if (turns && seen > 0 && (s == HandR || s == HandL) && stood[s == HandL] && !B.p.fours.prop[s == HandL].air) slide[i] += len(flat(x - x0[s]));
                v0[s] = v; x0[s] = x;
                for (const auto& c : B.h.b(s).shapes) deep[i] = max2(deep[i], c.r - min2(B.h.b(s).point(c.a).y, B.h.b(s).point(c.b).y));
            }
            ++seen;
        }
    });
    double all = 0;
    for (double x : slide) all += x / n;
    better("hands_slide", 100 * all, 2, 4, "cm both together, in a quarter turn on all fours");
    better("rising_jolt", *std::max_element(jolt.begin(), jolt.end()), 3, 4, "m/s in a tick, any part, at the worst");
    better("in_the_floor", 100 * *std::max_element(deep.begin(), deep.end()), 1, 2, "cm at the deepest, getting up");
}

// ---- Nothing favours one of them, and nothing is left to chance. ----
void fair(int seed) {
    constexpr int n = 24;
    std::vector<int> alike(n);
    side_by_side(n, [&](int k) {
        std::vector<long> all[2];
        for (int c = 0; c < 2; ++c) {
            auto d = std::make_unique<Duel>();
            const Sword a = carried[k % 3], b = carried[k / 3 % 3];
            d->start(c ? b : a, c ? a : b, 1, seed * 100 + k, Terms::Death, Against::Player);
            for (int i = 0; i < 2; ++i) { const int who = c ? 1 - i : i; d->minded[i] = true; d->mind[i].level = who ? 1 + k % 2 : 1; d->mind[i].rng = Rng(k * 2 + 11 + who + seed * 977); }
            for (int t = 0; t < 240 * 25 && d->over < 0; ++t) {
                d->step();
                const size_t from = all[c].size();
                for (const auto& e : d->events) all[c].push_back(e.tick * 1000 + e.kind * 10 + (c && e.who >= 0 ? 1 - e.who : e.who));
                std::sort(all[c].begin() + static_cast<long>(from), all[c].end());
                d->events.clear();
            }
        }
        alike[k] = all[0] == all[1];
        if (!alike[k]) tell("not the same from the other end: duel %d\n", k);
    });
    int same = 0;
    for (int x : alike) same += x;
    keeps("fair_from_both_ends", 100.0 * same / n, 65, 100, 5, "% of duels the same with their places changed");
    uint64_t h[2];
    side_by_side(2, [&](int i) { auto d = std::make_unique<Duel>(); d->start(Sword::Sabre, Sword::Rapier, 2, 77); d->minded[0] = true; for (int t = 0; t < 240 * 15; ++t) d->step(); h[i] = d->w.hash(); });
    keeps("the_same_each_time", h[0] == h[1] ? 1 : 0, 1, 1, 0.1, "the same duel twice, bit for bit");
}
}  // namespace

int main(int argc, char** argv) {
    int seed = 1;
    const char *out = nullptr, *against = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--where")) where = true;
        else if (!std::strcmp(argv[i], "--mover")) mover_from_now = true;
        else if (i + 1 < argc && !std::strcmp(argv[i], "--seed")) seed = std::atoi(argv[++i]);
        else if (i + 1 < argc && !std::strcmp(argv[i], "--out")) out = argv[++i];
        else if (i + 1 < argc && !std::strcmp(argv[i], "--against")) against = argv[++i];
    }
    drawn(Sword::Sabre);
    if (mover_from_now) std::printf("(With the new movement.)\n");
    speed();
    duels(seed);
    thrusts();
    parries();
    on_the_floor();
    fair(seed);
    std::map<std::string, double> was;
    if (against)
        if (FILE* f = std::fopen(against, "r")) {
            char name[64];
            double x;
            while (std::fscanf(f, "%63s %lf%*[^\n]", name, &x) == 2) was[name] = x;
            std::fclose(f);
        }
    double sum = 0;
    std::printf("%-22s %9s %9s %9s %8s\n", "", "now", against ? "was" : "", "aim", "badness");
    for (const Row& r : table) {
        sum += r.bad();
        char aim[32], before[32] = "";
        if (r.keep) std::snprintf(aim, sizeof aim, "%g..%g", r.low, r.high); else std::snprintf(aim, sizeof aim, "%g", r.aim);
        if (was.count(r.name)) std::snprintf(before, sizeof before, "%.3f", was[r.name]);
        std::printf("%-22s %9.3f %9s %9s %8.2f  %s\n", r.name.c_str(), r.now, before, aim, r.bad(), r.what);
    }
    std::printf("%-22s %9.2f", "SCORE", sum);
    if (was.count("SCORE")) std::printf(" %9.2f", was["SCORE"]);
    std::printf("      (0 is perfect; seed %d)\n", seed);
    if (out)
        if (FILE* f = std::fopen(out, "w")) {
            for (const Row& r : table) {
                std::fprintf(f, "%s %.4f %.3f", r.name.c_str(), r.now, r.bad());
                if (r.keep) std::fprintf(f, " %g %g %g", r.low, r.high, r.unit);      // (Its band, for land.sh, that judges it on several seeds together.)
                std::fprintf(f, "\n");
            }
            std::fprintf(f, "SCORE %.3f 0\n", sum);
            std::fclose(f);
        }
}
