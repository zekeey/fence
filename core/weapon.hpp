#pragma once
// Swords: rigid bodies whose mass, balance and inertia follow from their
// parts, and the hands' hold on them.
//
// A sword's own frame: +Y toward the point, -Z the way the true edge faces,
// X through the flat. Lengths along Y are measured from the cross.
#include "control.hpp"

namespace misura {

enum class Sword { Long, Rapier, Scimitar, Great };
constexpr int sword_count = 4;

struct SwordDef {
    const char* name;
    double blade;              // Length from cross to point, m.
    double blade_mass, taper;  // kg; how much thinner in section it is at the point, 0..1.
    double width0, width1;     // Half-widths at the cross and near the point.
    double thick;              // Half-thickness.
    double curve;              // How far the point lies back of the straight line.
    double guard_mass, guard_half;  // The cross, or cup.
    bool cup;                  // A guard round the hand, not only in the plane of the edge.
    double grip_len, grip_mass, grip_r;
    double pommel_mass, pommel_r;
    double lead, off;          // Where each hand holds, from the cross (negative); off 0: one-handed.
    double slant;              // How far the blade lies forward of square to the forearm, rad.
    // Worked out.
    double mass = 0, balance = 0;   // Balance point, from the cross toward the point.
    V3 com{};                  // In the frame at the cross.
    V3 inertia{};
};
const SwordDef& sword_def(Sword s);

// A sword as a body, its centre of mass at the origin, ready to place.
Body make_sword(Sword s);

// Put a sword in a fighter's right hand (and the left's place on it, if it is
// a two-handed one; that hand takes hold when it gets there). Returns the
// body's index. Call before Human::pose, which places it.
int give_sword(World& w, Human& h, Sword s);

// A hand closes on a handle within reach of it. False if there is none there.
// Snatched at, it may be caught in passing, and by the fingers first.
bool take_hold(World& w, Human& h, Grip& g, bool snatched = false);

// ---- Where the sword is wanted, and the arms that take it there. ---------
struct SwordPose {
    V3 at;      // The lead hand's place on the handle: right, up and back of the chest's centre (heading frame).
    V3 point;   // The way the blade points, and
    V3 edge;    // the way its true edge faces.
    double turn = 0;  // The chest turned with it, rad, + to the left.
    Q rotation() const;
};
SwordPose between(const SwordPose& a, const SwordPose& b, double t);

// Guards both arms can reach with the handle clear of the body (found by
// looking for the nearest such pose to each). A long handle needs its own.
enum class Guard { Middle, High, Low, Right, Left, Hanging };
constexpr int guard_count = 6;
const char* guard_name(Guard g);
SwordPose guard_pose(Guard g, Sword s = Sword::Long);

// A cut or thrust as a path for the sword: from one pose, through another,
// to a third, quickest in the middle. Only a wish: the arms follow as well
// as their muscles can.
struct Stroke {
    SwordPose from, through, to;
    double time;                // Seconds from first to last.
    SwordPose at(double t) const;
};
// (On one knee the sword must not be hurried over his head: it topples him.)
Stroke guard_change(Guard from, Guard to, Sword s, bool kneeling = false);
// The plain strokes, named by where they start: from above, from the right
// or left shoulder downward, level from either side, rising from the right,
// and the thrust.
enum class Cut { Down, RightDown, LeftDown, RightLevel, LeftLevel, Rising, Thrust };
constexpr int cut_count = 7;
const char* cut_name(Cut c);
Stroke cut_stroke(Cut c, Sword s);
// The thrust of a lunge: straight out, and held there while his weight follows
// (found by search, for each sword).
Stroke lunge_thrust(Sword s);
double lunge_lead(Sword s);  // How long after the foot leaves the floor it starts, s.
// Into the way of that stroke, coming from a man of one's own height at
// striking distance: found for a longsword, held in the middle guard, against a
// longsword. From elsewhere, or with or against another sword, it serves less well.
Stroke parry_stroke(Cut against, const SwordPose& from);

// ---- The same strokes as they are drawn for the duel (motion.hpp). ---------
// There the arms go exactly where they are told, so these are drawn for their
// form: a clear wind-up, one line through the middle, a tidy finish. `time` is 1.
Stroke drawn_stroke(Cut c);
Stroke drawn_lunge();
// Where the blade stands to stop such a stroke of his.
SwordPose drawn_parry(Cut against);

// Joint angles that bring a hand to a place (thorax frame, right side's
// convention). `a` holds shoulder girdle, upper arm, forearm and hand, and
// starts from its present values. `roll` is how much turning about the
// handle's axis matters. Returns the distance left over, and in `reached`
// and `turned` where the hand's hold and the hand itself would really be.
double arm_reach(const BodyPlan& plan, const V3& at_hand, const V3& want, const Q& turn, const V3& axis_in_hand,
                 double roll, V3 a[4], int passes, V3* reached = nullptr, Q* turned = nullptr);

// A fighter's arms at work with a sword.
struct Swordsman {
    int weapon = -1;
    Sword kind = Sword::Long;
    V3 arm[2][4];
    bool known = false;
    double tight = 0;          // The fist closing by reflex on a handle that slips,
    static constexpr int late = 24;  // a tenth of a second after it is felt.
    bool felt[late] = {};
    int now = 0;
    V3 bring;                  // How far the sword is moved to where a free hand can take it.
    V3 give_at, give_turn;     // How far it gives way so that both hands can sit on it.
    double drawn_in = 0;       // How far the sword is drawn in upright for turning about, 0..1.
    double off_floor = 1;      // How far he minds the floor again since his last stroke, 0..1.
    double one_for = 0;        // How long he has had but one hand on a sword for two, s.
    double regain = 0;         // How far he has moved it to where a hand that is off can take hold, 0..1.
    double both_for = 0;       // How long both have been on again where he is told to be, s.
    double regain_for = 0;     // How long he has waited there, s,
    int regains = 0;           // and how often he has gone, for the pose he is told.
    double keep_drawn = 0;     // How long he will keep it so, turning no more, s.
    bool seizing = false;
    bool keeps = false;        // Down, and getting up, he keeps the sword in the leading hand.
    bool resettling = false;   // The fingers rolling the handle round.
    double cramp = 0;          // How long the hands have wrung it between them, s.
    double ill_for = 0;        // How long a hand has sat ill on the handle in quiet, s.
    Q told_was;                // The turn of the pose he was told last tick.
    Q asked;                   // The turn asked of the sword last tick.
    double moving = 0;         // How fast it is being asked to turn, rad/s, eased.
    double miss[2] = {0, 0};   // How far the arms fall short of the pose asked, m.
    // The arms' effort: firm and quick while striking, easy otherwise.
    void effort(Intent& in, bool striking) const;
    void aim(World& w, Human& h, const Controller& c, const SwordPose& p, Intent& in);
    // The left hand reaches for the other man's blade, and closes on it if it
    // comes slowly enough within the palm; then draws it aside. Call after
    // aim, while he wants it; let_blade_go when he does not.
    bool seize(World& w, Human& h, int their_sword, Sword their_kind, const V3& pull, Intent& in);
    void let_blade_go(World& w, Human& h);
    // Take the sword up from wherever it is: call each tick in place of aim,
    // until it returns false. He stoops and reaches for it as he is, standing, walking or
    // falling. `going` is where he is told to walk meanwhile, m/s; told nothing,
    // he goes to it himself. Sets how he bends, turns and moves as well as his arms.
    bool fetch(World& w, Human& h, const Controller& c, const SwordPose& then, Intent& in, const V3& going = {});
    // Give that up, whatever he was about.
    void leave_off(Intent& in);
    long fetched_at = -9;
    int fetching = 0;          // 0 not, 1 reaching for it, 2 up with it.
    int with = 0;              // The hand he reaches with.
    double yaw_wanted = 0;     // The way he means to face to have it at hand.
    double short_for = 0;      // How long he has been down to it and it out of reach, s.
    double balked = 0;         // How long it has been at his hand and not come round to it, s.
    double let_drop = 0;       // How much longer he lets it be, having let it drop, s.
    double close_for = 0;      // How long it has been at his palm and not yet taken, s.
    double fetch_t = 0;
    SwordPose lifted;          // How he held it when he had just taken it.
    // Place a fighter standing in a guard, both hands where they belong.
    void ready(World& w, Human& h, Controller& c, const SwordPose& p, V3 at, double yaw, Intent& in);
};

}  // namespace misura
