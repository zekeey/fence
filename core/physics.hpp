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
    V3 effort;                 // Mean |torque| / cap on each axis, 0..1.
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
    V3 ff_axes;                // Feed-forward torque this tick on the parent's axes, after capping.
};

struct Contact {
    int body;
    int key;       // Which shape end, for matching across substeps.
    V3 local;      // Contact point on the body, body frame.
    V3 normal;     // Out of the floor.
    double depth;
    double lam_n = 0, lam_t = 0;
    V3 anchor;     // Where on the floor the point is held by static friction.
    double load = 0;  // Normal impulse in the previous substep, for the friction bound.
};

struct WorldParams {
    double dt = 1.0 / 240;
    int substeps = 8;
    int iterations = 2;      // Joint and limit passes per substep.
    V3 gravity{0, -9.81, 0};
    double static_friction = 0.85;
    double dynamic_friction = 0.7;
};

class World {
public:
    WorldParams params;
    std::vector<Body> bodies;
    std::vector<Joint> joints;
    long tick = 0;

    int add_body(const Body& b) { bodies.push_back(b); return static_cast<int>(bodies.size()) - 1; }
    int add_joint(const Joint& j) { joints.push_back(j); return static_cast<int>(joints.size()) - 1; }

    void step();                         // Advance one tick.
    V3 joint_angles(int j) const;        // Child relative to parent, (x, twist, z).
    Q joint_relative(int j) const;
    double kinetic_energy() const;
    uint64_t hash() const;               // Exact state digest for determinism checks.

private:
    std::vector<Contact> contacts_, previous_;
    void integrate(double h);
    void solve_joints(double h);
    void solve_limits(double h);
    void solve_drives(double h);
    void find_contacts();
    void solve_contacts(double h, bool friction);
    void update_velocities(double h);
    void solve_velocities(double h);
};

}  // namespace misura
