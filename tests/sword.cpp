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
            if (!both_on(f) || on_himself(w, f)) o.good = false;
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
                check::todo(x.good && x.off < 8 && x.place < 0.06, "holds a two-handed sword hanging with both hands", "point within %.0f degrees", x.off);
                continue;
            }
            off = max2(off, x.off); still = max2(still, x.still); place = max2(place, x.place); good = good && x.good; }
        std::string what = std::string("holds its guards with the ") + sword_def(static_cast<Sword>(k)).name + ", every hand on it, clear of himself";
        check::that(good && off < 8 && still < 0.25 && place < 0.06, what.c_str(), "point within %.0f degrees, hand within %.3f m", off, place);
    }
    // From guard to guard, every one to every other. A hand that cannot
    // follow may open on the way, but not the leading one, and both are on
    // the handle again soon after.
    constexpr int ways = guard_count * guard_count;
    std::vector<int> lost(sword_count * ways), slow(sword_count * ways), fell(sword_count * ways);
    std::vector<double> miss(sword_count * ways);
    side_by_side(sword_count * ways, [&](int i) {
        int k = i / ways, a = i % ways / guard_count, b = i % guard_count;
        if (a == b) return;
        Sword s = static_cast<Sword>(k);
        SwordPose from = guard_pose(static_cast<Guard>(a), s), to = guard_pose(static_cast<Guard>(b), s);
        Stroke move{from, between(from, to, 0.5), to, s == Sword::Great ? 1.6 : 0.7};
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, from);
        for (int t = 0; t < 720; ++t) {
            f.want = move.at((t - 24) / 240.0);
            f.think(w); w.step(); f.after(w);
            if (f.h.holds(0) < 0) lost[i] = 1;
        }
        slow[i] = !both_on(f);
        fell[i] = f.fell;
        miss[i] = lost[i] ? 0 : degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), to.point);
    });
    for (int k = 0; k < sword_count; ++k) {
        // The hanging guard apart: two hands cannot follow a sword straight
        // into or out of it; that wants a path of its own.
        int l = 0, sl = 0, fe = 0, hl = 0;
        double worst = 0;
        bool two = sword_def(static_cast<Sword>(k)).off != 0;
        for (int i = k * ways; i < (k + 1) * ways; ++i) {
            bool hanging = i % ways / guard_count == static_cast<int>(Guard::Hanging) || i % guard_count == static_cast<int>(Guard::Hanging);
            if (two && hanging) { hl += lost[i] || slow[i]; fe += fell[i]; continue; }
            l += lost[i]; sl += slow[i]; fe += fell[i]; worst = max2(worst, miss[i]);
        }
        std::string what = std::string("goes from any guard to any other with the ") + sword_def(static_cast<Sword>(k)).name;
        check::that(l == 0 && fe == 0 && sl == 0 && worst < 25, what.c_str(), "within %.0f degrees", worst);
        check::todo(worst < 10, "and comes to it exactly, the handle not left askew in his fists", "within %.0f degrees", worst);
        if (two) check::todo(hl == 0, "and into and out of the hanging guard with both hands", "%.0f of 10 ways a hand comes off", hl);
    }
}

static void cuts() {
    struct R { double speed = 0, edge = 0, off = 9, himself = 0; int slips = 0; bool kept = false, up = false; } r[sword_count][cut_count];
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
            // Held on to for seconds afterwards, and never into himself.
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
            bool ok = o.kept && o.up && o.slips == 0 && o.himself < 1.5 && o.speed > (thrust ? 2.5 : 9) && o.edge < 25;
            // Too much sword for these: no path found yet brings it round well.
            Cut cut = static_cast<Cut>(c);
            bool gap = k == static_cast<int>(Sword::Great) &&
                       (cut == Cut::RightLevel || cut == Cut::LeftLevel || cut == Cut::LeftDown || cut == Cut::Down || cut == Cut::Thrust);
            (gap ? check::todo : [](bool g, const char* w, const char* f, double a, double b) { check::that(g, w, f, a, b); })(ok, what.c_str(), thrust ? "%.1f m/s, %.0f degrees off its line" : "%.1f m/s, the edge %.0f degrees off its path", o.speed, o.edge);
            if (!ok) std::printf("      (slips afterwards %d, meets himself at %.1f m/s, kept %d, up %d)\n", o.slips, o.himself, o.kept, o.up);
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
    Stroke s = cut_stroke(cut, static_cast<Sword>(sword));
    a.enter(w, 0, {aside, 0, 0}, 0, sword, s.from);
    b.enter(w, 1, {0, 0, -apart}, pi, defence ? 0 : -1, guard_pose(defence == 3 ? Guard::Left : Guard::Middle));
    Meeting m;
    for (int t = 0; t < 360; ++t) {
        double u = (t - 60) / 240.0;
        a.want = s.at(max2(u, 0));
        a.m.effort(a.in, u >= 0 && u < s.time + 0.1);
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
            if (u > min2(m.body_at, s.time + 0.1) + 0.05) continue;
            if (b.armed && o == b.m.weapon) { m.steel += e.impulse; m.steel_at = min2(m.steel_at, u); }
            else if (w.bodies[o].owner == 1) { m.body += e.impulse; m.body_at = min2(m.body_at, u); }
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
        // (A thrust from where he stands has less reach.)
        double far = apart[k] - (cut == Cut::Thrust ? 0.12 : 0);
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
    check::todo(points * 3 >= tries * 2, "and so are thrusts", "%.0f of %.0f", points, tries);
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
    parries();
    disarms();
    let_go();
    second_round();
    same_twice();
    return check::done();
}
