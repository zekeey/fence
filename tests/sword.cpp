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

static void guards() {
    struct R { double off = 0, still = 0; bool good = false; } r[sword_count][guard_count];
    side_by_side(sword_count * guard_count, [&](int i) {
        int k = i / guard_count, g = i % guard_count;
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, guard_pose(static_cast<Guard>(g)));
        for (int t = 0; t < 240 * 4; ++t) { f.think(w); w.step(); f.after(w); }
        const Body& W = w.bodies[f.m.weapon];
        r[k][g].off = degrees_between(rotate(W.q, axis_y), f.want.point);
        r[k][g].still = len(W.w);
        r[k][g].good = !f.fell && f.c.steps == 0 && f.h.holds(0) >= 0;
    });
    for (int k = 0; k < sword_count; ++k) {
        double off = 0, still = 0;
        bool good = true;
        for (auto& x : r[k]) { off = max2(off, x.off); still = max2(still, x.still); good = good && x.good; }
        std::string what = std::string("holds six guards with the ") + sword_def(static_cast<Sword>(k)).name + ", steady on his feet";
        check::that(good && off < 8 && still < 0.2, what.c_str(), "the point within %.0f degrees, turning %.2f rad/s", off, still);
    }
}

static void cuts() {
    struct R { double speed = 0, edge = 0, off = 9; bool kept = false, up = false; } r[sword_count][cut_count];
    sketch::Sheet sheet(12, cut_count, 150, 200, 70);
    side_by_side(sword_count * cut_count, [&](int i) {
        int k = i / cut_count, ci = i % cut_count;
        const SwordDef& d = sword_def(static_cast<Sword>(k));
        Stroke s = cut_stroke(static_cast<Cut>(ci), d.off != 0);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, s.from);
        R& o = r[k][ci];
        double best = 0;
        for (int t = 0; t < 240 * 3; ++t) {
            double u = (t - 60) / 240.0;
            f.want = s.at(max2(u, 0));
            f.m.effort(f.in, u >= 0 && u < s.time + 0.1);
            f.think(w); w.step(); f.after(w);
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
        o.kept = f.h.holds(0) >= 0;
        o.up = !f.fell;
    });
    sketch::write_png(sheet.im, "docs/visual/cuts.png");
    for (int k = 0; k < sword_count; ++k)
        for (int c = 0; c < cut_count; ++c) {
            const R& o = r[k][c];
            bool thrust = static_cast<Cut>(c) == Cut::Thrust;
            std::string what = std::string(sword_def(static_cast<Sword>(k)).name) + ": " + cut_name(static_cast<Cut>(c));
            bool ok = o.kept && o.up && o.speed > (thrust ? 2.5 : 9) && o.edge < 25;
            check::that(ok, what.c_str(), thrust ? "%.1f m/s, %.0f degrees off its line" : "%.1f m/s, the edge %.0f degrees off its path", o.speed, o.edge);
        }
}

struct Meeting {
    double steel = 0, body = 0;    // Impulses, N s, of the attacker's blade, up to a moment after the first touch.
    double steel_at = 9, body_at = 9;
    bool attacker_holds = false, defender_holds = false, fell = false;
};
static Meeting meet(int sword, Cut cut, int guard, double grip, double apart, double aside = 0, sketch::Sheet* sheet = nullptr, int row = 0) {
    World w;
    Fighter a, b;
    Stroke s = cut_stroke(cut, sword_def(static_cast<Sword>(sword)).off != 0);
    a.enter(w, 0, {aside, 0, 0}, 0, sword, s.from);
    b.enter(w, 1, {0, 0, -apart}, pi, guard < 0 ? -1 : 0, guard_pose(static_cast<Guard>(max2(guard, 0))));
    Meeting m;
    for (int t = 0; t < 360; ++t) {
        double u = (t - 60) / 240.0;
        a.want = s.at(max2(u, 0));
        a.m.effort(a.in, u >= 0 && u < s.time + 0.1);
        b.in.grip = grip;
        a.think(w); b.think(w);
        w.step();
        a.after(w); b.after(w);
        for (const auto& e : w.touches) {
            if (e.a != a.m.weapon && e.b != a.m.weapon) continue;
            int o = e.a == a.m.weapon ? e.b : e.a;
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

static void parries() {
    // Every cut against an open man, and against each guard held still. A
    // guard stops a cut if the blades meet first and little reaches the body.
    constexpr int cuts = 6;
    Meeting open[cuts], shut[cuts][guard_count];
    side_by_side(cuts * (guard_count + 1), [&](int i) {
        int c = i / (guard_count + 1), g = i % (guard_count + 1) - 1;
        (g < 0 ? open[c] : shut[c][g]) = meet(0, static_cast<Cut>(c), g, 0.8, 1.3);
    });
    int land = 0, stopped = 0, show_c = 0, show_g = 0;
    double best = 9;
    for (int c = 0; c < cuts; ++c) {
        land += open[c].body > 3;
        bool can = false;
        std::printf("      %-28s open man %5.1f N s;", cut_name(static_cast<Cut>(c)), open[c].body);
        for (int g = 0; g < guard_count; ++g) {
            const Meeting& m = shut[c][g];
            double left = m.body / max2(open[c].body, 1e-6);
            bool stops = open[c].body > 3 && m.steel_at < m.body_at && left < 0.35;
            can = can || stops;
            std::printf("  %s %.1f%s", guard_name(static_cast<Guard>(g)), m.body, stops ? "*" : "");
            if (stops && left < best) { best = left; show_c = c; show_g = g; }
        }
        std::printf("\n");
        stopped += can;
    }
    sketch::Sheet sheet(12, 2, 190, 200, 70);
    meet(0, static_cast<Cut>(show_c), -1, 0.8, 1.3, 0, &sheet, 0);
    meet(0, static_cast<Cut>(show_c), show_g, 0.8, 1.3, 0, &sheet, 1);
    sketch::write_png(sheet.im, "docs/visual/parry.png");
    check::that(land >= 5, "cuts at an open man land", "%.0f of %.0f", land, cuts);
    check::that(stopped >= 3, "and most are stopped by a blade held in the right place (*)", "%.0f of %.0f", stopped, cuts);
}

static void disarms() {
    // The same cuts beaten into a sword held loosely, and firmly.
    std::atomic<int> loose{0}, firm{0}, n{0};
    side_by_side(24, [&](int i) {
        Rng rng(40 + i);
        Cut c = static_cast<Cut>(i % 3);
        double aside = rng.range(-0.15, 0.15), apart = rng.range(1.25, 1.5);
        Guard g = i % 2 ? Guard::Middle : Guard::Left;
        Meeting x = meet(0, c, static_cast<int>(g), 0.12, apart, aside), y = meet(0, c, static_cast<int>(g), 0.95, apart, aside);
        ++n;
        loose += !x.defender_holds;
        firm += !y.defender_holds;
    });
    check::that(loose >= 6, "a hard beat knocks a sword from a loose hand", "%.0f of %.0f times", loose, n);
    check::that(firm * 3 <= loose, "far less often from a firm one", "%.0f of %.0f times", firm, n);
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

static void same_twice() {
    uint64_t h[2];
    for (auto& x : h) {
        World w;
        Fighter a, b;
        Stroke s = cut_stroke(Cut::RightDown, true);
        a.enter(w, 0, {}, 0, 0, s.from);
        b.enter(w, 1, {0, 0, -1.3}, pi, 3, guard_pose(Guard::Left));
        for (int t = 0; t < 300; ++t) { a.want = s.at(t / 240.0); a.think(w); b.think(w); w.step(); a.after(w); b.after(w); }
        x = w.hash();
    }
    check::that(h[0] == h[1], "the same fight comes out the same");
}

int main() {
    guards();
    cuts();
    parries();
    disarms();
    let_go();
    same_twice();
    return check::done();
}
