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

// Spinning by itself a sword keeps what it has.
static void spin() {
    double worst = 0, turn = 0;
    for (int k = 0; k < sword_count; ++k)
        for (double fast : {50.0, 200.0, 300.0}) {
            World w;
            w.params.gravity = {};
            Body s = make_sword(static_cast<Sword>(k));
            place(s, {0, 50, 0}, Q{});
            s.w = {3, fast, 3};
            int id = w.add_body(s);
            auto L = [&] {
                const Body& b = w.bodies[id];
                V3 l = unrotate(b.q, b.w);
                return rotate(b.q, V3{l.x / b.inv_inertia.x, l.y / b.inv_inertia.y, l.z / b.inv_inertia.z});
            };
            double e = w.kinetic_energy(), l = len(L());
            for (int t = 0; t < 240; ++t) w.step();
            worst = max2(worst, absd(w.kinetic_energy() / e - 1));
            turn = max2(turn, absd(len(L()) / l - 1));
        }
    check::that(worst < 0.01 && turn < 0.01, "a sword spinning at up to 300 rad/s keeps its energy and spin for a second", "off by %.4f and %.4f", worst, turn);
}

// Each substep a contact may take energy but never make it, and friction
// keeps to its share of the push, with everything spinning and overlapping.
static void many_clashes() {
    double gain = 0, cone = 0;
    int hits = 0, bad = 0;
    for (int i = 0; i < 1500; ++i) {
        Rng rng(9000 + i);
        World w;
        w.params.gravity = {};
        Body a = make_sword(static_cast<Sword>(i % 4)), b = make_sword(static_cast<Sword>(i / 4 % 4));
        auto any = [&] { return qexp(V3{rng.range(-2, 2), rng.range(-2, 2), rng.range(-2, 2)}); };
        place(a, {0, 50, 0}, any());
        place(b, {rng.range(-0.4, 0.4), 50 + rng.range(-0.4, 0.4), 0.4}, any());
        b.v = {0, 0, -rng.range(2, 25)};
        a.w = {rng.range(-20, 20), rng.range(-20, 20), rng.range(-20, 20)};
        b.w = {rng.range(-20, 20), rng.range(-20, 20), rng.range(-20, 20)};
        w.add_body(a);
        w.add_body(b);
        double e = w.kinetic_energy(), first = e;
        for (int t = 0; t < 60; ++t) {
            w.step();
            double now = w.kinetic_energy();
            if (!w.touches.empty()) {
                ++hits;
                if (now > e + 0.001 * first) ++bad;
                gain = max2(gain, (now - e) / first);
            }
            for (const auto& x : w.touches)
                if (x.impulse > 0.02) cone = max2(cone, len(x.rub) / x.impulse);
            e = now;
        }
    }
    check::that(hits > 300 && bad == 0, "in 1500 wild clashes no tick of contact makes energy", "at most %.5f of it, %.0f ticks over", gain, bad);
    check::that(cone < 0.185, "nor rubs harder than steel can", "%.3f of the push", cone);
}

// Weight resting on flesh and on a blade is carried, not swallowed.
static void leaning_weight() {
    double worst = 0, slip = 0;
    for (double force : {150.0, 800.0, 2000.0}) {
        World w;
        w.params.gravity = {};
        Body still, man;
        still.shapes.push_back({{-0.3, 0, 0}, {0.3, 0, 0}, 0.05});
        still.owner = 0;
        man.inv_mass = 1 / 30.0;
        man.inv_inertia = {1, 1, 1};
        man.shapes.push_back({{0, 0, -0.3}, {0, 0, 0.3}, 0.05});
        man.owner = 1;
        place(still, {0, 50, 0}, Q{});
        place(man, {0, 50.1, 0}, Q{});
        w.add_body(still);
        int id = w.add_body(man);
        w.bodies[id].force = {0, -force, 0};
        for (int t = 0; t < 480; ++t) w.step();
        worst = max2(worst, 50.1 - w.bodies[id].x.y);
    }
    check::that(worst < 0.001, "a man's weight on another is borne", "sinks %.4f m under 2000 N", worst);
    // A sword sliding flat over a fixed limb slows as fast as its friction says.
    World w;
    w.params.gravity = {};
    Body limb;
    limb.shapes.push_back({{0, 0, -0.3}, {0, 0, 0.3}, 0.05});
    limb.owner = 0;
    Body s = make_sword(Sword::Long);
    s.inv_inertia = {};
    place(limb, {0, 50, 0}, Q{});
    place(s, {0, 50.0525, 0}, from_axes({0, 1, 0}, {1, 0, 0}, {0, 0, -1}));
    s.v = {-2, 0, 0};
    w.add_body(limb);
    int id = w.add_body(s);
    w.bodies[id].force = {0, -10, 0};
    for (int t = 0; t < 24; ++t) w.step();
    double lost = 2 + w.bodies[id].v.x, due = w.params.steel_on_flesh * 10 * w.bodies[id].inv_mass * 0.1;
    slip = lost / due;
    check::that(slip > 0.95 && slip < 1.05, "a blade drawn over flesh is slowed by just the friction due", "%.3f of it", slip);
}

// A round bar brought up to a blade: it is met at the edge or at the flat,
// where they are, and pushed squarely off the flat wherever on it.
static void blade_shape() {
    auto met = [](V3 way, V3 aside, V3& n) {
        World w;
        w.params.gravity = {};
        Body s = make_sword(Sword::Great), bar;
        s.inv_mass = 0;
        s.inv_inertia = {};
        s.shapes.resize(1);
        const SwordDef& d = sword_def(Sword::Great);
        place(s, {0, 50, 0}, Q{});
        bar.inv_mass = 1;
        bar.inv_inertia = {1, 1, 1};
        bar.owner = 0;
        bar.shapes.push_back({{0, -0.05, 0}, {0, 0.05, 0}, 0.02});
        double y = 0.4 - d.balance;
        w.add_body(s);
        int id = w.add_body(bar);
        for (double g = 0.09; g > 0; g -= 0.0002) {
            place(w.bodies[id], V3{0, 50 + y, 0} + way * g + aside, Q{});
            w.bodies[id].v = w.bodies[id].w = {};
            w.step();
            if (!w.touches.empty() || len(w.bodies[id].x - (V3{0, 50 + y, 0} + way * g + aside)) > 1e-9) {
                n = w.touches.empty() ? V3{} : w.touches[0].n;
                return g - 0.02;
            }
        }
        return 0.0;
    };
    V3 n;
    const SwordDef& d = sword_def(Sword::Great);
    double half = lerp(d.width0, d.width1, 0.4 / d.blade);
    double edge = met({0, 0, -1}, {}, n), flat_on = met({1, 0, 0}, {}, n), off = met({1, 0, 0}, {0, 0, -0.012}, n);
    check::that(absd(edge - half - d.thick) < 0.0015, "a blade is met at its edge edge-on", "%.4f m from its middle, half-width %.4f", edge, half);
    check::that(absd(flat_on - d.thick) < 0.0015 && absd(off - d.thick) < 0.0015 && absd(n.x) > 0.99,
                "and at its flat flat-on, squarely, off its middle too", "%.4f m, %.4f off the middle", flat_on, off);
    // Standing on its edge a sword stands on its edge.
    World w;
    Body s = make_sword(Sword::Great);
    s.shapes.resize(1);
    s.inv_inertia = {};
    place(s, {0, 0.1, 0}, from_axes({1, 0, 0}, {0, 0, -1}, {0, 1, 0}));
    w.add_body(s);
    for (int t = 0; t < 240; ++t) w.step();
    double low = w.bodies[0].point(s.shapes[0].a + s.shapes[0].wide * s.shapes[0].half_a).y;
    check::that(low > -0.001 && low < 0.006, "the floor meets a blade's edge, not its middle", "edge %.4f m up", low);
}

// A fixed hand on a longsword's handle, pulled and turned.
static double held_for(V3 force, V3 torque, double close, double* slid = nullptr, double* rolled = nullptr) {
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
    if (rolled) *rolled = len(qlog(w.grips[0].rest * conj(g.rest)));
    return 1;
}

// With the sword's own ends to its handle: the cross and the pommel.
static bool keeps(Sword k, double along, double close) {
    World w;
    w.params.gravity = {};
    Body post;
    post.seg = HandR;
    post.owner = 0;
    int hand_id = w.add_body(post);
    w.bodies[hand_id].x = {0, 50, 0};
    Human h;  // Only its numbering is used.
    h.world = &w;
    h.first_body = hand_id - HandR;
    int id = give_sword(w, h, k);
    w.grips.resize(1);
    Grip& g = w.grips[0];
    g.pull = 380 * close; g.across = 650 * close; g.twist = 9 * close; g.lever = 24 * close;
    for (int t = 0; t < 240; ++t) {
        Body& b = w.bodies[id];
        V3 f = rotate(b.q, axis_y) * along;
        b.force = f;
        b.torque = cross(rotate(b.q, w.grips[0].at_weapon), f);
        w.step();
        if (!w.grips[0].on) return false;
    }
    return true;
}

static void ends_of_the_handle() {
    int thrust = 0, out = 0;
    for (int k = 0; k < sword_count; ++k) {
        thrust += keeps(static_cast<Sword>(k), -1200, 0.6);
        out += !keeps(static_cast<Sword>(k), 900, 1);
    }
    check::that(thrust == sword_count, "a thrust that lands with 1200 N does not drive the fist through the cross", "%.0f of 4 kept", thrust);
    check::that(out == sword_count, "but 900 N the other way drags the pommel out of it", "%.0f of 4", out);
    // A lost sword is an object like any other to the arm that held it.
    World w;
    w.params.gravity = {};
    Body arm;
    arm.owner = 0;
    arm.seg = ForearmR;
    arm.shapes.push_back({{0, -0.12, 0}, {0, 0.12, 0}, 0.036});
    place(arm, {0, 50, 0}, Q{});
    Body s = make_sword(Sword::Long);
    const SwordDef& d = sword_def(Sword::Long);
    Q q = from_to(axis_y, axis_x);
    place(s, V3{0, 50, 0.3} - rotate(q, V3{0, -0.15, 0} - d.com), q);
    s.v = {0, 0, -8};
    Body palm;
    palm.owner = 0;
    palm.seg = HandR;
    palm.x = {0, 49.7, 0};
    w.add_body(arm);
    Grip g;
    g.hand = w.add_body(palm);
    g.weapon = w.add_body(s);
    g.on = false;
    g.handle_shape = static_cast<int>(s.shapes.size()) - 2;
    w.grips.push_back(g);
    double push = 0;
    for (int t = 0; t < 24; ++t) { w.step(); for (const auto& e : w.touches) push += e.impulse; }
    check::that(push > 3, "a lost sword's handle meets the arm that held it", "%.1f N s", push);
}

// What fingers can do with a handle in the hand, and what they cannot.
static void fingers() {
    auto run = [](double load_twist, double pull_out, bool in_fingers, double& turned, double& drawn) {
        World w;
        w.params.gravity = {};
        Body post;
        post.seg = HandR;
        post.owner = 0;
        int hid = w.add_body(post);
        w.bodies[hid].x = {0, 50, 0};
        Human h;
        h.world = &w;
        h.first_body = hid - HandR;
        int id = give_sword(w, h, Sword::Long);
        w.grips.resize(1);
        Grip& g = w.grips[0];
        g.close = 0.4;
        g.pull = 152; g.across = 260; g.twist = 3.6; g.lever = 9.6;
        g.roll = in_fingers ? 0 : 3;
        const Q start = w.bodies[id].q;
        if (in_fingers) {
            g.in_fingers = true;
            w.bodies[id].x.x -= 0.05;
            g.at_weapon = unrotate(w.bodies[id].q, w.bodies[hid].point(g.at_hand) - w.bodies[id].x);
        }
        double was = w.bodies[id].x.x;
        for (int t = 0; t < 240; ++t) {
            Body& b = w.bodies[id];
            b.torque = rotate(b.q, axis_y) * -load_twist + cross(rotate(b.q, w.grips[0].at_weapon), V3{-pull_out, 0, 0});
            b.force = {-pull_out, 0, 0};
            w.step();
        }
        turned = len(qlog(w.bodies[id].q * conj(start)));
        drawn = w.bodies[id].x.x - was;
    };
    double free_turn, held_turn, d0, in0, in1, t0;
    run(0, 0, false, free_turn, d0);
    run(1.5, 0, false, held_turn, d0);
    check::that(free_turn > 1.5 && held_turn < 0.1, "fingers roll a loose handle round, but not against 1.5 N m", "%.2f and %.2f rad", free_turn, held_turn);
    run(0, 0, true, t0, in0);
    run(0, 200, true, t0, in1);
    check::that(in0 > 0.03 && in1 < 0.005, "and draw it into the palm, but not against 200 N", "%.3f and %.3f m", in0, in1);
    // Pressed into the palm it bears on bone; drawn out of it, on fingers.
    auto across = [](double x) {
        World w;
        w.params.gravity = {};
        Body post;
        post.seg = HandR;
        post.owner = 0;
        int hid = w.add_body(post);
        w.bodies[hid].x = {0, 50, 0};
        Human h;
        h.world = &w;
        h.first_body = hid - HandR;
        int id = give_sword(w, h, Sword::Long);
        w.grips.resize(1);
        Grip& g = w.grips[0];
        g.pull = 380; g.across = 650; g.twist = 9; g.lever = 24;
        for (int t = 0; t < 240; ++t) {
            Body& b = w.bodies[id];
            b.force = {x, 0, 0};
            b.torque = cross(rotate(b.q, w.grips[0].at_weapon), b.force);
            w.step();
            if (!w.grips[0].on) return false;
        }
        return true;
    };
    check::that(across(1500) && !across(-900), "1500 N into the palm is borne, 900 N out of it is not");
}

static void grips() {
    double s0 = 0, s1 = 0;
    check::that(held_for({0, 340, 0}, {}, 1, &s0) == 1 && s0 < 1e-3, "a full grip holds 340 N along the handle", "slid %.4f m", s0);
    check::that(held_for({0, 420, 0}, {}, 1) < 1, "but not 420 N", "gone in %.2f s", held_for({0, 420, 0}, {}, 1));
    check::that(held_for({0, 340, 0}, {}, 0.5) < 1, "and a loose one not 340 N", "gone in %.2f s", held_for({0, 340, 0}, {}, 0.5));
    check::that(held_for({}, {21, 0, 0}, 1) == 1, "it holds 21 N m levering at the blade");
    check::that(held_for({}, {28, 0, 0}, 1) < 1, "and is broken open by 28 N m", "in %.2f s", held_for({}, {28, 0, 0}, 1));
    double r0 = 0, r1 = 0;
    held_for({}, {0, 7, 0}, 1, nullptr, &r0);
    held_for({}, {0, 11, 0}, 1, nullptr, &r1);
    check::that(r0 < 0.01 && r1 > 0.5, "7 N m about the handle does not turn it in the fist, 11 N m does", "%.3f and %.1f rad", r0, r1);
    check::that(held_for({500, 0, 0}, {}, 1) == 1 && held_for({720, 0, 0}, {}, 1) < 1, "500 N across the handle is held, 720 N is not");
    double both = 0;
    bool stays = held_for({0, 300, 0}, {0, 7, 0}, 1, nullptr, &both) == 1;
    check::that((!stays || both > 0.5) && held_for({0, 300, 0}, {}, 1) == 1, "pulled at 300 N as well, 7 N m does turn it", "%.1f rad", both);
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

// The fingers work a slipped handle back to its place, but not against more
// than they can: not pressed hard into the palm, nor off a loaded cross.
static void worked_back() {
    // Pressed into the palm (or, `on_cross`, down on the fist) with so many
    // newtons for two seconds: how far it came back, m.
    auto run = [](double press, bool on_cross) {
        const SwordDef& d = sword_def(Sword::Long);
        World w;
        w.params.gravity = {};
        Body fixed;
        fixed.x = {0, 1.5, 0};
        const int H = w.add_body(fixed), S = w.add_body(make_sword(Sword::Long));
        Grip g;
        g.hand = H;
        g.weapon = S;
        g.at_hand = V3{-0.030, -0.028, 0};
        g.nominal_at = V3{0, d.lead, 0} - d.com;
        g.to_cross = -d.lead - 0.045;
        g.to_pommel = max2(d.grip_len + d.lead - 0.035, 0.005);
        g.at_weapon = g.nominal_at + V3{0, on_cross ? g.to_cross : -0.03, 0};
        g.rest = g.nominal = g.made = axis_angle(axis_x, -(half_pi + d.slant));
        g.axis = axis_y;
        g.close = 0.6;
        g.pull = 91; g.across = 156; g.twist = 2.2; g.lever = 5.8;  // As a hand has while it does this.
        g.seating = true;
        Body& b = w.bodies[S];
        b.q = g.rest;
        b.x = w.bodies[H].point(g.at_hand) - rotate(b.q, g.at_weapon);
        w.grips.push_back(g);
        const V3 from = b.x;
        double back = 0;
        for (int t = 0; t < 480; ++t) {
            Body& W = w.bodies[S];
            const V3 along = rotate(W.q, axis_y);
            V3 f = on_cross ? -along * press : normalize(V3{-1, 0, 0} + along * along.x) * -press;
            W.force = f;
            W.torque = cross(W.point(w.grips[0].at_weapon) - W.x, f);
            w.step();
            back = max2(back, on_cross ? dot(w.bodies[S].x - from, along) : 0.03 - len(w.grips[0].at_weapon - w.grips[0].nominal_at));
        }
        return back;
    };
    const double free = run(0, false), light = run(40, false), hard = run(300, false), harder = run(1000, false);
    check::that(free > 0.02 && light > 0.02, "a slipped handle is worked back in the fingers", "%.3f m in two seconds; %.3f m pressed with 40 N", free, light);
    check::that(hard < 0.001 && harder < 0.001, "but not while it is pressed hard into the palm", "%.4f m at 300 N, %.4f m at 1000 N", hard, harder);
    const double off = run(0, true), loaded = max2(run(300, true), run(3000, true));
    check::that(off > 0.005 && loaded < 0.0003, "nor is a loaded cross pushed off the fist", "%.4f m; %.4f m without load", loaded, off);
}

int main() {
    balance();
    steel_on_steel();
    steel_on_flesh();
    spin();
    many_clashes();
    leaning_weight();
    blade_shape();
    grips();
    fingers();
    worked_back();
    ends_of_the_handle();
    dropped();
    return check::done();
}
