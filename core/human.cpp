// See human.hpp.
#include "human.hpp"

#include <algorithm>

namespace misura {

Human Human::spawn(World& w, const BodyPlan& plan, V3 at, double yaw, int id) {
    Human h;
    h.world = &w;
    h.plan = plan;
    h.id = id;
    h.limb_strength.fill(1);
    Q qy = yaw_q(yaw);
    h.first_body = static_cast<int>(w.bodies.size());
    for (int i = 0; i < seg_count; ++i) {
        const SegmentDef& s = plan.seg[i];
        Body b;
        b.x = at + rotate(qy, s.com);
        b.q = qy;
        b.inv_mass = 1 / s.mass;
        b.inv_inertia = {1 / s.inertia.x, 1 / s.inertia.y, 1 / s.inertia.z};
        b.shapes = s.shapes;
        b.owner = id;
        b.seg = i;
        w.add_body(b);
    }
    h.first_joint = static_cast<int>(w.joints.size());
    for (int i = 1; i < seg_count; ++i) {
        Joint J;
        J.a = h.first_body + plan.seg[i].parent;
        J.b = h.first_body + i;
        J.ra = plan.anchor_parent(i);
        J.rb = plan.anchor_child(i);
        J.def = plan.seg[i].j;
        w.add_joint(J);
    }
    return h;
}

namespace {
// Everything the body carries itself with: its segments, and each weapon in
// its hands, once.
template <class F> void each_part(const Human& h, F f) {
    for (int i = 0; i < seg_count; ++i) f(h.b(i));
    int a = h.holds(0), b = h.holds(1);
    if (a >= 0) f(h.world->bodies[a]);
    if (b >= 0 && b != a) f(h.world->bodies[b]);
}
}  // namespace

int Human::holds(int side) const {
    for (const auto& g : world->grips)
        if (g.on && !g.on_blade && g.hand == first_body + hand(side)) return g.weapon;  // (Not another man's blade he has hold of.)
    return -1;
}

double Human::mass() const {
    double m = 0;
    each_part(*this, [&](const Body& p) { m += p.mass(); });
    return m;
}

V3 Human::com() const {
    V3 s{};
    double m = 0;
    each_part(*this, [&](const Body& p) { s += p.x * p.mass(); m += p.mass(); });
    return s / m;
}

V3 Human::com_velocity() const {
    V3 s{};
    double m = 0;
    each_part(*this, [&](const Body& p) { s += p.v * p.mass(); m += p.mass(); });
    return s / m;
}

void Human::refresh() {
    fatigue.fill(0);
    vigor = 1;
    limb_strength.fill(1);
    limp = false;
    for (int i = 1; i < seg_count; ++i) {
        j(i).drive = Drive{};
        j(i).rel_w = {};
    }
    for (auto& g : world->grips) {
        if (g.hand < first_body || g.hand >= first_body + seg_count) continue;
        Grip fresh;
        g.close = fresh.close;
        g.pull = fresh.pull; g.across = fresh.across; g.twist = fresh.twist; g.lever = fresh.lever;
        g.strain = 0;
        g.nominal = g.rest = g.made;
        g.at_weapon = g.nominal_at;
        g.free_for = 9;
        g.roll = g.rolling = 0;
        g.in_fingers = false;
    }
}

void Human::place_held(Grip& g) {
    const Body& H = world->bodies[g.hand];
    Body& W = world->bodies[g.weapon];
    g.at_weapon = g.nominal_at;
    g.rest = g.nominal;
    W.q = qnormalize(H.q * g.rest);
    W.x = H.point(g.at_hand) - rotate(W.q, g.at_weapon);
    W.w = H.w;
    W.v = H.velocity_at(W.x);
    world->forget_contacts(g.weapon, 1);
}

int Human::support_points(SupportPoint* out, int max, double tolerance) const {
    int n = 0;
    for (int i = 0; i < seg_count; ++i) {
        const Body& bd = b(i);
        for (const auto& c : bd.shapes) {
            for (const V3* e : {&c.a, &c.b}) {
                V3 p = bd.point(*e);
                if (p.y - c.r > tolerance) continue;
                if (n < max) out[n++] = {{p.x, 0, p.z}, i};
            }
        }
    }
    return n;
}

void Human::update_muscles(double dt) {
    for (int i = 1; i < seg_count; ++i) {
        Joint& J = j(i);
        double e = min2(1, max2(J.drive.effort.x, max2(J.drive.effort.y, J.drive.effort.z)));
        // Holding on tires the fingers, hanging on more.
        for (const auto& g : world->grips)
            if (g.on && !limp && g.hand == first_body + plan.seg[i].parent && (i == FingersR || i == FingersL))
                e = max2(e, g.close * (0.3 + 0.7 * min2(1, g.strain)));
        double F = fatigue[i];
        // A muscle held at its utmost has lost half of what it can lose in some
        // 20 s; rest restores it at much the same pace. A fully spent muscle keeps a little over half its torque.
        F += dt * (0.03 * e * e * (1 - F) - 0.05 * (1 - e) * F);
        fatigue[i] = clamp(F, 0, 1);
        double s = limp ? 0 : vigor * limb_strength[i] * (1 - 0.45 * fatigue[i]);
        J.drive.strength = {s, s, s};
        J.drive.on = !limp;
    }
    // A fist is as strong as the fingers that close it, and the forearm that
    // moves them.
    for (auto& g : world->grips) {
        for (int s = 0; s < 2; ++s) {
            if (g.hand != first_body + hand(s)) continue;
            double F = fatigue[fingers(s)];
            double force = limp ? clings ? 3 : 0 : clamp(g.close, 0, 1) * vigor * limb_strength[fingers(s)] * limb_strength[hand(s)] *
                                          limb_strength[forearm(s)] * (1 - 0.45 * F);
            if (g.fast && !limp) force = max2(force, 0.3);  // (He clings to it with what he has.)
            g.pull = 380 * force;    // A fist round a handle: some 40 kg along it,
            g.across = 650 * force;  // more across it,
            g.twist = 9 * force;     // less against turning in it,
            g.lever = 24 * force;    // and across the palm by its breadth.
            // Flat steel between fingers that dare not close hard on its edges.
            if (g.on_blade) { g.pull *= 0.4; g.across *= 0.6; g.twist *= 0.8; g.lever *= 0.5; }
            if (g.seating) { g.pull *= 0.4; g.across *= 0.4; g.twist *= 0.4; g.lever *= 0.4; }
            if (g.in_fingers) { g.pull *= 0.3; g.across *= 0.3; g.twist *= 0.3; g.lever *= 0.3; }
        }
    }
}

void Human::set_limp(bool on) {
    limp = on;
    for (int i = 1; i < seg_count; ++i) j(i).drive.on = !on;
}

void Human::pose(const std::array<V3, seg_count>& angles, V3 pelvis_xz, double yaw) {
    world->forget_contacts(first_body, seg_count);
    // Segments are listed parent before child, so one pass suffices.
    Body& root = b(Pelvis);
    root.q = yaw_q(yaw);
    root.x = {pelvis_xz.x, plan.seg[Pelvis].com.y, pelvis_xz.z};
    for (int i = 1; i < seg_count; ++i) {
        const Body& par = b(plan.seg[i].parent);
        Joint& J = j(i);
        Q rel = joint_rotation(angles[i], J.def.twist);
        Body& c = b(i);
        c.q = qnormalize(par.q * rel);
        V3 anchor = par.point(J.ra);
        c.x = anchor - rotate(c.q, J.rb);
        J.drive.target = rel;
    }
    double low = 1e9;
    for (int i = 0; i < seg_count; ++i)
        for (const auto& c : b(i).shapes)
            for (const V3* e : {&c.a, &c.b}) low = min2(low, b(i).point(*e).y - c.r);
    for (int i = 0; i < seg_count; ++i) {
        b(i).x.y -= low;
        b(i).v = {};
        b(i).w = {};
    }
    for (auto& g : world->grips)
        if (g.on_blade && (g.hand == first_body + HandL || g.hand == first_body + HandR)) g.on = false;
    for (auto& g : world->grips)
        if (g.on && g.hand == first_body + HandR) place_held(g);
        else if (g.on && g.hand == first_body + HandL && holds(0) != g.weapon) place_held(g);
}

int hull_2d(const V3* in, int n, V3* out) {
    if (n <= 0) return 0;
    V3 pts[256];
    n = n > 256 ? 256 : n;
    std::copy(in, in + n, pts);
    std::sort(pts, pts + n, [](const V3& a, const V3& b) { return a.x < b.x || (a.x == b.x && a.z < b.z); });
    auto cr = [](const V3& o, const V3& a, const V3& b) {
        return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x);
    };
    int k = 0;
    V3 h[512];
    for (int i = 0; i < n; ++i) {
        while (k >= 2 && cr(h[k - 2], h[k - 1], pts[i]) <= 0) --k;
        h[k++] = pts[i];
    }
    for (int i = n - 2, t = k + 1; i >= 0; --i) {
        while (k >= t && cr(h[k - 2], h[k - 1], pts[i]) <= 0) --k;
        h[k++] = pts[i];
    }
    int m = k > 1 ? k - 1 : k;
    for (int i = 0; i < m; ++i) out[i] = h[i];
    return m;
}

double polygon_distance(const V3* poly, int n, const V3& p, V3* nearest) {
    if (n <= 0) return 1e9;
    V3 q{p.x, 0, p.z};
    if (n == 1) {
        if (nearest) *nearest = poly[0];
        return len(flat(q - poly[0]));
    }
    double best = 1e18;
    V3 bp = poly[0];
    bool inside = n >= 3;
    for (int i = 0; i < n; ++i) {
        V3 a = flat(poly[i]), b = flat(poly[(i + 1) % n]);
        V3 ab = b - a;
        double t = clamp(dot(q - a, ab) / max2(dot(ab, ab), 1e-12), 0, 1);
        V3 c = a + ab * t;
        double d = len(q - c);
        if (d < best) { best = d; bp = c; }
        double crs = ab.x * (q.z - a.z) - ab.z * (q.x - a.x);
        if (crs < 0) inside = false;
    }
    if (nearest) *nearest = bp;
    return inside ? -best : best;
}

}  // namespace misura
