// The physics layer on its own: maths, a pendulum, resting and sliding on
// the floor, joint limits, muscle caps, a limp body falling, determinism.
#include <cmath>

#include "check.hpp"
#include "human.hpp"
#include "physics.hpp"

using namespace misura;

static Body sphere_body(V3 x, double m, double r) {
    Body b;
    b.x = x;
    b.inv_mass = 1 / m;
    double I = 0.4 * m * r * r;
    b.inv_inertia = {1 / I, 1 / I, 1 / I};
    b.shapes.push_back({{0, 0, 0}, {0, 0, 0}, r});
    return b;
}

static void maths() {
    double worst_s = 0, worst_a = 0, worst_e = 0;
    for (int i = -2000; i <= 2000; ++i) {
        double x = i * 0.0137;
        worst_s = max2(worst_s, absd(dsin(x) - std::sin(x)) + absd(dcos(x) - std::cos(x)));
        double y = std::sin(i * 0.7) * 3, z = std::cos(i * 0.3) * 2;
        worst_a = max2(worst_a, absd(datan2(y, z) - std::atan2(y, z)));
        double e = i * 0.01;
        worst_e = max2(worst_e, absd(dexp(e) - std::exp(e)) / std::exp(e));
    }
    check::that(worst_s < 1e-13, "sin and cos agree with libm", "worst %.2e", worst_s);
    check::that(worst_a < 1e-13, "atan2 agrees with libm", "worst %.2e", worst_a);
    check::that(worst_e < 1e-13, "exp agrees with libm", "worst relative %.2e", worst_e);
    // Swing-twist round trip.
    double worst_q = 0;
    Rng rng(7);
    for (int i = 0; i < 1000; ++i) {
        V3 a{rng.range(-2, 2), rng.range(-2.5, 2.5), rng.range(-2, 2)};
        if (a.x * a.x + a.z * a.z > 2.9 * 2.9) continue;
        for (int t = 0; t < 3; ++t) {
            V3 c{a[(t + 2) % 3], a[t], a[(t + 1) % 3]};  // Twist value on the twist axis.
            V3 d{};
            d[t] = a.y; d[(t + 1) % 3] = a.z; d[(t + 2) % 3] = a.x;
            (void)c;
            V3 b = joint_angles_of(joint_rotation(d, t), t);
            worst_q = max2(worst_q, len(d - b));
        }
    }
    check::that(worst_q < 1e-9, "joint angles round-trip through a rotation", "worst %.2e", worst_q);
}

static void pendulum() {
    // A uniform rod swinging from one end.
    World w;
    Body anchor;
    anchor.x = {0, 2, 0};
    int a = w.add_body(anchor);
    double L = 1.0, m = 1.0, theta0 = 0.2;
    Body rod;
    V3 dir{dsin(theta0), -dcos(theta0), 0};
    rod.x = anchor.x + dir * (L / 2);
    rod.q = from_to({0, -1, 0}, dir);
    rod.inv_mass = 1 / m;
    double Ic = m * L * L / 12, Il = m * 0.01 * 0.01 / 2;
    rod.inv_inertia = {1 / Ic, 1 / Il, 1 / Ic};
    int p = w.add_body(rod);
    Joint J;
    J.a = a; J.b = p; J.ra = {}; J.rb = {0, L / 2, 0};
    J.limits = false; J.drive.on = false; J.def.damping = 0;
    w.add_joint(J);
    double last_x = w.bodies[p].x.x;
    int crossings = 0;
    double first = -1, lastc = -1;
    auto energy = [&] {
        const Body& b = w.bodies[p];
        V3 wl = unrotate(b.q, b.w);
        return 0.5 * m * len2(b.v) + 0.5 * (Ic * (wl.x * wl.x + wl.z * wl.z)) + m * 9.81 * b.x.y;
    };
    double e0 = energy();
    for (int t = 0; t < 240 * 20; ++t) {
        w.step();
        double x = w.bodies[p].x.x;
        if ((x < 0) != (last_x < 0)) {
            double tt = (t + 1) / 240.0;
            if (first < 0) first = tt;
            lastc = tt;
            ++crossings;
        }
        last_x = x;
    }
    double period = 2 * (lastc - first) / (crossings - 1);
    double expect = 2 * pi * std::sqrt((m * L * L / 3) / (m * 9.81 * L / 2)) * (1 + theta0 * theta0 / 16);
    check::that(absd(period - expect) / expect < 0.005, "pendulum period", "%.4f s vs %.4f s", period, expect);
    double loss = (e0 - energy()) / (m * 9.81 * L / 2 * (1 - std::cos(theta0)));
    // First-order XPBD damps a little, in proportion to the substep: about
    // 0.7% of the energy a second at 8 substeps (0.2% at 32).
    check::that(loss >= -0.01 && loss < 0.2, "pendulum keeps most of its energy over 20 s (numerical damping only)", "lost %.3f", loss);
}

static void resting_and_sliding() {
    World w;
    int s = w.add_body(sphere_body({0, 0.5, 0}, 2, 0.1));
    w.bodies[s].inv_inertia = {0, 0, 0};  // No rolling: a block.
    for (int t = 0; t < 480; ++t) w.step();
    double pen = 0.1 - w.bodies[s].x.y;
    check::that(pen > -0.001 && pen < 0.002, "a dropped body comes to rest on the floor", "penetration %.4f m", pen);
    check::that(len(w.bodies[s].v) < 0.01, "and stays still", "speed %.4f", len(w.bodies[s].v));
    check::that(absd(w.bodies[s].floor_force - 2 * 9.81) < 0.5, "the floor carries its weight", "%.2f N", w.bodies[s].floor_force);
    // Slide at 3 m/s: dynamic friction decelerates at mu g.
    w.bodies[s].v = {3, 0, 0};
    double x0 = w.bodies[s].x.x;
    int ticks = 0;
    while (w.bodies[s].v.x > 1e-4 && ticks < 2400) { w.step(); ++ticks; }
    double dist = w.bodies[s].x.x - x0;
    double expect = 9.0 / (2 * w.params.dynamic_friction * 9.81);
    check::that(absd(dist - expect) / expect < 0.05, "sliding stops where friction says", "%.3f m vs %.3f m", dist, expect);
}

static void limits_and_muscles() {
    // A forearm on a fixed upper arm, driven hard past its range.
    BodyPlan plan = make_body_plan();
    World w;
    w.params.gravity = {0, 0, 0};
    Body upper;
    upper.x = plan.seg[UpperArmR].com;
    int a = w.add_body(upper);
    Body fore;
    fore.x = plan.seg[ForearmR].com;
    fore.inv_mass = 1 / plan.seg[ForearmR].mass;
    V3 I = plan.seg[ForearmR].inertia;
    fore.inv_inertia = {1 / I.x, 1 / I.y, 1 / I.z};
    int b = w.add_body(fore);
    Joint J;
    J.a = a; J.b = b;
    J.ra = plan.seg[ForearmR].joint - plan.seg[UpperArmR].com;
    J.rb = plan.anchor_child(ForearmR);
    J.def = plan.seg[ForearmR].j;
    J.drive.target = joint_rotation({175 * deg, 0, 0});
    J.drive.kp = {2000, 2000, 2000};
    J.drive.kd = {5, 5, 5};
    int ji = w.add_joint(J);
    double worst = 0;
    for (int t = 0; t < 480; ++t) {
        w.step();
        worst = max2(worst, w.joint_angles(ji).x);
    }
    double hi = plan.seg[ForearmR].j.hi.x;
    check::that(worst < hi + 3 * deg, "the elbow stops at its range when driven past it", "%.1f deg vs %.1f", worst / deg, hi / deg);
    double sep = len(w.bodies[a].point(J.ra) - w.bodies[b].point(J.rb));
    check::that(sep < 1e-3, "the joint holds together", "%.2e m", sep);
    // Under gravity, a weak muscle cannot hold the forearm level.
    World g;
    int ga = g.add_body(upper);
    int gb = g.add_body(fore);
    Joint K = J;
    K.a = ga; K.b = gb;
    K.drive.target = joint_rotation({90 * deg, 0, 0});
    K.drive.kp = {500, 50, 50};
    K.drive.kd = {2, 1, 1};
    int gk = g.add_joint(K);
    for (int t = 0; t < 480; ++t) g.step();
    double held = g.joint_angles(gk).x;
    // Gravity torque of the forearm held level: m g d.
    double need = plan.seg[ForearmR].mass * 9.81 * len(plan.anchor_child(ForearmR));
    check::that(absd(held - 90 * deg) < 4 * deg, "a full-strength elbow holds the forearm level", "%.1f deg; needs %.1f N m", held / deg, need);
    g.joints[gk].drive.strength = {need / plan.seg[ForearmR].j.torque_pos.x * 0.5, 1, 1};
    for (int t = 0; t < 480; ++t) g.step();
    held = g.joint_angles(gk).x;
    check::that(held < 45 * deg, "at half the torque it needs, the forearm falls", "%.1f deg", held / deg);
}

static void limp_body() {
    World w;
    Human h = Human::spawn(w, make_body_plan(), {0, 0, 0}, 0.3, 0);
    h.set_limp(true);
    w.bodies[h.first_body + Thorax].v = {0.5, 0, -0.3};
    double worst_sep = 0, worst_limit = 0, low = 1e9, hand_sep = 0, hand_limit = 0;
    for (int t = 0; t < 240 * 4; ++t) {
        w.step();
        for (int i = 1; i < seg_count; ++i) {
            const Joint& J = h.j(i);
            bool digit = i == FingersR || i == FingertipsR || i == ThumbR || i == ThumbtipR || i == FingersL ||
                         i == FingertipsL || i == ThumbL || i == ThumbtipL;
            double& sep = digit ? hand_sep : worst_sep;
            double& lim = digit ? hand_limit : worst_limit;
            sep = max2(sep, len(w.bodies[J.a].point(J.ra) - w.bodies[J.b].point(J.rb)));
            V3 ang = joint_angles_of(conj(w.bodies[J.a].q) * w.bodies[J.b].q, J.def.twist);
            for (int k = 0; k < 3; ++k) lim = max2(lim, max2(ang[k] - J.def.hi[k], J.def.lo[k] - ang[k]));
        }
        for (int i = 0; i < seg_count; ++i)
            for (auto& c : h.b(i).shapes)
                for (const V3* e : {&c.a, &c.b}) low = min2(low, h.b(i).point(*e).y - c.r);
    }
    check::that(h.com().y < 0.3, "a limp body falls", "centre of mass at %.2f m", h.com().y);
    check::that(w.kinetic_energy() < 0.5, "and comes to rest", "%.3f J", w.kinetic_energy());
    check::that(worst_sep < 0.003, "body joints stay together through the fall", "worst %.4f m", worst_sep);
    check::that(worst_limit < 12 * deg, "body joints stay near their range in a limp fall (soft end stops give under impact)", "worst %.1f deg past", worst_limit / deg);
    check::that(hand_sep < 0.01, "finger joints stay together (they are tiny and take the floor's knocks)", "worst %.4f m", hand_sep);
    check::that(hand_limit < 45 * deg, "finger joints stay near their range (they take the floor's knocks)", "worst %.1f deg past", hand_limit / deg);
    check::that(low > -0.02, "nothing sinks into the floor", "lowest %.4f m", low);
}

static uint64_t run_hash() {
    World w;
    Human h = Human::spawn(w, make_body_plan(), {0, 0, 0}, 1.1, 0);
    h.set_limp(true);
    w.bodies[h.first_body + Head].v = {1.3, 0.2, 0.7};
    for (int t = 0; t < 600; ++t) w.step();
    return w.hash();
}

static void determinism() {
    uint64_t a = run_hash(), b = run_hash();
    check::that(a == b, "the same start gives the same state, bit for bit");
    std::printf("      state digest %016llx\n", static_cast<unsigned long long>(a));
}

int main() {
    maths();
    pendulum();
    resting_and_sliding();
    limits_and_muscles();
    limp_body();
    determinism();
    return check::done();
}
