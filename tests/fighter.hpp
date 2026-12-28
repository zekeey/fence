#pragma once
// A man with a sword, or without one, and what the sword tests ask of him.
#include <algorithm>
#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "check.hpp"
#include "sketch.hpp"
#include "weapon.hpp"

using namespace misura;

inline void side_by_side(int n, const std::function<void(int)>& f) {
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

inline double degrees_between(const V3& a, const V3& b) {
    return dacos(clamp(dot(normalize(a), normalize(b)), -1, 1)) / deg;
}

// In one hand at least: the other may be taking a better hold.
inline bool in_hand(const Fighter& f) { return f.h.holds(0) == f.m.weapon || f.h.holds(1) == f.m.weapon; }
inline bool both_on(const Fighter& f) {
    return f.h.holds(0) >= 0 && (sword_def(f.m.kind).off == 0 || f.h.holds(1) >= 0);
}
// The sword leaning on his own trunk.
inline bool on_himself(const World& w, const Fighter& f) {
    for (const auto& e : w.touches) {
        int o = e.a == f.m.weapon ? e.b : (e.b == f.m.weapon ? e.a : -1);
        if (o >= f.h.first_body && o <= f.h.first_body + Head) return true;
    }
    return false;
}

// How fast the blade goes, edge leading, where it would meet a man who stands
// before him at striking distance; 0 anywhere else.
inline double reaching(const World& w, const Fighter& f, const SwordDef& d, double face, bool thrust) {
    const Body& W = w.bodies[f.m.weapon];
    const Q back = yaw_q(-face);
    const V3 at = flat(f.h.b(Pelvis).x), going = flat(f.h.b(Pelvis).v);
    const V3 y = rotate(back, rotate(W.q, axis_y));
    double best = 0;
    for (double part : {0.85, 0.95}) {
        const V3 q = W.point(V3{0, d.blade * (thrust ? 1 : part), 0} - d.com);
        const V3 p = rotate(back, q - at), v = rotate(back, W.velocity_at(q) - going);
        const double along = dot(v, y), sp = thrust ? along : len(v - y * along);
        const double edge = thrust ? degrees_between(v, y) : degrees_between(v - y * along, rotate(back, rotate(W.q, -axis_z)));
        if (p.z < -1.08 && absd(p.x) < 0.25 && absd(p.y - 1.17) < 0.35 && edge < 30) best = max2(best, sp);
    }
    return best;
}
