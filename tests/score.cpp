// A scorecard for balance and gait: every scenario the body should manage
// in stage 1, pass or fail, and a total. Always exits 0: the checks that
// must hold are in body.cpp; this measures how far along the rest is.
//
//   build/tests/score            all scenarios
//   build/tests/score push       only those whose name contains "push"
//   SHEET=dir build/tests/score  also write a contact sheet per scenario
#include <atomic>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "control.hpp"
#include "sketch.hpp"

using namespace misura;

struct Rig {
    World w;
    Human h;
    Controller c;
    Intent in;
    bool fell = false;
    Rig() {
        h = Human::spawn(w, make_body_plan(), {0, 0, 0}, 0, 0);
        h.pose(standing_guard(), {0, 0, 0}, 0);
        c.reset(h);
    }
    void tick() {
        c.update(h, in, w.params.dt);
        w.step();
        h.update_muscles(w.params.dt);
        if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
    }
};

struct Scenario {
    std::string name;
    double seconds;
    std::function<void(Rig&, int)> drive;            // Set intent / forces for tick t.
    std::function<bool(Rig&, std::string&)> judge;  // After the run.
    bool start_down = false;
};

static bool standing_end(Rig& r, std::string& why) {
    char b[160];
    std::snprintf(b, sizeof b, "mode %s, fell %d, steps %d, com (%.2f, %.2f)", mode_name(r.c.mode), r.fell, r.c.steps,
                  r.c.com.x, r.c.com.z);
    why = b;
    return !r.fell && r.c.mode == Mode::Stand;
}

int main(int argc, char** argv) {
    const char* only = argc > 1 ? argv[1] : nullptr;
    const char* sheet_dir = std::getenv("SHEET");
    std::vector<Scenario> all;

    all.push_back({"stand still 10 s", 10, [](Rig&, int) {},
                   [](Rig& r, std::string& why) { return standing_end(r, why) && r.c.steps == 0; }});
    const V3 dirs[4] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}};
    const char* dn[4] = {"forward", "backward", "right", "left"};
    for (double F : {100.0, 200.0, 300.0, 400.0})
        for (int i = 0; i < 4; ++i) {
            V3 d = dirs[i];
            char n[64];
            std::snprintf(n, sizeof n, "push %s %.0f N", dn[i], F);
            all.push_back({n, 6,
                           [d, F](Rig& r, int t) {
                               r.w.bodies[r.h.first_body + Thorax].force = (t >= 240 && t < 264) ? d * F : V3{};
                           },
                           standing_end});
        }
    auto walk = [&](const char* n, V3 v, double dist_min) {
        all.push_back({n, 8, [v](Rig& r, int t) { r.in.move = t > 240 && t < 240 * 5 ? v : V3{}; },
                       [v, dist_min](Rig& r, std::string& why) {
                           bool ok = standing_end(r, why);
                           double along = dot(flat(r.c.com), normalize(v));
                           char b[80];
                           std::snprintf(b, sizeof b, ", went %.2f m", along);
                           why += b;
                           return ok && along > dist_min;
                       }});
    };
    walk("walk forward 0.6 m/s", {0, 0, -0.6}, 1.4);
    walk("walk forward 1.2 m/s", {0, 0, -1.2}, 2.8);
    walk("walk backward 0.4 m/s", {0, 0, 0.4}, 0.9);
    walk("walk right 0.4 m/s", {0.4, 0, 0}, 0.9);
    walk("walk left 0.4 m/s", {-0.4, 0, 0}, 0.9);
    auto turn = [&](const char* n, double to) {
        all.push_back({n, 6, [to](Rig& r, int t) { r.in.face = t > 240 ? to : 0; },
                       [to](Rig& r, std::string& why) {
                           bool ok = standing_end(r, why);
                           double err = absd(wrap_angle(heading(r.h.b(Pelvis).q) - to));
                           double ferr = max2(absd(wrap_angle(r.c.foot_yaw(r.h, 0) - to)), absd(wrap_angle(r.c.foot_yaw(r.h, 1) - to)));
                           char b[80];
                           std::snprintf(b, sizeof b, ", trunk off %.0f deg, feet off %.0f deg", err / deg, ferr / deg);
                           why += b;
                           return ok && err < 10 * deg && ferr < 30 * deg;
                       }});
    };
    turn("turn left 90 deg", 1.57);
    turn("turn right 90 deg", -1.57);
    turn("turn round 180 deg", 3.1);
    all.push_back({"crouch and stand", 6, [](Rig& r, int t) { r.in.crouch = t > 240 && t < 240 * 3 ? 1 : 0; },
                   [](Rig& r, std::string& why) { return standing_end(r, why); }});
    all.push_back({"walk while turning", 8,
                   [](Rig& r, int t) {
                       r.in.move = t > 240 && t < 240 * 5 ? rotate(yaw_q(t / 240.0 * 0.6), V3{0, 0, -0.5}) : V3{};
                       r.in.face = t > 240 && t < 240 * 5 ? t / 240.0 * 0.6 : r.in.face;
                   },
                   [](Rig& r, std::string& why) { return standing_end(r, why); }});
    all.push_back({"kneel on one knee, then rise", 9, [](Rig& r, int t) { r.in.kneel = t > 240 && t < 240 * 4; },
                   [](Rig& r, std::string& why) { return standing_end(r, why); }});
    all.push_back({"kneel and hold 3 s", 5, [](Rig& r, int t) { r.in.kneel = t > 240; },
                   [](Rig& r, std::string& why) {
                       why = std::string("mode ") + mode_name(r.c.mode) + ", pelvis " + std::to_string(r.h.b(Pelvis).x.y);
                       return !r.fell && r.c.mode == Mode::Kneel && r.h.b(Pelvis).x.y < 0.7 &&
                              r.h.joint_world(ShinL).y < 0.08 &&
                              // The knee itself: either side of the joint.
                              r.h.knee_force(1) + r.h.floor_force(ThighL) > 50;
                   }});
    // (Time enough to step round to where he was facing, once he is up.)
    all.push_back({"get up after a fall", 16,
                   [](Rig& r, int t) {
                       r.w.bodies[r.h.first_body + Thorax].force = (t >= 240 && t < 264) ? V3{0, 0, 1} * 1500 : V3{};
                   },
                   [](Rig& r, std::string& why) {
                       char b[120];
                       std::snprintf(b, sizeof b, "mode %s, pelvis %.2f", mode_name(r.c.mode), r.h.b(Pelvis).x.y);
                       why = b;
                       return r.c.mode == Mode::Stand && r.h.b(Pelvis).x.y > 0.85;  // Falling is expected here.
                   }});

    // Scenarios share nothing, so they run side by side; results print in order.
    struct Result { bool run = false, ok = false; std::string why; double secs = 0; };
    std::vector<Result> res(all.size());
    std::atomic<size_t> next{0};
    auto work = [&] {
        for (size_t i; (i = next++) < all.size();) {
            auto& s = all[i];
            if (only && s.name.find(only) == std::string::npos) continue;
            Rig r;
            int n = static_cast<int>(s.seconds * 240);
            sketch::Sheet sh(sheet_dir ? 20 : 1, 1, 140, 210, 75);
            int every = n / 20, k = 0;
            timespec a, b;
            clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a);
            for (int t = 0; t < n; ++t) {
                s.drive(r, t);
                r.tick();
                if (sheet_dir && t % every == 0 && k < 20) sh.panel(k++, r.w, flat(r.c.com), r.c.yaw);
            }
            clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b);
            res[i].run = true;
            res[i].secs = (b.tv_sec - a.tv_sec) + 1e-9 * (b.tv_nsec - a.tv_nsec);
            res[i].ok = s.judge(r, res[i].why);
            if (sheet_dir) {
                std::string f = std::string(sheet_dir) + "/";
                for (char ch : s.name) f += ch == ' ' ? '-' : (ch == '/' ? '_' : ch);
                sketch::write_png(sh.im, f + ".png");
            }
        }
    };
    std::vector<std::thread> pool;
    unsigned cores = std::thread::hardware_concurrency();
    for (unsigned i = 0; i < (cores > 2 ? cores - 2 : 1); ++i) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    int passed = 0, run = 0;
    double ticks = 0, secs = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        if (!res[i].run) continue;
        passed += res[i].ok;
        ++run;
        secs += res[i].secs;
        ticks += static_cast<int>(all[i].seconds * 240);
        std::printf("%s  %-30s %s\n", res[i].ok ? "PASS" : "fail", all[i].name.c_str(), res[i].why.c_str());
    }
    std::printf("SCORE %d / %d   (%.3f ms per tick for one body)\n", passed, run, 1000 * secs / max2(ticks, 1));
    return 0;
}
