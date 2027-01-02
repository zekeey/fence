// Walking: at any speed and bearing, turning, reversing and stopping, with
// empty hands and with each sword. Nearly every claim is a rate over many
// varied trials, on seeds the gait was not tuned on.
// Draws build/visual/walking.png.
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
    // Still with the sword he was given, if any.
    bool armed() const { return sword < 0 || h.holds(0) == m.weapon || h.holds(1) == m.weapon; }
    bool stands() const { return !fell && c.mode == Mode::Stand && armed(); }
};

static V3 toward(double bearing) { return {dsin(bearing), 0, -dcos(bearing)}; }

struct Pace {
    bool well = false;
    double got = 0, late = 0;            // Speed kept over asked: once up to speed, and in the last 4 s.
    double stop = 0, ran_on = 0;         // Told to stop: time to stand, and how far he went on, m.
    double chest = 0;                    // How far the chest was turned off front.
    double slid = 0, twisted = 0;        // The worst of any foot while it bore him.
};

static Pace pace(int sword, double speed, double bearing, double seconds) {
    Walker r(sword);
    V3 d = toward(bearing), from{}, near_end{}, set{};
    Pace p;
    const int start = 240, end = start + static_cast<int>(seconds * 240), last = end - 960;
    // Up to speed once what he asks of himself no longer grows.
    int steady = -1, steps = -1;
    double was = 0, yaw0 = 0;
    bool down = false;
    for (int t = 0; t < end && !r.fell; ++t) {
        r.in.move = t > start ? d * speed : V3{};
        r.tick();
        double v = len(r.c.walk_v);
        if (steady < 0 && t > start + 240 && v <= was + 1e-9) { steady = t; from = flat(r.c.com); }
        was = v;
        if (t == last) near_end = flat(r.c.com);
        if (steady > 0) p.chest += absd(wrap_angle(heading(r.h.b(Thorax).q)));
        // The foot he stands on, from when it first bears him.
        if (r.c.mode == Mode::Step && t > start + 240) {
            int st = 1 - r.c.swing;
            if (r.c.steps != steps) { steps = r.c.steps; down = false; }
            V3 ball = flat(r.h.joint_world(toes(st)));
            double y = r.c.foot_yaw(r.h, st);
            if (!down && r.h.foot_load(st) > 100) { down = true; set = ball; yaw0 = y; }
            if (down && r.h.foot_load(st) > 100) {
                p.slid = max2(p.slid, len(ball - set));
                p.twisted = max2(p.twisted, absd(wrap_angle(y - yaw0)));
            }
        }
    }
    if (steady > 0) {
        p.got = dot(flat(r.c.com) - from, d) / ((end - steady) / 240.0) / speed;
        p.chest /= end - steady;
    }
    p.late = dot(flat(r.c.com) - near_end, d) / 4 / speed;
    V3 told = flat(r.c.com);
    r.in.move = {};
    int still = 0;
    for (int t = 0; t < 960 && !r.fell; ++t) {
        r.tick();
        still = r.c.mode == Mode::Stand && len(r.c.com_vel) < 0.1 ? still + 1 : 0;
        if (still == 24 && p.stop == 0) { p.stop = t / 240.0; p.ran_on = dot(flat(r.c.com) - told, d); }
    }
    p.well = r.stands() && steady > 0;
    return p;
}

static void at_every_speed() {
    // Bearings from the middle one, either side by as much as the spread.
    struct Band { const char* what; double lo, hi, middle, spread, seconds, least, kept, stop, twist; };
    const Band bands[] = {
        {"walks forward or aslant at 0.3 to 0.8 m/s", 0.3, 0.8, 0, 0.8, 8, 0.95, 0.9, 2, 20},
        {"backward at 0.3 to 0.75 m/s", 0.3, 0.75, pi, 0.7, 8, 0.95, 0.88, 2, 30},
        {"sideways at 0.3 to 0.7 m/s", 0.3, 0.7, pi / 2, 0.5, 8, 0.95, 0.9, 2, 30},
        {"forward or aslant at 0.8 to 1.1 m/s, for 20 s", 0.8, 1.1, 0, 0.8, 20, 0.95, 0.85, 2.2, 20},
        {"forward or aslant at 1.1 to 1.25 m/s, for 20 s, slowing as he tires", 1.1, 1.25, 0, 0.8, 20, 0.9, 0.7, 2.5, 25},
    };
    constexpr int n = 40;
    for (const Band& b : bands) {
        std::vector<Pace> out(n);
        side_by_side(n, [&](int i) {
            Rng rng(31000 + i + static_cast<int>(1000 * (b.lo + b.middle)));
            double v = rng.range(b.lo, b.hi), a = b.middle + rng.range(-b.spread, b.spread);
            if (i % 2) a = -a;
            out[i] = pace(i % 5 - 1, v, a, b.seconds);
        });
        int well = 0;
        Pace m;  // Means, and the worst speed.
        double worst = 9, slid = 0, twist = 0;
        for (auto& p : out) {
            if (!p.well) continue;
            ++well;
            m.got += p.got; m.late += p.late; m.stop += p.stop; m.ran_on += p.ran_on; m.chest += p.chest;
            m.slid += p.slid; m.twisted += p.twisted;
            worst = min2(worst, p.got);
            slid = max2(slid, p.slid);
            twist = max2(twist, p.twisted);
        }
        double k = max2(well, 1);
        check::that(well >= n * b.least, b.what, "%.0f of %.0f", well, n);
        check::that(m.got / k > b.kept && m.got / k < 1.08, "  keeping the speed asked for", "%.0f %% of it on average, %.0f %% at worst", 100 * m.got / k, 100 * worst);
        std::printf("      (over the last 4 s, %.0f %%; told to stop he goes on %.2f m)\n", 100 * m.late / k, m.ran_on / k);
        check::that(m.stop / k < b.stop && m.chest / k < 12 * deg, "  soon standing once told to, his chest kept to the front",
                    "%.1f s, %.0f degrees off", m.stop / k, m.chest / k / deg);
        check::that(m.slid / k < 0.03 && m.twisted / k < b.twist * deg, "  the worst any foot slid or turned under him, averaged over the walks",
                    "%.3f m, %.0f degrees", m.slid / k, m.twisted / k / deg);
        std::printf("      (in the worst walk of all, %.3f m and %.0f degrees)\n", slid, twist / deg);
    }
}

static void round_about() {
    constexpr int n = 40;
    std::vector<int> ok(n), rev(n), arc(n);
    std::vector<double> took(n), out(n), back(n), along(n), off(n);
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
            // Going one way for 4 s or so, then back for 6.
            double v = rng.range(0.5, 0.75);
            V3 d = toward(rng.range(-pi, pi)), at0{}, far{};
            int turn = 1100 + static_cast<int>(rng.range(0, 240)), end = turn + 1440;
            double most = 0;
            for (int t = 0; t < end + 600 && !r.fell; ++t) {
                r.in.move = t < 240 || t > end ? V3{} : (t < turn ? d : -d) * v;
                r.tick();
                if (t == 240) at0 = flat(r.c.com);
                double gone = dot(flat(r.c.com) - at0, d);
                if (gone > most) { most = gone; far = flat(r.c.com); }
                if (t == end) back[i] = dot(far - flat(r.c.com), d) / (v * 6);
            }
            out[i] = most / (v * (turn - 240) / 240.0);
            rev[i] = r.stands() && out[i] > 0.5 && back[i] > 0.4;
        } else {
            // Round a bend, always going where he faces.
            double v = rng.range(0.4, 0.9), w = rng.range(-0.8, 0.8), path = 0;
            V3 was{};
            for (int t = 0; t < 240 * 10 && !r.fell; ++t) {
                bool go = t > 240 && t < 1800;
                double way = wrap_angle(w * (min2(t, 1800) - 240) / 240.0);
                r.in.face = t > 240 ? way : 0;
                r.in.move = go ? toward(-heading(r.h.b(Thorax).q)) * v : V3{};
                r.tick();
                V3 now = flat(r.c.com);
                if (go && t > 600) {  // Once under way.
                    path += dot(now - was, toward(-way));
                    off[i] += absd(wrap_angle(heading(r.h.b(Thorax).q) - way)) / 1199;
                }
                was = now;
            }
            along[i] = path / (v * 1199 / 240.0);
            arc[i] = r.stands() && along[i] > 0.5 && off[i] < 30 * deg;
        }
    });
    int a = 0, b = 0, c = 0;
    double mean = 0, go = 0, come = 0, path = 0, lag = 0;
    for (int i = 0; i < n; ++i) {
        a += ok[i]; b += rev[i]; c += arc[i];
        mean += ok[i] ? took[i] : 0;
        go += out[i] / n; come += back[i] / n; path += along[i] / n; lag += off[i] / n;
    }
    check::that(a >= n * 0.9 && mean / max2(a, 1) < 3.2, "turns right about on the spot", "%.0f of 40, in %.1f s", a, mean / max2(a, 1));
    check::that(b >= n * 0.9, "goes one way and then back", "%.0f of 40", b);
    std::printf("      (of the ground asked for, starting and turning included: %.0f %% out, %.0f %% back)\n", 100 * go, 100 * come);
    check::that(c >= n * 0.9, "walks round a bend, keeping to it", "%.0f of 40", c);
    std::printf("      (%.0f %% of the path asked for, facing within %.0f degrees of it)\n", 100 * path, lag / deg);
}

// Changing his mind, and upset at the wrong moment.
static void hard_moments() {
    constexpr int n = 60;
    std::vector<int> fell(4 * n), late(n), lost(2 * n);
    side_by_side(5 * n, [&](int j) {
        int g = j / n, i = j % n;
        Rng rng(33000 + 7 * j);
        Walker r(g < 2 ? 3 : i % 5 - 1);
        if (g < 2) {
            // Greatsword in hand, told to face one way after another.
            for (int t = 0, next = 240; t < 240 * 12 && !r.fell; ++t) {
                if (t == next && t < 240 * 9) { r.in.face = rng.range(-pi, pi); next += static_cast<int>(240 * (g ? rng.range(0.5, 1.5) : rng.range(0.1, 0.5))); }
                r.tick();
            }
            fell[j] = r.fell;
            lost[j] = !r.fell && !r.armed();
        } else if (g < 4) {
            // Shoved, and told to turn about while he is still catching himself.
            double a = rng.range(-pi, pi), to = rng.range(1.5, 3) * (i % 2 ? 1 : -1), F = g == 2 ? 300 : 400;
            int at = 240 + static_cast<int>(rng.range(0, 40)), turn = at + static_cast<int>(rng.range(0, 200));
            for (int t = 0; t < 240 * 8 && !r.fell; ++t) {
                r.w.bodies[r.h.first_body + Thorax].force = t >= at && t < at + 24 ? toward(a) * F : V3{};
                r.in.face = t >= turn ? to : 0;
                r.tick();
            }
            fell[j] = r.fell || !r.armed() || absd(wrap_angle(heading(r.h.b(Pelvis).q) - to)) > 0.5;
        } else {
            // One turn, and then nothing: he is to stand.
            double to = rng.range(0.6, 1.5) * (i % 2 ? 1 : -1);
            for (int t = 0; t < 240 * 21; ++t) {
                r.in.face = t > 240 ? to : 0;
                r.tick();
                if (t > 240 * 7 && r.c.mode != Mode::Stand) late[i] = 1;
            }
        }
    });
    int f[4] = {}, l = 0;
    for (int j = 0; j < 4 * n; ++j) f[j / n] += fell[j];
    for (int x : late) l += x;
    check::that(f[0] + f[1] <= 9, "with the greatsword, faced about again and again before he is round, keeps his feet", "fell %.0f of %.0f", f[0] + f[1], 2 * n);
    int gone = 0;
    for (int x : lost) gone += x;
    check::todo(gone * 20 <= 2 * n, "and the sword", "dropped %.0f times in %.0f", gone, 2 * n);
    check::that(f[2] <= 3, "shoved with 300 N and told to turn about, does it", "failed %.0f of %.0f", f[2], n);
    check::that(f[3] <= 9, "with 400 N, mostly", "failed %.0f of %.0f", f[3], n);
    check::that(l <= 1, "having turned he stands, and takes no more steps", "%.0f of %.0f did", l, n);
}

// Facing a man who goes round him, standing and walking; and asked for more
// speed than he has, any way.
static void keeping_up() {
    constexpr int n = 40;
    struct Case { const char* what; double turn, speed; bool aside; double mean; };
    const Case cases[] = {
        {"standing, keeps facing a man who circles at 0.6 rad/s", 0.6, 0, false, 0.4},
        {"and at 0.8 rad/s", 0.8, 0, false, 0.7},
        {"walking where he faces, at 1 rad/s", 1, 0.5, false, 0.6},
        {"circling him sideways, at 1 rad/s", 1, 0.5, true, 0.65},
    };
    int heavy = 0, heavy_lost = 0;  // (The greatsword is counted by itself: he often loses it.)
    for (const Case& k : cases) {
        std::vector<int> ok(n), lost(n);
        std::vector<double> off(n), most(n);
        side_by_side(n, [&](int i) {
            Walker r(i % 5 - 1);
            Rng rng(34000 + i);
            double w = k.turn * (i % 2 ? 1 : -1), v = k.speed * rng.range(0.8, 1.2);
            for (int t = 0; t < 240 * 11 && !r.fell; ++t) {
                r.in.face = t > 240 ? wrap_angle(w * (t - 240) / 240.0) : 0;
                V3 way = k.aside ? V3{w > 0 ? 1.0 : -1.0, 0, 0} : V3{0, 0, -1};
                r.in.move = t > 240 ? rotate(yaw_q(heading(r.h.b(Thorax).q)), way) * v : V3{};
                r.tick();
                double e = absd(wrap_angle(heading(r.h.b(Thorax).q) - r.in.face));
                if (t >= 720) { off[i] += e / (240 * 8); most[i] = max2(most[i], e); }
            }
            lost[i] = !r.armed();
            ok[i] = !r.fell && (r.armed() || r.sword == static_cast<int>(Sword::Great));
        });
        int good = 0;
        double mean = 0, worst = 0;
        for (int i = 0; i < n; ++i) { if (i % 5 == 4) { ++heavy; heavy_lost += lost[i]; } good += ok[i]; mean += off[i] / n; worst += most[i] / n; }
        check::that(good >= n * 0.95 && mean < k.mean, k.what, "%.0f degrees behind on average, %.0f at the worst moment", mean / deg, worst / deg);
        std::printf("      (%d of %d kept their feet, and the lighter swords)\n", good, n);
    }
    check::todo(heavy_lost * 20 <= heavy, "and keeps hold of the greatsword doing so", "dropped %.0f times in %.0f", heavy_lost, heavy);
    std::vector<int> ok(2 * n);
    side_by_side(2 * n, [&](int i) {
        Walker r(i % 5 - 1);
        Rng rng(35000 + i);
        double a = i < n ? (i % 2 ? 1 : -1) * (pi / 2 + rng.range(-0.2, 0.2)) : rng.range(-pi, pi), v = rng.range(1.2, 3);
        for (int t = 0; t < 240 * 12 && !r.fell; ++t) { r.in.move = t > 240 ? toward(a) * v : V3{}; r.tick(); }
        ok[i] = !r.fell && r.armed();
    });
    int side = 0, any = 0;
    for (int i = 0; i < n; ++i) { side += ok[i]; any += ok[n + i]; }
    check::that(side >= n * 0.95, "told to go sideways faster than he can, goes as fast as he can", "%.0f of %.0f", side, n);
    check::that(any >= n * 0.95, "and any other way", "%.0f of %.0f", any, n);
}

// Level and upright as he goes; and a picture of it.
static void the_step_itself() {
    Walker r(-1);
    sketch::Sheet sheet(14, 1, 150, 210, 90);
    double lowest = 9, highest = 0;
    int p = 0;
    for (int t = 0; t < 240 * 8 && !r.fell; ++t) {
        r.in.move = t > 240 && t < 1680 ? V3{0, 0, -1.15} : V3{};
        r.tick();
        if (t < 1100 || t > 1660) continue;
        lowest = min2(lowest, r.h.b(Pelvis).x.y);
        highest = max2(highest, r.h.b(Pelvis).x.y);
        if (t >= 1200 && t % 14 == 0 && p < 14) sheet.panel(p++, r.w, flat(r.c.com));
    }
    sketch::write_png(sheet.im, "build/visual/walking.png");
    check::that(!r.fell && highest - lowest < 0.07 && lowest > 0.85, "he goes along level and upright", "pelvis %.2f to %.2f m", lowest, highest);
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
    hard_moments();
    keeping_up();
    the_step_itself();
    the_same_twice();
    return check::done();
}
