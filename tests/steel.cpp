// Swords as bodies: their mass and balance, steel on steel, steel on flesh,
// and the grip. No controller here, only physics.
#include <cmath>

#include "check.hpp"
#include "weapon.hpp"

using namespace misura;

static void place(Body& b, V3 at, Q q) {
    b.x = at;
    b.q = b.q_prev = q;
    b.x_prev = at;
}

// Which side of one another two lines lie, as a signed distance, if they
// cross within both (seen along their common normal); 0 if they do not.
static double side(const Body& a, const Capsule& ca, const Body& b, const Capsule& cb) {
    V3 p = a.point(ca.a), u = a.point(ca.b) - p, q = b.point(cb.a), v = b.point(cb.b) - q, n = cross(u, v), d = q - p;
    double nn = len2(n);
    if (nn < 1e-6) return 0;
    double s = dot(cross(d, v), n) / nn, t = dot(cross(d, u), n) / nn;
    if (s < 0.02 || s > 0.98 || t < 0.02 || t > 0.98) return 0;
    return dot(d, n) / dsqrt(nn);
}
// Watches two bodies' first shapes (or all of the second's) for passing through.
struct Watch {
    double was[8] = {};
    bool through = false;
    void look(const Body& a, const Body& b, int pieces) {
        for (int i = 0; i < pieces; ++i) {
            double now = side(a, a.shapes[0], b, b.shapes[i]);
            if (now * was[i] < 0) through = true;
            was[i] = now;
        }
    }
};

static void balance() {
    // What surviving swords of each kind weigh and where they balance.
    const double kg[sword_count][2] = {{1.1, 1.6}, {1.0, 1.4}, {0.7, 1.0}, {2.0, 3.2}};
    const double at[sword_count][2] = {{0.08, 0.15}, {0.07, 0.15}, {0.14, 0.24}, {0.10, 0.20}};
    for (int k = 0; k < sword_count; ++k) {
        const SwordDef& d = sword_def(static_cast<Sword>(k));
        char what[96];
        std::snprintf(what, sizeof what, "the %s has a real one's weight and balance", d.name);
        check::that(d.mass > kg[k][0] && d.mass < kg[k][1] && d.balance > at[k][0] && d.balance < at[k][1], what,
                    "%.2f kg, %.3f m from the cross", d.mass, d.balance);
    }
}

// Two swords crossed in the air, no gravity: one comes down on the other.
struct Clash {
    double before, after, rub, push;
    V3 rel;       // Speed of the struck blade away from the other afterwards.
    bool crossed;
    double momentum;
};
static Clash clash(double speed, double turn, double slide, double at_a = 0.45, double at_b = 0.45) {
    World w;
    w.params.gravity = {};
    Body a = make_sword(Sword::Long), b = make_sword(Sword::Long);
    double ca = sword_def(Sword::Long).balance;
    // One lies along -Z, its flat or edge up; the other along X above it.
    Q qa = from_to(axis_y, V3{0, 0, -1}), qb = axis_angle(axis_y, turn) * from_to(axis_y, V3{1, 0, 0});
    place(a, rotate(qa, V3{0, ca - at_a, 0}) + V3{0, 50, 0}, qa);
    place(b, rotate(qb, V3{0, ca - at_b, 0}) + V3{0, 50.1, 0}, qb);
    b.v = V3{0, -speed, 0} + rotate(qb, axis_y) * slide;
    int ia = w.add_body(a), ib = w.add_body(b);
    Clash r{};
    r.before = w.kinetic_energy();
    V3 p0 = w.bodies[ia].v * w.bodies[ia].mass() + w.bodies[ib].v * w.bodies[ib].mass();
    int end = static_cast<int>(240 * (0.1 / speed + 0.06));
    Watch see;
    for (int t = 0; t < end; ++t) {
        w.step();
        see.look(w.bodies[ia], w.bodies[ib], 1);
        for (const auto& e : w.touches) { r.push += e.impulse; r.rub += len(e.rub); }
    }
    r.after = w.kinetic_energy();
    V3 p1 = w.bodies[ia].v * w.bodies[ia].mass() + w.bodies[ib].v * w.bodies[ib].mass();
    r.momentum = len(p1 - p0);
    r.crossed = see.through;
    return r;
}

static void steel_on_steel() {
    int through = 0, gained = 0, stuck = 0, n = 0;
    double worst = 0, cone = 0, drift = 0;
    for (int i = 0; i < 60; ++i) {
        Rng rng(100 + i);
        double v = rng.range(1, 40), slide = rng.range(-1, 1) * min2(v, 8);
        Clash c = clash(v, rng.range(-0.8, 0.8), slide, rng.range(0.2, 0.8), rng.range(0.2, 0.8));
        ++n;
        through += c.crossed || c.push <= 0;
        gained += c.after > c.before * 1.0001;
        worst = max2(worst, c.after / c.before);
        cone = max2(cone, c.push > 0 ? c.rub / c.push : 0);
        drift = max2(drift, c.momentum);
        stuck += c.after < 1e-6;
    }
    check::that(through == 0, "no blade passes through another, up to 40 m/s", "%.0f of %.0f did", through, n);
    check::that(gained == 0, "a clash never makes energy", "at most %.3f of it is left", worst);
    check::that(cone < 0.19, "blades rub no harder than steel does", "friction %.3f of the push", cone);
    check::that(drift < 1e-6, "and what one loses the other gets", "%.1e N s astray", drift);

    // Not sticky: resting together, one is drawn away and the other stays.
    World w;
    w.params.gravity = {};
    Body a = make_sword(Sword::Long), b = make_sword(Sword::Long);
    double ca = sword_def(Sword::Long).balance;
    Q qa = from_to(axis_y, V3{0, 0, -1}), qb = from_to(axis_y, V3{1, 0, 0});
    place(a, rotate(qa, V3{0, ca - 0.4, 0}) + V3{0, 50, 0}, qa);
    place(b, rotate(qb, V3{0, ca - 0.4, 0}) + V3{0, 50.04, 0}, qb);
    b.v = {0, -0.4, 0};
    int ia = w.add_body(a), ib = w.add_body(b);
    for (int t = 0; t < 60; ++t) w.step();
    for (int i : {ia, ib}) w.bodies[i].v = w.bodies[i].w = {};
    for (int t = 0; t < 24; ++t) { w.bodies[ib].force = {0, 4, 0}; w.step(); }
    check::that(len(w.bodies[ia].v) < 1e-6 && w.bodies[ib].v.y > 0.2, "a blade drawn off another is not held by it", "the other moves %.1e m/s",
                len(w.bodies[ia].v));
}

// A blade against a limb-sized cylinder of flesh, edge or flat first.
static void steel_on_flesh() {
    int through = 0, gained = 0;
    double cone = 0;
    for (int i = 0; i < 40; ++i) {
        Rng rng(500 + i);
        World w;
        w.params.gravity = {};
        Body limb;
        limb.inv_mass = 1 / 4.0;
        limb.inv_inertia = {20, 80, 20};
        limb.shapes.push_back({{0, -0.2, 0}, {0, 0.2, 0}, 0.045});
        limb.owner = 0;
        limb.seg = ThighR;
        place(limb, {0, 50, 0}, Q{});
        Body s = make_sword(static_cast<Sword>(i % sword_count));
        // Along X, coming from +Z.
        Q q = axis_angle(axis_x, rng.range(-pi, pi)) * from_to(axis_y, V3{1, 0, 0});
        place(s, V3{rng.range(-0.4, -0.1), 50, 0.3}, q);
        s.v = {0, 0, -rng.range(1, 30)};
        int il = w.add_body(limb), is = w.add_body(s);
        double before = w.kinetic_energy(), push = 0, rub = 0;
        double speed = -s.v.z;
        Watch see;
        for (int t = 0; t < static_cast<int>(240 * (0.35 / speed + 0.04)); ++t) {
            w.step();
            see.look(w.bodies[il], w.bodies[is], s.shapes.size() > 5 ? 4 : 1);
            for (const auto& e : w.touches) { push += e.impulse; rub += len(e.rub); }
        }
        through += push <= 0 || see.through;
        gained += w.kinetic_energy() > before * 1.0001;
        if (push > 0) cone = max2(cone, rub / push);
    }
    check::that(through == 0, "a blade that meets a limb is stopped by it, up to 30 m/s", "%.0f of 40 went through", through);
    check::that(gained == 0 && cone < 0.36, "without energy from nowhere, and with fair friction", "%.0f gained, friction %.2f", gained, cone);
}

// A fixed hand on a longsword's handle, pulled and turned.
static double held_for(V3 force, V3 torque, double close, double* slid = nullptr) {
    World w;
    w.params.gravity = {};
    Body post;
    post.seg = HandR;
    post.owner = 0;
    Body s = make_sword(Sword::Long);
    const SwordDef& d = sword_def(Sword::Long);
    Grip g;
    g.hand = w.add_body(post);
    g.at_weapon = g.nominal_at = V3{0, d.lead, 0} - d.com;
    g.axis = axis_y;
    g.pull = 380 * close; g.across = 650 * close; g.twist = 9 * close; g.lever = 24 * close;
    place(s, -g.at_weapon, Q{});
    s.x.y += 1.5;
    w.bodies[0].x = {0, 1.5, 0};
    g.weapon = w.add_body(s);
    w.grips.push_back(g);
    // The push acts at the handle, so that it is a push and no lever.
    for (int t = 0; t < 240; ++t) {
        Body& b = w.bodies[g.weapon];
        b.force = force;
        b.torque = torque + cross(rotate(b.q, g.at_weapon), force);
        w.step();
        if (!w.grips[0].on) return t / 240.0;
    }
    if (slid) *slid = len(w.grips[0].at_weapon - g.at_weapon);
    return 1;
}

static void grips() {
    double s0 = 0, s1 = 0;
    check::that(held_for({0, 340, 0}, {}, 1, &s0) == 1 && s0 < 1e-3, "a full grip holds 340 N along the handle", "slid %.4f m", s0);
    check::that(held_for({0, 420, 0}, {}, 1) < 1, "but not 420 N", "gone in %.2f s", held_for({0, 420, 0}, {}, 1));
    check::that(held_for({0, 340, 0}, {}, 0.5) < 1, "and a loose one not 340 N", "gone in %.2f s", held_for({0, 340, 0}, {}, 0.5));
    check::that(held_for({}, {21, 0, 0}, 1) == 1, "it holds 21 N m levering at the blade");
    check::that(held_for({}, {28, 0, 0}, 1) < 1, "and is broken open by 28 N m", "in %.2f s", held_for({}, {28, 0, 0}, 1));
    held_for({0, 0, 100}, {}, 1, &s1);
    check::that(s1 < 1e-3, "pushed sideways within its strength it does not creep", "%.4f m", s1);
}

static void dropped() {
    for (int k = 0; k < sword_count; ++k) {
        World w;
        Body s = make_sword(static_cast<Sword>(k));
        place(s, {0, 1.2, 0}, axis_angle(normalize({1, 0.3, 0.6}), 1.1));
        int id = w.add_body(s);
        double top = 0, e0 = 0;
        for (int t = 0; t < 240 * 6; ++t) {
            w.step();
            if (t == 239) e0 = w.kinetic_energy();
            if (t > 1200) top = max2(top, len(w.bodies[id].v));
        }
        (void)e0;
        char what[96];
        std::snprintf(what, sizeof what, "a dropped %s falls and lies still", sword_def(static_cast<Sword>(k)).name);
        check::that(w.bodies[id].x.y < 0.12 && w.bodies[id].x.y > 0 && top < 0.02, what, "%.3f m up, moving %.4f m/s", w.bodies[id].x.y, top);
    }
}

int main() {
    balance();
    steel_on_steel();
    steel_on_flesh();
    grips();
    dropped();
    return check::done();
}
