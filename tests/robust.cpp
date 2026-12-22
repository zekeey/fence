// How reliable balance and gait are: each kind of task many times over, with
// the direction, size and timing varied, and the fraction that end well.
// The scorecard runs each scenario once, and one run of a chaotic system can
// be luck; these rates are what to steer by. Always exits 0.
//
//   build/tests/robust [name-filter] [-v]     -v lists the failures
#include <atomic>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "control.hpp"

using namespace misura;
namespace misura { extern double tune[24]; }

struct Trial {
    std::string group, what;
    double seconds;
    std::function<void(World&, Human&, Intent&, int)> drive;
    std::function<bool(Human&, Controller&)> judge;
    bool may_fall = false;
};

int main(int argc, char** argv) {
    bool verbose = false;
    if (const char* e = std::getenv("TUNE")) { int i, n; double v; while (std::sscanf(e, "%d=%lf%n", &i, &v, &n) == 2) { tune[i] = v; e += n; if (*e == ',') ++e; } }
    const char* only = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v")) verbose = true;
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
        all.push_back({"kneel and rise", name("up at tick %.0f", up_at, 0, 0), 11,
                       [up_at](World&, Human&, Intent& in, int t) { in.kneel = t > 240 && t < up_at; }, ok});
    }
    for (int d = 0; d < 16; ++d) {
        double a = d * two_pi / 16;
        V3 f = V3{dsin(a), 0, -dcos(a)} * 1300;
        all.push_back({"get up after a fall", name("shoved to %.0f deg", a / deg, 0, 0), 16,
                       [f](World& w, Human& h, Intent&, int t) {
                           w.bodies[h.first_body + Thorax].force = t >= 240 && t < 264 ? f : V3{};
                       },
                       ok, true});
    }

    std::vector<int> result(all.size(), -1);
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
            bool fell = false;
            int n = static_cast<int>(T.seconds * 240);
            for (int t = 0; t < n && (T.may_fall || !fell); ++t) {
                T.drive(w, h, in, t);
                c.update(h, in, w.params.dt);
                w.step();
                h.update_muscles(w.params.dt);
                if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
            }
            result[i] = (T.may_fall || !fell) && c.mode == Mode::Stand && T.judge(h, c);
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
        int a = 0, b = 0;
        // Groups are not contiguous (crouch and kneel alternate): gather, then skip done ones.
        bool first = true;
        for (size_t k = 0; k < i; ++k)
            if (all[k].group == g) first = false;
        if (first)
            for (size_t k = i; k < all.size(); ++k) {
                if (all[k].group != g || result[k] < 0) continue;
                ++b;
                a += result[k];
                if (!result[k]) bad += "        " + all[k].what + "\n";
            }
        if (b) std::printf("%3d / %-3d  %s\n", a, b, g.c_str());
        if (verbose) std::printf("%s", bad.c_str());
        good += a;
        total += b;
        i = j + 1;
    }
    std::printf("RELIABILITY %d / %d\n", good, total);
    return 0;
}
