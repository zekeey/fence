#pragma once
// One human in a World: the bodies and joints made from a BodyPlan, what the
// body can sense of itself, and the muscles' state (fatigue, and the
// strength that wounds and blood loss leave).
#include <array>

#include "anatomy.hpp"
#include "physics.hpp"

namespace misura {

struct SupportPoint {
    V3 p;          // On the floor.
    int seg;
};

class Human {
public:
    World* world = nullptr;
    BodyPlan plan;
    int id = 0;
    int first_body = 0, first_joint = 0;

    // Muscle state, per segment's joint to its parent.
    std::array<double, seg_count> fatigue{};       // 0 fresh .. 1 spent.
    std::array<double, seg_count> limb_strength{}; // What injury leaves, 0..1; set by the damage model.
    double vigor = 1;                              // Whole-body strength: blood, breath, exhaustion.
    bool limp = false;                             // Muscles off (death, or released in practice).
    bool clings = false;                           // But his fist is closed on his sword all the same.

    static Human spawn(World& w, const BodyPlan& plan, V3 at, double yaw, int id);

    Body& b(int seg) { return world->bodies[first_body + seg]; }
    const Body& b(int seg) const { return world->bodies[first_body + seg]; }
    // The joint between a segment and its parent (seg > 0).
    Joint& j(int seg) { return world->joints[first_joint + seg - 1]; }
    const Joint& j(int seg) const { return world->joints[first_joint + seg - 1]; }

    V3 com() const;                      // Of the body and what it holds.
    V3 com_velocity() const;
    double mass() const;                 // With what he holds.
    // Where segment-local point lies in the world, e.g. a joint.
    V3 joint_world(int seg) const { return b(seg).point(plan.anchor_child(seg)); }
    V3 tip_world(int seg) const { return b(seg).point(plan.seg[seg].tip - plan.seg[seg].com); }
    double floor_force(int seg) const { return b(seg).floor_force; }
    double foot_load(int side) const { return floor_force(foot(side)) + floor_force(toes(side)); }
    // The knee is where shin and thigh end: either may be what bears.
    double knee_force(int side) const { return floor_force(shin(side)) + floor_force(thigh(side)); }
    // Points of the body now on the floor (within a few millimetres).
    int support_points(SupportPoint* out, int max, double tolerance = 0.006) const;

    // Apply fatigue and strength to the drives; call once a tick after step.
    void update_muscles(double dt);
    // Rested and whole: fatigue, muscle state and holds as at the start.
    void refresh();
    // A held weapon is put where the hand holds it, moving with the hand.
    void place_held(Grip& g);
    // Which weapon a hand holds, or -1.
    int holds(int side) const;
    // Muscles off or on.
    void set_limp(bool on);
    // Place the body in a posture: joint angles for each segment (index 0
    // unused), the pelvis at a heading; then lower it so the lowest point
    // touches the floor. Velocities are zeroed. Drive targets are set to
    // the posture so the muscles hold it from the first tick.
    void pose(const std::array<V3, seg_count>& angles, V3 pelvis_xz, double yaw);
};

// Convex hull of points in the floor plane (x, z), counter-clockwise.
int hull_2d(const V3* in, int n, V3* out);
// Signed distance from p to a convex polygon in the floor plane: negative
// inside, positive outside.
double polygon_distance(const V3* poly, int n, const V3& p, V3* nearest = nullptr);

}  // namespace misura
