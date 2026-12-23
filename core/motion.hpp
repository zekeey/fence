#pragma once
// Authored movement: a fighter's whole body, drawn anew every tick from what
// he is doing.
//
// Nothing here is left to muscles and balance. He goes where he is told at
// once and at a set speed; his feet step to keep up; his trunk leans, turns
// and gives with a blow; his arms take the sword exactly where the stroke
// has it, and his hands stay on it. So the same order always gives the same
// movement, in the same time. His body and his sword are carried along it
// (Body::led), and what the blades meet on the way is noted for the rules of
// the duel (duel.hpp). Dead, he is let go, and falls as a body falls.
#include <array>

#include "human.hpp"
#include "weapon.hpp"

namespace misura {

// The sword arm in a posture, as joint angles (shoulder girdle to hand), and
// the chest turned with it. Movements go from one to the next through the
// angles themselves, so an arm never has to look for its way.
struct ArmPose {
    V3 a[4];
    double turn = 0;
    // The handle in the fist: the point let forward by the fingers, and rolled about its length, rad.
    double tip = 0, roll = 0;
    Q in_hand(Sword s) const;
};
ArmPose mix(const ArmPose& a, const ArmPose& b, double t);
struct Swing {
    ArmPose from, through, to;
    ArmPose at(double u) const;       // 0..1, quickest where it strikes.
};
// Every posture there is for one sword, worked out once from the places
// drawn for it (weapon.hpp) as a man's arm can best take them.
struct Drawn {
    ArmPose guard[guard_count];
    Swing cut[cut_count];
    Swing lunge;
    ArmPose parry[cut_count];
    // The point held at any place on a plane before him, and a thrust drawn back and
    // sent out any way: worked out on a grid, and run between.
    static constexpr int wide = 9, high = 9, ways = 7;
    ArmPose tip[wide][high];
    ArmPose line[3][ways][ways];      // Drawn back, half way, and at full stretch.
    // The point at x to his right and y above the middle of his chest, m.
    ArmPose point_at(double x, double y) const;
    // A thrust that way: a to the right, b upward, rad.
    Swing thrust(double a, double b) const;
    double worst = 0;                 // How far the worst of them is from what was drawn, m.
};
const Drawn& drawn(Sword s);
// How far the point can be sent: x either way, y down and up, m; and where a thrust's line starts
// from (chest's frame), and how far round it goes, rad.
constexpr double tip_wide = 0.90, tip_low = -1.0, tip_high = 0.85;
constexpr V3 thrust_from{0.10, 0.02, -0.02};
constexpr double thrust_wide = 0.75, thrust_low = -0.95, thrust_high = 0.97;

// What he is to look like he is doing.
struct Wish {
    V3 move;                  // Wanted velocity over the floor, world, m/s.
    double face = 0;          // Wanted heading, world yaw.
    double lean = 0;          // - left .. + right.
    double crouch = 0;        // 0..1.
    bool kneel = false;
    double reach = 0;         // How far he goes out after his point: 0 on guard .. 1 a full lunge.
    double dip = 0;           // His trunk with the stroke: + for a high one, - for a low one.
    double press = 0;         // His weight thrown forward (+) or back (-), -1..1.
    ArmPose arm;              // The sword arm, if he has a sword.
    bool armed = false;
    Sword kind = Sword::Long;
    // A skip: how far through it he is, 0..1, or -1; both feet leave the floor, and `move` is his speed as it is.
    double skip = -1;
    // Stooping for something: his right hand goes to `grab`, as far as `stoop` (0..1).
    double stoop = 0;
    V3 grab;
};

class Performer {
public:
    V3 root, vel;             // Where he stands, on the floor, and how fast he goes.
    double yaw = 0;           // The way he faces.
    int steps = 0;            // Footfalls so far, for the ear.
    bool on = false;

    // Where the point is, told as Drawn::point_at is, but from a fixed height over the floor.
    V3 tip(const World& w, int weapon, Sword kind) const;
    // The line from his shoulder to a place in the world, as the two angles of a thrust.
    void way_to(const Human& h, const V3& mark, double& a, double& b) const;
    static constexpr double chest_height = 1.36;
    static constexpr double top_speed = 2.3;  // Forward, m/s.

    void place(World& w, Human& h, V3 at, double facing);
    // One tick, before World::step.
    void step(World& w, Human& h, int weapon, const Wish& wish);
    // A blow has met him, or his blade: his trunk gives that way. m/s, about.
    void jolt(const V3& push) { sway_v += push; }
    bool planted(int side) const { return !foot_[side].air; }
    // He closes his hand on a sword that lay loose: it comes to lie in it over a moment.
    void seize(const World& w, int weapon);
    // No longer carried: from here on he is a body like any other.
    void let_go(World& w, Human& h, int weapon);
    // The sword arm as it is now.
    ArmPose now() const { return {{arm_[0][0], arm_[0][1], arm_[0][2], arm_[0][3]}, turn_, tip_, roll_}; }

private:
    struct Foot {
        V3 at, from, to;
        double turned = 0, turned_from = 0, turned_to = 0, t = 0, takes = 0.2, pitch = 0;
        bool air = false;
    } foot_[2];
    V3 arm_[2][4];
    bool arms_known_ = false, fresh_ = true, both_hands_ = true;
    V3 sway_, sway_v;
    V3 pace_;                 // His speed, smoothed: what his trunk leans by.
    double crouch_ = 0, lean_ = 0, kneel_ = 0, dip_ = 0, reach_ = 0, reach_v_ = 0, press_ = 0, press_v_ = 0, turn_ = 0, sink_ = 0, hop_ = 0, stoop_ = 0, stoop_v_ = 0;
    V3 loose_x_;              // Where a sword just seized lay, and how far it has come from there, 0..1.
    Q loose_q_, lay_;
    bool lay_known_ = false;
    double seized_ = 1;
    double tip_ = 0, roll_ = 0;
    bool skips_ = false;
    int last_ = 1;            // The foot that stepped last.
};

}  // namespace misura
