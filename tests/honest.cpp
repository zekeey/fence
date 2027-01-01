// Physics decides: nothing may come from nothing. Each check here was once a
// fault: muscles giving more than they have, friction beyond the cone, an end
// stop or an overlap turned into speed.
#include <cmath>

#include "check.hpp"
#include "human.hpp"

using namespace misura;

static Body ball(double m, double r, V3 at) {
    Body b;
    b.x = at;
    b.inv_mass = 1 / m;
    double I = 0.4 * m * r * r;
    b.inv_inertia = {1 / I, 1 / I, 1 / I};
    b.shapes.push_back({{0, 0, 0}, {0, 0, 0}, r});
    return b;
}

static void muscle_caps() {
    // A wheel of 1 kg m^2 on a fixed post, muscle peak 100 N m, top speed 10 rad/s.
    auto torque = [](double start, V3 ff, double kd, double target_w, double kp) {
        World w;
        w.params.gravity = {};
        Body post, wheel;
        wheel.inv_mass = 1;
        wheel.inv_inertia = {1, 1, 1};
        wheel.w = {start, 0, 0};
        Joint J;
        J.a = w.add_body(post);
        J.b = w.add_body(wheel);
        J.limits = false;
        J.def.damping = 0;
        J.def.torque_pos = J.def.torque_neg = {100, 100, 100};
        J.def.speed = {10, 10, 10};
        J.drive.torque_ff = ff;
        J.drive.kd = {kd, 0, 0};
        J.drive.kp = {kp, 0, 0};
        J.drive.target = axis_angle(axis_x, 1.0);
        J.drive.target_w = {target_w, 0, 0};
        w.add_joint(J);
        w.step();
        return (w.bodies[1].w.x - start) * 240;
    };
    check::that(torque(0, {1000, 0, 0}, 1000, 20, 5000) < 101, "feed-forward, servo and damping share one peak torque", "%.1f of 100 N m",
                torque(0, {1000, 0, 0}, 1000, 20, 5000));
    check::that(absd(torque(20, {1000, 0, 0}, 0, 0, 0)) < 1, "past its top speed a muscle gives nothing by feed-forward", "%.1f N m",
                torque(20, {1000, 0, 0}, 0, 0, 0));
    check::that(absd(torque(15, {}, 1000, 40, 0)) < 1, "nor by driving toward a faster target", "%.1f N m", torque(15, {}, 1000, 40, 0));
    double brake = -torque(5, {-1000, 0, 0}, 0, 0, 0);
    check::that(brake > 125 && brake < 131, "braking, it holds up to 1.3 times its peak", "%.1f N m", brake);
}

static void shoulder_stop() {
    BodyPlan plan = make_body_plan();
    Rng rng(5);
    double worst = 0;
    int gained = 0;
    for (int trial = 0; trial < 1500; ++trial) {
        World w;
        w.params.gravity = {};
        Body clav, arm;
        clav.x = plan.seg[ClavR].com;
        const SegmentDef& s = plan.seg[UpperArmR];
        arm.inv_mass = 1 / s.mass;
        arm.inv_inertia = {1 / s.inertia.x, 1 / s.inertia.y, 1 / s.inertia.z};
        V3 a{rng.range(s.j.lo.x, s.j.hi.x), rng.range(s.j.lo.y, s.j.hi.y), rng.range(s.j.lo.z, s.j.hi.z)};
        if (a.x * a.x + a.z * a.z > sqr(149 * deg)) continue;
        arm.q = joint_rotation(a);
        Joint J;
        J.a = w.add_body(clav);
        J.def = s.j;
        J.ra = s.joint - clav.x;
        J.rb = plan.anchor_child(UpperArmR);
        J.drive.on = false;
        arm.x = s.joint - rotate(arm.q, J.rb);
        arm.w = {rng.range(-5, 5), rng.range(-5, 5), rng.range(-5, 5)};
        arm.v = cross(arm.w, rotate(arm.q, J.rb) * -1.0);
        J.b = w.add_body(arm);
        w.add_joint(J);
        double e0 = w.kinetic_energy();
        for (int t = 0; t < 480; ++t) {
            w.step();
            double g = w.kinetic_energy() - e0;
            worst = max2(worst, g);
            if (g > 0.05) { ++gained; break; }
        }
    }
    // It was 430 J. What is left is the solver's own error under a hard stop.
    check::that(worst < 1.0, "a limp arm gains no speed from the shoulder's end stop", "%.0f of 1500 gained over 0.05 J; worst %.3f J", gained, worst);
}

static void floor_contacts() {
    {
        World w;
        int i = w.add_body(ball(2, 0.1, {0, 0.1, 0}));
        for (int t = 0; t < 240; ++t) {
            w.bodies[i].force = {20, -800, 0};
            w.step();
        }
        check::that(absd(w.bodies[i].v.x - 7.14) < 0.3, "a pushed ball rolls under a heavy load", "%.2f m/s, ideal 7.14", w.bodies[i].v.x);
        check::that(absd(w.bodies[i].x.x - 3.57) < 0.2, "and goes as far as its speed says", "%.2f m, ideal 3.57", w.bodies[i].x.x);
    }
    // A block landing at 3 m/s down and 8 m/s sideways, from slightly
    // different heights: always the same push, always sliding friction.
    double least = 1e9, most = 0, mu_lo = 1e9, mu_hi = 0;
    for (double gap : {0.0, 0.0003, 0.0005, 0.001, 0.0015}) {
        World w;
        Body b = ball(2, 0.1, {0, 0.1 + gap, 0});
        b.inv_inertia = {};
        b.v = {8, -3, 0};
        int i = w.add_body(b);
        w.step();
        double push = w.bodies[i].floor_force / 240, lost = (8 - w.bodies[i].v.x) * 2;
        least = min2(least, push); most = max2(most, push);
        mu_lo = min2(mu_lo, lost / push); mu_hi = max2(mu_hi, lost / push);
    }
    check::that(least > 5.9 && most < 6.3, "a landing is felt the same whatever moment of the step it falls in", "%.2f to %.2f N s, true 6.1", least, most);
    check::that(mu_lo > 0.66 && mu_hi < 0.74, "and slides with dynamic friction, no more", "%.2f to %.2f, set 0.70", mu_lo, mu_hi);
    {
        World w;
        Body b = ball(2, 0.1, {0, 0.1, 0});
        b.inv_inertia = {};
        b.v = {4.5, -3, 0};
        int i = w.add_body(b);
        double push = 0;
        for (int t = 0; t < 4; ++t) { w.step(); push += w.bodies[i].floor_force / 240; }
        double mu = (4.5 - w.bodies[i].v.x) * 2 / push;
        check::that(mu < 0.86, "a hard landing grips no more than static friction", "%.2f of 0.85", mu);
    }
    double rise = 0;
    for (double deep : {0.001, 0.005, 0.02}) {
        World w;
        int i = w.add_body(ball(2, 0.1, {0, 0.1 - deep, 0}));
        for (int t = 0; t < 240; ++t) { w.step(); rise = max2(rise, w.bodies[i].x.y - 0.1); }
    }
    check::that(rise < 0.001, "a body started inside the floor is lifted out, not launched", "rose %.4f m", rise);
}

static void whole_body_friction() {
    // Limp falls: the floor's sideways push on the whole body over a tick.
    double worst = 0, jump = 0;
    Rng rng(3);
    for (int k = 0; k < 24; ++k) {
        World w;
        Human h = Human::spawn(w, make_body_plan(), {}, 0, 0);
        h.set_limp(true);
        for (int i = 0; i < seg_count; ++i) h.b(i).v = {rng.range(-1, 1), rng.range(-0.5, 0.5), rng.range(-1, 1)};
        V3 p0 = h.com_velocity() * h.mass();
        auto energy = [&] { double e = w.kinetic_energy(); for (auto& b : w.bodies) e += b.mass() * 9.81 * b.x.y; return e; };
        double e0 = energy();
        for (int t = 0; t < 600; ++t) {
            w.step();
            V3 p = h.com_velocity() * h.mass();
            double N = 0;
            for (auto& b : w.bodies) N += b.floor_force;
            if (N > 300) worst = max2(worst, len(flat(p - p0)) * 240 / N);
            p0 = p;
            double e = energy();
            jump = max2(jump, e - e0);
            e0 = e;
        }
    }
    check::that(worst < 0.87, "in a fall the floor never grips beyond its friction", "worst %.2f, limit 0.85", worst);
    // It was 1900 J. The rest is solver error as limbs slam into stops and
    // floor: under 2% of the 700 J or so of a fall.
    check::that(jump < 14, "and a limp body gains next to nothing", "worst %.2f J in a tick", jump);
}

int main() {
    muscle_caps();
    shoulder_stop();
    floor_contacts();
    whole_body_friction();
    return check::done();
}
