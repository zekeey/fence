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

V3 Human::com() const {
    V3 s{};
    double m = 0;
    for (int i = 0; i < seg_count; ++i) {
        double mi = b(i).mass();
        s += b(i).x * mi;
        m += mi;
    }
    return s / m;
}

V3 Human::com_velocity() const {
    V3 s{};
    double m = 0;
    for (int i = 0; i < seg_count; ++i) {
        double mi = b(i).mass();
        s += b(i).v * mi;
        m += mi;
    }
    return s / m;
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
        double F = fatigue[i];
        // Hard work tires a muscle over some seconds; rest restores it more
        // slowly. A fully spent muscle keeps a little over half its torque.
        F += dt * (0.10 * e * e * (1 - F) - 0.05 * (1 - e) * F);
        fatigue[i] = clamp(F, 0, 1);
        double s = limp ? 0 : vigor * limb_strength[i] * (1 - 0.45 * fatigue[i]);
        J.drive.strength = {s, s, s};
        J.drive.on = !limp;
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
