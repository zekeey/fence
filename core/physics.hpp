#pragma once
// Rigid bodies, joints, muscles and floor contact, solved with extended
// position-based dynamics (Müller et al., "Detailed Rigid Body Simulation
// with Extended Position Based Dynamics", 2020): many small substeps, one
// constraint pass per substep, velocities taken from the positions.
//
// Every force here is a physical one with a limit. Joints hold their
// anchors together and stop at their anatomical range. Muscles pull each
// joint toward a target rotation with a stiffness and a damping the
// controller chooses, but never with more torque than the muscle has: the
// cap falls with shortening speed (force-velocity), fatigue and injury.
// The floor pushes only up and holds only by friction.
#include <vector>

#include "anatomy.hpp"
#include "math.hpp"

namespace misura {

struct Body {
    V3 x, v;               // Centre of mass and its velocity.
    Q q;                   // Orientation.
    V3 w;                  // Angular velocity, world.
    double inv_mass = 0;
    V3 inv_inertia;        // Principal, local.
    V3 force, torque;      // External, world, held for the tick.
    V3 muscle_torque;      // From feed-forward muscle torques this tick (solver scratch).
    // Solver scratch.
    V3 x_prev;
    Q q_prev;
    // Sensing, averaged over the last tick.
    double floor_force = 0;   // Upward force from the floor, N.
    V3 floor_point;           // Where it acted (force-weighted), world.
    std::vector<Capsule> shapes;
    int owner = -1;           // Which human, or -1.
    int seg = -1;             // Which segment of that human.
    double friction = 0.8;
    bool steel = false;       // A weapon, rather than flesh.
    // Moved by an authored movement (motion.hpp), exactly as it is told: `v` and
    // `w` are given anew each tick, and nothing turns it aside: the solver leaves
    // it alone. What a blade meets on its way is looked for only when it is asked
    // (World::sweeps), and noted for the rules of the duel to judge.
    bool led = false;
    bool own = false;         // An arm of one who falls: his own body stops it as well as another's.

    V3 point(const V3& local) const { return x + rotate(q, local); }
    V3 velocity_at(const V3& world) const { return v + cross(w, world - x); }
    V3 inv_inertia_world(const V3& a) const {
        return rotate(q, mul(inv_inertia, unrotate(q, a)));
    }
    double mass() const { return inv_mass > 0 ? 1 / inv_mass : 0; }
};

// A muscle group across a joint, on its three axes. The controller sets
// target, kp, kd; the solver enforces caps and reports torque.
struct Drive {
    Q target;                  // Wanted child-relative-to-parent rotation.
    V3 kp;                     // N m/rad on each axis.
    V3 kd;                     // N m s/rad on each axis.
    V3 target_w;               // Speed of the target itself, rad/s about the parent's axes (feed-forward).
    V3 torque_ff;              // A torque asked for directly (on the child, world frame), e.g. to push on the
                               // floor; capped like the rest and added to the position servo.
    V3 strength{1, 1, 1};      // Fraction of the peak torque available on each axis.
    bool on = true;
    // Outputs over the last tick.
    V3 torque;                 // Mean muscle torque on each axis, N m (signed).
    V3 effort;                 // Mean |torque| over the peak at rest on each axis (above 1 only when
                               // lengthening).
};

struct Joint {
    int a = -1, b = -1;        // Parent and child bodies.
    V3 ra, rb;                 // Anchors in each body's frame.
    JointDef def;
    Drive drive;
    bool limits = true;
    // Scratch.
    double lam[3] = {0, 0, 0};
    V3 rel_w;                  // Relative angular velocity about the parent's axes.
    V3 torque_acc, effort_acc;
    V3 pos_torque;             // This substep's positional muscle torque, for the damping budget.
    V3 ff_axes;                // Feed-forward torque this substep on the parent's axes, after capping.
    V3 most, least;            // What the muscles can give now, toward hi and toward lo, at this speed.
    // The end stops met this substep, of the swing and of the twist.
    struct Stop {
        V3 axis;               // The way it pushes the child, world,
        double speed = 0;      // how fast the joint was already going that way,
        double push = 0;       // and the angular impulse it gave.
        double beyond = 0;     // How far beyond it he was posed, and is not yet back, rad.
    } stop[2];
};

// Conservative clearance of a blade (including its width) from a body.
bool blade_near(const Body& weapon, const V3& at, const Q& rotation, const Body& body, double margin);

struct Contact {
    int body;
    int key;          // Which shape end, for matching across substeps.
    V3 local;         // Contact point on the body, body frame.
    V3 normal;        // Out of the floor, or the wall.
    double off = 0;   // How far that plane lies from the origin along its normal.
    V3 anchor;        // Where on the floor static friction holds that point.
    double vn = 0;    // Speed along the normal before the solve.
    double lam_n = 0; // Normal push this substep (positional).
    V3 lam_t;         // Friction this substep (positional), always within mu times the push.
    bool sliding = false;
};

// Two shapes touching: a blade on a blade, a blade on a body, body on body.
// Nothing holds them together: they push apart, and rub, as hard as mu times
// the push allows.
struct Touch {
    int a, b;                 // Bodies.
    int sa, sb;               // Shapes.
    V3 la, lb;                // The point on each, in its own frame.
    V3 n;                     // From a toward b.
    double ta = 0, tb = 0;    // Where along each shape's centre line, 0..1.
    V3 met;                   // Velocity of b's point relative to a's before the solve,
    double vn = 0;            // and its part along n: the speed apart.
    double spare = 0;         // Overlap left to go more gently, m.
    double lam_n = 0;
    V3 lam_t;
};

// What a touch amounted to over a tick, for whoever judges it (damage, the
// ear, the eye).
struct TouchEvent {
    int a, b, sa, sb;
    V3 at, n;
    double ta, tb;
    double impulse = 0;       // Along n, N s.
    V3 rub;                   // Friction impulse on b.
    V3 speed;                 // Velocity of b's point relative to a's when they met.
};

// A hand closed on a handle. It is the friction of fingers and palm, so it
// holds only so hard: along the handle, across it, against twisting in the
// fist and against being levered out of it. Beyond that the handle slips,
// and slipped far enough the hand has lost it.
struct Grip {
    int hand = -1, weapon = -1;
    V3 at_hand;               // The middle of the fist, hand's frame.
    V3 at_weapon;             // The point of the handle in it, weapon's frame.
    V3 nominal_at;            // Where on the handle the hand means to hold.
    Q rest, nominal;          // The weapon's rotation in the hand, now and as it was taken;
    Q made;                   // and as it is best held.
    V3 axis;                  // The handle's direction, weapon's frame.
    double half_length = 0.05;// How far along the handle the fist may slide before it is off.
    // Where the handle has ends the fist cannot slide past: the cross toward
    // the point, which it bears on with its whole breadth, and the pommel,
    // which can still be dragged through it. How far off each is, m.
    double to_cross = 1e9, to_pommel = 1e9;
    bool on_blade = false;    // A hand closed on a bare blade: it holds less, and is cut for it (damage model).
    int handle_shape = -1;    // The weapon's shape the hand closes round.
    double close = 0.6;       // How hard the hand is asked to squeeze, 0..1.
    // What that holds, from the fingers' strength (Human::update_muscles):
    double pull = 200, across = 400;  // forces, N, along the handle and across it;
    double twist = 5, lever = 12;     // moments, N m, about the handle and across it.
    bool on = true;
    // A hand that will not let go: it slips and is worked back like any other, but the
    // nearer the handle comes to leaving it the harder it clenches, and nothing
    // but opening it (Combatant: a blade struck hard) takes the handle out.
    bool fast = false;
    bool slack = false;       // Kept in a loose fist, in which it may turn as it likes: getting up with it.
    double free_for = 0;      // Since the hand lost it, s.
    // Taken up in the fingers, not yet in the palm: they draw it in, and
    // hold the less the farther out it still is.
    bool in_fingers = false;
    // Slipped in the fist, a handle can be worked back to where it belongs: the
    // hand loosens to its fingers, and they draw it there, and no harder than
    // they can. Asked for by the holder; it ends by itself.
    bool seating = false;
    // The fingers can roll a handle about its length, slowly and with little
    // force: how fast that is asked for, rad/s, and is now going.
    double roll = 0, rolling = 0;
    double finger_torque = 0.6;   // N m, at full strength.
    // Over the last tick.
    double strain = 0;        // Greatest share of its hold used, 1 when slipping.
    // Scratch.
    V3 lam, ang;
};

// The one place where the simulation helps. A man taking up a thing within
// reach may draw it the last hand's breadths into his hand: a pull of limited
// strength between the hand and the thing, that also turns it the way it is
// held. It is a force like any other: what is in the way stops it, what weighs
// on the thing holds it back, and he feels the whole of it himself, as if he
// had lifted it. It lasts for one tick and has to be asked for again.
struct Help {
    int hand = -1, thing = -1;
    int root = -1;            // The body that takes the turning moment: his trunk.
    V3 at_hand, at_thing;     // What is brought together, in each one's own frame.
    Q turn;                   // How the thing should come to be turned, world.
    double force = 0;         // At most, N,
    double torque = 0;        // and N m.
    double haste = 10;        // How fast it closes the gap that is left, 1/s.
};

// A blade that strikes in the coming tick, and what it may meet: so many bodies
// from `first` on. All of them are led. The way they go in the tick is gone
// through in short steps, and what the blade comes to is put into
// World::touches, without a push for either. Asked for anew each tick.
struct Sweep {
    int blade = -1;
    int first = 0, count = 0;
};

// A blade that has gone into a body, point first. It runs along its own line
// through the place where it went in: the flesh drags on it along that line
// and holds it across it, neither harder than flesh can. Levered beyond that
// the wound tears, and the blade lies as it has been put.
struct Lodged {
    int weapon = -1, body = -1;
    V3 entry;                 // Where the skin was pierced, the body's frame.
    V3 line;                  // The way of the wound, inward, the body's frame.
    double depth = 0;         // How far the point is in now, m,
    double deepest = 0;       // and how far it has been.
    double torn = 0;          // How far the wound has been levered round, rad.
    long since = 0;
};

// Whether duels begun from now on are moved by the new movement (docs/movement/PLAN.md). The score and the tests set it (--mover, MOVER=1).
inline bool mover_from_now = false;

struct WorldParams {
    bool mover = mover_from_now;
    double dt = 1.0 / 240;
    int substeps = 8;
    int looks = 8;           // Into so many parts the way of a tick is cut for a Sweep.
    int iterations = 2;      // Joint and limit passes per substep.
    V3 gravity{0, -9.81, 0};
    double static_friction = 0.85;
    double yard = 0;               // Four walls so far from the middle, m; 0 for open ground.
    double dynamic_friction = 0.7;
    double steel_on_steel = 0.18;   // Friction of dry blades.
    double steel_on_flesh = 0.35;   // Of a blade over cloth and skin.
    double flesh_on_flesh = 0.5;
    double steel_bounce = 0.35;     // Restitution of a clash, above a gentle touch.
};

class World {
public:
    WorldParams params;
    std::vector<Body> bodies;
    std::vector<Joint> joints;
    std::vector<Grip> grips;
    std::vector<Help> helps;             // For the coming tick only.
    std::vector<Sweep> sweeps;           // For the coming tick only.
    std::vector<TouchEvent> touches;     // Over the last tick.
    std::vector<Lodged> lodged;          // Blades in bodies.
    long tick = 0;

    int add_body(const Body& b) { bodies.push_back(b); return static_cast<int>(bodies.size()) - 1; }
    int add_joint(const Joint& j) { joints.push_back(j); return static_cast<int>(joints.size()) - 1; }

    // Advance one tick. Led bodies go where they are told, which costs next to nothing;
    // the solver runs only if there are others (loose()), and only for those.
    void step();
    bool loose() const;                  // Whether anything here moves by itself.
    V3 joint_angles(int j) const;        // Child relative to parent, (x, twist, z).
    Q joint_relative(int j) const;
    bool held(int weapon) const;         // By any hand.
    double kinetic_energy() const;
    uint64_t hash() const;               // Exact state digest for determinism checks.
    void forget_contacts(int first, int count);  // When bodies are placed anew.

private:
    std::vector<Contact> contacts_, previous_;
    std::vector<Touch> touch_;
    // Pairs near enough to meet this tick, and for blades the side on which
    // each lay, so that crossing in one substep is not missed.
    struct Near { int a, b, sa, sb; V3 side; double gap = 1; };
    // The nearest places of two shapes: s and t along their centre lines, pa and pb there, ra and rb from
    // there to the skin of each, n from a to b, and what is between them.
    struct Meeting { double s, t; V3 pa, pb, ra, rb, n; double gap; };
    Meeting nearest(const Near& q) const;
    std::vector<Near> near_, near_was_;
    std::vector<Near> crossed_;          // The same for two led swords (carry).
    bool may_touch(int a, int b) const;
    bool on_himself(const Body& a, const Body& b) const;
    bool of_that_arm(const Grip& g, const Body& flesh) const;
    void find_near();
    void carry();                        // The led ones, and what the sweeps find.
    void solve();                        // The others.
    bool reached_for(const Grip& g) const;
    void find_touches(double h);
    void solve_touches(double h);
    void touch_velocities(double h);
    void solve_grips(double h);
    void settle_grips(double h);
    void integrate(double h);
    void help(double h);
    void hold_lodged(double h);
    void pierce();
public:
    bool held_by(int weapon, int owner) const;
private:
    void lodge(int weapon, int body, const V3& at, const V3& y);
    bool goes_in(int weapon, int body, int shape, double along, const V3& at, const V3& in);
    bool lodged_in(int weapon, int owner) const;
    struct Point { int weapon, body; long tick; double speed; };
    std::vector<Point> points_;          // Points lying on skin, and how fast each came there.
    void solve_joints(double h);
    void solve_limits(double h);
    void muscles(double h);
    void solve_drives(double h);
    void find_contacts();
    void solve_contacts(double h, bool last);
    void update_velocities(double h);
    void solve_velocities(double h);
};

}  // namespace misura
