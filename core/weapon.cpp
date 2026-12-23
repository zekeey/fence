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
const V3 fist_axis{0, -0.5736, -0.8192};  // The way a handle lies in a fist, toward the thumb, hand's frame.
// A long heavy sword is drawn in upright for turning about, once he has this
// far to turn, rad, and wholly so with that much more; at these speeds, of the
// whole way a second, in and out, and kept so for this long after, s,
// unless the sword is wanted elsewhere: the pose he is told turning faster than this, rad/s.
constexpr double draw_from = 0.25, draw_over = 0.5, draw_in = 1.2, draw_out = 0.8, draw_stay = 1, want_rate = 0.5;
// A hand sits ill on the handle when it has slipped this far across, m, been
// turned so far, rad, or slid so far along, m. It opens after so long in quiet, s,
// with less than this share of its hold in use.
constexpr double ill_out = 0.02, ill_turn = 0.7, ill_slid = 0.05, ill_wait = 0.2, ill_calm = 0.35;
// Then it closes again this near its proper place, m, or when it has looked for it this long, s.
constexpr double take_near = 0.01, take_wait = 0.4;
// A hold is worked back to its place once it has slipped this far across or along, m, or tilted so far, rad; not
// while the sword is being moved faster than this, rad/s, or more than this share of
// the hold is in use, standing and stepping.
constexpr double seat_out = 0.005, seat_slid = 0.01, seat_tilt = 0.15, seat_moving = 3, seat_strain = 0.35, seat_step = 0.2, seat_second = 4;
// Taking a sword up, a handle this near his open hand, m, is helped into it, by at most so much, N and N m.
constexpr double help_reach = 0.5, help_force = 90, help_torque = 20;
constexpr double restart_calm = 0.3;  // The sword's asked-for motion below which a cornered arm starts over.
constexpr double regain_after = 1.5, regain_time = 1.2, regain_stay = 3;  // A hand off this long, he moves the sword where it can take hold, in so long, s.
constexpr double near_enough = 0.35;   // The sword's balance this near over his middle, m, is close enough to turn with.
constexpr double floor_ease = 0.4;    // How soon after a stroke he lifts it off, s.
constexpr double floor_room = 0.12;   // How near the floor he lets the point hang, m.
constexpr double lead_turn = 0.4;     // rad.
constexpr double over_thigh = -0.12;   // Of the hands, from the chest's middle, m.
V3 mirror_v(const V3& v) { return {-v.x, v.y, v.z}; }
// How far a handle is rolled round in the fist from how it is best held.
double rolled(const Grip& g) {
    Q r = conj(g.made) * g.rest;
    return wrap_angle(2 * datan2(dot(r.v(), g.axis), r.w));
}
// A hand not hurt past use, nor the arm that brings it.
bool can_hold(const Human& h, int s) {
    return min2(min2(h.limb_strength[upper_arm(s)], h.limb_strength[forearm(s)]), min2(h.limb_strength[hand(s)], h.limb_strength[fingers(s)])) > 0.3;
}
// The hold to aim by: as it is, but for a roll too great to be made up with
// the wrist. That is for the fingers; till then the hand goes where it would.
Q hold_of(const Grip& g, double most = 0.25) {
    double e = rolled(g);
    return g.rest * axis_angle(g.axis, clamp(e, -most, most) - e);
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

bool take_hold(World& w, Human& h, Grip& g, bool snatched) {
    if (g.on) return true;
    // A hand beaten open does not close again at once, nor on a handle flying past.
    if (g.free_for < 0.2) return false;
    const Body &H = w.bodies[g.hand], &W = w.bodies[g.weapon];
    int side = H.seg == HandL;
    V3 at = H.point(g.at_hand);
    if (len(W.velocity_at(at) - H.velocity_at(at)) > (snatched ? 3.5 : 1.0)) return false;
    if (h.limp || h.j(fingers(side)).drive.strength.z < 0.1) return false;
    V3 off = unrotate(W.q, H.point(g.at_hand) - W.x) - g.nominal_at;
    double along = dot(off, g.axis);
    Q now = conj(H.q) * W.q;
    // The handle has to lie in the palm, and across it the way a fist closes.
    V3 a = rotate(now, g.axis), want = rotate(g.nominal, g.axis);
    if (dot(a, want) < 0.85) return false;
    V3 aside = off - g.axis * along;
    if (absd(along) > 0.03 || len(aside) > (snatched ? 0.045 : 0.02)) return false;
    g.in_fingers = len(aside) > 0.02;  // Drawn into the palm from there.
    // A round handle can be taken at any turn about its own axis.
    g.at_weapon = unrotate(W.q, H.point(g.at_hand) - W.x);
    g.rest = now;
    g.nominal = qnormalize(from_to(a, want) * now);
    g.on = true;
    g.seating = false;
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
            {{0.014, 0.362, -0.612}, {-0.160, -0.931, -0.329}, {0.406, 0.242, -0.881}},
        },
        {
            {{0.08, -0.23, -0.45}, {-0.11, 0.58, -0.81}, {-0.05, -0.81, -0.58}},
            {{0.14, 0.26, -0.22}, {-0.10, 0.71, 0.70}, {-0.02, 0.70, -0.72}},
            {{0.11, -0.36, -0.48}, {-0.49, -0.02, -0.87}, {0.04, -1.00, 0.00}},
            {{0.17, 0.04, -0.31}, {-0.09, 0.97, 0.21}, {0.06, 0.21, -0.97}},
            {{-0.13, 0.03, -0.32}, {-0.04, 0.99, 0.16}, {-0.06, 0.16, -0.99}},
            {{0.017, 0.341, -0.598}, {-0.166, -0.967, -0.192}, {0.470, 0.093, -0.878}},
        },
    };
    // One hand alone reaches a flatter hanging guard than two.
    static const SwordPose one_handed_hanging = {{0.13, 0.33, -0.48}, {-0.36, -0.49, -0.80}, {0.52, 0.60, -0.60}};
    if (g == Guard::Hanging && sword_def(s).off == 0) return one_handed_hanging;
    return p[s == Sword::Great][static_cast<int>(g)];
}

// The sword over his head, on its way into the hanging guard or out of it.
static SwordPose over_head(bool great, bool out) {
    // In, and out; the longsword's and the greatsword's.
    static const SwordPose over[2][2] = {{{{0.008, 0.393, -0.320}, {-0.777, 0.271, 0.569}, {-0.330, 0.595, -0.733}},
                                          {{-0.085, 0.354, -0.441}, {-1.000, 0.025, 0.000}, {0.009, 0.372, -0.928}}},
                                         {{{-0.013, 0.536, -0.547}, {-0.932, 0.083, 0.352}, {-0.145, 0.806, -0.573}},
                                          {{-0.084, 0.480, -0.550}, {-0.957, 0.226, 0.182}, {0.020, 0.678, -0.735}}}};
    return over[great][out];
}

// With both hands the sword goes into the hanging guard, and out of it, over
// the head: the way was found by search. One hand opens on it for a moment.
Stroke guard_change(Guard from, Guard to, Sword s, bool kneeling) {
    const bool great = s == Sword::Great, two = sword_def(s).off != 0;
    const SwordPose a = guard_pose(from, s), b = guard_pose(to, s);
    if (two && (from == Guard::Hanging) != (to == Guard::Hanging)) {
        static const double time[2][2] = {{1.34, 0.95}, {2.04, 1.83}};
        const int out = from == Guard::Hanging;
        return {a, over_head(great, out), b, time[great][out] * (kneeling ? 1.5 : 1)};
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
            {{{0.390, 0.277, 0.053}, {0.753, 0.625, 0.206}, {-0.150, 0.468, -0.871}, 0.33}, {{0.029, -0.173, -0.156}, {0.206, 0.400, -0.893}, {-0.330, -0.831, -0.448}, -0.40}, {{0.174, -0.629, -0.172}, {-0.105, -0.792, -0.601}, {-0.308, -0.549, 0.777}, 0.14}, 0.46},
            {{{0.095, 0.411, -0.260}, {0.327, 0.596, 0.733}, {-0.055, 0.787, -0.615}, -0.04}, {{0.148, -0.080, -0.487}, {0.136, 0.134, -0.982}, {-0.839, -0.511, -0.186}, 0.12}, {{0.301, -0.663, -0.160}, {-0.091, -0.779, -0.621}, {-0.639, -0.432, 0.636}, 0.16}, 0.25},
            {{{-0.242, 0.391, -0.233}, {-0.609, 0.775, 0.170}, {0.657, 0.613, -0.439}, 0.26}, {{-0.103, -0.071, -0.440}, {-0.825, 0.506, -0.253}, {0.296, 0.005, -0.955}, -0.47}, {{0.009, -0.464, -0.453}, {0.978, -0.202, -0.055}, {-0.082, -0.612, 0.786}, -0.56}, 0.48},
            {{{0.444, 0.024, -0.196}, {0.670, 0.106, 0.735}, {0.713, 0.184, -0.677}, -0.04}, {{0.088, -0.137, -0.482}, {0.865, 0.148, -0.479}, {-0.453, 0.640, -0.621}, 0.19}, {{-0.131, -0.464, -0.358}, {-0.966, -0.259, -0.021}, {0.214, -0.837, 0.504}, 0.53}, 0.27},
            {{{-0.323, 0.191, -0.221}, {0.114, 0.061, 0.992}, {-0.720, 0.693, 0.040}, 0.36}, {{0.113, -0.138, -0.576}, {-0.501, 0.402, -0.767}, {0.820, 0.503, -0.273}, -0.25}, {{0.362, -0.550, -0.233}, {0.876, 0.476, -0.075}, {0.307, -0.431, 0.849}, -0.70}, 0.48},
            {{{0.394, -0.256, -0.064}, {0.381, 0.013, -0.924}, {-0.905, 0.210, -0.370}, -0.02}, {{0.217, -0.550, -0.309}, {0.746, -0.626, -0.227}, {0.616, 0.778, -0.122}, 0.53}, {{-0.384, -0.037, -0.358}, {-0.786, 0.410, -0.463}, {-0.528, -0.055, 0.848}, 0.50}, 0.41},
            {{{0.237, -0.473, 0.069}, {-0.218, 0.196, -0.956}, {0.115, -0.968, -0.225}, -0.40}, {{0.102, -0.212, -0.558}, {-0.168, 0.009, -0.986}, {-0.303, -0.952, 0.043}, -0.14}, {{-0.112, -0.116, -0.667}, {-0.346, 0.560, -0.752}, {0.146, -0.760, -0.633}, 0.13}, 0.41},
        },
        {
            {{{0.130, 0.428, -0.100}, {0.211, 0.891, 0.401}, {0.029, 0.404, -0.914}, 0.34}, {{0.112, -0.048, -0.377}, {-0.172, 0.262, -0.949}, {0.383, -0.870, -0.310}, -0.70}, {{0.362, -0.457, 0.096}, {0.069, -0.860, -0.506}, {0.176, -0.488, 0.855}, 0.57}, 0.39},
            {{{0.100, 0.426, -0.182}, {0.346, 0.441, 0.828}, {0.477, 0.677, -0.560}, -0.03}, {{-0.070, -0.280, -0.383}, {0.375, -0.025, -0.927}, {0.083, -0.995, 0.061}, -0.31}, {{0.331, -0.458, -0.136}, {0.155, -0.919, -0.362}, {-0.622, -0.375, 0.688}, 0.38}, 0.25},
            {{{-0.313, 0.427, -0.199}, {-0.448, 0.098, 0.889}, {-0.688, 0.597, -0.413}, 0.10}, {{-0.259, -0.332, -0.376}, {-0.260, 0.869, -0.422}, {0.069, -0.419, -0.905}, -0.54}, {{-0.256, -0.416, -0.431}, {0.473, -0.464, -0.749}, {-0.092, -0.872, 0.482}, -0.35}, 0.25},
            {{{0.342, -0.257, -0.231}, {0.893, 0.355, 0.274}, {0.355, -0.185, -0.916}, -0.26}, {{0.329, -0.035, -0.406}, {0.855, 0.516, 0.043}, {-0.422, 0.743, -0.519}, 0.04}, {{-0.289, -0.531, -0.274}, {-0.998, 0.039, -0.039}, {-0.054, -0.550, 0.833}, 0.65}, 0.42},
            {{{-0.233, 0.135, -0.246}, {-0.127, 0.707, 0.696}, {-0.338, 0.628, -0.701}, -0.02}, {{0.011, -0.010, -0.365}, {-0.621, 0.463, -0.632}, {0.646, -0.154, -0.748}, -0.01}, {{0.363, -0.379, 0.056}, {0.945, -0.280, -0.169}, {-0.005, -0.528, 0.849}, -0.52}, 0.25},
            {{{0.075, -0.585, -0.120}, {0.763, -0.636, -0.112}, {-0.012, 0.159, -0.987}, 0.46}, {{-0.466, -0.054, -0.526}, {0.308, -0.945, -0.111}, {0.650, 0.294, -0.701}, 0.54}, {{-0.463, -0.025, -0.411}, {0.518, 0.670, -0.531}, {0.064, 0.589, 0.806}, 0.62}, 0.38},
            {{{0.185, -0.383, -0.092}, {-0.220, -0.179, -0.959}, {0.199, -0.971, 0.135}, 0.03}, {{0.150, -0.170, -0.691}, {-0.334, -0.189, -0.924}, {0.325, -0.943, 0.075}, 0.23}, {{-0.008, -0.207, -0.686}, {-0.181, -0.013, -0.983}, {0.002, -1.000, 0.013}, 0.08}, 0.31},
        },
        {
            {{{0.126, 0.304, -0.100}, {0.093, 0.993, 0.080}, {-0.020, 0.082, -0.996}, 0.01}, {{0.163, -0.120, -0.443}, {0.048, 0.325, -0.944}, {-0.483, -0.820, -0.307}, -0.49}, {{0.416, -0.302, 0.189}, {-0.001, -0.319, -0.948}, {-0.967, -0.239, 0.082}, 0.56}, 0.35},
            {{{0.175, 0.265, -0.211}, {0.729, -0.017, 0.685}, {0.424, 0.796, -0.432}, -0.00}, {{0.252, -0.206, -0.255}, {0.363, 0.650, -0.668}, {-0.410, -0.533, -0.741}, -0.30}, {{0.344, -0.430, 0.024}, {-0.038, -0.543, -0.839}, {-0.209, -0.817, 0.538}, 0.55}, 0.41},
            {{{-0.277, 0.605, -0.317}, {-0.377, 0.340, 0.862}, {-0.283, 0.844, -0.456}, 0.04}, {{-0.298, -0.285, -0.656}, {0.115, 0.383, -0.916}, {0.030, -0.923, -0.383}, -0.43}, {{-0.154, -0.439, -0.467}, {0.521, -0.849, -0.090}, {-0.734, -0.499, 0.461}, 0.19}, 0.45},
            {{{0.045, 0.320, -0.382}, {0.389, 0.894, 0.224}, {0.530, -0.018, -0.848}, -0.43}, {{0.050, -0.203, -0.547}, {0.404, 0.530, -0.746}, {-0.861, -0.056, -0.505}, -0.04}, {{-0.293, -0.337, -0.495}, {-0.833, 0.395, -0.388}, {-0.538, -0.744, 0.396}, 0.53}, 0.50},
            {{{-0.360, 0.058, -0.455}, {-0.648, 0.722, 0.244}, {-0.048, 0.281, -0.959}, 0.07}, {{0.195, -0.138, -0.415}, {-0.757, 0.652, -0.049}, {0.361, 0.355, -0.863}, -0.67}, {{0.334, -0.366, 0.085}, {0.643, 0.266, -0.718}, {0.664, -0.661, 0.350}, -0.54}, 0.61},
            {{{-0.019, -0.490, -0.372}, {0.917, -0.372, 0.143}, {0.101, -0.130, -0.986}, 0.50}, {{-0.468, -0.228, -0.262}, {0.775, -0.631, -0.035}, {0.324, 0.445, -0.835}, 0.63}, {{-0.357, -0.290, -0.528}, {-0.855, 0.285, -0.434}, {-0.443, 0.035, 0.896}, 0.70}, 0.80},
            {{{0.219, -0.376, -0.115}, {-0.158, -0.009, -0.987}, {0.526, -0.847, -0.076}, 0.19}, {{0.296, -0.250, -0.577}, {-0.257, 0.066, -0.964}, {0.749, -0.617, -0.242}, -0.44}, {{0.133, -0.166, -0.641}, {0.176, 0.485, -0.857}, {-0.716, -0.534, -0.450}, -0.02}, 0.39},
        },
    };
    return table[s == Sword::Great ? 2 : (sword_def(s).off != 0 ? 1 : 0)][static_cast<int>(c)];
}

Stroke lunge_thrust(Sword s) {
    static const Stroke table[sword_count] = {
        {{{0.153, -0.384, -0.317}, {-0.020, 0.170, -0.985}, {0.023, -0.985, -0.170}, -0.18}, {{0.050, -0.313, -0.611}, {-0.244, -0.458, -0.855}, {-0.149, -0.854, 0.499}, -0.09}, {{-0.101, -0.177, -0.727}, {-0.237, -0.459, -0.856}, {-0.389, -0.763, 0.517}, 0.14}, 0.45},
        {{{0.305, -0.473, 0.038}, {-0.547, 0.658, -0.518}, {-0.053, -0.644, -0.763}, -0.40}, {{0.131, -0.309, -0.176}, {-0.129, 0.101, -0.987}, {0.115, -0.987, -0.116}, -0.05}, {{-0.026, -0.086, -0.853}, {-0.578, -0.581, -0.573}, {-0.456, -0.353, 0.817}, 0.59}, 0.62},
        {{{0.167, -0.525, -0.146}, {-0.592, 0.278, -0.756}, {-0.040, -0.947, -0.317}, -0.40}, {{0.066, -0.325, -0.263}, {-0.077, 0.088, -0.993}, {0.295, -0.950, -0.107}, -0.05}, {{0.037, -0.109, -0.753}, {0.045, -0.143, -0.989}, {-0.376, -0.919, 0.116}, 0.25}, 0.68},
        {{{0.219, -0.256, -0.126}, {-0.039, 0.497, -0.867}, {-0.573, -0.722, -0.388}, -0.06}, {{0.150, -0.285, -0.349}, {-0.301, 0.242, -0.922}, {-0.395, -0.912, -0.111}, -0.20}, {{0.138, -0.173, -0.639}, {-0.090, -0.138, -0.986}, {-0.283, -0.946, 0.158}, -0.13}, 0.33},
    };
    return table[static_cast<int>(s)];
}
double lunge_lead(Sword s) {
    static const double lead[sword_count] = {0.00, 0.16, 0.08, 0.06};
    return lead[static_cast<int>(s)];
}

// Where the blade stops each stroke: found by search, over several distances
// and offsets, longsword against longsword, starting from the middle guard.
Stroke parry_stroke(Cut against, const SwordPose& from) {
    static const SwordPose table[cut_count] = {
        {{-0.270, 0.179, -0.493}, {-0.968, 0.226, 0.112}, {-0.099, 0.066, -0.993}},
        {{0.019, 0.084, -0.676}, {0.029, 0.649, -0.761}, {-0.929, -0.262, -0.260}},
        {{0.215, -0.456, -0.183}, {0.910, 0.022, -0.414}, {0.308, -0.705, 0.639}},
        {{-0.265, -0.098, -0.095}, {0.641, 0.678, 0.359}, {-0.717, 0.363, 0.595}},
        {{0.248, -0.047, -0.385}, {-0.381, 0.813, 0.441}, {0.393, 0.574, -0.718}},
        {{0.149, -0.424, -0.367}, {-0.681, 0.086, -0.728}, {-0.231, -0.967, 0.103}},
        {{-0.254, -0.251, -0.416}, {0.891, -0.289, 0.349}, {0.085, -0.651, -0.755}},
    };
    const SwordPose& to = table[static_cast<int>(against)];
    return {from, between(from, to, 0.5), to, 0.24};
}

Stroke drawn_stroke(Cut c) {
    static const Stroke table[cut_count] = {
        {{{0.08, 0.32, -0.16}, {0.05, 0.58, 0.81}, {0, 0.81, -0.58}, -0.10}, {{0.05, 0.00, -0.50}, {0, 0.32, -0.95}, {0, -0.95, -0.32}, 0.0}, {{0.02, -0.36, -0.44}, {-0.04, -0.42, -0.91}, {0, -0.91, 0.42}, 0.10}, 1},
        {{{0.24, 0.22, -0.16}, {0.48, 0.66, 0.58}, {-0.30, 0.76, -0.58}, -0.45}, {{0.08, -0.02, -0.50}, {0.12, 0.28, -0.95}, {-0.70, -0.66, -0.28}, 0.05}, {{-0.14, -0.34, -0.40}, {-0.62, -0.40, -0.67}, {-0.45, -0.60, 0.66}, 0.45}, 1},
        {{{-0.14, 0.24, -0.24}, {-0.48, 0.66, 0.58}, {0.30, 0.76, -0.58}, 0.45}, {{0.02, -0.02, -0.50}, {-0.12, 0.28, -0.95}, {0.70, -0.66, -0.28}, 0.0}, {{0.20, -0.34, -0.38}, {0.62, -0.40, -0.67}, {0.45, -0.60, 0.66}, -0.40}, 1},
        {{{0.28, 0.02, -0.18}, {0.82, 0.22, 0.53}, {0.52, -0.10, -0.85}, -0.55}, {{0.09, -0.02, -0.50}, {0.22, 0.17, -0.96}, {-0.97, -0.05, -0.22}, 0.05}, {{-0.16, -0.10, -0.40}, {-0.90, -0.04, -0.43}, {-0.43, 0.0, 0.90}, 0.50}, 1},
        {{{-0.18, 0.04, -0.28}, {-0.82, 0.22, 0.53}, {-0.52, -0.10, -0.85}, 0.55}, {{0.03, -0.02, -0.50}, {-0.22, 0.17, -0.96}, {0.97, -0.05, -0.22}, 0.0}, {{0.26, -0.10, -0.34}, {0.90, -0.04, -0.43}, {0.43, 0.0, 0.90}, -0.50}, 1},
        {{{0.24, -0.36, -0.16}, {0.50, -0.55, 0.40}, {0.35, -0.35, -0.87}, -0.40}, {{0.08, -0.24, -0.48}, {0.16, -0.10, -0.98}, {-0.30, 0.95, -0.12}, 0.05}, {{-0.10, 0.12, -0.40}, {-0.38, 0.80, -0.46}, {-0.45, 0.28, 0.85}, 0.40}, 1},
        {{{0.17, -0.26, -0.14}, {0.0, 0.10, -0.99}, {0, -0.99, -0.10}, -0.35}, {{0.10, -0.10, -0.46}, {0.0, 0.18, -0.98}, {0, -0.98, -0.18}, 0.05}, {{0.05, -0.02, -0.68}, {-0.02, 0.20, -0.98}, {0, -0.98, -0.20}, 0.40}, 1},
    };
    return table[static_cast<int>(c)];
}

Stroke drawn_lunge() {
    static const Stroke lunge = {{{0.17, -0.24, -0.16}, {0.0, 0.08, -1.0}, {0, -1.0, -0.08}, -0.35}, {{0.09, -0.04, -0.52}, {0.0, 0.28, -0.96}, {0, -0.96, -0.28}, 0.25}, {{0.04, 0.06, -0.72}, {-0.02, 0.37, -0.93}, {0, -0.93, -0.37}, 0.60}, 1};
    return lunge;
}

SwordPose drawn_parry(Cut against) {
    static const SwordPose table[cut_count] = {
        {{0.20, 0.20, -0.42}, {-0.93, 0.18, -0.32}, {0.15, 0.96, -0.24}, 0.10},
        {{-0.16, -0.02, -0.42}, {-0.05, 0.94, -0.34}, {-0.98, -0.05, -0.20}, 0.30},
        {{0.26, -0.02, -0.40}, {0.05, 0.94, -0.34}, {0.98, -0.05, -0.20}, -0.30},
        {{-0.20, -0.14, -0.40}, {-0.03, 0.97, -0.24}, {-0.99, -0.03, -0.12}, 0.40},
        {{0.28, -0.14, -0.38}, {0.03, 0.97, -0.24}, {0.99, -0.03, -0.12}, -0.40},
        {{0.18, -0.20, -0.42}, {-0.70, -0.52, -0.49}, {-0.20, -0.50, -0.84}, 0.05},
        {{-0.06, -0.20, -0.42}, {-0.10, 0.55, -0.83}, {-0.95, -0.20, -0.02}, 0.30},
    };
    return table[static_cast<int>(against)];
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
    // Told no more to take it up, he straightens and goes on as before.
    if (fetching && w.tick != fetched_at) leave_off(in);
    // Turning about, a long heavy sword is drawn in upright, close to him.
    // (What he already holds close and upright needs no drawing in.)
    const double far_out = len(flat(asked_pose.at + normalize(asked_pose.point) * (d.balance - d.lead)));
    const double bulk = clamp((d.mass * d.blade - 1.2) / 2.0, 0, 1) * clamp((far_out - near_enough) / 0.2, 0, 1);
    const bool striking = in.arm_stiffness > 1;
    const bool coming = fetching;  // Up with it from the floor.
    const double about = striking ? 0 : clamp((absd(wrap_angle(in.face - c.yaw)) - draw_from) / draw_over, 0, 1);
    // (Wanted elsewhere, it is not kept: he raises it for what is to come.)
    const Q told = asked_pose.rotation();
    const bool wanted = known && len(qlog(told * conj(told_was))) > want_rate * w.params.dt;
    told_was = told;
    keep_drawn = striking || wanted ? 0 : about > 0 ? draw_stay : max2(0, keep_drawn - w.params.dt);
    drawn_in = move_to(drawn_in, keep_drawn > 0 ? max2(drawn_in, bulk * about) : bulk * about, (about > 0 ? draw_in : draw_out) * w.params.dt);
    SwordPose p = asked_pose;
    if (drawn_in > 0) p = between(p, guard_pose(p.at.x < 0 ? Guard::Left : Guard::Right, kind), smoothstep(drawn_in));
    // Some poses two hands can come to but not take up: with one off for long he
    // moves the sword where it can close again, and then goes back.
    if (d.off != 0) {
        int on = 0;
        bool able = !seizing;  // (A hand hurt, or busy elsewhere, is not to be waited for.)
        for (const auto& g : w.grips) {
            if (g.weapon != weapon || g.hand < h.first_body || g.hand >= h.first_body + seg_count) continue;
            on += g.on;
            const int s = g.hand == h.first_body + HandL;
            if (!g.on) able = able && can_hold(h, s);
        }
        // (A hold just taken and lost again is none.)
        one_for = on == 1 ? one_for + w.params.dt : max2(0, one_for - 3 * w.params.dt);
        const bool may = known && !striking && !coming && (c.mode == Mode::Stand || c.mode == Mode::Step);
        // He does it for a pose he is to stay in, and if twice has not served,
        // or he has waited there in vain, he makes do with one hand.
        if (!may || !able || wanted) one_for = 0;
        both_for = on == 2 && regain <= 0 ? both_for + w.params.dt : 0;
        if (wanted || both_for > regain_stay) regains = 0;  // (It has served: another time is another matter.)
        regain_for = regain >= 1 ? regain_for + w.params.dt : 0;
        const bool vain = regain_for > regain_stay;
        if (vain) regains = 2;
        if (regains > 1 && (vain || regain_for == 0)) one_for = 0;
        const bool hangs = p.point.y < -0.4;
        const Stroke way = guard_change(Guard::High, Guard::Hanging, kind);
        regain = striking ? 0 : move_to(regain, one_for > regain_after ? 1 : 0, w.params.dt / (hangs ? way.time : regain_time));
        if (regain >= 1 && regain_for == 0) ++regains;
        if (regain > 0 && hangs) {
            // The way it came down there, back up, and down again.
            Stroke back = way;
            back.to = p;
            p = back.at((1 - regain) * way.time);
        } else if (regain > 0) {
            p = between(p, guard_pose(Guard::Middle, kind), smoothstep(regain));
        }
    }
    const Body& T = h.b(Thorax);
    const Body& W = w.bodies[weapon];
    // The sword goes round with his chest, not ahead of it to where he means
    // to face: only a little of that lead is for the arms to take up.
    const double chest = wrap_angle(heading(T.q) - c.turn_now);
    const Q Qy = yaw_q(chest + clamp(wrap_angle(c.yaw - chest), -lead_turn, lead_turn));
    // Nor does he mean to let the point down onto the floor, but in a stroke:
    // hanging, it swings forward as he sinks. After a stroke that comes back
    // over him by and by.
    off_floor = striking || coming ? 0 : known ? min2(1, off_floor + w.params.dt / floor_ease) : 1;
    if (off_floor > 0) {
        const double meant = T.x.y + p.at.y, hand = known ? min2(meant, W.point(V3{0, d.lead, 0} - d.com).y) : meant;
        const double room = clamp((floor_room - hand) / (d.blade - d.lead), -1, 0.9);
        const V3 y = normalize(p.point);
        if (y.y < room) {
            const V3 on = normalize(flat(y), {0, 0, -1});
            const Q q = qslerp(Q{}, from_to(y, on * dsqrt(1 - room * room) + up * room), smoothstep(off_floor));
            p.point = rotate(q, y);
            p.edge = rotate(q, p.edge);
        }
    }
    const bool upright = c.mode == Mode::Stand || c.mode == Mode::Step || c.mode == Mode::Kneel;
    // Coming up off his knee with it he has enough to do: he keeps the hold he has.
    const bool on_feet = upright && c.mode != Mode::Kneel && !coming;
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
            if (g.weapon == weapon && g.hand == h.first_body + hand(s) && !g.on && upright) {
                // Opened to take a better hold, it waits till it is well placed.
                V3 off = unrotate(W.q, h.b(hand(s)).point(g.at_hand) - W.x) - g.nominal_at;
                if (on_feet && g.free_for < take_wait && len(off) > take_near) continue;
                if (take_hold(w, h, g)) hold[s] = &g;
            }
    if (!known)
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm[s][k] = c.arm_cmd[s][k];
    if (!upright) {
        // Falling, a hand clenches on what it holds. To get up he lets go: he
        // needs both hands to rise by, and a sword under him is in the way.
        // (Told to stay down, he keeps it.)
        if (c.mode == Mode::Rise || (c.mode == Mode::Down && in.rise))
            for (auto& g : w.grips)
                if ((&g == hold[0] && !keeps) || (&g == hold[1] && !(keeps && !hold[0]))) { g.on = false; g.free_for = 0; }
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
    // (One hand alone leaves a great roll to the fingers. Two would only wring
    // the handle between them, if either aimed by a hold it has not got.)
    const double as_is = hold[other] && on_feet && in.arm_stiffness < 1 ? pi : 0.25;
    V3 at, at2, short_by{}, twist_by{};
    Q q, q2;
    reach(first, lead + rotate(sword, hold[first]->at_weapon - lead_at), sword * conj(hold_of(*hold[first], as_is)),
          rotate(hold_of(*hold[first], as_is), axis_y), 1, passes, at, q);
    if (hold[other]) {
        // Both holding, they drive it to the one place, which is where the
        // leading arm can really bring it. Where the other cannot follow,
        // the sword gives way toward it, until both hands sit easily.
        const Q got = q * hold_of(*hold[first], as_is);
        const V3 want = at + rotate(got, hold[other]->at_weapon - hold[first]->at_weapon);
        reach(other, want, got * conj(hold_of(*hold[other], as_is)), rotate(hold_of(*hold[other], as_is), axis_y), 1, passes, at2, q2);
        short_by = at2 - want;
        twist_by = qlog(q2 * hold_of(*hold[other], as_is) * conj(got));
        V3 a = rotate(got, axis_y), b = rotate(q2 * hold_of(*hold[other], as_is), axis_y);
        // Two hands wrung against each other with the sword at rest, one
        // eases off and takes hold afresh.
        double strain = max2(hold[0]->strain, hold[1]->strain);
        cramp = moving < 0.3 && strain > 0.45 ? cramp + dt : max2(0, cramp - dt);
        if ((known && (miss[other] > 0.06 || dot(a, b) < 0.80)) || cramp > 0.3) {
            for (auto& g : w.grips)
                if (&g == hold[other]) { g.on = false; g.free_for = 0; }
            cramp = 0;
        }
        // A hand the handle has slipped in sits ill, and the next jolt would
        // have it out. In a quiet moment it opens and takes hold afresh.
        else {
            int worse = -1;
            double worst = 1;
            for (int s = 0; s < 2; ++s) {
                const Grip& g = *hold[s];
                V3 off = g.at_weapon - g.nominal_at;
                double slid = dot(off, g.axis), out = len(off - g.axis * slid);
                double turned = dacos(clamp(dot(rotate(g.rest, g.axis), rotate(g.made, g.axis)), -1, 1));
                double ill = max2(out / ill_out, max2(turned / ill_turn, absd(slid) / ill_slid));
                if (ill > worst) { worst = ill; worse = s; }
            }
            bool quiet = worse >= 0 && on_feet && moving < 0.5 && strain < ill_calm && in.arm_stiffness < 1 && hold[1 - worse]->strain < ill_calm;
            ill_for = quiet ? ill_for + dt : 0;
            if (ill_for > ill_wait) {
                // (Only if it can reach its proper place from here.)
                V3 probe[4] = {arm[worse][0], arm[worse][1], arm[worse][2], arm[worse][3]};
                V3 want = unrotate(T.q, W.point(hold[worse]->nominal_at) - T.x), axis = rotate(in_hand(d), axis_y);
                Q turn = conj(T.q) * W.q * conj(in_hand(d));
                if (worse) { want = mirror_v(want); turn = mirror_q(turn); axis = mirror_v(axis); }
                V3 to;
                Q as;
                bool can = arm_reach(h.plan, fist(0), want, turn, axis, 0.5, probe, 12, &to, &as) < 0.015 &&
                           dot(rotate(as, axis), rotate(turn, axis)) > 0.9;
                for (auto& g : w.grips)
                    if (can && &g == hold[worse]) { g.on = false; g.free_for = 0; }
                ill_for = can ? 0 : -1;  // (Else he asks again in a second.)
            }
        }
    } else if (two) {
        // A free hand goes to its place on the handle, if it is near.
        const V3 want = unrotate(T.q, W.point(V3{0, other ? d.off : d.lead, 0} - d.com) - T.x);
        reach(other, want, conj(T.q) * W.q * conj(in_hand(d)), rotate(in_hand(d), axis_y), on_feet ? 0.5 : 0, passes, at2, q2);
        // The sword still, an arm that has worked itself into a corner tries again
        // from the easy position it hangs in.
        if (moving < restart_calm && miss[other] > 0.1 && w.tick % 24 == 0) {
            const V3 was[4] = {arm[other][0], arm[other][1], arm[other][2], arm[other][3]};
            const double short_of = miss[other];
            const V3 at_was = at2;
            const Q q_was = q2;
            static const V3 easy[4] = {{0, 0, 0.05}, {0.6, 0.1, 0.2}, {1.0, 0.1, 0}, {-0.1, 0, 0}};
            for (int k = 0; k < 4; ++k) arm[other][k] = easy[k];
            reach(other, want, conj(T.q) * W.q * conj(in_hand(d)), rotate(in_hand(d), axis_y), on_feet ? 0.5 : 0, 20, at2, q2);
            if (miss[other] > short_of - 0.03) {
                for (int k = 0; k < 4; ++k) arm[other][k] = was[k];
                miss[other] = short_of;
                at2 = at_was;
                q2 = q_was;
            }
        }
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
        if (!g.on || g.in_fingers || coming || in.arm_stiffness > 1 || tight > 0.2) continue;
        double e = rolled(g);
        if (absd(e) < (resettling ? 0.05 : 0.2)) continue;
        g.roll = clamp(-5 * e, -4, 4);
        in.grip_most = 0.4;
    }
    resettling = in.grip_most < 1;
    // And one that has slipped they work back to its place, a hand at a time,
    // whenever the sword is not in use and his feet are under him: the hand
    // eased in a lunge shifts his weight, and that has felled him.
    {
        Grip* worst = nullptr;
        double ill = 1;
        bool quiet = on_feet && !c.was_out && in.lunge <= 0 && in.arm_stiffness < 1 && moving < seat_moving && tight < 0.5, busy = false;
        for (auto& g : w.grips) {
            if (g.weapon != weapon || g.hand < h.first_body || g.hand >= h.first_body + seg_count || !g.on || g.in_fingers) continue;
            if (g.strain > (c.mode == Mode::Step ? seat_step : seat_strain)) quiet = false;
            if (g.seating) busy = true;
            const V3 off = g.at_weapon - g.nominal_at;
            const double slid = dot(off, g.axis), out = len(off - g.axis * slid);
            const double tilt = dacos(clamp(dot(rotate(g.rest, g.axis), rotate(g.nominal, g.axis)), -1, 1));
            // (Of two hands the second takes the handle as the first gives it to
            // it; put quite right, it would push the sword askew.)
            const double leave = hold[0] && hold[1] && &g == hold[other] ? seat_second : 1;
            const double bad = max2(out / seat_out, max2(absd(slid) / seat_slid, tilt / seat_tilt)) / leave;
            if (bad > ill) { ill = bad; worst = &g; }
        }
        if (!quiet) {
            if (in.arm_stiffness > 1 || moving > 2 * seat_moving || tight > 0.5 || c.was_out)
                for (auto& g : w.grips)
                    if (g.weapon == weapon) g.seating = false;
        } else if (worst && !busy) worst->seating = true;
    }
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
    let_blade_go(w, h);
    leave_off(in);
    in.turn = in.crouch = in.lunge = 0;
    in.grip_most = 1;
    in.face = yaw;
    h.refresh();
    for (auto& g : w.grips)
        if (g.weapon == weapon) {  // (Any other man's hand on it is off it too.)
            g.on = g.hand == h.first_body + HandR;
            g.free_for = 9;
        }
    auto a = standing_guard();
    h.pose(a, at, yaw);
    c.reset(h);
    known = false;
    bring = give_at = give_turn = {};
    cramp = 0;
    drawn_in = keep_drawn = ill_for = 0;
    off_floor = 1;
    regain = one_for = regain_for = both_for = 0;
    regains = 0;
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
        if (g.weapon == weapon && !g.on && !g.on_blade && g.hand >= h.first_body && g.hand < h.first_body + seg_count) take_hold(w, h, g);
}

bool Swordsman::seize(World& w, Human& h, int theirs, Sword their_kind, const V3& pull, Intent& in) {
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
        // Taken as any handle is: lying across the fist one way or the other,
        // in the palm or within the fingers' reach of it, and not flying past.
        const V3 along = rotate(H.q, fist_axis);
        const double way = dot(along, axis) < 0 ? -1 : 1;
        if (best < 0.06 && apart < (best < 0.02 ? 2.5 : 1.5) && dot(along, axis) * way > 0.8 && !h.limp &&
            h.j(fingers(1)).drive.strength.z > 0.1 && (!mine || mine->free_for > 0.2)) {
            if (!mine) { w.grips.push_back(Grip{}); mine = &w.grips.back(); }
            Grip& g = *mine;
            g = Grip{};
            g.hand = me;
            g.weapon = theirs;
            g.at_hand = fist(1);
            g.axis = normalize(at->b - at->a);
            g.at_weapon = unrotate(W.q, palm - W.x);
            g.nominal_at = local;
            g.rest = conj(H.q) * W.q;
            g.nominal = g.made = qnormalize(from_to(rotate(g.rest, g.axis), fist_axis * way) * g.rest);
            g.in_fingers = best > 0.01;
            g.on_blade = true;
            // From here the hand can slide off the point, or up to the cross.
            const SwordDef& t = sword_def(their_kind);
            const double from_cross = dot(local + t.com, axis_y);
            g.to_cross = t.blade - from_cross;
            g.to_pommel = max2(from_cross - 0.05, 0.02);
            g.pull = g.across = g.twist = g.lever = 0;  // Till the fingers have closed.
        }
    }
    // The hand across the blade, whichever way round is nearer.
    if (dot(rotate(H.q, fist_axis), axis) < 0) axis = -axis;
    V3 a[4];
    for (int k = 0; k < 4; ++k) a[k] = seizing ? arm[1][k] : in.arm[1][k];
    const Q turn = from_to(rotate(H.q, fist_axis), axis) * H.q;
    V3 at = mirror_v(unrotate(T.q, want - T.x));
    miss[1] = arm_reach(h.plan, fist(0), at, mirror_q(conj(T.q) * turn), fist_axis, 0, a, seizing ? 2 : 12);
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
        if (g.on_blade && g.hand == h.first_body + HandL) { g.on = false; g.free_for = 0; }
    seizing = false;
}

void Swordsman::leave_off(Intent& in) {
    fetching = 0;
    fetch_t = close_for = balked = short_for = let_drop = 0;
    known = false;
    in.kneel = false;
    in.bow = in.lean = in.crouch = in.bow_pace = in.lunge = 0;
    in.reaching = -1;
    in.move = {};
    in.arm_stiffness = in.grip = 0.6;
    in.arm_pace = 0;
}

// Taking a sword up. There is no set way of doing it: every tick he looks at
// where the handle is and where he is, and stoops, leans, steps and reaches by
// as much as that asks for, with the same muscles and the same balance as in
// everything else. Over the last hand's breadths a limited pull (Help, in
// physics.hpp) brings the handle to his open hand.
bool Swordsman::fetch(World& w, Human& h, const Controller& c, const SwordPose& then, Intent& in, const V3& going) {
    const SwordDef& d = sword_def(kind);
    const Body &W = w.bodies[weapon], &T = h.b(Thorax);
    const double dt = w.params.dt;
    // Left off for a while and taken up again, it begins from the beginning.
    if (fetching && w.tick != fetched_at + 1) leave_off(in);
    fetched_at = w.tick;
    const bool on_feet = c.mode == Mode::Stand || c.mode == Mode::Step;
    const bool has = h.holds(0) == weapon || h.holds(1) == weapon;
    if (!fetching && has && on_feet) return false;  // He has it.
    auto go = [&](int stage) { fetching = stage; fetch_t = 0; known = false; };
    if (!fetching || (has && fetching == 1) || (!has && fetching == 2)) go(has ? 2 : 1);
    fetch_t += dt;
    in.move = going;
    in.kneel = false;
    in.crouch = in.bow = in.lean = in.turn = in.lunge = 0;
    in.bow_pace = 2.5;
    in.reaching = -1;
    in.arm_stiffness = 0.6;
    in.arm_pace = 0;
    in.grip = 0.6;
    if (fetching == 2 && !on_feet) {
        // Down with the sword still in his hand, he gets up first; the arms are for that.
        in.arms_set = false;
        in.move = {};
        in.face = c.yaw;
        in.grip_reflex = 1;
        known = false;
        fetch_t = 0;
        for (auto& g : w.grips)
            if (g.on && g.weapon == weapon && g.hand == h.first_body + HandL && h.holds(0) == weapon) { g.on = false; g.free_for = 0; }
        return true;
    }
    if (fetching == 2) {
        // He has it: up, and on into the guard, from however he holds it now.
        if (!known) {
            const int s = h.holds(0) == weapon ? 0 : 1;
            const Q Qy = yaw_q(c.yaw);
            Q as = W.q;
            for (const auto& g : w.grips)
                if (g.on && g.weapon == weapon && g.hand == h.first_body + hand(s)) as = h.b(hand(s)).q * hold_of(g);
            // (The pose is told by the leading hand's place, whichever hand has it.)
            const V3 at = h.b(hand(s)).point(fist(s)) + rotate(as, V3{0, s ? d.lead - d.off : 0, 0});
            lifted = {unrotate(Qy, at - T.x), unrotate(Qy, rotate(as, axis_y)), unrotate(Qy, rotate(as, -axis_z))};
        }
        const double lift_time = 0.45 + 0.25 * d.mass;  // A heavy sword comes up slower.
        in.grip = 0.9;
        aim(w, h, c, between(lifted, then, smoothstep(fetch_t / lift_time)), in);
        double astray = 9;
        for (const auto& g : w.grips)
            if (g.on && g.weapon == weapon) astray = min2(astray, absd(rolled(g)));
        if (on_feet && fetch_t > lift_time && (astray < 0.35 || fetch_t > lift_time + 1.5)) {
            fetching = 0;
            in.bow_pace = 0;
            return false;
        }
        return true;
    }
    // On his way up from the floor his balance is all he can see to, and he
    // needs his hands for it; he reaches as soon as his feet are under him.
    if (c.mode == Mode::Kneel || c.mode == Mode::Rise || (c.mode == Mode::Down && in.rise)) {
        in.arms_set = false;
        in.face = c.yaw;
        known = false;
        return true;
    }
    // Which hand: the nearer of those that can take it.
    const Grip* place[2] = {nullptr, nullptr};
    double near_by[2] = {1e9, 1e9};
    bool another = false;  // Someone else has hold of it: then it is his strength against theirs, unhelped.
    for (const auto& g : w.grips) {
        if (g.weapon != weapon) continue;
        for (int s = 0; s < 2; ++s)
            if (g.hand == h.first_body + hand(s) && !g.on_blade && can_hold(h, s)) {
                place[s] = &g;
                near_by[s] = len(W.point(g.nominal_at) - h.b(upper_arm(s)).x) - (fetch_t > 2 * dt ? (s == with ? 0.25 : 0) : (s == 0 ? 0.15 : 0));
            }
        if (g.on && (g.hand < h.first_body || g.hand >= h.first_body + seg_count)) another = true;
    }
    if (!place[0] && !place[1]) { leave_off(in); return false; }  // Neither hand is fit for it.
    with = near_by[1] < near_by[0] ? 1 : 0;
    const double way_out = with ? -1 : 1;  // To the right with the right hand.
    const Grip& g = *place[with];
    const Body& H = h.b(hand(with));
    const V3 G = W.point(g.nominal_at), palm = H.point(g.at_hand), b = rotate(W.q, axis_y);
    const V3 mid = (c.sole(h, 0) + c.sole(h, 1)) * 0.5;
    // How the blade lies to a man facing that way, + to the left; and how much of
    // that his wrist cannot follow, so that the sword must turn instead.
    auto lies = [&](double yaw) {
        const V3 l = rotate(yaw_q(-yaw), flat(b));
        return len(l) > 0.2 ? datan2(-l.x, -l.z) : 0;
    };
    auto beyond = [&](double a) { a *= way_out; return max2(0, max2(a - 1.3, -0.8 - a)); };
    // The sword on the floor, as a line his feet should keep off.
    const V3 s0 = flat(W.point(V3{0, -d.grip_len, 0} - d.com)), s1 = flat(W.point(V3{0, d.blade, 0} - d.com));
    auto clear_of = [&](const V3& p) {
        const V3 l = s1 - s0;
        return len(p - (s0 + l * clamp(dot(p - s0, l) / max2(len2(l), 1e-6), 0, 1)));
    };
    const bool low = W.x.y < 0.25;
    auto place_for = [&](double yaw) { return flat(G) - rotate(yaw_q(yaw), V3{0.20 * way_out, 0, -0.30}); };
    const double gap = len(G - palm);
    // Once it comes to his hand he stands, and rises with it.
    const double coming = on_feet ? smoothstep((0.30 - gap) / 0.2) : 0;
    if (on_feet && len(going) < 0.05 && coming > 0) {
        in.face = c.yaw;
    } else if (on_feet && len(going) < 0.05) {
        // Left to himself he goes where the handle comes to hand, by the way that costs least:
        // walking, turning, treading on the sword and wringing it round all count.
        // Near enough to stoop for it he keeps his feet where they are, a sword among
        // them trips him; only if he is down and it is still out of reach does he shift.
        short_for = c.crouch > 1.2 && gap > help_reach ? short_for + dt : max2(0, short_for - dt);
        const double slack = short_for > 0.25 ? 0.08 : 0.30;
        const V3 l = s1 - s0;
        auto over = [&](const V3& p) { return low && cross(l, mid - s0).y * cross(l, p - s0).y < 0 && cross(p - mid, s0 - mid).y * cross(p - mid, s1 - mid).y < 0; };
        double least = 1e9, pick = yaw_wanted;
        for (int k = 0; k <= 16; ++k) {
            // (What he has set about he does not leave for a trifle.)
            const bool same = k == 16;
            if (same && fetch_t < 2 * dt) break;
            const double yaw = same ? yaw_wanted : c.yaw + k * two_pi / 16, a = wrap_angle(yaw - c.yaw);
            const V3 p = place_for(yaw);
            const double cost = 1.6 * max2(0, len(p - mid) - slack) + (over(p) ? 0.4 : 0) + 0.35 * absd(a) + 0.25 * beyond(lies(yaw)) +
                                (low ? 0.6 * clamp(1 - clear_of(p) / 0.2, 0, 1) : 0) - (same ? 0.5 : 0);
            if (cost < least) { least = cost; pick = yaw; }
        }
        yaw_wanted = wrap_angle(pick);
        const V3 left = place_for(yaw_wanted) - mid;
        const double far = len(left);
        // A long way he walks facing where he goes.
        in.face = far > 1.2 ? datan2(-left.x, -left.z) : yaw_wanted;
        if (far > slack) {
            const double ahead = dot(left / far, rotate(yaw_q(c.yaw), {0, 0, -1}));
            in.move = left * (min2(ahead > 0.7 ? 1.2 : 0.7, 3 * far) / far);
        }
    } else {
        yaw_wanted = c.yaw;
        // Told where to walk he walks there, but as he comes by it he bears
        // a little to the side that brings it to his hand, and takes the time to stoop.
        if (on_feet) {
            const double pace = len(going);
            const V3 ahead = going / pace, aside = cross(ahead, up), to = place_for(c.yaw) - mid;
            const double on = dot(to, ahead);
            if (on > -0.3 && on < 2) {
                in.move += aside * clamp(dot(to, aside) * 1.5, -0.3, 0.3);
                if (on < 0.4) in.move -= ahead * max2(0, pace - 0.35);
            }
        }
    }
    // Standing on it, he cannot have it: off it, whichever way is nearer.
    if (on_feet && low && len(G - palm) < 0.8)
        for (int s = 0; s < 2; ++s) {
            const V3 p = c.sole(h, s);
            if (h.b(foot(s)).floor_force < 50 || clear_of(p) > 0.09) continue;
            const V3 l = normalize(s1 - s0, {0, 0, -1}), out = cross(l, up);
            in.move += out * (dot(mid - s0, out) < 0 ? -0.5 : 0.5);
            break;
        }
    // Down to it as he comes near, as far as it is low; and over to its side.
    const V3 from = flat(c.com) + rotate(yaw_q(c.yaw), V3{0.15 * way_out, 0, -0.2}), rest = flat(G) - from;
    const V3 soon = flat(c.com_vel) * 0.7;  // (Going by, he has to begin before he is there.)
    const double near = smoothstep((1.0 - len(rest - soon * clamp(dot(rest, soon) / max2(len2(soon), 1e-6), 0, 1))) / 0.6);
    if (on_feet) {
        const double deep = near * clamp((0.95 - G.y) / 0.6, 0, 1) * (1 - 0.8 * coming);
        in.crouch = 1.5 * deep;
        in.bow = 1.2 * deep;
        in.lean = clamp(dot(flat(G - c.com), rotate(yaw_q(c.yaw), {1, 0, 0})) * 2, -1, 1) * deep;
    }
    // It is at his hand and will not come round: the blade lies against him,
    // or he stands in its way. He steps back from it.
    balked = coming > 0.5 && on_feet ? balked + dt : max2(0, balked - 2 * dt);
    if (balked > 0.5 && on_feet) {
        const V3 off = flat(c.com) - flat(W.x);
        if (len(going) < 0.05) in.move += normalize(off, rotate(yaw_q(c.yaw), {0, 0, 1})) * 0.5;
        // Still not: he lets it drop and tries again, with the other hand if it can.
        if (balked > 1.6) {
            balked = 0;
            let_drop = 0.7;
            if (place[1 - with]) with = 1 - with;
        }
    }
    let_drop = max2(0, let_drop - dt);
    // The hand goes to the handle, open, the blade along the sword's as nearly
    // as his wrist allows; from far off it only starts that way.
    in.arms_set = true;
    in.reaching = with;
    in.arm_stiffness = 0.5;
    in.arm_pace = 12;
    if (!known)
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm[s][k] = c.arm_cmd[s][k];
    const double chest = heading(T.q);
    // (Come to hand, it is turned the way he can hold it: before him, the point up.)
    const double turned = lerp(clamp(lies(chest) * way_out, -0.8, 1.3), 0.2, coming) * way_out;
    const V3 along = normalize(rotate(yaw_q(chest + turned), {0, 0, -1}) + up * lerp(clamp(b.y, -0.6, 0.5), 0.4, coming));
    const SwordPose lying{{}, along, V3{0, -1, 0}, 0};
    // And it leads the sword out in front of him, clear of his legs, to turn there.
    const V3 carry = T.x + rotate(yaw_q(chest), V3{0.26 * way_out, -0.28, -0.48});
    V3 want = unrotate(T.q, vlerp(vlerp(G + (W.velocity_at(G) - H.v) * 0.05, palm, on_feet ? 0 : smoothstep((0.25 - gap) / 0.15)), palm + clamp_len(carry - palm, 0.15), coming) - T.x), axis = rotate(in_hand(d), axis_y);
    Q turn = conj(T.q) * lying.rotation() * conj(in_hand(d));
    // First of all the hand has to get there; how it is turned matters when it does.
    turn = qslerp(conj(T.q) * H.q, turn, on_feet ? 0.2 + 0.8 * smoothstep((0.7 - gap) / 0.4) : 1);
    if (with) { want = mirror_v(want); turn = mirror_q(turn); axis = mirror_v(axis); }
    miss[with] = arm_reach(h.plan, fist(0), want, turn, axis, 0.2, arm[with], known ? 3 : 12);
    known = true;
    static const V3 open[4] = {{0, 0, -0.35}, {0, 0, -0.3}, {0.2, 0, 0.1}, {0, 0, 0}};
    static const V3 easy[8] = {{0, 0, 0}, {0.1, 0.2, 0.35}, {0.8, 0.2, 0}, {0, 0, -0.1}, {0, 0, -0.4}, {0, 0, -0.3}, {0.1, 0, -0.2}, {0, 0, -0.2}};
    static const V3 aside[8] = {{0, 0, 0}, {0.15, 0.2, 0.45}, {0.9, 0.2, 0}, {0, 0, -0.1}, {0, 0, -0.4}, {0, 0, -0.3}, {0.1, 0, -0.2}, {0, 0, -0.2}};
    const double out = smoothstep((1.3 - len(G - T.x)) / 0.5);
    for (int k = 0; k < 8; ++k) {
        in.arm[with][k] = k < 4 ? vlerp(easy[k], arm[with][k], out) : open[k - 4];
        in.arm[1 - with][k] = aside[k];  // The other out of the way of the blade.
    }
    // Within reach, the handle is helped to his hand.
    if (another || h.limp || gap > help_reach || let_drop > 0) { close_for = 0; return true; }
    Help e;
    e.hand = h.first_body + hand(with);
    e.thing = weapon;
    e.root = h.first_body + Thorax;
    e.at_hand = g.at_hand;
    e.at_thing = g.nominal_at;
    // Turned the way the hand is; but far from that, not straight through his own
    // body: outward first, and round.
    const Q held = H.q * in_hand(d);
    const V3 to = rotate(held, axis_y), outward = normalize(flat(palm - T.x), rotate(yaw_q(chest), {way_out, 0, 0}));
    const double wrong = smoothstep((0.6 - dot(b, to)) / 0.6);
    const V3 by_way = normalize(to + (outward * 1.6 + up * 0.5) * wrong);
    e.turn = wrong > 0 ? qslerp(held, from_to(b, by_way) * W.q, wrong) : held;
    e.force = help_force * smoothstep((help_reach - gap) / 0.12);
    if (c.mode == Mode::Fall) { e.force *= 2; e.haste *= 2; }  // There is little time.
    e.torque = help_torque * smoothstep((help_reach - gap) / 0.3);
    // Two reaching for the same sword: it comes to the nearer hand.
    for (auto& o : w.helps)
        if (o.thing == weapon) {
            const double theirs = len(w.bodies[o.hand].point(o.at_hand) - W.point(o.at_thing));
            if (theirs <= gap) { close_for = 0; return true; }
            o = e;
            return true;
        }
    w.helps.push_back(e);
    // Taken with its edge the right way, unless that will not come.
    close_for = gap < 0.04 ? close_for + dt : 0;
    Grip now = g;
    now.rest = conj(H.q) * W.q;
    if (absd(rolled(now)) < 0.3 || close_for > 0.4 || c.mode == Mode::Fall)
        for (auto& x : w.grips)
            if (&x == &g) take_hold(w, h, x, c.mode == Mode::Fall);
    return true;
}

}  // namespace misura
