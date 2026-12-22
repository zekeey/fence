// Walking: at any speed and bearing, turning, reversing and stopping, with
// empty hands and with each sword. Every claim is a rate over many varied
// trials, none of them among those the gait was tuned on.
// Draws docs/visual/walking.png.
#include <atomic>
#include <functional>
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

struct Walker {
    World w;
    Human h;
    Controller c;
    Intent in;
    Swordsman m;
    SwordPose guard;
    int sword;  // -1: empty hands.
    bool fell = false;
    explicit Walker(int s) : sword(s) {
        h = Human::spawn(w, make_body_plan(), {}, 0, 0);
        h.pose(standing_guard(), {}, 0);
        c.reset(h);
        if (sword >= 0) {
            m.kind = static_cast<Sword>(sword);
            guard = guard_pose(Guard::Middle, m.kind);
            m.weapon = give_sword(w, h, m.kind);
            m.ready(w, h, c, guard, {}, 0, in);
        }
    }
    void tick() {
        if (sword >= 0) m.aim(w, h, c, guard, in);
        c.update(h, in, w.params.dt);
        w.step();
        h.update_muscles(w.params.dt);
        if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
    }
    bool stands() const { return !fell && c.mode == Mode::Stand; }
};

static V3 toward(double bearing) { return {dsin(bearing), 0, -dcos(bearing)}; }

struct Pace {
    bool well = false;
    double got = 0, stop = 0, chest = 0;  // Speed kept over asked; time to stand; how far the chest was turned off front.
};

static Pace pace(int sword, double speed, double bearing, int hold) {
    Walker r(sword);
    V3 d = toward(bearing), from{};
    Pace p;
    int t = 0;
    const int start = 240, steady = start + 720, end = steady + hold;
    for (; t < end && !r.fell; ++t) {
        r.in.move = t > start ? d * speed : V3{};
        if (t == steady) from = flat(r.c.com);
        r.tick();
        if (t > steady) p.chest += absd(wrap_angle(heading(r.h.b(Thorax).q))) / hold;
    }
    p.got = dot(flat(r.c.com) - from, d) / (hold / 240.0) / speed;
    r.in.move = {};
    int still = 0;
    for (t = 0; t < 960 && !r.fell; ++t) {
        r.tick();
        still = r.c.mode == Mode::Stand && len(r.c.com_vel) < 0.1 ? still + 1 : 0;
        if (still == 24 && p.stop == 0) p.stop = t / 240.0;
    }
    p.well = r.stands();
    return p;
}

static void at_every_speed() {
    struct Band { const char* what; double lo, hi, wide; double least, near, stop; };
    // (Nobody sidles or backs at more than about 0.8 m/s.)
    const Band bands[] = {
        {"walks any way at 0.3 to 0.7 m/s, and stops", 0.3, 0.7, pi, 0.95, 0.15, 2},
        {"walks forward or aslant at 0.8 to 1.1 m/s, and stops", 0.8, 1.1, 0.8, 0.95, 0.2, 2.2},
        {"walks forward or aslant at 1.1 to 1.25 m/s, and stops", 1.1, 1.25, 0.8, 0.9, 0.25, 2.5},
    };
    constexpr int n = 60;
    for (const Band& b : bands) {
        std::vector<Pace> out(n);
        side_by_side(n, [&](int i) {
            Rng rng(31000 + i);
            double v = rng.range(b.lo, b.hi), a = rng.range(-b.wide, b.wide);
            out[i] = pace(i % 5 - 1, v, a, 480 + static_cast<int>(rng.range(0, 100)));
        });
        int well = 0, kept = 0;
        double stop = 0, chest = 0;
        for (auto& p : out) {
            well += p.well;
            kept += p.well && absd(p.got - 1) < b.near;
            if (p.well) { stop += p.stop; chest += p.chest; }
        }
        check::that(well >= n * b.least, b.what, "%.0f of %.0f", well, n);
        check::that(kept >= 0.8 * n, "  at the speed asked for, nearly", "%.0f within %.0f %%", kept, b.near * 100);
        check::that(stop / max2(well, 1) < b.stop && chest / max2(well, 1) < 12 * deg, "  standing soon after he is told to, his chest kept to the front",
                    "%.1f s, %.0f degrees off", stop / max2(well, 1), chest / max2(well, 1) / deg);
    }
}

static void round_about() {
    constexpr int n = 40;
    std::vector<int> ok(n), rev(n), arc(n);
    std::vector<double> took(n);
    side_by_side(n * 3, [&](int j) {
        int i = j / 3;
        Rng rng(32000 + j);
        Walker r(i % 5 - 1);
        if (j % 3 == 0) {
            // About-face, on the spot.
            double to = rng.range(2.4, pi) * (i % 2 ? 1 : -1);
            for (int t = 0; t < 240 * 7 && !r.fell; ++t) {
                r.in.face = t > 240 ? to : 0;
                r.tick();
                bool there = absd(wrap_angle(heading(r.h.b(Pelvis).q) - to)) < 15 * deg && r.c.mode == Mode::Stand && len(r.c.com_vel) < 0.15;
                if (there && took[i] == 0) took[i] = (t - 240) / 240.0;
            }
            ok[i] = r.stands() && took[i] > 0;
        } else if (j % 3 == 1) {
            // Going one way, then straight back.
            V3 d = toward(rng.range(-pi, pi)) * rng.range(0.5, 0.75);
            int turn = 700 + static_cast<int>(rng.range(0, 240));
            for (int t = 0; t < turn + 1300 && !r.fell; ++t) {
                r.in.move = t < 240 || t > turn + 720 ? V3{} : (t < turn ? d : -d);
                r.tick();
            }
            rev[i] = r.stands();
        } else {
            // Round a bend, always going where he faces.
            double v = rng.range(0.4, 0.9), w = rng.range(-0.8, 0.8);
            for (int t = 0; t < 240 * 9 && !r.fell; ++t) {
                double s = (min2(t, 1560) - 240) / 240.0;
                r.in.face = t > 240 ? wrap_angle(w * s) : 0;
                r.in.move = t > 240 && t < 1560 ? toward(-heading(r.h.b(Thorax).q)) * v : V3{};
                r.tick();
            }
            arc[i] = r.stands();
        }
    });
    int a = 0, b = 0, c = 0;
    double mean = 0;
    for (int i = 0; i < n; ++i) { a += ok[i]; b += rev[i]; c += arc[i]; mean += ok[i] ? took[i] : 0; }
    check::that(a >= n * 0.9 && mean / max2(a, 1) < 3.2, "turns right about on the spot", "%.0f of 40, in %.1f s", a, mean / max2(a, 1));
    check::that(b >= n * 0.9, "goes one way and straight back", "%.0f of 40", b);
    check::that(c >= n * 0.9, "walks round a bend", "%.0f of 40", c);
}

// What the steps are like: the foot stays where it is put, and he does not
// bob or sink.
static void the_step_itself() {
    Walker r(-1);
    sketch::Sheet sheet(14, 1, 150, 210, 90);
    double slid = 0, lowest = 9, highest = 0;
    int steps = 0, was = 0, p = 0;
    V3 set{};
    for (int t = 0; t < 240 * 8 && !r.fell; ++t) {
        r.in.move = t > 240 && t < 1680 ? V3{0, 0, -1.15} : V3{};
        r.tick();
        if (t < 1100 || t > 1660) continue;
        int st = 1 - r.c.swing;
        if (r.c.swing < 0) continue;
        V3 ball = flat(r.h.joint_world(toes(st)));
        if (r.c.steps != was) { was = r.c.steps; ++steps; set = {}; }
        if (r.c.phase_t > 0.05 && len2(set) == 0) set = ball;
        if (len2(set) > 0) slid = max2(slid, len(ball - set));
        lowest = min2(lowest, r.h.b(Pelvis).x.y);
        highest = max2(highest, r.h.b(Pelvis).x.y);
        if (t >= 1200 && t % 14 == 0 && p < 14) sheet.panel(p++, r.w, flat(r.c.com));
    }
    sketch::write_png(sheet.im, "docs/visual/walking.png");
    check::that(!r.fell && slid < 0.03, "the ball of the foot stays where it was set down", "%.3f m at most over %.0f steps", slid, steps);
    check::that(highest - lowest < 0.07 && lowest > 0.85, "and he goes along level and upright", "pelvis %.2f to %.2f m", lowest, highest);
}

static void the_same_twice() {
    uint64_t h[2];
    for (auto& d : h) {
        Walker r(0);
        for (int t = 0; t < 240 * 5; ++t) { r.in.move = t > 200 && t < 900 ? toward(0.5) : V3{}; r.in.face = t > 700 ? 2 : 0; r.tick(); }
        d = r.w.hash();
    }
    check::that(h[0] == h[1], "the same walk comes out the same, bit for bit");
}

int main() {
    at_every_speed();
    round_about();
    the_step_itself();
    the_same_twice();
    return check::done();
}
