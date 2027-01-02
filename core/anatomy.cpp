// The body plan written out: see anatomy.hpp.
#include "anatomy.hpp"

namespace misura {
namespace {

V3 dg(double x, double y, double z) { return {x * deg, y * deg, z * deg}; }

// Principal moments from de Leva's radii of gyration (fractions of the
// reference length L): sagittal (about X), longitudinal (about Y),
// transverse (about Z).
V3 gyration(double m, double L, double k_sag, double k_trans, double k_long) {
    return {m * sqr(k_sag * L), m * sqr(k_long * L), m * sqr(k_trans * L)};
}
// A solid cylinder along local Y, for the small parts de Leva does not list.
V3 cylinder_y(double m, double L, double r) {
    double t = m * (3 * r * r + L * L) / 12;
    return {t, m * r * r / 2, t};
}
V3 cylinder_x(double m, double L, double r) {
    double t = m * (3 * r * r + L * L) / 12;
    return {m * r * r / 2, t, t};
}

JointDef joint(V3 lo, V3 hi, V3 tneg, V3 tpos, V3 speed, double damping) {
    JointDef j;
    j.lo = lo;
    j.hi = hi;
    j.torque_neg = tneg;
    j.torque_pos = tpos;
    j.speed = speed;
    j.damping = damping;
    return j;
}

// Mirror a right-side segment to the left: reflect X in every position, and
// for the angles, a rotation about X keeps its sign under the reflection
// while rotations about Y and Z change sign, so their ranges swap ends.
SegmentDef mirror(const SegmentDef& r, int parent) {
    SegmentDef l = r;
    l.side = 1;
    l.parent = parent;
    auto mx = [](V3 v) { return V3{-v.x, v.y, v.z}; };
    l.com = mx(r.com);
    l.joint = mx(r.joint);
    l.tip = mx(r.tip);
    for (auto& c : l.shapes) { c.a = mx(c.a); c.b = mx(c.b); }
    for (int a : {1, 2}) {
        l.j.lo[a] = -r.j.hi[a];
        l.j.hi[a] = -r.j.lo[a];
        l.j.torque_neg[a] = r.j.torque_pos[a];
        l.j.torque_pos[a] = r.j.torque_neg[a];
    }
    return l;
}

// Shapes are given in world coordinates of the reference pose, then made
// relative to the segment's centre of mass.
void shape(SegmentDef& s, V3 a, V3 b, double r) { s.shapes.push_back({a - s.com, b - s.com, r}); }

}  // namespace

static const char* const names[seg_count] = {
    "pelvis", "abdomen", "thorax", "neck", "head",
    "right clavicle", "right upper arm", "right forearm", "right hand", "right fingers", "right fingertips", "right thumb", "right thumb tip",
    "left clavicle", "left upper arm", "left forearm", "left hand", "left fingers", "left fingertips", "left thumb", "left thumb tip",
    "right thigh", "right shin", "right foot", "right toes",
    "left thigh", "left shin", "left foot", "left toes",
};
const char* seg_name(int i) { return i >= 0 && i < seg_count ? names[i] : "?"; }

BodyPlan make_body_plan(double scale, bool drawn) {
    BodyPlan p;
    auto& S = p.seg;
    for (int i = 0; i < seg_count; ++i) S[i].name = names[i];

    // ---- Trunk and head --------------------------------------------------
    {
        auto& s = S[Pelvis];
        s.mass = 8.4;
        s.com = {0, 0.965, 0.01};
        s.joint = s.com;
        s.tip = {0, 1.04, 0};
        s.inertia = gyration(s.mass, 0.1457, 0.615, 0.551, 0.587);
        shape(s, {-0.075, 0.955, 0.01}, {0.075, 0.955, 0.01}, 0.095);
    }
    {
        auto& s = S[Abdomen];
        s.parent = Pelvis;
        s.mass = 12.2;
        s.joint = {0, 1.04, 0.01};
        s.com = {0, 1.135, 0.0};
        s.tip = {0, 1.24, 0};
        s.inertia = gyration(s.mass, 0.2155, 0.482, 0.383, 0.468);
        shape(s, {-0.055, 1.13, 0.0}, {0.055, 1.13, 0.0}, 0.105);
        s.j = joint(dg(-40, -15, -22), dg(25, 15, 22), {180, 60, 150}, {250, 60, 150}, {8, 8, 8}, 8);
    }
    {
        auto& s = S[Thorax];
        s.parent = Abdomen;
        s.mass = 10.0;
        s.joint = {0, 1.24, 0.0};
        s.com = {0, 1.365, 0.0};
        s.tip = {0, 1.50, 0};
        s.inertia = gyration(s.mass, 0.1707, 0.716, 0.454, 0.659);
        shape(s, {-0.07, 1.37, 0.0}, {0.07, 1.37, 0.0}, 0.115);
        shape(s, {0, 1.29, 0.0}, {0, 1.44, 0.0}, 0.105);
        s.j = joint(dg(-30, -32, -20), dg(20, 32, 20), {150, 60, 120}, {200, 60, 120}, {8, 9, 8}, 8);
    }
    {
        auto& s = S[Neck];
        s.parent = Thorax;
        s.mass = 1.0;
        s.joint = {0, 1.50, 0.01};
        s.com = {0, 1.55, 0.005};
        s.tip = {0, 1.60, 0};
        s.inertia = cylinder_y(s.mass, 0.10, 0.05);
        shape(s, {0, 1.515, 0.005}, {0, 1.585, 0.005}, 0.05);
        s.j = joint(dg(-35, -40, -25), dg(40, 40, 25), {30, 15, 25}, {40, 15, 25}, {8, 8, 8}, 1.0);
    }
    {
        auto& s = S[Head];
        s.parent = Neck;
        s.mass = 4.2;
        s.joint = {0, 1.60, 0.0};
        s.com = {0, 1.685, -0.01};
        s.tip = {0, 1.785, -0.01};
        s.inertia = gyration(s.mass, 0.2033, 0.362, 0.376, 0.312);
        shape(s, {0, 1.65, -0.01}, {0, 1.70, -0.01}, 0.087);
        s.j = joint(dg(-25, -40, -15), dg(25, 40, 15), {20, 10, 15}, {25, 10, 15}, {9, 9, 9}, 0.6);
    }

    // ---- Right arm ---------------------------------------------------------
    {
        auto& s = S[ClavR];
        s.parent = Thorax;
        s.side = 0;
        // The shoulder girdle: clavicle and scapula together.
        s.mass = 1.0;
        s.joint = {0.02, 1.455, -0.02};
        s.com = {0.11, 1.44, 0.02};
        s.tip = {0.185, 1.465, 0};
        s.inertia = cylinder_x(s.mass, 0.16, 0.06);
        shape(s, {0.03, 1.455, -0.02}, {0.17, 1.465, 0.0}, 0.03);
        // X: tilt; Y: protraction (+) / retraction; Z: elevation (+).
        s.j = joint(dg(-10, -22, -10), dg(10, 20, 35), {40, 40, 40}, {40, 40, 45}, {6, 6, 6}, 1.5);
    }
    {
        auto& s = S[UpperArmR];
        s.parent = ClavR;
        s.side = 0;
        s.mass = 2.03;
        s.joint = {0.185, 1.44, 0};
        s.com = {0.185, 1.261, 0};
        s.tip = {0.185, 1.13, 0};
        s.inertia = gyration(s.mass, 0.2817, 0.285, 0.269, 0.158);
        shape(s, {0.185, 1.40, 0}, {0.185, 1.16, 0}, 0.045);
        // X: flexion (+) / extension; Y: internal (+) / external rotation; Z: abduction (+) / adduction.
        s.j = joint(dg(-60, -85, -40), dg(170, drawn ? 88 : 70, 170), {100, 45, 100}, {90, 45, 85}, {22, 22, 22}, 0.6);
    }
    {
        auto& s = S[ForearmR];
        s.parent = UpperArmR;
        s.side = 0;
        s.mass = 1.22;
        s.joint = {0.185, 1.13, 0};
        s.com = {0.185, 1.011, 0};
        s.tip = {0.185, 0.87, 0};
        s.inertia = gyration(s.mass, 0.2689, 0.276, 0.265, 0.121);
        shape(s, {0.185, 1.105, 0}, {0.185, 0.89, 0}, 0.036);
        // X: flexion (+); Y: pronation (+) / supination; Z: carrying angle.
        s.j = joint(dg(0, -85, -4), dg(148, 80, 4), {60, 12, 30}, {80, 10, 30}, {24, 28, 20}, 0.3);
        // (The elbow bends first, and the forearm turns about its own length: that is what lays the palm up or down. Split
        // about X, as a knee is, it turned about the upper arm's instead, which the shoulder does already.)
        s.j.twist = drawn ? 1 : 0;
    }
    {
        auto& s = S[HandR];
        s.parent = ForearmR;
        s.side = 0;
        s.mass = 0.30;
        s.joint = {0.185, 0.87, 0};
        s.com = {0.185, 0.825, -0.002};
        s.tip = {0.185, 0.78, 0};
        s.inertia = gyration(s.mass, 0.09, 0.628, 0.513, 0.401);
        shape(s, {0.185, 0.855, -0.022}, {0.185, 0.795, -0.022}, 0.016);
        shape(s, {0.185, 0.855, 0.022}, {0.185, 0.795, 0.022}, 0.016);
        // Z: flexion toward the palm (-) / extension; X: radial (+) / ulnar deviation.
        s.j = joint(dg(drawn ? -42 : -35, -4, -75), dg(20, 4, 70), {15, 8, 18}, {15, 8, 12}, {22, 15, 25}, 0.08);
    }
    {
        auto& s = S[FingersR];
        s.parent = HandR;
        s.side = 0;
        s.mass = 0.06;
        s.joint = {0.185, 0.78, 0.004};
        s.com = {0.185, 0.757, 0.004};
        s.tip = {0.185, 0.732, 0.004};
        s.inertia = cylinder_y(s.mass, 0.05, 0.02);
        shape(s, {0.185, 0.772, 0.004}, {0.185, 0.740, 0.004}, 0.016);
        // The four fingers move as one: the knuckles. Z: flexion (-).
        s.j = joint(dg(-12, -2, -95), dg(12, 2, 25), {3, 1, 15}, {3, 1, 5}, {20, 10, 22}, 0.01);
        s.j.twist = 2;
    }
    {
        auto& s = S[FingertipsR];
        s.parent = FingersR;
        s.side = 0;
        s.mass = 0.03;
        s.joint = {0.185, 0.732, 0.004};
        s.com = {0.185, 0.713, 0.004};
        s.tip = {0.185, 0.692, 0.004};
        s.inertia = cylinder_y(s.mass, 0.04, 0.016);
        shape(s, {0.185, 0.726, 0.004}, {0.185, 0.700, 0.004}, 0.014);
        s.j = joint(dg(-2, -2, -110), dg(2, 2, 5), {1, 1, 8}, {1, 1, 3}, {10, 10, 25}, 0.005);
        s.j.twist = 2;
    }
    {
        auto& s = S[ThumbR];
        s.parent = HandR;
        s.side = 0;
        s.mass = 0.04;
        s.joint = {0.180, 0.855, -0.032};
        s.com = {0.177, 0.835, -0.045};
        s.tip = {0.175, 0.815, -0.057};
        s.inertia = cylinder_y(s.mass, 0.045, 0.013);
        shape(s, {0.179, 0.848, -0.037}, {0.175, 0.818, -0.055}, 0.012);
        s.j = joint(dg(-20, -30, -60), dg(40, 30, 20), {6, 4, 8}, {6, 4, 5}, {15, 15, 18}, 0.005);
    }
    {
        auto& s = S[ThumbtipR];
        s.parent = ThumbR;
        s.side = 0;
        s.mass = 0.02;
        s.joint = {0.175, 0.815, -0.057};
        s.com = {0.173, 0.800, -0.064};
        s.tip = {0.172, 0.785, -0.070};
        s.inertia = cylinder_y(s.mass, 0.03, 0.011);
        shape(s, {0.174, 0.810, -0.060}, {0.172, 0.790, -0.068}, 0.011);
        s.j = joint(dg(-2, -2, -80), dg(2, 2, 10), {1, 1, 5}, {1, 1, 3}, {10, 10, 20}, 0.003);
        s.j.twist = 2;
    }

    // ---- Right leg ---------------------------------------------------------
    {
        auto& s = S[ThighR];
        s.parent = Pelvis;
        s.side = 0;
        s.mass = 10.6;
        s.joint = {0.09, 0.92, 0};
        s.com = {0.09, 0.744, 0};
        s.tip = {0.09, 0.49, 0};
        s.inertia = gyration(s.mass, 0.4222, 0.329, 0.329, 0.149);
        shape(s, {0.09, 0.86, 0}, {0.09, 0.53, 0}, 0.072);
        // X: flexion (+); Y: internal rotation (+); Z: abduction (+).
        s.j = joint(dg(-20, -45, -25), dg(125, 40, 50), {250, 60, 120}, {170, 60, 150}, {16, 12, 12}, 4);
    }
    {
        auto& s = S[ShinR];
        s.parent = ThighR;
        s.side = 0;
        s.mass = 3.25;
        s.joint = {0.09, 0.49, 0};
        s.com = {0.09, 0.307, 0.005};
        s.tip = {0.09, 0.08, 0};
        s.inertia = gyration(s.mass, 0.434, 0.255, 0.249, 0.103);
        shape(s, {0.09, 0.46, 0.005}, {0.09, 0.12, 0.01}, 0.05);
        // X: flexion (-); a little rotation once bent. Across the hinge (Y and
        // Z) the torques are what ligament and bone brace, not muscle alone.
        s.j = joint(dg(-150, -12, -2), dg(2, 12, 2), {130, 80, 140}, {260, 80, 140}, {20, 8, 8}, 2);
        s.j.twist = 0;
    }
    {
        auto& s = S[FootR];
        s.parent = ShinR;
        s.side = 0;
        s.mass = 0.85;
        s.joint = {0.09, 0.08, 0};
        s.com = {0.09, 0.045, -0.03};
        s.tip = {0.09, 0.03, -0.14};
        s.inertia = gyration(s.mass, 0.2581, 0.257, 0.245, 0.124);
        // Two rails under the sole, heel to ball, that sit on the floor.
        // Thin rails, so a foot rocking on the floor barely rolls (a round
        // contact rolls; a sole should not creep).
        shape(s, {0.072, 0.012, 0.05}, {0.062, 0.012, -0.13}, 0.012);
        shape(s, {0.108, 0.012, 0.05}, {0.123, 0.012, -0.13}, 0.012);
        shape(s, {0.09, 0.05, 0.03}, {0.092, 0.035, -0.10}, 0.03);  // The foot's body, clear of the floor.
        // X: dorsiflexion (+) / plantar flexion; Y: toe in (+) / out; Z: eversion (+) / inversion.
        // (32 degrees up: with the knee bent and weight on the foot, as in a lunge.)
        s.j = joint(dg(-50, -25, -30), dg(32, 25, 15), {170, 30, 45}, {55, 30, 40}, {16, 10, 10}, 1.5);
    }
    {
        auto& s = S[ToesR];
        s.parent = FootR;
        s.side = 0;
        s.mass = 0.18;
        s.joint = {0.09, 0.028, -0.14};
        s.com = {0.09, 0.016, -0.172};
        s.tip = {0.09, 0.015, -0.20};
        s.inertia = cylinder_x(s.mass, 0.07, 0.02);
        shape(s, {0.065, 0.012, -0.175}, {0.12, 0.012, -0.172}, 0.012);
        s.j = joint(dg(-30, -2, -3), dg(60, 2, 3), {20, 2, 5}, {20, 2, 5}, {12, 5, 5}, 0.3);
        s.j.twist = 0;
    }

    // ---- Mirror to the left ----------------------------------------------
    const int right[] = {ClavR, UpperArmR, ForearmR, HandR, FingersR, FingertipsR, ThumbR, ThumbtipR, ThighR, ShinR, FootR, ToesR};
    const int left[] = {ClavL, UpperArmL, ForearmL, HandL, FingersL, FingertipsL, ThumbL, ThumbtipL, ThighL, ShinL, FootL, ToesL};
    for (int k = 0; k < 12; ++k) {
        int parent = S[right[k]].parent;
        for (int m = 0; m < 12; ++m)
            if (parent == right[m]) parent = left[m];
        const char* name = S[left[k]].name;
        S[left[k]] = mirror(S[right[k]], parent);
        S[left[k]].name = name;
    }

    // ---- Scale -------------------------------------------------------------
    if (scale != 1.0) {
        double s3 = scale * scale * scale, s5 = s3 * scale * scale;
        for (auto& s : S) {
            s.com *= scale; s.joint *= scale; s.tip *= scale;
            s.mass *= s3; s.inertia *= s5;
            for (auto& c : s.shapes) { c.a *= scale; c.b *= scale; c.r *= scale; }
            s.j.torque_neg *= s3; s.j.torque_pos *= s3; s.j.damping *= s5;
        }
    }

    for (auto& s : S) p.total_mass += s.mass;
    p.thigh_len = len(S[ThighR].tip - S[ThighR].joint);
    p.shin_len = len(S[ShinR].tip - S[ShinR].joint);
    p.upper_arm_len = len(S[UpperArmR].tip - S[UpperArmR].joint);
    p.forearm_len = len(S[ForearmR].tip - S[ForearmR].joint);
    p.hip_height = S[ThighR].joint.y;
    p.ankle_height = S[FootR].joint.y;
    return p;
}

double dressed(int seg) {
    switch (seg) {
        case Pelvis: return 0.016;
        case Abdomen: return 0.007;
        case Thorax: return 0.012;
        case Neck: return 0.006;
        case Head: return 0.006;
        case ClavR: case ClavL: return 0.030;
        case UpperArmR: case UpperArmL: return 0.017;
        case ForearmR: return 0.028;
        case ForearmL: return 0.023;
        case HandR: case HandL: return 0.008;
        case ThighR: case ThighL: return 0.014;
        case ShinR: case ShinL: return 0.010;
        case FootR: case FootL: return 0.014;
        default: return 0;
    }
}

}  // namespace misura
