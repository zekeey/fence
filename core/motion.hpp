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
#include "footing.hpp"
#include <array>

#include "human.hpp"
#include "mover.hpp"
#include "school.hpp"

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

// The arm on its way to where a parry has it, or back on guard: no faster than a man can bring it there, and without
// a stop or a start when it is sent on to another place before it has come to the first.
class ArmFlow {
public:
    // The most a quick hand does with a sword: the point, m/s, the hand, m/s, and the turning of the blade, rad/s;
    static constexpr double tip = 24, hand = 6.5, turns = 27;
    // and when the stroke it is to meet is nearly there, so many times that.
    static constexpr double hurried = 1.6;
    // It sets out; it is there in no less than `least`, and if it can be when the stroke comes, `due` from now, s.
    void begin(Sword s, const ArmPose& now, const ArmPose& to, double least, double due = 9);
    // One tick on. (The place may move meanwhile.)
    ArmPose step(const ArmPose& to, double dt);
    bool on() const { return left_ > 0; }
    void stop() { left_ = 0; }
    V3 goes(int joint) const { return {goes_[3 * joint], goes_[3 * joint + 1], goes_[3 * joint + 2]}; }
    // It is always told where the arm is, and so knows how fast it goes;
    void watch(const ArmPose& now, double dt);
    // and thrown back from what it struck it comes away with a part of that, and is where it goes in so long.
    void thrown(const ArmPose& now, double back, double seconds);
    // Or it goes on as it goes, and is there in so long.
    void goes_on(const ArmPose& now, double seconds);

private:
    ArmPose at_;
    double v_[15] = {};
    double left_ = 0;
    double was_[15] = {}, goes_[15] = {};
    bool known_ = false;
};
// What the rest of him does with it: see Key.
struct Carriage {
    double reach = 0, bow = 0, roll = 0, sink = 0;
};
Carriage mix(const Carriage& a, const Carriage& b, double t);

// A stroke as he makes it: through several places, one after the other, without stopping in any.
struct Swing {
    static constexpr int most = 2 * most_keys - 1;
    int n = 0;
    double when[most];
    ArmPose arm[most];
    Carriage body[most];
    double meets = 0.5;               // How far through it meets him.
    ArmPose at(double u) const;       // 0..1.
    Carriage carriage(double u) const;
    const ArmPose& ready() const { return arm[0]; }
};
// Every posture there is for one sword, worked out once from the places
// drawn for it (school.hpp) as a man's arm can best take them.
struct Drawn {
    // An attack, meant for the middle of him or a little higher, lower or to one side: run between.
    static constexpr int aims = 3;
    struct Line {
        int n = 0;
        double when[Swing::most];
        ArmPose arm[Swing::most][aims][aims];
        Carriage body[Swing::most];
        ArmPose wind;
        double a = 0, b = 0;          // The way it goes as it is drawn, as the two angles of a thrust.
        double meets = 0.5;
    } line[ways_round];
    static int at_way(Cut c) { return static_cast<int>(way_of(c) / (2 * pi) * ways_round + 0.5) % ways_round; }
    // `a` and `b`: the way to the place it is meant for.
    Swing attack(double way, double a, double b) const;
    Swing attack(Cut c, double a, double b) const { return attack(way_of(c), a, b); }
    ArmPose parry[cut_count];
    ArmPose wards[ways_round];        // The parry against a cut from each way round.
    ArmPose ward(double way) const;
    ArmPose lowered;                  // At the halt, hand by the hip and point out to the side.
    ArmPose low;                      // His sword beaten down,
    ArmPose hilt;                     // and his hilt thrust in the other man's face.
    // Drawn back already, and over to be drawn back for another: the shortest way for his arm that does not take the
    // blade through himself, straight or past some other place it knows. (`when` runs from 0 to 1.)
    Swing over(Sword s, const ArmPose& from, const ArmPose& to) const;
    // The point held at any place on a plane before him, and a thrust drawn back and
    // sent out any way: worked out on a grid, and run between.
    static constexpr int wide = 9, high = 9, ways = 7;
    ArmPose tip[wide][high];
    ArmPose push[3][ways][ways];      // Drawn back, half way, and at full stretch.
    // The point at x to his right and y above the middle of his chest, m.
    ArmPose point_at(double x, double y) const;
    // A thrust that way: a to the right, b upward, rad.
    Swing thrust(double a, double b, bool lunge) const;
    double worst = 0;                 // How far the worst of the attacks and parries is from what was drawn, m,
    const char* worst_name = "";      // and which it is.
};
const Drawn& drawn(Sword s);
// How far the point can be sent: x either way, y down and up, m; and where a thrust's line starts
// from (chest's frame), and how far round it goes, rad.
constexpr double tip_wide = 0.90, tip_low = -1.0, tip_high = 0.85;
constexpr V3 thrust_from{0.10, 0.02, -0.02};
constexpr double thrust_wide = 0.75, thrust_low = -0.95, thrust_high = 0.97;
constexpr double aim_wide = 0.30, aim_high = 0.36;      // How far an attack can be sent beside or above where it is drawn, rad.
constexpr double blade_strikes = 0.74;                  // The part of the blade a cut is meant to strike with.

// Something an arm must not be in: a line with a thickness, in the chest's frame (mirrored, for the left arm), and the way out of
// it from its very middle. So much of the forearm, and of the hand, may sink in it, m.
struct Obstacle {
    V3 a, b;
    double r = 0;
    V3 out{0, 0, -1};
    double arm = 0, hand = 0;
};
// A limb of two bones, where the joint between them comes; and a bone hanging so, with its front that way (motion.cpp).
V3 bent(const V3& a, const V3& b, double l1, double l2, const V3& bend);
Q hangs(const V3& top, const V3& bottom, const V3& front);
struct Leg { V3 knee; Q thigh, shin; };
// `across`: to his right, as the knee is to fold.
Leg folded(const V3& hip, const V3& ankle, double l1, double l2, const V3& across);
// A sword in the hand turned up about the fist, if it would go into the floor; and whether it had to be (rise.cpp).
bool over_floor(const SwordDef& d, const V3& fist_at, Q& q, V3& x);
struct HandAt { V3 x; Q q; };      // In the chest's frame.
// The arm moved off all of them (arms.cpp), from `as_it_was` off it a moment ago. (`only_hand`: no more than the hand brought there, and the rest
// as it was.) `holds` and `turns`: how much it matters that the hand stays where it is, and as it lies.
void keeps_off(const BodyPlan& plan, V3 (&arm)[4], const Obstacle* what, int n, double holds, double turns, const V3* as_it_was = nullptr, const HandAt* only_hand = nullptr);
HandAt hand_at(const BodyPlan& plan, const V3 (&arm)[4]);

// What he is to look like he is doing.
struct Wish {
    V3 move;                  // Wanted velocity over the floor, world, m/s.
    double face = 0;          // Wanted heading, world yaw.
    double lean = 0;          // - left .. + right.
    double crouch = 0;        // 0..1.
    bool kneel = false;
    double reach = 0;         // How far he goes out after his point: 0 on guard .. 1 a full lunge.
    double brisk = 0;         // How soon he is at that speed, m/s^2; 0 is as he walks.
    double press = 0;         // His weight thrown forward (+) or back (-), -1..1.
    double bow = 0, roll = 0, sink = 0;   // Of the stroke: see Key.
    ArmPose arm;              // The sword arm, if he has a sword.
    bool armed = false;
    Sword kind = Sword::Sabre;
    // A skip: how far through it he is, 0..1, or -1; both feet leave the floor, and `move` is his speed as it is.
    double skip = -1;
    // Stooping for something: his right hand goes to `grab`, as far as `stoop` (0..1).
    double stoop = 0;
    V3 grab;
    // The hand without a sword goes to a place, world, open palm foremost, or to close on something, or
    // to be laid on himself; the chest turns that shoulder forward (-) for it, rad.
    enum { Idle, Palm, Fist, Press } left = Idle;
    V3 left_to, left_in, left_along;     // (Laid on himself: the way into him, and the way the fingers go, if it is not as the arm comes.)
    double left_quick = 20;   // How fast its joints may turn for it, rad/s.
    double twist = 0;
    double hangs = 0;         // That arm is hurt, and hangs, so much, 0..1.
    double sights = 0;        // Drawn back for a thrust, his free hand goes out before him along the line of it, 0..1.
    // The foot that is behind comes through to a place (its heel's) and goes back: how far through that he is, 0..1, or -1.
    double kick = -1;
    V3 kick_to;
    double kick_high = 0;     // 0 along the floor .. 1 into his body, with the knee drawn right up and the sole foremost.
    double nod = 0;           // His head thrown forward (+) or back (-) off the level it keeps, rad.
    // A leg is hurt, so badly (0..1), and which: 0 the right, 1 the left.
    double limp = 0;
    int lame = 0;
    Limbs limbs;              // What each of his limbs is still good for.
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
    static constexpr double top_speed = 1.9;  // Forward, m/s.

    void place(World& w, Human& h, V3 at, double facing, Sword kind);
    // One tick, before World::step.
    void step(World& w, Human& h, int weapon, const Wish& wish);
    // After `step`, and before World::step: the sword arm has to be so, and not as he was told (solid.cpp).
    // (With the new movement it is told what came of the arm, and the sword goes with it only if he has it: `sword`.)
    void bends(World& w, Human& h, int weapon, const ArmPose& arm, Sword kind, bool sword = true);
    // ---- The new movement (mover.hpp), while World::params.mover is set. ----
    // The sword arm as it is asked for in this tick, by `step` and whatever was before it;
    ArmPose asked() const { return {{arm_[0][0], arm_[0][1], arm_[0][2], arm_[0][3]}, mover_.at(Mover::Turn).x, tip_, roll_}; }
    // where it goes for that if nothing is in its way (once a tick, and then `bends` with what came of it);
    ArmPose free(const Human& h, const ArmPose& asked, Sword kind, double dt, bool drawn = false, double quick = 1);
    // (what is asked now was made from where the arm is, not from what was asked last: Mover::from_here;)
    void from_here() { for (int k = 0; k < 4; ++k) mover_.from_here(ClavR + k); }
    // both, for a man whose sword nothing is held against in this tick: the arm goes as the mover has it, or, while his sword is
    // still coming into his hand or he is off the floor only just, as it is drawn.
    void moves(World& w, Human& h, int weapon, Sword kind, bool stands);
    // How fast that joint of the sword arm went in the last tick, rad/s.
    V3 went(int joint) const { return mover_.went(ClavR + joint); }
    // How far the sword arm is from what is asked of it, rad, at the joint that is farthest.
    double astray() const { double far = 0; for (int k = 0; k < 4; ++k) far = max2(far, len(mover_.off(ClavR + k))); return far; }
    // (Not while it is still coming up into his hand.)
    bool carries_sword() const { return seized_ >= 1 && melds_ >= 1 && !bridled_ && !blade_low_; }
    // At the halt only, turn the whole sword arm clear of the other man.
    // (By so many degrees at the most.)
    bool clear_blade(Human& h, Body& sword, const Human& other, const Body* their_sword, int most = 90);
    // Where the sword would be, in the world, with the arm so and the rest of him as he is: the hand on it, and how it lies.
    void holds(const Human& h, const ArmPose& arm, Sword kind, V3& hand, Q& blade) const;
    // The arm, from how it is now, that has the sword there.
    ArmPose reaches(const Human& h, const ArmPose& like, Sword kind, const V3& hand, const Q& blade) const;
    // His head is knocked round, rad/s, world.
    void snaps(const V3& turn) { snap_v_ += turn; }
    // A leg gives under him, m/s.
    void buckles(double much) { dip_v_ += much; }
    // A blow has met him, or his blade: his trunk gives that way. m/s, about.
    void jolt(const V3& push) { sway_v += push; footing.blow(push); }
    Footing footing;          // His weight over his feet,
    Fours fours;              // and on his hands and knees (footing.hpp).
    bool planted(int side) const { return !foot_[side].air; }
    // He closes his hand on a sword that lay loose: it comes to lie in it over a moment.
    void seize(const World& w, int weapon);
    // No longer carried: from here on he is a body like any other.
    void let_go(World& w, Human& h, int weapon);
    // The sword arm as it is now.
    // (With the new movement that is what the mover has, and `arm_` what is asked.)
    ArmPose now() const {
        if (moved_ && mover_.knows(ClavR)) return {{mover_.at(ClavR), mover_.at(UpperArmR), mover_.at(ForearmR), mover_.at(HandR)}, mover_.at(Mover::Turn).x, mover_.knows(Mover::Tip) ? mover_.at(Mover::Tip).x : tip_, mover_.knows(Mover::Roll) ? mover_.at(Mover::Roll).x : roll_};
        return {{arm_[0][0], arm_[0][1], arm_[0][2], arm_[0][3]}, turn_, tip_, roll_};
    }
    // And as he means it, without what it does to keep off himself (arms.cpp): from this he goes on to the next.
    ArmPose told() const { return {{arm_[0][0] - aside_[0], arm_[0][1] - aside_[1], arm_[0][2] - aside_[2], arm_[0][3] - aside_[3]}, turn_, tip_, roll_}; }

    // ---- On the floor, and up off it: rise.cpp. ----
    // A whole figure: where the hips are, and how each part lies to the one it hangs on (the hips, in the world).
    struct Figure { V3 at; Q q[seg_count]; };
    struct Low {
        double level = 2;         // 2 propped on his elbow .. 3 on hands and knees.
        V3 move;                  // Wanted velocity, world, m/s.
        double face = 0;
        bool armed = false, grabs = false;
        Sword kind = Sword::Sabre;
        V3 grab;                  // What his right hand goes to.
        Limbs limbs;
        double writhes = 0, at = 0;      // He cannot lie still: how much, 0..1, and how far he is in it, rad.
    };
    // He has lain where he fell: from here on he is moved as he is drawn again, beginning with how he lies.
    void lands(World& w, Human& h);
    void crawls(World& w, Human& h, int weapon, const Low& low);
    // From how he is now he goes over to how he is drawn, in so long, s.
    void sets_out(const World& w, const Human& h, int weapon, double takes, bool upright = false);
    // Off his hands: from the next `step` on he kneels, and stands up.
    void gets_off(World& w, Human& h, int weapon, Sword kind);
    // (Carried along with him as he falls.)
    void lies_at(const V3& at, const V3& goes) { vel = flat(goes); root = flat(at); }
    // (What of it the next tick goes on from, and no body shows.)
    void digest(Digest& mix) const { for (const V3& v : aside_) mix(v); mix(hand_off_); mix(hand_round_); mix(melds_); footing.digest(mix); fours.digest(mix); if (moved_) mover_.digest(mix); }

private:
    struct Foot {
        V3 at, from, to;
        double turned = 0, turned_from = 0, turned_to = 0, t = 0, takes = 0.2, pitch = 0;
        bool air = false;
    } foot_[2];
    V3 arm_[2][4], fingers_[4];
    V3 aside_[4], told_[4], hand_off_, hand_round_;             // How far the sword arm is off what it was told, so as not to go through himself.
    bool arms_known_ = false, fresh_ = true, both_hands_ = true;
    V3 sway_, sway_v;
    V3 snap_, snap_v_;        // His head, knocked out of its way, and coming back, rad.
    double dip_ = 0, dip_v_ = 0;      // How far he has gone down on a leg that gave, m.
    V3 went_;                 // His speed in the last tick, without what his own weight did to it.
    V3 pace_;                 // His speed, smoothed: what his trunk leans by.
    double crouch_ = 0, lean_ = 0, kneel_ = 0, reach_ = 0, reach_v_ = 0, press_ = 0, press_v_ = 0, turn_ = 0, sink_ = 0, hop_ = 0, stoop_ = 0, stoop_v_ = 0;
    V3 loose_x_;              // Where a sword just seized lay, and how far it has come from there, 0..1.
    Q loose_q_, lay_;
    bool lay_known_ = false;
    double seized_ = 1;
    double tip_ = 0, roll_ = 0;
    double bow_ = 0, bow_v_ = 0, side_ = 0, side_v_ = 0, low_ = 0, low_v_ = 0;
    double twist_ = 0, twist_v_ = 0, limp_ = 0, nod_ = 0, nod_v_ = 0;
    V3 kick_from_;
    double kick_toes_ = 0;    // The foot's pitch in it: + pointed, - drawn up.
    Figure was_;              // How he lay when he began to get up, or how he was on his hands (`at`: from where he stands),
    double melds_ = 1, meld_takes_ = 0.3;      // how far he is from that to how he is drawn, 0..1, and how long it takes, s;
    bool melds_world_ = false, bridled_ = false;
    bool blade_low_ = false;  // Just taken up, his sword would go into the floor as his arm has it: it is held over it.
    bool bridles(const Human& h, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, bool armed, Q& sword_q, V3& sword_x, double dt, const SwordDef* lifts = nullptr);
    Q blade_was_;             // how the sword lay in his hand;
    V3 blade_off_;
    V3 prop_arm_[2][4];       // how his arms hold him up, each as for the right side,
    bool props_known_ = false;
    double grabs_ = 0;        // and how far his hand is on its way to something, 0..1,
    V3 grab_at_;              // which is there.
    Figure figure(const World& w, const Human& h, int weapon);
    void melds(const BodyPlan& plan, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, bool armed, Q& sword_q, V3& sword_x, double dt);
    bool skips_ = false, kicks_ = false;
    int last_ = 1;            // The foot that stepped last.
    // The new movement: what holds where his arms, his chest's turn and the sword in his hand are and how fast they go, when it is
    // that which moves them (`moved_`); whether it moved the sword arm in the last tick (or something else drew it, and it has to
    // be taken over); and whether he had a sword to move.
    Mover mover_;
    bool moved_ = false, arm_led_ = false, armed_ = false;
    void takes_over(const Human& h, double dt, int s = 0);
    // (On hands and knees both his arms are asked of it, rise.cpp; and whether they were in the last tick.)
    void arms_asked(const Human& h, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, Q& sword_q, V3& sword_x, double dt);
    bool crawl_led_ = false;
};

}  // namespace misura
