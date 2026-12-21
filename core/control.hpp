#pragma once
// The body's own motor control: what a person does without thinking to
// stand, keep balance, step, walk, turn, lean, kneel, fall and get up.
//
// It reads only what the body can sense of itself (its segments, its centre
// of mass and velocity, which parts bear on the floor) and acts only through
// the muscle drives: a target rotation for each joint, a stiffness and a
// damping. It never moves a body directly. Whether the result stands up is
// decided by the physics.
//
// Balance uses the capture point: where the centre of mass would come to
// rest over a fixed point of support, xi = c + v / omega0. While xi is over
// the feet the legs push it toward the middle (ankle strategy) and the
// trunk bends at the hips if that is not enough (hip strategy). When it
// leaves, a foot steps to where it will be. Walking is the same stepping,
// asked for. Falling is when no step can reach it.
#include <array>

#include "human.hpp"

namespace misura {

struct Intent {
    V3 move;              // Wanted horizontal velocity, world, m/s.
    double face = 0;      // Wanted heading of the trunk, world yaw (0 faces -Z).
    double lean = 0;      // -1 left .. +1 right.
    double crouch = 0;    // 0 upright .. 1 deep.
    bool kneel = false;   // Go down on one knee (the left), or stay there.
    bool rise = true;     // Get up when down.
    // Arm posture from the technique layer: joint angles for each arm
    // segment (clavicle to thumb tip), right side's convention for both;
    // the left is mirrored here. Unset: a plain guard.
    bool arms_set = false;
    std::array<V3, 8> arm[2];
    double arm_stiffness = 0.6;
};

enum class Mode { Stand, Step, Fall, Down, Rise, Kneel };
const char* mode_name(Mode m);

struct Controller {
    Mode mode = Mode::Stand;
    double time_in_mode = 0;
    double yaw = 0;               // Trunk heading being commanded.
    // Stepping.
    int swing = -1;               // Swinging foot's side.
    int last_swing = 1;
    double phase_t = 0, step_T = 0.38;
    bool recovery = false;
    V3 swing_start, swing_target; // Sole centres on the floor.
    double swing_yaw_start = 0, swing_yaw = 0;
    // Kneeling and rising.
    int stage = 0;
    double kneel_depth = 0;       // 0 standing .. 1 knee down.
    // Diagnostics, from the last update.
    V3 xi, com, com_vel, target_point;
    double margin = 0;            // Signed distance of xi from the support polygon (+ outside).
    double omega0 = 3.2;
    int steps = 0;
    double idle[2] = {0, 0};       // How long each foot has borne almost nothing.
    double lost = 0;              // How long the capture point has been out of reach.
    // Arm angles being commanded; they move toward the wanted ones at the
    // speed of a deliberate movement, never jump.
    std::array<V3, 8> arm_cmd[2];
    double arm_speed = 6;         // rad/s.
    V3 lean_bias;                 // Integral of the balance error: where the feet must hold the weight.

    void reset(const Human& h);
    void update(Human& h, const Intent& in, double dt);

    // Where a foot's sole centre is now, on the floor.
    V3 sole(const Human& h, int side) const;
    double foot_yaw(const Human& h, int side) const;
};

// A standing guard for the whole body, to place a fighter at the start.
std::array<V3, seg_count> standing_guard();

}  // namespace misura
