// How reliable balance and gait are: each kind of task many times over, with
// the direction, size and timing varied, and the fraction that end well.
// The scorecard runs each scenario once, and one run of a chaotic system can
// be luck; these rates are what to steer by. Always exits 0.
//
//   build/tests/robust [name-filter] [-v] [--sword 0..3]     -v lists the failures;
//                    --sword runs it all with that sword held in the middle guard
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "weapon.hpp"

using namespace misura;

struct Trial {
    std::string group, what;
    double seconds;
    std::function<void(World&, Human&, Intent&, int)> drive;
    std::function<bool(Human&, Controller&)> judge;
    bool may_fall = false;
    bool on_knee = false;  // His left knee has to have borne on the floor.
};

int main(int argc, char** argv) {
    bool verbose = false;
    const char* only = nullptr;
    int sword = -1;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v")) verbose = true;
        else if (!std::strcmp(argv[i], "--sword") && i + 1 < argc) sword = std::atoi(argv[++i]);
        else only = argv[i];
    }
    std::vector<Trial> all;
    auto name = [](const char* f, double a, double b, double c) {
        char s[96];
        std::snprintf(s, sizeof s, f, a, b, c);
        return std::string(s);
    };
    auto ok = [](Human&, Controller&) { return true; };
    for (double F : {150.0, 250.0, 350.0, 450.0})
        for (int d = 0; d < 16; ++d)
            for (int j = 0; j < 2; ++j) {
                double a = (d + 0.37 * j) * two_pi / 16;
                int at = 240 + 31 * j;
                V3 f = V3{dsin(a), 0, -dcos(a)} * F;
                all.push_back({name("push %.0f N", F, 0, 0), name("bearing %.0f deg, tick %.0f", a / deg, at, 0), 7,
                               [f, at](World& w, Human& h, Intent&, int t) {
                                   w.bodies[h.first_body + Thorax].force = t >= at && t < at + 24 ? f : V3{};
                               },
                               ok});
            }
    for (double v : {0.4, 0.8, 1.2})
        for (int d = 0; d < 8; ++d)
            for (int j = 0; j < 2; ++j) {
                double a = d * two_pi / 8;
                double sp = v * (1 + 0.08 * j);
                if (v > 1 && dcos(a) < 0.5) continue;  // Nobody backs or sidles that fast.
                V3 m = V3{dsin(a), 0, -dcos(a)} * sp;
                int off = 240 * 5 + 40 * j;
                all.push_back({name("walk %.1f m/s", v, 0, 0), name("bearing %.0f deg at %.2f m/s", a / deg, sp, 0), 9,
                               [m, off](World&, Human&, Intent& in, int t) { in.move = t > 240 && t < off ? m : V3{}; },
                               [m, off](Human&, Controller& c) {
                                   double went = dot(flat(c.com), normalize(m));
                                   return went > 0.6 * len(m) * (off / 240.0 - 1.3);
                               }});
            }
    for (int d = -6; d <= 6; ++d)
        for (int j = 0; j < 2; ++j) {
            if (!d) continue;
            double to = d * 30 * deg * (j ? 0.97 : 1);
            all.push_back({"turn", name("%.0f deg", to / deg, 0, 0), 7,
                           [to](World&, Human&, Intent& in, int t) { in.face = t > 240 ? to : 0; },
                           [to](Human& h, Controller&) { return absd(wrap_angle(heading(h.b(Pelvis).q) - to)) < 12 * deg; }});
        }
    for (int j = 0; j < 8; ++j) {
        double c = 0.3 + 0.1 * j;
        all.push_back({"crouch", name("depth %.1f", c, 0, 0), 6,
                       [c](World&, Human&, Intent& in, int t) { in.crouch = t > 240 && t < 720 ? c : 0; }, ok});
        int up_at = 900 + 37 * j;
        all.push_back({"kneel and rise", name("up at tick %.0f", up_at, 0, 0), 14,
                       [up_at](World&, Human&, Intent& in, int t) { in.kneel = t > 240 && t < up_at; }, ok, false, true});
    }
    // Use as a player would: changing his mind, and two things at once.
    for (int k = 0; k < 24; ++k) {
        auto script = [k](bool move, bool face, int every) {
            return [k, move, face, every](World&, Human&, Intent& in, int t) {
                if (t < 240 || t > 240 * 10) { in.move = {}; return; }
                if (t % every) return;
                Rng rng(1000 * k + t);
                double a = rng.range(-pi, pi), v = rng.range(0, 0.7), f = rng.range(-pi, pi);
                if (move) in.move = v < 0.1 ? V3{} : V3{dsin(a), 0, -dcos(a)} * v;
                if (face) in.face = f;
            };
        };
        all.push_back({"new direction each second", name("seed %.0f", k, 0, 0), 13, script(true, false, 240), ok});
        all.push_back({"new facing every 1.5 s", name("seed %.0f", k, 0, 0), 13, script(false, true, 360), ok});
        all.push_back({"both at once, each second", name("seed %.0f", k, 0, 0), 13, script(true, true, 240), ok});
    }
    for (int k = 0; k < 16; ++k) {
        double a = (k % 8) * two_pi / 8, c = k < 8 ? 0.6 : 1.0, v = k % 2 ? 0.3 : 0.5;
        V3 m = V3{dsin(a), 0, -dcos(a)} * v;
        all.push_back({"walk crouched", name("depth %.1f, bearing %.0f deg, %.1f m/s", c, a / deg, v), 8,
                       [m, c](World&, Human&, Intent& in, int t) { in.crouch = t > 120 && t < 1500 ? c : 0; in.move = t > 360 && t < 1320 ? m : V3{}; },
                       [m](Human&, Controller& q) { return dot(flat(q.com), normalize(m)) > 0.5 * len(m) * 3.0; }});
        all.push_back({"reverse", name("bearing %.0f deg, turned at %.0f", a / deg, 960 + 23 * k, 0), 9,
                       [a, k](World&, Human&, Intent& in, int t) {
                           V3 d = V3{dsin(a), 0, -dcos(a)} * 0.6;
                           in.move = t < 240 || t > 1700 ? V3{} : (t < 960 + 23 * k ? d : -d);
                       }, ok});
    }
    // Shoved down from any side, at any strength, facing anywhere.
    for (int k = 0; k < 24; ++k) {
        Rng rng(9000 + k);
        double a = rng.range(-pi, pi), F = rng.range(1100, 2000), face = rng.range(-pi, pi);
        V3 f = V3{dsin(a), 0, -dcos(a)} * F;
        all.push_back({"get up after a fall", name("shoved to %.0f deg with %.0f N, facing %.0f", a / deg, F, face / deg), 18,
                       [f, face](World& w, Human& h, Intent& in, int t) {
                           if (t == 0) h.pose(standing_guard(), {}, face);
                           in.face = face;
                           w.bodies[h.first_body + Thorax].force = t >= 240 && t < 264 ? f : V3{};
                       },
                       [](Human& h, Controller&) { return h.b(Pelvis).x.y > 0.85; }, true});
    }

    std::vector<int> result(all.size(), -1);
    std::vector<char> armed(all.size(), 0);  // Whether he still had the sword at the end, by every hand it takes.
    std::atomic<size_t> next{0};
    auto work = [&] {
        for (size_t i; (i = next++) < all.size();) {
            Trial& T = all[i];
            if (only && T.group.find(only) == std::string::npos) continue;
            World w;
            Human h = Human::spawn(w, make_body_plan(), {0, 0, 0}, 0, 0);
            h.pose(standing_guard(), {0, 0, 0}, 0);
            Controller c;
            c.reset(h);
            Intent in;
            Swordsman m;
            SwordPose guard = guard_pose(Guard::Middle, static_cast<Sword>(max2(sword, 0)));
            if (sword >= 0) {
                m.kind = static_cast<Sword>(sword);
                m.weapon = give_sword(w, h, m.kind);
                m.ready(w, h, c, guard, {}, 0, in);
            }
            bool knee = false;
            bool fell = false;
            int n = static_cast<int>(T.seconds * 240);
            for (int t = 0; t < n && (T.may_fall || !fell); ++t) {
                T.drive(w, h, in, t);
                if (t == 0 && sword < 0) c.reset(h);  // It may have placed him.
                if (t == 0 && sword >= 0) m.ready(w, h, c, guard, {}, heading(h.b(Pelvis).q), in);
                if (sword >= 0) m.aim(w, h, c, guard, in);
                c.update(h, in, w.params.dt);
                w.step();
                h.update_muscles(w.params.dt);
                if (h.floor_force(ShinL) > 20) knee = true;
                if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
            }
            armed[i] = sword >= 0 && h.holds(0) >= 0 && (sword_def(m.kind).off == 0 || h.holds(1) >= 0);
            result[i] = (!T.on_knee || knee) && (T.may_fall || !fell) && c.mode == Mode::Stand && T.judge(h, c);
        }
    };
    std::vector<std::thread> pool;
    unsigned cores = std::thread::hardware_concurrency();
    for (unsigned i = 0; i < (cores > 2 ? cores - 2 : 1); ++i) pool.emplace_back(work);
    for (auto& t : pool) t.join();

    int good = 0, total = 0;
    for (size_t i = 0; i < all.size();) {
        size_t j = i;
        std::string g = all[i].group, bad;
        int a = 0, b = 0, with = 0;
        // Groups are not contiguous (crouch and kneel alternate): gather, then skip done ones.
        bool first = true;
        for (size_t k = 0; k < i; ++k)
            if (all[k].group == g) first = false;
        if (first)
            for (size_t k = i; k < all.size(); ++k) {
                if (all[k].group != g || result[k] < 0) continue;
                ++b;
                a += result[k];
                with += result[k] && armed[k];
                if (!result[k]) bad += "        " + all[k].what + "\n";
            }
        if (b && sword < 0) std::printf("%3d / %-3d  %s\n", a, b, g.c_str());
        if (b && sword >= 0) std::printf("%3d / %-3d  %s  (sword still in hand: %d)\n", a, b, g.c_str(), with);
        if (verbose) std::printf("%s", bad.c_str());
        good += a;
        total += b;
        i = j + 1;
    }
    std::printf("RELIABILITY %d / %d\n", good, total);
    return 0;
}
