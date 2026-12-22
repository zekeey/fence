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
constexpr double bend_down = 1.15;     // How far he bends to the floor from one knee, rad.
constexpr double lead_turn = 0.4;     // rad.
constexpr double over_thigh = -0.12;   // Of the hands, from the chest's middle, m.
V3 clamp_len(const V3& v, double m) {
    double l = len(v);
    return l > m ? v * (m / l) : v;
}
V3 mirror_v(const V3& v) { return {-v.x, v.y, v.z}; }
// How far a handle is rolled round in the fist from how it is best held.
double rolled(const Grip& g) {
    Q r = conj(g.made) * g.rest;
    return wrap_angle(2 * datan2(dot(r.v(), g.axis), r.w));
}
// The hold to aim by: as it is, but for a roll too great to be made up with
// the wrist. That is for the fingers; till then the hand goes where it would.
Q hold_of(const Grip& g) {
    double e = rolled(g);
    return g.rest * axis_angle(g.axis, clamp(e, -0.25, 0.25) - e);
}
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
        g.rest = g.nominal = g.made = in_hand(d);
        // The fist is some 9 cm broad.
        g.to_cross = -at - 0.045;
        g.to_pommel = max2(d.grip_len + at - 0.035, 0.005);
        g.handle_shape = static_cast<int>(w.bodies[id].shapes.size()) - 2;
        g.axis = axis_y;
        g.on = side == 0;
        g.free_for = 9;
        w.grips.push_back(g);
    }
    for (auto& g : w.grips)
        if (g.weapon == id && g.on) h.place_held(g);
    return id;
}

bool take_hold(World& w, Human& h, Grip& g, bool by_fingers) {
    if (g.on) return true;
    // A hand beaten open does not close again at once, nor on a handle flying past.
    if (g.free_for < 0.2) return false;
    const Body &H = w.bodies[g.hand], &W = w.bodies[g.weapon];
    int side = H.seg == HandL;
    V3 at = H.point(g.at_hand);
    if (len(W.velocity_at(at) - H.velocity_at(at)) > 1.0) return false;
    if (h.limp || h.j(fingers(side)).drive.strength.z < 0.1) return false;
    V3 off = unrotate(W.q, H.point(g.at_hand) - W.x) - g.nominal_at;
    double along = dot(off, g.axis);
    Q now = conj(H.q) * W.q;
    // The handle has to lie in the palm, and across it the way a fist closes.
    V3 a = rotate(now, g.axis), want = rotate(g.nominal, g.axis);
    if (dot(a, want) < 0.85) return false;
    V3 aside = off - g.axis * along;
    g.in_fingers = false;
    if (absd(along) > 0.03 || len(aside) > 0.02) {
        // The fingers reach some 7 cm beyond the palm, and only that way.
        if (!by_fingers || along > min2(g.to_cross, 0.05) || along < -min2(g.to_pommel, 0.12)) return false;
        V3 from_palm = -rotate(now, aside);  // Where the handle is from the palm, in the hand's frame.
        bool toward_fingers = from_palm.y < 0.01 && from_palm.x * sign(g.at_hand.x) > -0.03;
        if (len(aside) > 0.065 || !toward_fingers) return false;
        if (len(W.velocity_at(at) - H.velocity_at(at)) > 0.4) return false;
        g.in_fingers = true;
    }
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
    return {vlerp(a.at, b.at, t), rotate(q, axis_y), rotate(q, -axis_z), lerp(a.turn, b.turn, t)};
}

const char* guard_name(Guard g) {
    static const char* n[guard_count] = {"middle", "high", "low", "right", "left", "hanging"};
    return n[static_cast<int>(g)];
}
SwordPose guard_pose(Guard g, Sword s) {
    static const SwordPose p[2][guard_count] = {
        {
            {{0.06, -0.22, -0.40}, {-0.05, 0.47, -0.88}, {0.00, -0.88, -0.47}},
            {{0.14, 0.26, -0.21}, {-0.10, 0.76, 0.64}, {-0.02, 0.64, -0.77}},
            {{0.04, -0.45, -0.33}, {0.00, -0.44, -0.90}, {0.00, -0.90, 0.44}},
            {{0.18, 0.02, -0.26}, {-0.10, 0.97, 0.21}, {0.08, 0.22, -0.97}},
            {{-0.12, 0.02, -0.30}, {-0.04, 0.98, 0.17}, {-0.04, 0.17, -0.98}},
            {{-0.003, 0.358, -0.633}, {-0.117, -0.928, -0.354}, {0.269, 0.313, -0.911}},
        },
        {
            {{0.08, -0.23, -0.45}, {-0.11, 0.58, -0.81}, {-0.05, -0.81, -0.58}},
            {{0.14, 0.26, -0.22}, {-0.10, 0.71, 0.70}, {-0.02, 0.70, -0.72}},
            {{0.11, -0.36, -0.48}, {-0.49, -0.02, -0.87}, {0.04, -1.00, 0.00}},
            {{0.17, 0.04, -0.31}, {-0.09, 0.97, 0.21}, {0.06, 0.21, -0.97}},
            {{-0.13, 0.03, -0.32}, {-0.04, 0.99, 0.16}, {-0.06, 0.16, -0.99}},
            {{-0.197, 0.503, -0.479}, {0.211, -0.822, -0.529}, {0.168, 0.563, -0.809}},
        },
    };
    // One hand alone reaches a flatter hanging guard than two.
    static const SwordPose one_handed_hanging = {{0.13, 0.33, -0.48}, {-0.36, -0.49, -0.80}, {0.52, 0.60, -0.60}};
    if (g == Guard::Hanging && sword_def(s).off == 0) return one_handed_hanging;
    return p[s == Sword::Great][static_cast<int>(g)];
}

// With both hands the sword goes into the hanging guard, and out of it, over
// the head: the way was found by search. One hand opens on it for a moment.
Stroke guard_change(Guard from, Guard to, Sword s) {
    const bool great = s == Sword::Great, two = sword_def(s).off != 0;
    const SwordPose a = guard_pose(from, s), b = guard_pose(to, s);
    if (two && (from == Guard::Hanging) != (to == Guard::Hanging)) {
        static const SwordPose over[2] = {{{-0.013, 0.317, -0.330}, {-0.992, -0.027, 0.119}, {-0.108, 0.655, -0.748}},
                                          {{-0.010, 0.554, -0.538}, {-0.949, 0.049, 0.312}, {-0.140, 0.820, -0.555}}};
        return {a, over[great], b, great ? 1.8 : 1.1};
    }
    return {a, between(a, b, 0.5), b, great ? 1.6 : 0.7};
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
// hand and his feet still under him. One set for one hand, one for the
// longsword in two, one for the greatsword.
Stroke cut_stroke(Cut c, Sword s) {
    static const Stroke table[3][cut_count] = {
        {
            {{{0.273, 0.260, 0.019}, {0.566, 0.734, 0.375}, {-0.186, 0.557, -0.809}, 0.24}, {{0.143, -0.161, -0.129}, {-0.054, 0.500, -0.864}, {-0.058, -0.866, -0.497}, -0.28}, {{0.038, -0.613, -0.198}, {0.028, -0.641, -0.767}, {0.196, -0.749, 0.633}, 0.19}, 0.47},
            {{{0.181, 0.316, -0.391}, {0.470, 0.674, 0.570}, {0.301, 0.485, -0.821}, 0.02}, {{0.141, -0.291, -0.293}, {0.196, 0.318, -0.928}, {-0.642, -0.674, -0.366}, 0.05}, {{0.128, -0.574, -0.214}, {-0.398, -0.423, -0.814}, {-0.223, -0.816, 0.533}, 0.33}, 0.26},
            {{{-0.251, 0.277, -0.164}, {-0.754, 0.621, 0.216}, {0.286, 0.606, -0.742}, 0.03}, {{-0.145, -0.061, -0.286}, {-0.807, 0.562, -0.182}, {0.244, 0.036, -0.969}, -0.70}, {{0.049, -0.488, -0.320}, {0.611, -0.215, -0.762}, {0.331, -0.805, 0.493}, -0.66}, 0.39},
            {{{0.464, -0.016, -0.322}, {0.676, 0.178, 0.715}, {0.700, 0.146, -0.699}, 0.04}, {{0.165, -0.172, -0.408}, {0.610, 0.296, -0.735}, {-0.759, 0.486, -0.434}, -0.05}, {{-0.036, -0.479, -0.168}, {-0.815, 0.192, -0.546}, {-0.562, -0.490, 0.666}, 0.15}, 0.36},
            {{{-0.235, 0.224, -0.286}, {-0.128, 0.040, 0.991}, {-0.949, 0.285, -0.134}, 0.23}, {{0.155, -0.222, -0.449}, {-0.239, 0.210, -0.948}, {0.847, 0.522, -0.098}, -0.06}, {{0.345, -0.501, -0.185}, {0.717, 0.569, -0.402}, {0.646, -0.325, 0.691}, -0.40}, 0.38},
            {{{0.220, -0.240, -0.075}, {0.543, -0.390, -0.744}, {-0.829, -0.109, -0.548}, 0.14}, {{0.028, -0.366, -0.366}, {0.768, -0.246, -0.591}, {-0.069, 0.886, -0.459}, 0.09}, {{-0.383, 0.040, -0.329}, {-0.555, 0.534, -0.638}, {-0.117, 0.709, 0.695}, 0.55}, 0.49},
            {{{0.206, -0.453, -0.024}, {-0.285, 0.165, -0.944}, {0.224, -0.946, -0.233}, -0.43}, {{0.092, -0.180, -0.533}, {-0.116, 0.109, -0.987}, {-0.415, -0.908, -0.052}, -0.12}, {{-0.102, -0.068, -0.677}, {-0.333, 0.469, -0.818}, {0.178, -0.820, -0.543}, 0.26}, 0.25},
        },
        {
            {{{0.108, 0.414, -0.027}, {-0.113, 0.823, 0.556}, {-0.312, 0.502, -0.807}, -0.06}, {{0.069, -0.174, -0.334}, {0.283, 0.437, -0.854}, {0.131, -0.899, -0.417}, -0.70}, {{0.341, -0.380, 0.221}, {0.012, -0.727, -0.686}, {-0.186, -0.676, 0.713}, 0.50}, 0.30},
            {{{0.158, 0.337, -0.215}, {0.576, 0.364, 0.732}, {0.243, 0.778, -0.579}, 0.23}, {{0.136, -0.282, -0.198}, {0.332, 0.037, -0.943}, {-0.476, -0.856, -0.201}, -0.01}, {{0.332, -0.507, 0.016}, {0.078, -0.786, -0.614}, {-0.259, -0.610, 0.749}, 0.69}, 0.27},
            {{{-0.351, 0.358, -0.223}, {-0.573, -0.348, 0.742}, {-0.536, 0.844, -0.018}, 0.05}, {{-0.292, -0.200, -0.260}, {-0.412, 0.621, -0.667}, {0.599, -0.367, -0.712}, -0.42}, {{-0.126, -0.480, -0.360}, {0.741, -0.671, -0.016}, {-0.423, -0.486, 0.765}, -0.53}, 0.25},
            {{{0.321, -0.083, -0.283}, {0.609, 0.792, 0.032}, {0.376, -0.253, -0.891}, -0.43}, {{0.235, -0.045, -0.447}, {0.873, -0.078, -0.481}, {-0.338, 0.615, -0.713}, 0.04}, {{-0.085, -0.450, -0.253}, {-0.792, 0.524, -0.313}, {-0.259, 0.177, 0.950}, 0.70}, 0.51},
            {{{-0.241, 0.043, -0.277}, {-0.114, 0.873, 0.474}, {0.146, 0.486, -0.862}, -0.15}, {{0.078, -0.073, -0.377}, {-0.708, 0.583, -0.399}, {0.582, 0.161, -0.797}, -0.01}, {{0.361, -0.381, 0.128}, {0.795, 0.010, -0.607}, {0.521, -0.524, 0.674}, -0.46}, 0.37},
            {{{0.126, -0.490, -0.092}, {0.837, -0.481, 0.261}, {0.237, -0.111, -0.965}, 0.18}, {{-0.295, -0.196, -0.153}, {0.606, -0.188, -0.773}, {0.090, 0.982, -0.168}, 0.35}, {{-0.327, 0.003, -0.189}, {-0.024, 0.989, 0.146}, {-0.068, -0.147, 0.987}, 0.58}, 0.60},
            {{{0.133, -0.413, -0.180}, {-0.145, 0.287, -0.947}, {-0.078, -0.957, -0.278}, -0.07}, {{0.112, -0.231, -0.644}, {-0.174, 0.261, -0.949}, {0.438, -0.843, -0.312}, 0.16}, {{0.068, -0.143, -0.632}, {-0.221, 0.153, -0.963}, {-0.469, -0.883, -0.033}, 0.15}, 0.33},
        },
        {
            {{{0.100, 0.342, -0.074}, {0.110, 0.952, 0.286}, {-0.078, 0.295, -0.952}, 0.15}, {{0.232, -0.171, -0.396}, {0.840, 0.154, -0.520}, {-0.308, -0.654, -0.691}, -0.53}, {{0.432, -0.317, 0.150}, {0.245, -0.505, -0.828}, {-0.259, -0.857, 0.446}, 0.46}, 0.29},
            {{{0.044, 0.203, -0.268}, {0.853, 0.312, 0.419}, {0.207, 0.534, -0.820}, 0.15}, {{0.339, -0.166, -0.165}, {0.186, 0.373, -0.909}, {-0.552, -0.726, -0.411}, 0.02}, {{0.415, -0.383, 0.125}, {-0.067, -0.486, -0.871}, {-0.004, -0.873, 0.487}, 0.70}, 0.44},
            {{{-0.220, 0.231, -0.407}, {-0.662, 0.747, 0.062}, {0.556, 0.545, -0.628}, 0.05}, {{-0.185, -0.158, -0.441}, {-0.547, 0.669, -0.503}, {0.647, -0.044, -0.761}, -0.13}, {{0.003, -0.618, -0.019}, {0.671, -0.679, -0.298}, {0.008, -0.396, 0.918}, -0.52}, 0.36},
            {{{0.039, 0.339, -0.293}, {0.746, 0.641, 0.183}, {0.537, -0.414, -0.735}, -0.48}, {{0.189, -0.096, -0.573}, {0.566, 0.688, -0.455}, {-0.825, 0.464, -0.323}, -0.17}, {{-0.183, -0.292, -0.383}, {-0.570, 0.797, -0.199}, {-0.626, -0.265, 0.733}, 0.55}, 0.54},
            {{{-0.220, 0.067, -0.320}, {-0.386, 0.783, 0.487}, {0.029, 0.538, -0.842}, -0.03}, {{0.073, -0.168, -0.431}, {-0.624, 0.647, -0.438}, {0.672, 0.159, -0.723}, -0.36}, {{0.321, -0.290, -0.035}, {0.474, 0.047, -0.879}, {0.772, -0.502, 0.389}, -0.45}, 0.59},
            {{{0.092, -0.496, -0.100}, {0.974, -0.178, -0.141}, {-0.136, 0.040, -0.990}, -0.09}, {{-0.258, -0.266, -0.101}, {0.653, -0.471, -0.593}, {-0.121, 0.708, -0.695}, -0.02}, {{-0.398, -0.006, -0.285}, {-0.233, 0.928, -0.291}, {0.068, 0.314, 0.947}, 0.45}, 0.60},
            {{{0.180, -0.398, -0.183}, {-0.207, 0.191, -0.960}, {-0.096, -0.980, -0.174}, -0.25}, {{0.255, -0.290, -0.545}, {-0.180, 0.251, -0.951}, {0.290, -0.910, -0.295}, -0.51}, {{0.209, -0.154, -0.446}, {-0.067, 0.854, -0.516}, {-0.389, -0.499, -0.775}, 0.49}, 0.44},
        },
    };
    return table[s == Sword::Great ? 2 : (sword_def(s).off != 0 ? 1 : 0)][static_cast<int>(c)];
}

// Where the blade stops each stroke: found by search, over several distances
// and offsets, starting from the plain guards.
Stroke parry_stroke(Cut against, const SwordPose& from) {
    static const SwordPose table[cut_count] = {
        {{-0.110, -0.117, -0.420}, {0.374, 0.411, -0.831}, {0.256, -0.907, -0.333}},
        {{-0.011, -0.334, -0.418}, {0.483, -0.079, -0.872}, {0.469, -0.818, 0.334}},
        {{0.091, -0.264, -0.399}, {-0.330, 0.521, -0.787}, {-0.094, -0.848, -0.522}},
        {{-0.210, -0.375, -0.139}, {-0.729, -0.255, -0.635}, {0.313, -0.949, 0.021}},
        {{0.207, -0.151, -0.353}, {-0.044, 0.993, 0.110}, {-0.213, 0.098, -0.972}},
        {{0.012, -0.405, -0.218}, {-0.285, 0.066, -0.956}, {-0.048, -0.997, -0.054}},
        {{0.180, 0.020, -0.260}, {-0.100, 0.970, 0.210}, {0.080, 0.220, -0.970}},
    };
    const SwordPose& to = table[static_cast<int>(against)];
    return {from, between(from, to, 0.5), to, 0.24};
}

double arm_reach(const BodyPlan& plan, const V3& at_hand, const V3& want, const Q& turn, const V3& axis,
                 double roll, V3 a[4], int passes, V3* reached, Q* turned) {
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
        if (reached) *reached = want - d;
        if (turned) *turned = q;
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

void Swordsman::aim(World& w, Human& h, const Controller& c, const SwordPose& asked_pose, Intent& in) {
    const SwordDef& d = sword_def(kind);
    // Turning about, a long heavy sword is drawn in upright, close to him.
    const double bulk = clamp((d.mass * d.blade - 1.2) / 2.0, 0, 1);
    const double about = in.arm_stiffness > 1 ? 0 : clamp((absd(wrap_angle(in.face - c.yaw)) - 0.25) / 0.5, 0, 1);
    drawn_in = move_to(drawn_in, bulk * about, (about > 0 ? 3 : 1.2) * w.params.dt);
    SwordPose p = asked_pose;
    if (drawn_in > 0) p = between(p, guard_pose(p.at.x < 0 ? Guard::Left : Guard::Right, kind), 0.85 * smoothstep(drawn_in));
    const Body& T = h.b(Thorax);
    const Body& W = w.bodies[weapon];
    // The sword goes round with his chest, not ahead of it to where he means
    // to face: only a little of that lead is for the arms to take up.
    const double chest = wrap_angle(heading(T.q) - c.turn_now);
    const Q Qy = yaw_q(chest + clamp(wrap_angle(c.yaw - chest), -lead_turn, lead_turn));
    const bool upright = c.mode == Mode::Stand || c.mode == Mode::Step || c.mode == Mode::Kneel;
    const Grip* hold[2] = {nullptr, nullptr};
    for (auto& g : w.grips)
        for (int s = 0; s < 2; ++s)
            if (g.weapon == weapon && g.hand == h.first_body + hand(s) && g.on) hold[s] = &g;
    if (!hold[0] && !hold[1]) {
        // It is out of his hands. Picking it up is something to decide on,
        // not something the arms do by themselves.
        in.arms_set = false;
        in.turn = in.grip_reflex = tight = 0;
        for (auto& f : felt) f = false;
        known = false;
        bring = give_at = give_turn = {};
        cramp = 0;
        miss[0] = miss[1] = 0;
        return;
    }
    for (auto& g : w.grips)
        for (int s = 0; s < 2; ++s)
            if (g.weapon == weapon && g.hand == h.first_body + hand(s) && !g.on && upright && take_hold(w, h, g)) hold[s] = &g;
    if (!known)
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm[s][k] = c.arm_cmd[s][k];
    if (!upright) {
        // Falling, a hand clenches on what it holds. Down, he lets go: he
        // needs both hands to rise by, and a sword under him is in the way.
        if (c.mode != Mode::Fall)
            for (auto& g : w.grips)
                if (&g == hold[0] || &g == hold[1]) { g.on = false; g.free_for = 0; }
        in.grip_reflex = tight = 1;
        known = false;
        bring = give_at = give_turn = {};
        return;
    }
    in.arms_set = true;
    in.turn = p.turn;
    // Everything in the chest's own frame, as it is now.
    // On one knee the raised thigh is where a low handle would be.
    V3 place = p.at;
    if (c.mode == Mode::Kneel) place.y = lerp(place.y, max2(place.y, over_thigh), smoothstep(c.kneel_depth * 2));
    V3 lead = unrotate(T.q, rotate(Qy, place)) + bring + give_at;
    const V3 lead_at = V3{0, d.lead, 0} - d.com;
    const Q sword = qexp(give_turn) * (conj(T.q) * Qy * p.rotation());
    const double dt = w.params.dt;
    const int first = hold[0] ? 0 : 1, other = 1 - first;  // The hand that leads the sword, and
    const bool two = d.off != 0;                            // whether there is place for another.
    auto reach = [&](int s, V3 want, Q turn, V3 axis, double roll, int passes, V3& at, Q& q) {
        if (s) { want = mirror_v(want); turn = mirror_q(turn); axis = mirror_v(axis); }
        miss[s] = arm_reach(h.plan, fist(0), want, turn, axis, roll, arm[s], passes, &at, &q);
        if (s) { at = mirror_v(at); q = mirror_q(q); }
    };
    if (!two || (hold[0] && hold[1]) || moving >= 0.3) bring -= clamp_len(bring, 0.1 * w.params.dt);
    // He aims by how he really holds it, felt in the palm, not by how he meant to.
    const int passes = known ? 2 : 20;
    V3 at, at2, short_by{}, twist_by{};
    Q q, q2;
    reach(first, lead + rotate(sword, hold[first]->at_weapon - lead_at), sword * conj(hold_of(*hold[first])),
          rotate(hold_of(*hold[first]), axis_y), 1, passes, at, q);
    if (hold[other]) {
        // Both holding, they drive it to the one place, which is where the
        // leading arm can really bring it. Where the other cannot follow,
        // the sword gives way toward it, until both hands sit easily.
        const Q got = q * hold_of(*hold[first]);
        const V3 want = at + rotate(got, hold[other]->at_weapon - hold[first]->at_weapon);
        reach(other, want, got * conj(hold_of(*hold[other])), rotate(hold_of(*hold[other]), axis_y), 1, passes, at2, q2);
        short_by = at2 - want;
        twist_by = qlog(q2 * hold_of(*hold[other]) * conj(got));
        V3 a = rotate(got, axis_y), b = rotate(q2 * hold_of(*hold[other]), axis_y);
        // Two hands wrung against each other with the sword at rest, one
        // eases off and takes hold afresh.
        double strain = max2(hold[0]->strain, hold[1]->strain);
        cramp = moving < 0.3 && strain > 0.45 ? cramp + dt : max2(0, cramp - dt);
        if ((known && (miss[other] > 0.06 || dot(a, b) < 0.80)) || cramp > 0.3) {
            for (auto& g : w.grips)
                if (&g == hold[other]) { g.on = false; g.free_for = 0; }
            cramp = 0;
        }
    } else if (two) {
        // A free hand goes to its place on the handle, if it is near.
        const V3 want = unrotate(T.q, W.point(V3{0, other ? d.off : d.lead, 0} - d.com) - T.x);
        reach(other, want, conj(T.q) * W.q * conj(in_hand(d)), rotate(in_hand(d), axis_y), 0, passes, at2, q2);
        // Just out of its reach, the sword, once still, is brought to it.
        if (upright && moving < 0.3 && miss[other] < 0.2) bring += clamp_len(at2 - want, 0.05) * (4 * dt);
        bring = clamp_len(bring, 0.12);
    }
    give_at = clamp_len(give_at * (1 - 1.5 * dt) + short_by * (15 * dt), 0.15);
    give_turn = clamp_len(give_turn * (1 - 1.5 * dt) + twist_by * (15 * dt), 0.6);
    static const V3 closed[4] = {{0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}};
    static const V3 back[8] = {{0, 0, 0}, {0.1, 0.5, 0.35}, {1.5, 0.3, 0}, {0, 0, -0.1},
                               {0, 0, -0.4}, {0, 0, -0.3}, {0.1, 0, -0.2}, {0, 0, -0.2}};
    for (int s = 0; s < 2; ++s) {
        // A hand with no place on the handle keeps back, out of the way.
        bool idle = s && !two && !hold[1];
        if (idle) miss[1] = 0;
        for (int k = 0; k < 8; ++k) in.arm[s][k] = idle ? back[k] : (k < 4 ? arm[s][k] : closed[k - 4]);
    }
    // A handle that sits rolled round in the fist the fingers turn back, the
    // fist loosened for it; not in the middle of a stroke, nor under load.
    in.grip_most = 1;
    for (auto& g : w.grips) {
        if (g.weapon != weapon || g.hand < h.first_body || g.hand >= h.first_body + seg_count) continue;
        g.roll = 0;
        if (!g.on || g.in_fingers || fetching || in.arm_stiffness > 1 || tight > 0.2) continue;
        double e = rolled(g);
        if (absd(e) < (resettling ? 0.05 : 0.2)) continue;
        g.roll = clamp(-5 * e, -4, 4);
        in.grip_most = 0.4;
    }
    resettling = in.grip_most < 1;
    // A fist closes by reflex on a handle it feels slipping, but a tenth of a
    // second late: it cannot save a sword from a sudden beat.
    bool slips = false;
    for (const auto& g : w.grips)
        if (g.weapon == weapon && g.on && h.first_body <= g.hand && g.hand < h.first_body + seg_count) slips = slips || g.strain > 0.7;
    bool then = felt[now];
    felt[now] = slips;
    now = (now + 1) % late;
    tight = move_to(tight, then ? 1 : 0, (then ? 8 : 1.5) * w.params.dt);
    // And he takes a firmer hold before he moves the sword fast, as anyone
    // does with a thing he is about to swing.
    double rate = known ? len(qlog(p.rotation() * conj(asked))) / w.params.dt : 0;
    asked = p.rotation();
    moving += (min2(rate, 30) - moving) * min2(1, (rate > moving ? 40 : 4) * w.params.dt);
    in.grip_reflex = max2(tight, min2(1, moving / 5));
    known = true;
}

void Swordsman::ready(World& w, Human& h, Controller& c, const SwordPose& p, V3 at, double yaw, Intent& in) {
    h.refresh();
    for (auto& g : w.grips)
        if (g.weapon == weapon) {
            g.on = g.hand == h.first_body + HandR;
            g.free_for = 9;
        }
    auto a = standing_guard();
    h.pose(a, at, yaw);
    c.reset(h);
    known = false;
    bring = give_at = give_turn = {};
    cramp = 0;
    let_blade_go(w, h);
    drawn_in = settled_for = 0;
    fetching = 0;
    resettling = false;
    tight = moving = in.grip_reflex = miss[0] = miss[1] = 0;
    for (auto& f : felt) f = false;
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

bool Swordsman::seize(World& w, Human& h, int theirs, const V3& pull, Intent& in) {
    const int me = h.first_body + HandL;
    const Body &W = w.bodies[theirs], &T = h.b(Thorax), &H = w.bodies[me];
    Grip* mine = nullptr;
    for (auto& g : w.grips)
        if (g.on_blade && g.hand == me) mine = &g;
    // From his own handle, if it is there, the hand comes off for this.
    for (auto& g : w.grips)
        if (g.hand == me && !g.on_blade && g.weapon == weapon) { g.on = false; g.free_for = 0; }
    const V3 palm = H.point(fist(1));
    V3 want, axis;
    if (mine && mine->on) {
        axis = rotate(W.q, axis_y);
        want = palm + pull * 0.25;  // Drawn the way he wants it.
    } else {
        // The nearest part of the blade, but for the last hand's breadth of the point.
        double best = 1e9;
        const Capsule* at = nullptr;
        double u = 0;
        for (const auto& c : W.shapes) {
            if (c.half_a <= 0) continue;
            V3 a = W.point(c.a), b = W.point(c.b);
            double t = clamp(dot(palm - a, b - a) / max2(len2(b - a), 1e-9), 0.08, 0.85), l = len(vlerp(a, b, t) - palm);
            if (l < best) { best = l; at = &c; u = t; }
        }
        if (!at) return false;
        const V3 local = vlerp(at->a, at->b, u), p = W.point(local);
        axis = rotate(W.q, normalize(at->b - at->a));
        want = p + (W.velocity_at(p)) * 0.05;  // Where it will be.
        double apart = len(W.velocity_at(p) - H.velocity_at(p));
        if (best < 0.06 && apart < 2.5 && !h.limp && h.j(fingers(1)).drive.strength.z > 0.1) {
            if (!mine) { w.grips.push_back(Grip{}); mine = &w.grips.back(); }
            Grip& g = *mine;
            g = Grip{};
            g.hand = me;
            g.weapon = theirs;
            g.at_hand = fist(1);
            g.at_weapon = g.nominal_at = unrotate(W.q, palm - W.x);
            g.rest = g.nominal = g.made = conj(H.q) * W.q;
            g.axis = normalize(at->b - at->a);
            g.half_length = 0.12;
            g.on_blade = true;
        }
    }
    // The hand across the blade, whichever way round is nearer.
    const V3 mid{0, -dsin(35 * deg), -dcos(35 * deg)};
    if (dot(rotate(H.q, mid), axis) < 0) axis = -axis;
    V3 a[4];
    for (int k = 0; k < 4; ++k) a[k] = seizing ? arm[1][k] : in.arm[1][k];
    const Q turn = from_to(rotate(H.q, mid), axis) * H.q;
    V3 at = mirror_v(unrotate(T.q, want - T.x));
    miss[1] = arm_reach(h.plan, fist(0), at, mirror_q(conj(T.q) * turn), mid, 0, a, seizing ? 2 : 12);
    static const V3 open[4] = {{0, 0, -0.35}, {0, 0, -0.3}, {0.2, 0, 0}, {0, 0, 0}}, shut[4] = {{0, 0, -1.3}, {0, 0, -1.4}, {0.3, 0, -0.6}, {0, 0, -0.6}};
    const bool has = mine && mine->on;
    for (int k = 0; k < 4; ++k) {
        in.arm[1][k] = arm[1][k] = a[k];
        in.arm[1][k + 4] = has ? shut[k] : open[k];
    }
    in.arms_set = true;
    in.arm_pace = max2(in.arm_pace, 14);
    if (has) in.grip_reflex = 1;
    seizing = true;
    return has;
}

void Swordsman::let_blade_go(World& w, Human& h) {
    for (auto& g : w.grips)
        if (g.on_blade && g.hand == h.first_body + HandL) g.on = false;
    seizing = false;
}

bool Swordsman::fetch(World& w, Human& h, const Controller& c, const SwordPose& then, Intent& in) {
    const SwordDef& d = sword_def(kind);
    const Body &W = w.bodies[weapon], &T = h.b(Thorax);
    const double dt = w.params.dt;
    fetch_t += dt;
    in.move = {};
    in.lean = 0;
    in.crouch = 0;
    in.arm_stiffness = 0.6;
    in.arm_pace = 0;
    in.grip = 0.6;
    auto go = [&](int stage) { fetching = stage; fetch_t = 0; };
    const bool upright = c.mode == Mode::Stand || c.mode == Mode::Step || c.mode == Mode::Kneel;
    const bool has = h.holds(0) == weapon || h.holds(1) == weapon;
    if (!upright) { go(1); in.kneel = false; in.bow = 0; aim(w, h, c, then, in); return true; }  // Knocked down on the way: he starts over.
    if (!fetching) go(1);
    if (has && fetching < 4) { go(4); known = false; }
    if (fetching == 4) {
        const double lift_time = 1.4 + 0.8 * d.mass;  // A heavy sword comes up slower.
        // Drawn into the palm before anything else; then he straightens, and
        // then he is up; the sword comes to the guard meanwhile.
        bool still = false;
        for (const auto& g : w.grips) still = still || (g.on && g.weapon == weapon && g.in_fingers);
        if (still || fetch_t < 0.25) {
            if (still) fetch_t = 0;
            in.kneel = true;
            in.bow = bend_down;
            // The arm stays as it was, soft: nothing is lifted by the fingertips.
            in.arm_stiffness = 0.1;
            in.arm_pace = 2;
            in.grip = 1;
            in.turn = 0;
            if (!has) go(1);
            return true;
        }
        if (!known) {
            // His. How he has it now, seen as a pose, is where the lift begins.
            V3 at = h.b(HandR).point(fist(0)) - T.x;
            Q Qy = yaw_q(c.yaw);
            Q as = W.q;
            for (const auto& g : w.grips)
                if (g.on && g.weapon == weapon && g.hand == h.first_body + HandR) as = h.b(HandR).q * hold_of(g);
            lifted = {unrotate(Qy, at), unrotate(Qy, rotate(as, axis_y)), unrotate(Qy, rotate(as, -axis_z))};
        }
        in.grip = 0.9;
        in.bow = 0;
        straight_for = c.bow_now > 0.03 ? 0 : straight_for + dt;
        in.kneel = c.mode == Mode::Kneel && straight_for < 1.0;
        aim(w, h, c, between(lifted, then, smoothstep((fetch_t - 0.25) / lift_time)), in);
        if (!has) { go(1); return true; }
        if (!in.kneel && c.mode == Mode::Stand && fetch_t > lift_time) { fetching = 0; return false; }
        return true;
    }
    // Where it lies: the place on the handle, and the way the blade points.
    const V3 G = W.point(V3{0, d.lead, 0} - d.com);
    const V3 b = normalize(flat(rotate(W.q, axis_y)), {0, 0, -1}), side = cross(b, up);
    const double face = datan2(-b.x, -b.z);
    // He comes up behind the pommel, facing along the blade, so that kneeling
    // the handle is beside and just ahead of his front foot.
    const V3 stand = flat(G) - b * 0.17 - side * (0.20 + 0.095);
    const V3 mid = (c.sole(h, 0) + c.sole(h, 1)) * 0.5;
    in.arms_set = false;
    in.turn = in.grip_reflex = 0;
    if (fetching == 1) {
        in.bow = 0;
        straight_for = c.bow_now > 0.03 ? 0 : straight_for + dt;
        in.kneel = c.mode == Mode::Kneel && straight_for < 1.0;  // Never up while still bent over.
        if (in.kneel) { in.face = c.yaw; settled_for = 0; return true; }
        V3 to = stand;
        double ahead = dot(mid - G, b), off = dot(mid - G, side);
        // Not over the sword, but round it.
        if (ahead > -0.45 && len(stand - mid) > 0.35) {
            double s = off < 0 ? -1 : 1;
            to = absd(off) < 0.7 ? mid + side * (s * 0.6) : flat(G) - b * 0.8 + side * (s * 0.8);
        }
        V3 way = to - mid;
        double far = len(way);
        // Standing over it, he steps clear before he turns or goes anywhere:
        // a blade underfoot trips him.
        const V3 s0 = flat(W.point(V3{0, -d.grip_len - 0.05, 0} - d.com)), s1 = flat(W.point(V3{0, d.blade, 0} - d.com));
        const V3 near = s0 + (s1 - s0) * clamp(dot(mid - s0, s1 - s0) / max2(len2(s1 - s0), 1e-6), 0, 1);
        const double room = len(mid - near);
        if (room < 0.27 && len(stand - mid) > 0.15) {
            V3 out = room > 0.02 ? (mid - near) / room : side * (off < 0 ? -1.0 : 1.0);
            in.move = out * 0.35;
            in.face = c.yaw;
            settled_for = 0;
            return true;
        }
        // First he turns, on the spot, to face as he will kneel; then he goes
        // there without turning. Both at once is how he falls.
        double turned = absd(wrap_angle(heading(h.b(Pelvis).q) - face));
        in.face = face;
        facing = turned < (facing ? 0.5 : 0.2);
        in.move = facing && far > 0.03 ? way * (min2(0.42, 1.8 * far) / far) : V3{};
        bool there = len(stand - mid) < 0.08 && turned < 0.15;
        settled_for = there || (len(stand - mid) < 0.12 && turned < 0.25 && c.mode == Mode::Stand) ? settled_for + dt : 0;
        if (settled_for > (there ? 0.6 : 1.2) && c.mode == Mode::Stand) go(2);
        return true;
    }
    in.face = face;
    in.kneel = true;
    if (fetching == 2) {
        in.bow = 0;
        if (c.mode == Mode::Kneel && c.kneel_depth >= 1 && (h.knee_force(1) > 10 || fetch_t > 5)) { go(3); known = false; }
        if (fetch_t > 9) go(1);
        return true;
    }
    // Reaching: over it, then down onto it, the palm toward the floor.
    in.bow = bend_down;
    in.lean = 0.3;
    in.arm_stiffness = 0.1;  // Softly: a stiff arm on the floor would push him over.
    in.arm_pace = 2;
    in.grip = 0.02;  // The fingers slack, to fold as the palm comes down.
    if (!known)
        for (int k = 0; k < 4; ++k) arm[0][k] = c.arm_cmd[0][k];
    double down = smoothstep((fetch_t - 1.4) / 0.8);
    V3 want = unrotate(T.q, G + up * (0.16 * (1 - down)) - T.x);
    V3 bl = rotate(in_hand(d), axis_y), palm{-1, 0, 0};
    V3 wb = rotate(W.q, axis_y), wp = normalize(-up * 0.5 - side * 0.6);
    wp = normalize(wp - wb * dot(wp, wb));
    // The hand that has its blade along the sword's and its palm down on it.
    Q turn = from_axes(wb, wp, cross(wb, wp)) * conj(from_axes(bl, palm, cross(bl, palm)));
    miss[0] = arm_reach(h.plan, fist(0), want, conj(T.q) * turn, bl, 0.25, arm[0], known ? 3 : 20);
    known = true;
    in.arms_set = true;
    static const V3 open[4] = {{0, 0, -0.5}, {0, 0, -0.4}, {0.2, 0, 0.1}, {0, 0, 0}};
    static const V3 rest[8] = {{0, 0, 0}, {0.3, 0.6, 0.4}, {1.9, 0.3, 0}, {0, 0, -0.1}, {0, 0, -0.4}, {0, 0, -0.3}, {0.1, 0, -0.2}, {0, 0, -0.2}};
    for (int k = 0; k < 8; ++k) {
        in.arm[0][k] = k < 4 ? arm[0][k] : open[k - 4];
        in.arm[1][k] = rest[k];
    }
    if (down > 0.5)
        for (auto& g : w.grips)
            if (g.weapon == weapon && g.hand == h.first_body + HandR) take_hold(w, h, g, true);
    if (fetch_t > 6) { go(1); known = false; }
    return true;
}

}  // namespace misura
