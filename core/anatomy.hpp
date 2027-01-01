#pragma once
// The human body plan: segments, masses, inertia, collision shapes and the
// joints between them, with anatomical ranges, muscle strength and speed.
//
// Frame: Y is up, X is the fighter's right, forward is -Z. In the reference
// pose the figure stands upright, arms hanging with the palms turned in, and
// every segment's local frame is aligned with the world. So a joint's angles
// are the child's rotation relative to the parent, as swing-twist about the
// local Y axis: (swing about X, twist about Y, swing about Z). For the right
// side, +X swings a hanging limb forward (hip and shoulder flexion, elbow
// flexion; knee flexion is -X), +Z swings it outward (abduction), +Y turns
// it inward (internal rotation, pronation). The left side is the mirror
// image, built from the right by reflecting X.
//
// Masses and radii of gyration follow de Leva (1996), adjusted from
// Zatsiorsky, for a 75 kg, 1.78 m man. Ranges of motion and peak torques are
// round figures from the clinical and biomechanics literature, chosen to be
// plausible rather than exact; they are all in this one file.
#include <array>
#include <vector>

#include "math.hpp"

namespace misura {

enum Seg : int {
    Pelvis, Abdomen, Thorax, Neck, Head,
    ClavR, UpperArmR, ForearmR, HandR, FingersR, FingertipsR, ThumbR, ThumbtipR,
    ClavL, UpperArmL, ForearmL, HandL, FingersL, FingertipsL, ThumbL, ThumbtipL,
    ThighR, ShinR, FootR, ToesR,
    ThighL, ShinL, FootL, ToesL,
    SegCount
};
constexpr int seg_count = SegCount;

// Side 0 is the right, 1 the left.
inline int clav(int s) { return s ? ClavL : ClavR; }
inline int upper_arm(int s) { return s ? UpperArmL : UpperArmR; }
inline int forearm(int s) { return s ? ForearmL : ForearmR; }
inline int hand(int s) { return s ? HandL : HandR; }
inline int fingers(int s) { return s ? FingersL : FingersR; }
inline int fingertips(int s) { return s ? FingertipsL : FingertipsR; }
inline int thumb(int s) { return s ? ThumbL : ThumbR; }
inline int thumbtip(int s) { return s ? ThumbtipL : ThumbtipR; }
inline int thigh(int s) { return s ? ThighL : ThighR; }
inline int shin(int s) { return s ? ShinL : ShinR; }
inline int foot(int s) { return s ? FootL : FootR; }
inline int toes(int s) { return s ? ToesL : ToesR; }

struct Capsule {
    V3 a, b;      // Ends of the centre line, in the segment's frame (from its centre of mass).
    double r;
    // A blade is no round bar: across the centre line it reaches half_a at
    // the first end and half_b at the second, along `wide` (toward its true
    // edge), and only r through the flat. Zero for everything round.
    V3 wide{};
    double half_a = 0, half_b = 0;
};

struct JointDef {
    V3 lo, hi;                 // Range of motion, radians: (swing x, twist y, swing z).
    V3 torque_neg, torque_pos; // Peak muscle torque, N m, toward lo and toward hi on each axis.
    V3 speed;                  // Unloaded shortening speed, rad/s, on each axis.
    double damping = 1;        // Passive damping, N m s/rad.
    int twist = 1;             // Axis the swing-twist split twists about (0 X, 1 Y, 2 Z).
    double limit_compliance = 2e-4; // Softness of the end stops, rad/(N m).
};

struct SegmentDef {
    const char* name = "";
    int parent = -1;
    int side = -1;             // -1 centre, 0 right, 1 left.
    double mass = 0;
    V3 inertia;                // Principal moments about the local axes, kg m^2.
    V3 com;                    // Centre of mass in the reference pose (world, standing at the origin).
    V3 joint;                  // The joint to the parent in the reference pose (world).
    V3 tip;                    // The far end of the segment, for drawing and reach.
    std::vector<Capsule> shapes;
    JointDef j;
};

struct BodyPlan {
    std::array<SegmentDef, seg_count> seg;
    double total_mass = 0;
    // Lengths used by the controller's inverse kinematics.
    double thigh_len = 0, shin_len = 0, upper_arm_len = 0, forearm_len = 0;
    double hip_height = 0, ankle_height = 0;
    V3 anchor_parent(int i) const { return seg[i].joint - seg[seg[i].parent].com; }
    V3 anchor_child(int i) const { return seg[i].joint - seg[i].com; }
};

// The standard fighter. Scale changes height and mass together.
// `drawn`: for one who is moved as he is drawn (motion.hpp). His forearm turns about its own length, and shoulder and wrist go a
// little farther; the muscles of the other (control.cpp) were taught on the joints as they are without it.
BodyPlan make_body_plan(double scale = 1.0, bool drawn = false);

const char* seg_name(int i);
// How much stouter he is with his clothes on than his shapes are, m (sleeves, cuffs and gauntlets, the folds of the breeches).
// What a blade strikes is his body; what it comes up against, and goes round, is what is seen.
double dressed(int seg);

}  // namespace misura
