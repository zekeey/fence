#include "weapon.hpp"

namespace misura {
namespace {

// Masses and lengths are those of surviving pieces of each kind, in round figures.
SwordDef defs[sword_count] = {
    {"longsword", 0.93, 0.80, 0.90, 0.024, 0.009, 0.0025, 0, 0.16, 0.10, false, 0.25, 0.06, 0.014, 0.36, 0.024, -0.055, -0.165, 35 * deg},
    {"rapier", 1.04, 0.48, 0.80, 0.011, 0.005, 0.0028, 0, 0.32, 0.055, true, 0.11, 0.04, 0.013, 0.28, 0.022, -0.055, 0, 50 * deg},
    {"scimitar", 0.80, 0.60, 0.70, 0.018, 0.013, 0.0022, 0.09, 0.10, 0.07, false, 0.12, 0.05, 0.014, 0.10, 0.018, -0.055, 0, 35 * deg},
    {"greatsword", 1.22, 1.60, 0.90, 0.027, 0.011, 0.0030, 0, 0.35, 0.16, false, 0.42, 0.12, 0.016, 0.55, 0.028, -0.06, -0.24, 30 * deg},
};

// Mass, centre and inertia, part by part.
void work_out(SwordDef& d) {
    double L = d.blade, k = d.taper, line = d.blade_mass / (L * (1 - k / 2));
    double gm = d.grip_mass, pm = d.pommel_mass, py = -d.grip_len - d.pommel_r;
    d.mass = d.blade_mass + d.guard_mass + gm + pm;
    // A blade of line density line * (1 - k y / L), curved back as (y / L)^2.
    double my = line * L * L * (0.5 - k / 3), mz = line * L * d.curve * (1.0 / 3 - k / 4);
    double yy = line * L * L * L * (1.0 / 3 - k / 4), zz = line * L * d.curve * d.curve * (0.2 - k / 6);
    my += -gm * d.grip_len / 2 + pm * py;
    yy += gm * d.grip_len * d.grip_len / 3 + pm * py * py;
    double g2 = d.guard_mass * d.guard_half * d.guard_half / 3;
    double gx = d.cup ? g2 : 0, gz = g2;
    d.balance = my / d.mass;
    d.com = {0, d.balance, mz / d.mass};
    zz -= d.mass * d.com.z * d.com.z;
    yy -= d.mass * d.com.y * d.com.y;
    double wide = d.blade_mass * sqr(d.width0 + d.width1) / 12, round = pm * sqr(d.pommel_r) * 0.4;
    d.inertia = {yy + zz + gz + wide + round, zz + gx + gz + wide + round + gm * sqr(d.grip_r) / 2, yy + gx + round};
}

// The blade lies in the hand from the heel of the palm to the thumb, with
// its edge the way the knuckles face.
Q in_hand(const SwordDef& d) { return axis_angle(axis_x, -(half_pi + d.slant)); }
V3 fist(int side) { return {side ? 0.030 : -0.030, -0.028, 0}; }
V3 mirror_v(const V3& v) { return {-v.x, v.y, v.z}; }
int arm_segment(int side, int k) { return (side ? ClavL : ClavR) + k; }
Q mirror_q(const Q& q) { return {q.w, q.x, -q.y, -q.z}; }

}  // namespace

const SwordDef& sword_def(Sword s) {
    static const bool ready = [] {
        for (auto& d : defs) work_out(d);
        return true;
    }();
    (void)ready;
    return defs[static_cast<int>(s)];
}

Body make_sword(Sword s) {
    const SwordDef& d = sword_def(s);
    Body b;
    b.steel = true;
    b.friction = 0.35;
    b.inv_mass = 1 / d.mass;
    b.inv_inertia = {1 / d.inertia.x, 1 / d.inertia.y, 1 / d.inertia.z};
    // The blade, first: one straight piece, or a few along a curve.
    int pieces = d.curve > 0 ? 4 : 1;
    for (int i = 0; i < pieces; ++i) {
        double u0 = static_cast<double>(i) / pieces, u1 = static_cast<double>(i + 1) / pieces;
        Capsule c;
        c.a = V3{0, u0 * d.blade, d.curve * u0 * u0} - d.com;
        c.b = V3{0, u1 * d.blade, d.curve * u1 * u1} - d.com;
        c.r = d.thick;
        c.wide = normalize(cross(normalize(c.b - c.a), axis_x));
        if (c.wide.z > 0) c.wide = -c.wide;
        c.half_a = lerp(d.width0, d.width1, u0);
        c.half_b = lerp(d.width0, d.width1, u1);
        b.shapes.push_back(c);
    }
    auto bar = [&](V3 p, V3 q, double r) {
        Capsule c{p - d.com, q - d.com, r};
        b.shapes.push_back(c);
    };
    bar({0, -0.006, -d.guard_half}, {0, -0.006, d.guard_half}, 0.007);
    if (d.cup) bar({-d.guard_half, -0.006, 0}, {d.guard_half, -0.006, 0}, 0.007);
    bar({0, -0.01, 0}, {0, -d.grip_len, 0}, d.grip_r);
    double py = -d.grip_len - d.pommel_r;
    bar({0, py, 0}, {0, py, 0}, d.pommel_r);
    return b;
}

int give_sword(World& w, Human& h, Sword s) {
    const SwordDef& d = sword_def(s);
    int id = w.add_body(make_sword(s));
    for (int side = 0; side < 2; ++side) {
        double at = side ? d.off : d.lead;
        if (at == 0) continue;
        Grip g;
        g.hand = h.first_body + hand(side);
        g.weapon = id;
        g.at_hand = fist(side);
        g.at_weapon = g.nominal_at = V3{0, at, 0} - d.com;
        g.rest = g.nominal = in_hand(d);
        g.axis = axis_y;
        g.on = side == 0;
        w.grips.push_back(g);
    }
    for (auto& g : w.grips)
        if (g.weapon == id && g.on) h.place_held(g);
    return id;
}

bool take_hold(World& w, Human& h, Grip& g) {
    if (g.on) return true;
    const Body &H = w.bodies[g.hand], &W = w.bodies[g.weapon];
    int side = H.seg == HandL;
    if (h.limp || h.j(fingers(side)).drive.strength.z < 0.1) return false;
    V3 off = unrotate(W.q, H.point(g.at_hand) - W.x) - g.nominal_at;
    double along = dot(off, g.axis);
    Q now = conj(H.q) * W.q;
    // The handle has to lie in the palm, and across it the way a fist closes.
    V3 a = rotate(now, g.axis), want = rotate(g.nominal, g.axis);
    if (absd(along) > 0.03 || len(off - g.axis * along) > 0.02 || dot(a, want) < 0.85) return false;
    // A round handle can be taken at any turn about its own axis.
    g.at_weapon = unrotate(W.q, H.point(g.at_hand) - W.x);
    g.rest = now;
    g.nominal = qnormalize(from_to(a, want) * now);
    g.on = true;
    return true;
}

Q SwordPose::rotation() const {
    V3 y = normalize(point), z = -normalize(edge - y * dot(edge, y));
    return from_axes(cross(y, z), y, z);
}

SwordPose between(const SwordPose& a, const SwordPose& b, double t) {
    Q q = qslerp(a.rotation(), b.rotation(), t);
    return {vlerp(a.at, b.at, t), rotate(q, axis_y), rotate(q, -axis_z)};
}

const char* guard_name(Guard g) {
    static const char* n[guard_count] = {"middle", "high", "low", "right", "left", "hanging"};
    return n[static_cast<int>(g)];
}
SwordPose guard_pose(Guard g) {
    static const SwordPose p[guard_count] = {
        {{0.06, -0.22, -0.40}, {-0.05, 0.47, -0.88}, {0.00, -0.88, -0.47}},
        {{0.14, 0.26, -0.21}, {-0.10, 0.76, 0.64}, {-0.02, 0.64, -0.77}},
        {{0.04, -0.45, -0.33}, {0.00, -0.44, -0.90}, {0.00, -0.90, 0.44}},
        {{0.18, 0.02, -0.26}, {-0.10, 0.97, 0.21}, {0.08, 0.22, -0.97}},
        {{-0.12, 0.02, -0.30}, {-0.04, 0.98, 0.17}, {-0.04, 0.17, -0.98}},
        {{0.13, 0.38, -0.51}, {-0.18, -0.79, -0.59}, {0.33, 0.52, -0.79}},
    };
    return p[static_cast<int>(g)];
}

SwordPose Stroke::at(double t) const {
    double u = clamp(t / time, 0, 1);
    double s = u * u * u * (10 - 15 * u + 6 * u * u);  // The smoothest way from rest to rest.
    return s < 0.5 ? between(from, through, 2 * s) : between(through, to, 2 * s - 1);
}

const char* cut_name(Cut c) {
    static const char* n[cut_count] = {"downward cut", "diagonal cut from the right", "diagonal cut from the left",
                                       "level cut from the right", "level cut from the left", "rising cut", "thrust"};
    return n[static_cast<int>(c)];
}

// Found by search: which path for the hands brings the blade through the
// place in front of him fastest with its edge leading, the sword still in
// hand and his feet still under him. One set for one hand, one for two.
Stroke cut_stroke(Cut c, bool two_handed) {
    static const Stroke table[2][cut_count] = {
        {
            {{{0.193, 0.360, -0.088}, {0.043, 0.893, 0.448}, {0.040, 0.446, -0.894}}, {{0.028, -0.131, -0.275}, {-0.131, 0.145, -0.981}, {0.017, -0.989, -0.148}}, {{0.069, -0.514, -0.206}, {-0.080, -0.606, -0.791}, {-0.070, -0.788, 0.611}}, 0.33},
            {{{0.297, 0.100, -0.340}, {0.168, 0.932, 0.322}, {0.419, 0.228, -0.879}}, {{0.005, -0.168, -0.370}, {0.029, 0.556, -0.831}, {-0.666, -0.609, -0.431}}, {{-0.015, -0.549, -0.244}, {-0.300, -0.560, -0.773}, {-0.038, -0.802, 0.596}}, 0.25},
            {{{-0.179, 0.127, -0.231}, {-0.551, 0.812, -0.195}, {0.176, -0.115, -0.978}}, {{0.089, -0.178, -0.338}, {-0.215, 0.267, -0.940}, {0.749, -0.572, -0.334}}, {{0.000, -0.540, -0.284}, {0.322, -0.037, -0.946}, {0.472, -0.860, 0.195}}, 0.39},
            {{{0.323, -0.074, -0.227}, {0.802, 0.368, 0.470}, {0.459, 0.122, -0.880}}, {{0.030, -0.224, -0.392}, {0.021, 0.329, -0.944}, {-1.000, 0.019, -0.016}}, {{-0.318, -0.181, -0.173}, {-0.616, 0.516, -0.595}, {-0.777, -0.275, 0.566}}, 0.35},
            {{{-0.258, 0.056, -0.240}, {-0.702, 0.239, 0.671}, {-0.598, 0.315, -0.737}}, {{0.030, -0.260, -0.415}, {0.013, 0.067, -0.998}, {0.985, -0.170, 0.001}}, {{0.276, -0.429, -0.299}, {0.776, 0.291, -0.560}, {0.615, -0.152, 0.774}}, 0.33},
            {{{0.284, -0.099, -0.121}, {0.579, -0.233, 0.781}, {0.508, -0.647, -0.569}}, {{-0.059, 0.099, -0.248}, {0.353, -0.169, -0.920}, {-0.772, 0.503, -0.389}}, {{0.035, -0.044, -0.319}, {-0.492, 0.857, -0.152}, {-0.481, -0.123, 0.868}}, 0.41},
            {{{0.16, -0.24, -0.20}, {-0.06, 0.12, -0.99}, {0, -0.99, -0.12}}, {{0.09, -0.16, -0.42}, {-0.04, 0.06, -1}, {0, -1, -0.06}}, {{0.04, -0.10, -0.60}, {-0.02, 0.02, -1}, {0, -1, -0.02}}, 0.35},
        },
        {
            {{{0.228, 0.313, -0.166}, {-0.184, 0.592, 0.785}, {0.169, 0.806, -0.568}}, {{0.020, -0.077, -0.415}, {-0.090, 0.338, -0.937}, {-0.044, -0.941, -0.335}}, {{0.092, -0.522, -0.192}, {-0.138, -0.482, -0.865}, {-0.207, -0.840, 0.501}}, 0.32},
            {{{0.152, 0.119, -0.170}, {0.211, 0.913, 0.348}, {0.148, 0.323, -0.935}}, {{0.139, -0.094, -0.512}, {0.233, -0.079, -0.969}, {-0.806, -0.574, -0.147}}, {{0.178, -0.422, -0.245}, {-0.171, -0.527, -0.833}, {-0.152, -0.821, 0.551}}, 0.38},
            {{{-0.127, -0.112, -0.343}, {-0.146, 0.938, 0.315}, {-0.150, 0.293, -0.944}}, {{-0.051, -0.068, -0.498}, {0.397, 0.300, -0.867}, {0.779, -0.610, 0.146}}, {{0.075, -0.554, -0.232}, {0.219, -0.660, -0.719}, {0.337, -0.640, 0.690}}, 0.33},
            {{{0.248, 0.050, -0.300}, {0.594, 0.771, 0.231}, {0.123, 0.197, -0.973}}, {{0.237, -0.110, -0.515}, {0.335, 0.293, -0.896}, {-0.942, 0.120, -0.313}}, {{-0.177, -0.219, -0.371}, {-0.781, 0.584, -0.220}, {-0.435, -0.258, 0.863}}, 0.41},
            {{{-0.062, 0.032, -0.287}, {-0.486, 0.865, 0.125}, {-0.273, -0.014, -0.962}}, {{-0.025, -0.114, -0.493}, {0.148, 0.499, -0.854}, {0.984, -0.165, 0.074}}, {{0.221, -0.292, -0.387}, {0.703, 0.125, -0.700}, {0.711, -0.137, 0.689}}, 0.45},
            {{{0.205, -0.114, -0.236}, {0.683, -0.468, 0.561}, {0.026, -0.752, -0.659}}, {{0.062, 0.029, -0.290}, {0.148, 0.106, -0.983}, {-0.607, 0.794, -0.006}}, {{0.028, 0.097, -0.281}, {-0.527, 0.689, -0.498}, {-0.638, 0.066, 0.767}}, 0.45},
            {{{0.16, -0.24, -0.20}, {-0.06, 0.12, -0.99}, {0, -0.99, -0.12}}, {{0.09, -0.16, -0.42}, {-0.04, 0.06, -1}, {0, -1, -0.06}}, {{0.04, -0.10, -0.60}, {-0.02, 0.02, -1}, {0, -1, -0.02}}, 0.35},
        },
    };
    return table[two_handed][static_cast<int>(c)];
}

double arm_reach(const BodyPlan& plan, const V3& at_hand, const V3& want, const Q& turn, const V3& axis,
                 double roll, V3 a[4], int passes) {
    static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
    // The angles that are free to move, and where they rest.
    static const struct { int k, axis; double rest, pull; } dof[9] = {
        {0, 1, 0, 0.10}, {0, 2, 0.05, 0.10}, {1, 0, 0.6, 0.015}, {1, 1, 0.1, 0.015}, {1, 2, 0.2, 0.03},
        {2, 0, 1.0, 0.01}, {2, 1, 0.1, 0.015}, {3, 0, -0.1, 0.02}, {3, 2, 0, 0.03}};
    auto error = [&](const V3 ang[4], double e[6]) {
        Q q;
        V3 p{};
        for (int i = 0; i < 4; ++i) {
            V3 anchor = p + rotate(q, plan.anchor_parent(seg[i]));
            q = q * joint_rotation(ang[i], plan.seg[seg[i]].j.twist);
            p = anchor - rotate(q, plan.anchor_child(seg[i]));
        }
        V3 d = want - p - rotate(q, at_hand);
        V3 r = qlog(turn * conj(q));
        V3 ax = rotate(turn, axis);
        double al = dot(r, ax);
        r = (r - ax * al) * 0.30 + ax * (al * 0.30 * roll);
        e[0] = d.x; e[1] = d.y; e[2] = d.z; e[3] = r.x; e[4] = r.y; e[5] = r.z;
        return len(d);
    };
    double e[6], left = error(a, e);
    for (int pass = 0; pass < passes; ++pass) {
        double J[6][9], A[9][9], g[9];
        for (int c = 0; c < 9; ++c) {
            V3 t[4] = {a[0], a[1], a[2], a[3]};
            t[dof[c].k][dof[c].axis] += 1e-4;
            double f[6];
            error(t, f);
            for (int r = 0; r < 6; ++r) J[r][c] = (e[r] - f[r]) / 1e-4;
        }
        for (int i = 0; i < 9; ++i) {
            double now = a[dof[i].k][dof[i].axis], w = sqr(dof[i].pull);
            g[i] = w * (dof[i].rest - now);
            for (int r = 0; r < 6; ++r) g[i] += J[r][i] * e[r];
            for (int j = 0; j < 9; ++j) {
                A[i][j] = i == j ? w + 4e-4 : 0;
                for (int r = 0; r < 6; ++r) A[i][j] += J[r][i] * J[r][j];
            }
        }
        // Cholesky.
        for (int i = 0; i < 9; ++i)
            for (int j = 0; j <= i; ++j) {
                double s = A[i][j];
                for (int k = 0; k < j; ++k) s -= A[i][k] * A[j][k];
                A[i][j] = i == j ? dsqrt(max2(s, 1e-12)) : s / A[j][j];
            }
        for (int i = 0; i < 9; ++i) {
            for (int k = 0; k < i; ++k) g[i] -= A[i][k] * g[k];
            g[i] /= A[i][i];
        }
        for (int i = 8; i >= 0; --i) {
            for (int k = i + 1; k < 9; ++k) g[i] -= A[k][i] * g[k];
            g[i] /= A[i][i];
        }
        for (int i = 0; i < 9; ++i) {
            const JointDef& D = plan.seg[seg[dof[i].k]].j;
            double& v = a[dof[i].k][dof[i].axis];
            double margin = 0.03;
            v = clamp(v + clamp(g[i], -0.35, 0.35), D.lo[dof[i].axis] + margin, D.hi[dof[i].axis] - margin);
        }
        left = error(a, e);
    }
    return left;
}

void Swordsman::effort(Intent& in, bool striking) const {
    in.arm_stiffness = striking ? 1.3 : 0.6;
    in.arm_pace = striking ? 40 : 0;
    in.grip = striking ? 0.95 : 0.6;
}

void Swordsman::aim(World& w, Human& h, const Controller& c, const SwordPose& p, Intent& in) {
    const SwordDef& d = sword_def(kind);
    const Body& T = h.b(Thorax);
    Q Qy = yaw_q(c.yaw);
    // Everything in the chest's own frame, as it is now.
    V3 lead = unrotate(T.q, rotate(Qy, p.at));
    Q sword = conj(T.q) * Qy * p.rotation();
    if (!known)
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm[s][k] = c.arm_cmd[s][k];
    int passes = known ? 2 : 20;
    static const V3 closed[4] = {{0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}};
    in.arms_set = true;
    for (int s = 0; s < 2; ++s) {
        if (s && d.off == 0) {
            // The free hand keeps back, out of the way.
            static const V3 back[8] = {{0, 0, 0}, {0.1, 0.5, 0.35}, {1.5, 0.3, 0}, {0, 0, -0.1},
                                       {0, 0, -0.4}, {0, 0, -0.3}, {0.1, 0, -0.2}, {0, 0, -0.2}};
            for (int k = 0; k < 8; ++k) in.arm[1][k] = back[k];
            continue;
        }
        V3 want = lead;
        Q turn = sword * conj(in_hand(d));
        double roll = 1;
        if (s) {
            // The other hand goes where the handle is, not where it should be.
            const Body& W = w.bodies[weapon];
            want = unrotate(T.q, W.point(V3{0, d.off, 0} - d.com) - T.x);
            turn = conj(T.q) * W.q * conj(in_hand(d));
            roll = 0;
            for (auto& g : w.grips)
                if (g.weapon == weapon && g.hand == h.first_body + HandL) {
                    take_hold(w, h, g);
                    if (g.on) {
                        // Holding it, he drives it with both arms to the one place.
                        want = lead + rotate(sword, V3{0, d.off - d.lead, 0});
                        turn = sword * conj(g.nominal);
                        roll = 0.3;
                    }
                }
            want = mirror_v(want);
            turn = mirror_q(turn);
        }
        miss[s] = arm_reach(h.plan, fist(0), want, turn, rotate(in_hand(d), axis_y), roll, arm[s], passes);
        for (int k = 0; k < 4; ++k) in.arm[s][k] = arm[s][k];
        for (int k = 0; k < 4; ++k) in.arm[s][k + 4] = closed[k];
    }
    known = true;
}

void Swordsman::ready(World& w, Human& h, Controller& c, const SwordPose& p, V3 at, double yaw, Intent& in) {
    for (auto& g : w.grips)
        if (g.weapon == weapon) g.on = g.hand == h.first_body + HandR;
    auto a = standing_guard();
    h.pose(a, at, yaw);
    c.reset(h);
    known = false;
    // The lead hand first, then the other to where that puts the handle.
    for (int pass = 0; pass < 3; ++pass) {
        aim(w, h, c, p, in);
        known = pass > 0;
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 8; ++k) {
                const V3& v = in.arm[s][k];
                a[arm_segment(s, k)] = s ? V3{v.x, -v.y, -v.z} : v;
            }
        h.pose(a, at, yaw);
        c.reset(h);
    }
    for (auto& g : w.grips)
        if (g.weapon == weapon && !g.on) take_hold(w, h, g);
}

}  // namespace misura
