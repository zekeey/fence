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
    double turn = 0;      // The chest turned on the hips, rad, + to the left.
    double crouch = 0;    // 0 upright .. 1 deep; as far as 1.6 to stoop for something.
    double bow = 0;       // The trunk bent forward at the hips, rad.
    double bow_pace = 0;  // How fast it bends and straightens, rad/s; 0: with care.
    int reaching = -1;    // The side whose arm goes on reaching (arm, below) even as he falls.
    double lunge = 0;     // Step far out with the sword-side foot, this far from the other, m, and stay so while asked.
    bool kneel = false;   // Go down on one knee (the left), or stay there.
    bool rise = true;     // Get up when down.
    // Arm posture from the technique layer: joint angles for each arm
    // segment (clavicle to thumb tip), right side's convention for both;
    // the left is mirrored here. Unset: a plain guard.
    bool arms_set = false;
    std::array<V3, 8> arm[2];
    double arm_stiffness = 0.6;   // How firmly the arms hold it, 0 loose .. 1 rigid.
    double grip = 0.6;            // The same for the fingers, and their hold on a handle.
    double grip_most = 1;         // Held no tighter than this: loosened, to roll the handle.
    double grip_reflex = 0;       // The fist closing by itself on a handle that slips (Swordsman).
    double arm_pace = 0;          // How fast the arms may be asked to move, rad/s; 0: an easy movement.
};

enum class Mode { Stand, Step, Fall, Down, Rise, Kneel };
const char* mode_name(Mode m);

// A posture on the way up from the floor: joint angles in the right side's
// convention, for the leading side (0) and the other (1).
struct RisePose {
    V3 trunk[4];                  // Abdomen, thorax, neck, head.
    V3 arm[2][4];                 // Shoulder girdle, upper arm, forearm, hand.
    V3 leg[2][4];                 // Thigh, shin, foot, toes.
    double time;                  // How long it is given, s.
    double speed;                 // How fast the joints seek it, rad/s.
    double firm;                  // Stiffness, as in drive_rel.
};
extern const RisePose rise_pose[6];

struct Controller {
    Mode mode = Mode::Stand;
    double time_in_mode = 0;
    double yaw = 0;               // Trunk heading being commanded.
    double faced = 0;             // The heading he was last told to take and took.
    bool told_round = false;      // Told to turn far round from it, and not there yet.
    double hips_turned = 0;       // The hips turned from it toward the way he walks, rad.
    // Stepping.
    int swing = -1;               // Swinging foot's side.
    double phase_t = 0, step_T = 0.38;
    V3 swing_start, swing_target; // Sole centres on the floor.
    V3 swing_pos, swing_vel;      // The swinging sole's commanded path over the floor, and its speed.
    double swing_lift = 0;        // Height commanded of the swinging sole.
    double plant_yaw[2] = {0, 0}; // The heading each foot was set down at.
    double shift_T = 0;           // Double support at the start of a step, while the weight goes over.
    bool fixed_step = false;      // A step to a set place, not re-planned.
    Q reach_was[3];               // The swinging leg's last commanded orientations, for their speed.
    bool reach_known = false;
    double turn_now = 0, bow_now = 0;
    double crouch = 0, lean_now = 0;  // Eased versions of the intent.
    bool was_out = false;         // His feet are still apart from a lunge.
    bool lunging = false;         // Out in a lunge, or on the way.
    bool walk_step = false;       // A step of a walk.
    bool settle_step = false;     // A step to tidy the stance, to a set place beside the other foot.
    bool crossover = false;       // A crossover step: the swinging foot lands past the stance foot.
    int pending = -1;             // A foot about to step once the weight is off it.
    double pend_t = 0;
    int pend_why = 0;             // 0 to tidy the stance, 1 to walk, 2 to kneel.
    double swing_yaw_start = 0, swing_yaw = 0;
    // Kneeling and rising.
    int stage = 0;
    bool steadying = false;       // On the knee, just up from the floor.
    double straighten = 1;        // The trunk coming upright, 0..1, from
    Q lean_from[5];               // how it was, pelvis to head.
    double knee_lean = 1;         // 1 with the weight inside foot, knee and toes; 0 over the line of the feet.
    bool from_floor = false;      // Up from the floor, not down from standing.
    bool must_rest = false;
    double up_t = 0;
    double rest_t = 0;
    bool bent = false;            // He has bent down since he knelt.
    double knee_feel = 0;         // How much lower than planned he has gone to find the floor with it, m.
    double drawn = 0;             // What he adds to have the pressure under him where he means it, m.
    V3 meant;                     // Where he last meant it.
    bool meant_known = false;
    double off_line = 0;          // How far off that line it is, m.
    double rise_wait = 0;
    double knee_load = 0;         // Share of the back leg's load that its knee takes.
    V3 kneel_ball;                // Where the ball of the back foot came down.
    V3 kneel_aim;                 // Where the weight is being taken, kneeling.
    double kneel_depth = 0;       // 0 standing .. 1 knee down.
    // Getting up.
    const RisePose* rise_table = rise_pose;
    std::array<V3, seg_count> rise_cmd{};
    bool rise_known = false;
    int rise_side = 0;            // The side going over, rolling.
    // Diagnostics, from the last update.
    V3 xi, com, com_vel, target_point;
    V3 cop_des;                   // Centre of pressure asked of the feet.
    double margin = 0;            // Signed distance of xi from the support polygon (+ outside).
    double omega0 = 3.2;
    int steps = 0;
    std::array<V3, seg_count> plan_alpha{}, plan_acc{};  // From the whole-body solve, for checks.
    V3 plan_push;
    V3 walk_v;                    // The walking velocity being asked for, eased.
    V3 walk_slow;                 // The same, smoothed: what his going has caught up with.
    V3 walk_trim, walk_from;      // Correction to the walking speed, and where the last step began.
    double walk_since = 9;
    double untidy = 0;            // How long his feet have stood untidily.
    double lost = 0;              // How long the capture point has been out of reach.
    // Arm angles being commanded; they move toward the wanted ones at the
    // speed of a deliberate movement, never jump.
    std::array<V3, 8> arm_cmd[2];
    double arm_speed = 6;         // rad/s.

    void reset(const Human& h);
    void update(Human& h, const Intent& in, double dt);

    // Where a foot's sole centre is now, on the floor.
    V3 sole(const Human& h, int side) const;
    double foot_yaw(const Human& h, int side) const;
};

// A standing guard for the whole body, to place a fighter at the start.
std::array<V3, seg_count> standing_guard();

}  // namespace misura
