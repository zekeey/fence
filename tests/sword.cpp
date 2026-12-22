// A fighter with a sword: guards held, cuts and thrusts made, a cut parried
// by blades meeting, a sword knocked out of a loose hand. Everything goes
// through the muscles and the grip.
#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "check.hpp"
#include "sketch.hpp"
#include "weapon.hpp"

using namespace misura;

static void side_by_side(int n, const std::function<void(int)>& f) {
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    unsigned m = std::max(2u, std::thread::hardware_concurrency() / 2);
    for (unsigned t = 0; t < m; ++t) pool.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (auto& t : pool) t.join();
}

struct Fighter {
    Human h;
    Controller c;
    Intent in;
    Swordsman m;
    SwordPose want;
    bool armed = false, fell = false;
    void enter(World& w, int id, V3 at, double yaw, int sword, const SwordPose& p) {
        h = Human::spawn(w, make_body_plan(), at, yaw, id);
        in.face = yaw;
        want = p;
        armed = sword >= 0;
        if (armed) {
            m.kind = static_cast<Sword>(sword);
            m.weapon = give_sword(w, h, m.kind);
            m.ready(w, h, c, p, at, yaw, in);
        } else {
            h.pose(standing_guard(), at, yaw);
            c.reset(h);
        }
    }
    void think(World& w) {
        if (armed) m.aim(w, h, c, want, in);
        c.update(h, in, w.params.dt);
    }
    void after(World& w) {
        h.update_muscles(w.params.dt);
        if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
    }
};

static double degrees_between(const V3& a, const V3& b) {
    return dacos(clamp(dot(normalize(a), normalize(b)), -1, 1)) / deg;
}

// In one hand at least: the other may be taking a better hold.
static bool in_hand(const Fighter& f) { return f.h.holds(0) == f.m.weapon || f.h.holds(1) == f.m.weapon; }
static bool both_on(const Fighter& f) {
    return f.h.holds(0) >= 0 && (sword_def(f.m.kind).off == 0 || f.h.holds(1) >= 0);
}
// The sword leaning on his own trunk.
static bool on_himself(const World& w, const Fighter& f) {
    for (const auto& e : w.touches) {
        int o = e.a == f.m.weapon ? e.b : (e.b == f.m.weapon ? e.a : -1);
        if (o >= f.h.first_body && o <= f.h.first_body + Head) return true;
    }
    return false;
}

static void guards() {
    struct R { double off = 0, still = 0, place = 0; bool good = true; } r[sword_count][guard_count];
    side_by_side(sword_count * guard_count, [&](int i) {
        int k = i / guard_count, g = i % guard_count;
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, guard_pose(static_cast<Guard>(g), static_cast<Sword>(k)));
        R& o = r[k][g];
        for (int t = 0; t < 240 * 4; ++t) {
            f.think(w); w.step(); f.after(w);
            // (Hanging, the second hand may need a moment to close, as he is put there.)
            if ((!both_on(f) && (g != static_cast<int>(Guard::Hanging) || t > 24)) || on_himself(w, f)) o.good = false;
            if (t < 480) continue;
            const Body &W = w.bodies[f.m.weapon], &T = f.h.b(Thorax);
            o.off = max2(o.off, degrees_between(rotate(W.q, axis_y), f.want.point));
            o.still = max2(o.still, len(W.w));
            o.place = max2(o.place, len(f.h.b(HandR).point({-0.03, -0.028, 0}) - T.x - f.want.at));
        }
        o.good = o.good && !f.fell && f.c.steps == 0;
    });
    for (int k = 0; k < sword_count; ++k) {
        double off = 0, still = 0, place = 0;
        bool good = true;
        for (int g = 0; g < guard_count; ++g) {
            const R& x = r[k][g];
            if (sword_def(static_cast<Sword>(k)).off != 0 && g == static_cast<int>(Guard::Hanging)) {
                check::that(x.good && x.off < 8 && x.still < 0.25, "holds a two-handed sword hanging with both hands", "point within %.0f degrees", x.off);
                check::todo(x.place < 0.06, "and as high as he means to", "%.2f m off", x.place);
                continue;
            }
            off = max2(off, x.off); still = max2(still, x.still); place = max2(place, x.place); good = good && x.good; }
        std::string what = std::string("holds its guards with the ") + sword_def(static_cast<Sword>(k)).name + ", every hand on it, clear of himself";
        check::that(good && off < 8 && still < 0.25 && place < 0.06, what.c_str(), "point within %.0f degrees, hand within %.3f m", off, place);
    }
    // From guard to guard, every one to every other. A hand that cannot
    // follow may open on the way, but never both at once, and both are on the
    // handle again soon after, the blade clear of himself.
    constexpr int ways = guard_count * guard_count;
    constexpr int moments = 4;  // Each begun at four different moments.
    std::vector<std::atomic<int>> lost(sword_count * ways), slow(sword_count * ways), fell(sword_count * ways), leant(sword_count * ways);
    std::vector<double> miss(sword_count * ways * moments);
    side_by_side(sword_count * ways * moments, [&](int all) {
        const int i = all / moments, wait = 24 + 97 * (all % moments);
        int k = i / ways, a = i % ways / guard_count, b = i % guard_count;
        if (a == b) return;
        Sword s = static_cast<Sword>(k);
        SwordPose from = guard_pose(static_cast<Guard>(a), s), to = guard_pose(static_cast<Guard>(b), s);
        Stroke move = guard_change(static_cast<Guard>(a), static_cast<Guard>(b), s);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, from);
        bool off = false;
        int leaning = 0;
        for (int t = 0; t < 816 + wait; ++t) {
            f.want = move.at((t - wait) / 240.0);
            f.think(w); w.step(); f.after(w);
            off = off || !in_hand(f);
            if (t >= 576 + wait) leaning += on_himself(w, f);
        }
        lost[i] += off;
        slow[i] += !both_on(f);
        leant[i] += leaning > 60;
        fell[i] += f.fell;
        miss[all] = off ? 0 : degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), to.point);
    });
    for (int k = 0; k < sword_count; ++k) {
        // The hanging guard apart: two hands cannot follow a sword straight
        // into or out of it; that wants a path of its own.
        int l = 0, sl = 0, fe = 0, hl = 0;
        double worst = 0;
        bool two = sword_def(static_cast<Sword>(k)).off != 0;
        for (int i = k * ways; i < (k + 1) * ways; ++i) {
            bool hanging = i % ways / guard_count == static_cast<int>(Guard::Hanging) || i % guard_count == static_cast<int>(Guard::Hanging);
            if (two && hanging) { hl += max2(max2(lost[i], slow[i]), leant[i]); fe += fell[i]; continue; }
            l += lost[i]; sl += slow[i] + leant[i]; fe += fell[i];
            for (int q = 0; q < moments; ++q) worst = max2(worst, miss[i * moments + q]);
        }
        std::string what = std::string("goes from any guard to any other with the ") + sword_def(static_cast<Sword>(k)).name;
        check::that(l == 0 && fe == 0 && sl <= 1 && worst < 25, what.c_str(), "within %.0f degrees", worst);
        check::todo(worst < 10, "and comes to it exactly, the handle not left askew in his fists", "within %.0f degrees", worst);
        if (two) check::that(hl <= 1, "and into and out of the hanging guard with both hands", "%.0f of 40 times a hand comes off for good, or the blade rests on him", hl);
    }
}

static void cuts() {
    struct R { double speed = 0, edge = 0, off = 9, himself = 0; int slips = 0; bool kept = false, up = false, gone = false; } r[sword_count][cut_count];
    sketch::Sheet sheet(12, cut_count, 150, 200, 70);
    side_by_side(sword_count * cut_count, [&](int i) {
        int k = i / cut_count, ci = i % cut_count;
        const SwordDef& d = sword_def(static_cast<Sword>(k));
        Stroke s = cut_stroke(static_cast<Cut>(ci), static_cast<Sword>(k));
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, s.from);
        R& o = r[k][ci];
        double best = 0;
        bool was = true;
        for (int t = 0; t < 240 * 8; ++t) {
            double u = (t - 60) / 240.0;
            f.want = s.at(max2(u, 0));
            f.m.effort(f.in, u >= 0 && u < s.time + 0.1);
            f.think(w); w.step(); f.after(w);
            // Held on to for seconds afterwards, and never into himself. (A hand may
            // open and take a better hold, once or twice, the other holding on.)
            o.gone = o.gone || (f.h.holds(0) != f.m.weapon && f.h.holds(1) != f.m.weapon);
            if (u > s.time + 0.5) { bool now = both_on(f); o.slips += was && !now; was = now; }
            for (const auto& e : w.touches) {
                int b = e.a == f.m.weapon ? e.b : e.a;
                if (w.bodies[b].owner == 0) o.himself = max2(o.himself, absd(dot(e.speed, e.n)));
            }
            if (u > 0 && u < s.time + 0.1) {
                const Body& W = w.bodies[f.m.weapon];
                V3 y = rotate(W.q, axis_y), p = W.point(V3{0, d.blade * 0.85, 0} - d.com), v = W.velocity_at(p);
                bool thrust = static_cast<Cut>(ci) == Cut::Thrust;
                double along = dot(v, y);
                double sp = thrust ? along : len(v - y * along);
                // In front of him, where a man would be.
                double off = max2(absd(p.x) - 0.25, max2(0, absd(p.y - 1.2) - 0.35));
                if (p.z < -0.7 && off <= 0 && sp > best) {
                    best = o.speed = sp;
                    o.edge = thrust ? degrees_between(v, y) : degrees_between(v - y * along, rotate(W.q, -axis_z));
                    o.off = off;
                }
            }
            if (k == 0 && t >= 60 && (t - 60) % 12 == 0 && (t - 60) / 12 < 12) sheet.panel(ci * 12 + (t - 60) / 12, w, flat(f.c.com));
        }
        o.kept = both_on(f);
        o.up = !f.fell;
    });
    sketch::write_png(sheet.im, "docs/visual/cuts.png");
    for (int k = 0; k < sword_count; ++k)
        for (int c = 0; c < cut_count; ++c) {
            const R& o = r[k][c];
            bool thrust = static_cast<Cut>(c) == Cut::Thrust;
            std::string what = std::string(sword_def(static_cast<Sword>(k)).name) + ": " + cut_name(static_cast<Cut>(c));
            bool ok = o.kept && o.up && !o.gone && o.slips <= 2 && o.himself < 1.5 && o.speed > (thrust ? 2.5 : 9) && o.edge < 25;
            check::that(ok, what.c_str(), thrust ? "%.1f m/s, %.0f degrees off its line" : "%.1f m/s, the edge %.0f degrees off its path", o.speed, o.edge);
            if (!ok) std::printf("      (slips afterwards %d, meets himself at %.1f m/s, kept %d, up %d)\n", o.slips, o.himself, o.kept, o.up);
        }
}

// The same strokes at any moment: begun sooner or later, from a guard or
// ready drawn back, facing a little off, now and then while walking.
static void cuts_at_any_moment() {
    constexpr int n = 40;
    struct R { bool good = false, fell = false, gone = false, hit = false; double speed = 0; };
    std::vector<R> r(sword_count * cut_count * n);
    side_by_side(sword_count * cut_count * n, [&](int j) {
        const int k = j / n / cut_count, ci = j / n % cut_count;
        Rng rng(8800 + 13 * j);
        const Sword s = static_cast<Sword>(k);
        const SwordDef& d = sword_def(s);
        const Stroke st = cut_stroke(static_cast<Cut>(ci), s);
        const bool thrust = static_cast<Cut>(ci) == Cut::Thrust, guarded = rng.range(0, 1) < 0.3, walks = rng.range(0, 1) < 0.25;
        const SwordPose first = guarded ? guard_pose(static_cast<Guard>(static_cast<int>(rng.range(0, 4.99))), s) : st.from;
        const int at = static_cast<int>(rng.range(24, 240)) + (guarded ? 260 : 0);
        const double face = rng.range(-0.2, 0.2), bearing = rng.range(-pi, pi);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, first);
        f.in.face = face;
        if (walks) f.in.move = V3{dsin(bearing), 0, -dcos(bearing)} * 0.5;
        R& o = r[j];
        double himself = 0;
        for (int t = 0; t < at + 720 && !f.fell && !o.gone; ++t) {
            double u = (t - at) / 240.0;
            f.want = u < 0 ? between(first, st.from, smoothstep(u + 1.05)) : st.at(u);
            f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
            f.think(w); w.step(); f.after(w);
            o.gone = !in_hand(f);
            for (const auto& e : w.touches) {
                int b = e.a == f.m.weapon ? e.b : e.a;
                if (u > 0 && w.bodies[b].owner == 0) himself = max2(himself, absd(dot(e.speed, e.n)));
            }
            if (u <= 0 || u > st.time + 0.1) continue;
            // As the man in front of him, whom he faces, would meet it.
            const Body& W = w.bodies[f.m.weapon];
            const Q back = yaw_q(-face);
            V3 y = rotate(back, rotate(W.q, axis_y)), p = W.point(V3{0, d.blade * 0.85, 0} - d.com);
            V3 v = rotate(back, W.velocity_at(p) - (walks ? flat(f.h.b(Pelvis).v) : V3{}));
            p = rotate(back, p - (walks ? flat(f.h.b(Pelvis).x) : V3{}));
            double along = dot(v, y), sp = thrust ? along : len(v - y * along);
            double edge = thrust ? degrees_between(v, y) : degrees_between(v - y * along, rotate(back, rotate(W.q, -axis_z)));
            if (p.z < -0.7 && absd(p.x) < 0.3 && absd(p.y - 1.2) < 0.4 && edge < 30) o.speed = max2(o.speed, sp);
        }
        o.fell = f.fell;
        o.hit = himself >= 2;
        o.good = !o.fell && !o.gone && !o.hit && o.speed > (thrust ? 2 : 8);
    });
    for (int k = 0; k < sword_count; ++k) {
        int good = 0, fell = 0, gone = 0, hit = 0, least = n, worst = 0;
        for (int c = 0; c < cut_count; ++c) {
            int g = 0;
            for (int i = 0; i < n; ++i) { const R& o = r[(k * cut_count + c) * n + i]; g += o.good; fell += o.fell; gone += o.gone; hit += o.hit; }
            good += g;
            if (g < least) { least = g; worst = c; }
        }
        std::string what = std::string("and at any moment, with the ") + sword_def(static_cast<Sword>(k)).name;
        check::that(good >= 0.75 * n * cut_count && least >= n / 2, what.c_str(), "%.0f strokes in %.0f good", good, n * cut_count);
        std::printf("      (he fell %d times, lost it %d, struck himself %d; worst the %s, %d of %d)\n", fell, gone, hit, cut_name(static_cast<Cut>(worst)), least, n);
    }
}

// A stroke right after a turn, while a long sword may still be drawn in for
// it; and down on one knee and up again in every guard.
static void after_turning_and_kneeling() {
    constexpr int n = 72;
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        const Sword s = static_cast<Sword>(k);
        const SwordDef& d = sword_def(s);
        std::vector<double> speed(2 * n);
        std::vector<int> bad(2 * n), down(guard_count * 8);
        side_by_side(2 * n, [&](int j) {
            Rng rng(8300 + j);
            const Stroke st = cut_stroke(static_cast<Cut>(j % 6), s);
            const SwordPose mid = guard_pose(Guard::Middle, s);
            const double to = j < n ? 0 : (j % 2 ? 1 : -1) * rng.range(0.6, 1.4);
            // He is told to turn, a second and a half later he strikes.
            const int turn = 240 + static_cast<int>(rng.range(0, 60)), at = turn + 360;
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, mid);
            for (int t = 0; t < at + 480 && !bad[j]; ++t) {
                double u = (t - at) / 240.0;
                f.in.face = t > turn ? to : 0;
                f.want = u < 0 ? between(mid, st.from, smoothstep(u + 1.05)) : st.at(u);
                f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
                f.think(w); w.step(); f.after(w);
                bad[j] = f.fell || !in_hand(f);
                const Body& W = w.bodies[f.m.weapon];
                V3 y = rotate(W.q, axis_y), p = W.point(V3{0, d.blade * 0.85, 0} - d.com), v = W.velocity_at(p);
                if (u > 0 && u < st.time + 0.1 && rotate(yaw_q(-to), p).z < -0.7) speed[j] = max2(speed[j], len(v - y * dot(v, y)));
            }
        });
        double still = 0, turned = 0;
        int lost = 0;
        for (int i = 0; i < n; ++i) { still += speed[i] / n; turned += speed[n + i] / n; lost += bad[n + i]; }
        std::string name = sword_def(s).name;
        check::that(turned > 0.5 * still && lost * 5 <= n, ("cuts soon after a turn with the " + name).c_str(), "%.1f m/s on average, against %.1f without one", turned, still);
        std::printf("      (sword or feet lost in %d of %d)\n", lost, n);
        side_by_side(guard_count * 8, [&](int j) {
            Rng rng(8500 + j);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, guard_pose(static_cast<Guard>(j / 8), s));
            int a = 240 + static_cast<int>(rng.range(0, 60)), b = a + static_cast<int>(rng.range(400, 1300));
            for (int t = 0; t < b + 1300 && !down[j]; ++t) {
                f.in.kneel = t > a && t < b;
                f.think(w); w.step(); f.after(w);
                down[j] = f.fell || !in_hand(f);
            }
        });
        int fell = 0;
        for (int x : down) fell += x;
        check::that(fell <= 1, ("kneels and rises in every guard with the " + name).c_str(), "%.0f of %.0f times fell or lost it", fell, guard_count * 8);
    }
}

struct Meeting {
    double steel = 0, body = 0;    // Impulses, N s, of the attacker's blade, up to a moment after the first touch.
    double steel_at = 9, body_at = 9;
    bool attacker_holds = false, defender_holds = false, fell = false;
};
// The defender: 0 unarmed, 1 parrying from the middle guard, 2 holding the
// middle guard, 3 the left one; always with a longsword.
static Meeting meet(int sword, Cut cut, int defence, double grip, double apart, double aside = 0, sketch::Sheet* sheet = nullptr, int row = 0) {
    World w;
    Fighter a, b;
    // A thrust is made with a lunge, from out of reach.
    const bool lunge = cut == Cut::Thrust;
    Stroke s = lunge ? lunge_thrust(static_cast<Sword>(sword)) : cut_stroke(cut, static_cast<Sword>(sword));
    int from = lunge ? 9999 : 60;
    a.enter(w, 0, {aside, 0, 0}, 0, sword, s.from);
    b.enter(w, 1, {0, 0, -apart}, pi, defence ? 0 : -1, guard_pose(defence == 3 ? Guard::Left : Guard::Middle));
    Meeting m;
    for (int t = 0; t < 420; ++t) {
        if (lunge) {
            a.in.lunge = t > 30 && t < 330 ? 0.5 : 0;
            if (from > 999 && a.c.lunging && a.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(static_cast<Sword>(sword)) * 240);
        }
        double u = (t - from) / 240.0;
        a.want = s.at(max2(u, 0));
        a.m.effort(a.in, u >= 0 && u < (lunge ? 1.1 : s.time + 0.1));
        b.in.grip = grip;
        if (defence == 1) {
            b.want = parry_stroke(cut, guard_pose(Guard::Middle)).at(max2(u, 0));
            b.m.effort(b.in, u >= 0 && u < 0.5);
        }
        a.think(w); b.think(w);
        w.step();
        a.after(w); b.after(w);
        for (const auto& e : w.touches) {
            if (e.a != a.m.weapon && e.b != a.m.weapon) continue;
            int o = e.a == a.m.weapon ? e.b : e.a;
            // Only the blow: what comes after its first moment is leaning.
            if (u > min2(m.body_at, (lunge ? 1.0 : s.time + 0.1)) + 0.05) continue;
            if (b.armed && o == b.m.weapon) { m.steel += e.impulse; m.steel_at = min2(m.steel_at, u); }
            else if (w.bodies[o].owner == 1) {
                // Of a thrust only the point is a hit; a blade turned aside may lie along him.
                if (cut == Cut::Thrust && ((e.a == a.m.weapon ? e.ta : e.tb) < 0.9 || (e.a == a.m.weapon ? e.sa : e.sb) != 0)) continue;
                m.body += e.impulse;
                m.body_at = min2(m.body_at, u);
            }
        }
        if (sheet && t >= 60 && (t - 60) % 12 == 0 && (t - 60) / 12 < sheet->cols)
            sheet->panel(row * sheet->cols + (t - 60) / 12, w, {0, 0, -apart / 2});
    }
    m.attacker_holds = a.h.holds(0) >= 0;
    m.defender_holds = b.armed && b.h.holds(0) >= 0;
    m.fell = a.fell || b.fell;
    return m;
}

// Every cut and the thrust, against an open man and against one who moves
// his blade from the middle guard into its way as it starts, at distances
// and offsets the parries were not searched on. Stopped means the blades
// meet first, he keeps his sword and his feet, and little reaches him.
static void parries() {
    constexpr int tries = 24;
    static Meeting open[cut_count][tries], shut[cut_count][tries], still[cut_count][tries];
    double apart[tries], aside[tries];
    Rng rng(4242);
    for (int k = 0; k < tries; ++k) { apart[k] = rng.range(1.22, 1.38); aside[k] = rng.range(-0.08, 0.1); }
    side_by_side(cut_count * tries * 3, [&](int i) {
        int c = i / (tries * 3), k = i / 3 % tries, d = i % 3;
        Cut cut = static_cast<Cut>(c);
        // (The lunge carries a thrust from out of reach.)
        double far = apart[k] + (cut == Cut::Thrust ? 0.42 : 0);
        (d == 0 ? open : d == 1 ? shut : still)[c][k] = meet(0, cut, d, 0.6, far, aside[k]);
    });
    int good = 0, land = 0, all = 0, idle = 0, better = 0, points = 0;
    for (int c = 0; c < cut_count; ++c) {
        double mean = 0, left = 0;
        int stops = 0, stood = 0;
        for (auto& m : open[c]) { mean += m.body / tries; land += m.body > 0.5; }
        auto stopped = [&](const Meeting& m) {
            return m.steel_at < m.body_at && m.defender_holds && !m.fell && m.body < 0.25 * max2(mean, 2);
        };
        for (auto& m : shut[c]) { left += m.body / tries; stops += stopped(m); }
        for (auto& m : still[c]) stood += stopped(m);
        std::printf("      %-28s open %5.1f N s on the body; parried %5.1f, stopped %d of %d (holding the middle guard, %d)\n",
                    cut_name(static_cast<Cut>(c)), mean, left, stops, tries, stood);
        if (static_cast<Cut>(c) == Cut::Thrust) { points = stops; continue; }
        good += stops;
        idle += stood;
        better += stops > stood;
        all += tries;
    }
    sketch::Sheet sheet(12, 2, 190, 200, 70);
    meet(0, Cut::Down, 0, 0.6, 1.3, 0, &sheet, 0);
    meet(0, Cut::Down, 1, 0.6, 1.3, 0, &sheet, 1);
    sketch::write_png(sheet.im, "docs/visual/parry.png");
    check::that(land * 10 >= (all + tries) * 8, "strokes at an open man land", "%.0f of %.0f", land, all + tries);
    check::that(good * 3 >= all * 2, "and two cuts in three are stopped by a blade brought into their way", "%.0f of %.0f", good, all);
    check::that(better >= cut_count - 2, "far more than by only standing on guard", "for %.0f of %.0f strokes", better, cut_count - 1);
    check::that(points * 2 >= tries, "and half the thrusts", "%.0f of %.0f", points, tries);
    std::printf("      (standing on guard stops %d of %d)\n", idle, all);
}

static void disarms() {
    // The same strokes beaten into a sword held loosely, and firmly. Only
    // those that really struck the steel are counted.
    std::atomic<int> loose{0}, firm{0}, n{0};
    side_by_side(48, [&](int i) {
        Rng rng(40 + i);
        Cut c = static_cast<Cut>(i % 3);
        double aside = rng.range(-0.15, 0.15), apart = rng.range(1.25, 1.5);
        int d = i % 2 ? 2 : 3;
        Meeting x = meet(0, c, d, 0.12, apart, aside), y = meet(0, c, d, 0.95, apart, aside);
        if (x.steel < 3 || y.steel < 3) return;
        ++n;
        loose += !x.defender_holds;
        firm += !y.defender_holds;
    });
    check::that(n >= 12 && loose * 4 >= n, "a hard beat knocks a sword from a loose hand", "%.0f of %.0f times", loose, n);
    check::that(loose > 3 && firm * 3 <= loose, "far less often from a firm one", "%.0f of %.0f times", firm, n);
}

// His sword on the floor somewhere about him, any way round, either side up:
// he goes to it, kneels, takes it and stands again with it.
static void picking_up() {
    constexpr int n = 32;
    std::vector<double> done(n, -1), took(n, -1);
    side_by_side(n, [&](int i) {
        Rng rng(4700 + i);
        World w;
        Fighter f;
        Sword s = static_cast<Sword>(i % 4);
        f.enter(w, 0, {}, 0, i % 4, guard_pose(Guard::Middle, s));
        for (auto& g : w.grips) { g.on = false; g.free_for = 9; }
        double a = rng.range(-pi, pi), far = rng.range(0.6, 1.6), way = rng.range(-pi, pi);
        Body& W = w.bodies[f.m.weapon];
        W.q = yaw_q(way) * (i / 4 % 2 ? from_axes({0, -1, 0}, {0, 0, -1}, {1, 0, 0}) : from_axes({0, 1, 0}, {0, 0, -1}, {-1, 0, 0}));
        W.x = {dsin(a) * far, 0.08, -dcos(a) * far};
        W.v = W.w = {};
        w.forget_contacts(f.m.weapon, 1);
        for (int t = 0; t < 240 * 40 && done[i] < 0; ++t) {
            bool busy = t < 120 || f.m.fetch(w, f.h, f.c, f.want, f.in);
            if (t < 120) f.m.aim(w, f.h, f.c, f.want, f.in);
            f.c.update(f.h, f.in, w.params.dt);
            w.step();
            f.after(w);
            if (took[i] < 0 && t > 120 && f.h.holds(0) == f.m.weapon) took[i] = t / 240.0;
            if (!busy && f.h.holds(0) == f.m.weapon) done[i] = t / 240.0;
        }
    });
    int up = 0, by[4] = {}, least = 99;
    double mean = 0;
    for (int i = 0; i < n; ++i)
        if (done[i] > 0) { ++up; ++by[i % 4]; mean += done[i]; }
    for (int b : by) least = min2(least, b);
    std::printf("      up with it, of 8 each: longsword %d, rapier %d, scimitar %d, greatsword %d\n", by[0], by[1], by[2], by[3]);
    check::that(least >= 4, "whichever sword it is", "%.0f of 8 at worst", least);
    check::that(up >= n * 2 / 3, "takes his sword up from the floor and stands again with it", "%.0f of 32, in %.0f s on average", up, up ? mean / up : 0);
}

// Knocked down, he gets up, fetches his sword, and is ready again.
static void down_and_ready_again() {
    constexpr int n = 24;
    std::vector<int> ready(n);
    sketch::Sheet sheet(24, 1, 120, 190, 70);
    side_by_side(n, [&](int i) {
        Rng rng(5200 + i);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, i % 4, guard_pose(Guard::Middle, static_cast<Sword>(i % 4)));
        double a = rng.range(-pi, pi), F = rng.range(1100, 2000);
        V3 push = V3{dsin(a), 0, -dcos(a)} * F;
        for (int t = 0; t < 240 * 60 && !ready[i]; ++t) {
            w.bodies[f.h.first_body + Thorax].force = t >= 120 && t < 144 ? push : V3{};
            bool has = f.h.holds(0) == f.m.weapon;
            if (t > 400 && (f.m.fetching || (!has && f.c.mode == Mode::Stand))) {
                if (!f.m.fetch(w, f.h, f.c, f.want, f.in) && f.h.holds(0) == f.m.weapon) ready[i] = t;
            } else {
                f.m.aim(w, f.h, f.c, f.want, f.in);
                if (t > 400 && has && f.c.mode == Mode::Stand && !f.m.fetching) ready[i] = t;
            }
            f.c.update(f.h, f.in, w.params.dt);
            w.step();
            f.after(w);
            if (i == 1 && t % 280 == 0 && t / 280 < 24) sheet.panel(t / 280, w, flat(f.c.com), heading(f.h.b(Pelvis).q));
        }
    });
    sketch::write_png(sheet.im, "docs/visual/fetching-the-sword.png");
    int ok = 0;
    for (int x : ready) ok += x > 0;
    check::that(ok * 3 >= n * 2, "thrown down, he rises, fetches his sword and is ready again within a minute", "%.0f of %.0f", ok, n);
}

static void lunges() {
    double reach[2][sword_count];
    std::vector<int> fell(sword_count), armed(sword_count);
    sketch::Sheet sheet(14, 1, 190, 210, 70);
    side_by_side(sword_count * 2, [&](int i) {
        int k = i / 2, out = i % 2;
        World w;
        Fighter f;
        Sword s = static_cast<Sword>(k);
        Stroke st = lunge_thrust(s);
        f.enter(w, 0, {}, 0, k, st.from);
        const SwordDef& d = sword_def(s);
        int from = out ? -1 : 240, p = 0;
        double far = 0;
        for (int t = 0; t < 240 * 6; ++t) {
            f.in.lunge = out && t > 240 && t < 510 ? 0.5 : 0;
            if (out && from < 0 && f.c.lunging && f.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(s) * 240);
            double u = from < 0 ? 0 : (t - from) / 240.0;
            f.want = st.at(max2(u, 0));
            f.m.effort(f.in, u > 0 && u < 1.1);
            f.think(w); w.step(); f.after(w);
            // How far the point gets at the height of a man's trunk, pointing at him.
            const Body& W = w.bodies[f.m.weapon];
            V3 pt = W.point(V3{0, d.blade, 0} - d.com);
            if (u > 0 && u < 1.2 && absd(pt.y - 1.2) < 0.3 && absd(pt.x) < 0.25 && rotate(W.q, axis_y).z < -0.93) far = max2(far, -pt.z);
            if (k == 1 && out && t >= 240 && t % 20 == 0 && p < 14) sheet.panel(p++, w, {0, 0, -0.4});
        }
        reach[out][k] = far;
        if (out) { fell[k] = f.fell; armed[k] = in_hand(f); }
    });
    sketch::write_png(sheet.im, "docs/visual/lunge.png");
    int down = 0, held = 0;
    double gain = 9;
    for (int k = 0; k < sword_count; ++k) { down += fell[k]; held += armed[k]; gain = min2(gain, reach[1][k] - reach[0][k]); }
    check::that(down == 0 && held == sword_count, "lunges with a thrust, sword in hand", "%.0f of 4 still held it, %.0f fell", held, down);
    check::that(gain > 0.1, "and his point goes farther than the same thrust standing", "%.2f m at least; %.2f m with the rapier", gain, reach[1][1]);
    // Held for half a second or for ten, he comes back to stand.
    constexpr int m = 120;
    std::vector<int> stands(m), lost(m);
    side_by_side(m, [&](int i) {
        Rng rng(6100 + i);
        World w;
        Fighter f;
        Sword s = static_cast<Sword>(i % 4);
        Stroke st = lunge_thrust(s);
        f.enter(w, 0, {}, 0, i % 4, st.from);
        int at = 200 + static_cast<int>(rng.range(0, 60)), till = at + static_cast<int>(rng.range(0, 1) < 0.5 ? rng.range(150, 330) : rng.range(330, 2400)), from = -1;
        for (int t = 0; t < till + 960; ++t) {
            f.in.lunge = t > at && t < till ? 0.5 : 0;
            if (from < 0 && f.c.lunging && f.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(s) * 240);
            double u = from < 0 ? 0 : (t - from) / 240.0;
            f.want = st.at(max2(u, 0));
            f.m.effort(f.in, u > 0 && u < 1.1);
            f.think(w); w.step(); f.after(w);
        }
        lost[i] = !in_hand(f);
        stands[i] = !f.fell && f.c.mode == Mode::Stand && in_hand(f);
    });
    int back_up[2] = {}, dropped[2] = {};  // With the greatsword, and with the others.
    for (int i = 0; i < m; ++i) { int g = i % 4 == static_cast<int>(Sword::Great) ? 0 : 1; back_up[g] += stands[i]; dropped[g] += lost[i]; }
    check::that(back_up[1] * 10 >= m * 3 / 4 * 9, "and recovers from it to stand, sword in hand", "%.0f of %.0f, longsword, rapier and scimitar", back_up[1], m * 3 / 4);
    check::that(back_up[0] * 10 >= m / 4 * 9, "and with the greatsword", "%.0f of %.0f", back_up[0], m / 4);
    std::printf("      (sword dropped by the end: %d times with the greatsword, %d with the others)\n", dropped[0], dropped[1]);
    // With other orders before, during and after.
    constexpr int n = 64;
    std::vector<int> bad(n);
    side_by_side(n, [&](int i) {
        Rng rng(80 + i);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, i % 4, guard_pose(static_cast<Guard>(i / 4 % 4), static_cast<Sword>(i % 4)));
        int at = 200 + static_cast<int>(rng.range(0, 60)), what = i / 16;
        for (int t = 0; t < 240 * 7; ++t) {
            f.in.lunge = t > at && t < at + 260 ? 0.5 : 0;
            if (what == 1) f.in.crouch = t > 30 ? 0.7 : 0;
            if (what == 2) f.in.move = t > at + 130 && t < at + 600 ? V3{0, 0, 0.5} : V3{};
            if (what == 3) f.in.face = t > 60 ? 1.5 : 0;
            f.think(w); w.step(); f.after(w);
        }
        bad[i] = f.fell;
    });
    int falls = 0;
    for (int b : bad) falls += b;
    check::that(falls * 10 <= n, "crouched, turning or drawing back as well, he mostly keeps his feet", "fell %.0f of %.0f", falls, n);
}

static void seizing() {
    constexpr int n = 64;
    std::vector<int> got(n), fell(n);
    std::vector<double> drawn(n);
    sketch::Sheet sheet(14, 1, 170, 210, 80);
    side_by_side(n, [&](int i) {
        Rng rng(6100 + i);
        World w;
        Fighter a, b;
        double apart = rng.range(1.15, 1.45), aside = rng.range(-0.15, 0.15);
        a.enter(w, 0, {aside, 0, 0}, 0, 1, guard_pose(Guard::Middle, Sword::Rapier));
        b.enter(w, 1, {0, 0, -apart}, pi, 0, guard_pose(Guard::Middle, Sword::Long));
        V3 at{};
        for (int t = 0; t < 240 * 3; ++t) {
            a.m.aim(w, a.h, a.c, a.want, a.in);
            b.m.aim(w, b.h, b.c, b.want, b.in);
            bool has = t > 120 && t < 480 && a.m.seize(w, a.h, b.m.weapon, Sword::Long, V3{-1, 0, 0.3}, a.in);
            if (t == 480) a.m.let_blade_go(w, a.h);
            a.c.update(a.h, a.in, w.params.dt);
            b.c.update(b.h, b.in, w.params.dt);
            w.step();
            a.after(w); b.after(w);
            V3 pt = w.bodies[b.m.weapon].point({0, 0.8, 0});
            if (has && !got[i]) { got[i] = 1; at = pt; }
            if (has) drawn[i] = max2(drawn[i], at.x - pt.x);
            if (i == 1 && t >= 100 && (t - 100) % 40 == 0 && (t - 100) / 40 < 14) sheet.panel((t - 100) / 40, w, {0, 0, -apart / 2});
        }
        fell[i] = a.fell;
    });
    sketch::write_png(sheet.im, "docs/visual/seizing-a-blade.png");
    int caught = 0, down = 0;
    double most = 0;
    for (int i = 0; i < n; ++i) { caught += got[i]; down += fell[i]; most = max2(most, drawn[i]); }
    check::that(caught * 2 >= n, "seizes the other man's blade with his free hand", "%.0f of %.0f", caught, n);
    check::that(most > 0.3, "and can draw it aside", "by up to %.2f m", most);
    check::that(down * 4 <= n, "mostly keeping his feet in the struggle", "%.0f of %.0f fell", down, n);
}

static void let_go() {
    World w;
    Fighter f;
    f.enter(w, 0, {}, 0, 0, guard_pose(Guard::Middle));
    for (int t = 0; t < 240; ++t) { f.think(w); w.step(); f.after(w); }
    bool had = f.h.holds(0) >= 0 && f.h.holds(1) >= 0;
    f.h.limb_strength[forearm(0)] = f.h.limb_strength[forearm(1)] = 0;
    for (int t = 0; t < 480; ++t) { f.think(w); w.step(); f.after(w); }
    check::that(had && f.h.holds(0) < 0 && f.h.holds(1) < 0 && w.bodies[f.m.weapon].x.y < 0.3,
                "with the forearms spent the sword falls from both hands", "it lies %.2f m up", w.bodies[f.m.weapon].x.y);
    check::that(!f.fell, "and he stays on his feet without it");
}

// Made ready in the middle of fetching, or with a hand on the other man's
// blade: he stands in guard, and the other's sword stays where it was.
static void interrupted() {
    World w;
    Fighter a, b;
    a.enter(w, 0, {}, 0, 1, guard_pose(Guard::Middle, Sword::Rapier));
    b.enter(w, 1, {0, 0, -1.2}, pi, 0, guard_pose(Guard::Middle, Sword::Long));
    bool has = false;
    for (int t = 0; t < 600 && !has; ++t) {
        a.m.aim(w, a.h, a.c, a.want, a.in);
        b.m.aim(w, b.h, b.c, b.want, b.in);
        if (t > 120) has = a.m.seize(w, a.h, b.m.weapon, Sword::Long, V3{-1, 0, 0}, a.in);
        a.c.update(a.h, a.in, w.params.dt);
        b.c.update(b.h, b.in, w.params.dt);
        w.step();
        a.after(w); b.after(w);
    }
    V3 was = w.bodies[b.m.weapon].x;
    a.m.ready(w, a.h, a.c, a.want, {0, 0, 3}, 0, a.in);
    check::that(has && len(w.bodies[b.m.weapon].x - was) < 1e-9 && b.h.holds(0) == b.m.weapon, "made ready while he has hold of a blade, he leaves the other's sword be");
    // (The other man goes on standing where he is.)
    auto both = [&] { b.think(w); w.step(); a.after(w); b.after(w); };
    for (auto& g : w.grips) if (g.weapon == a.m.weapon) { g.on = false; g.free_for = 9; }
    Body& W = w.bodies[a.m.weapon];
    W.x = {0.4, 0.05, 2.4};
    W.q = from_axes({0, 1, 0}, {0, 0, -1}, {-1, 0, 0});
    W.v = W.w = {};
    for (int t = 0; t < 240 * 20 && a.m.fetching != 3; ++t) {
        a.m.fetch(w, a.h, a.c, a.want, a.in);
        a.c.update(a.h, a.in, w.params.dt);
        both();
    }
    bool bent = a.m.fetching == 3;
    for (int t = 0; t < 200; ++t) { a.m.fetch(w, a.h, a.c, a.want, a.in); a.c.update(a.h, a.in, w.params.dt); both(); }
    a.m.ready(w, a.h, a.c, a.want, {0, 0, 3}, 0, a.in);
    a.fell = false;
    for (int t = 0; t < 480; ++t) { a.think(w); both(); }
    std::printf("      (bent %d, fell %d, %s, pelvis %.2f, holds %d)\n", bent, a.fell, mode_name(a.c.mode), a.h.b(Pelvis).x.y, a.h.holds(0));
    check::that(bent && !a.fell && a.c.mode == Mode::Stand && a.h.b(Pelvis).x.y > 0.88 && a.h.holds(0) == a.m.weapon, "made ready while bent to the floor, he stands in guard");
}

// The next bout starts as clean as the first.
static void second_round() {
    int same = 0;
    for (int k = 0; k < sword_count; ++k) {
        World w;
        Fighter f;
        Stroke s = cut_stroke(Cut::RightDown, static_cast<Sword>(k));
        f.enter(w, 0, {}, 0, k, s.from);
        uint64_t h[2];
        for (auto& x : h) {
            for (int t = 0; t < 360; ++t) {
                f.want = s.at((t - 60) / 240.0);
                f.m.effort(f.in, t >= 60 && t < 180);
                f.think(w); w.step(); f.after(w);
            }
            x = w.hash();
            w.tick = 0;
            f.m.ready(w, f.h, f.c, s.from, {}, 0, f.in);
        }
        same += h[0] == h[1];
    }
    check::that(same == sword_count, "a second round goes exactly as the first", "%.0f of 4 swords", same);
}

static void same_twice() {
    uint64_t h[2];
    int met = 0;
    for (auto& x : h) {
        World w;
        Fighter a, b;
        Stroke s = cut_stroke(Cut::RightDown, Sword::Long);
        a.enter(w, 0, {}, 0, 0, s.from);
        b.enter(w, 1, {0, 0, -1.1}, pi, 3, guard_pose(Guard::Left));
        for (int t = 0; t < 300; ++t) { a.want = s.at(t / 240.0); a.think(w); b.think(w); w.step(); a.after(w); b.after(w); met += !w.touches.empty(); }
        x = w.hash();
    }
    check::that(h[0] == h[1] && met > 0, "the same fight comes out the same");
}

int main() {
    guards();
    cuts();
    cuts_at_any_moment();
    after_turning_and_kneeling();
    parries();
    disarms();
    let_go();
    lunges();
    seizing();
    picking_up();
    down_and_ready_again();
    interrupted();
    second_round();
    same_twice();
    return check::done();
}
