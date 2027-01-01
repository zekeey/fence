#pragma once
// The three weapons of the game, and how each is fought with: its guard, its six
// attacks round the other man, its thrust, its lunge and its parries. Each comes out
// of a fencing book, which is named beside it.
//
// An attack is told as a few places the sword goes through, `Key`, and drawn from them
// (motion.cpp). The six are named by the side of the other man they come in from, as
// the attacker sees it, which is also the side they are parried on: see Cut.
#include "weapon.hpp"

namespace misura {

constexpr int carried_count = 3;
constexpr Sword carried[carried_count] = {Sword::Sabre, Sword::Epee, Sword::Rapier};

// One place on the way of a stroke.
struct Key {
    double u;                  // When, as a share of the stroke: 0 let go .. 1 finished.
    SwordPose sword;           // The hand's place from the middle of the chest (to his right, up, back: ahead is -z)
                               // whichever way the chest is turned, the way the blade points, the way its edge faces,
                               // and the chest turned with it (+ to his left, which brings the sword arm forward).
    double reach = 0;          // How far he is out after it, 0 on guard .. 1 a full lunge: the front foot goes with it.
    double bow = 0, roll = 0;  // His trunk, over what the guard has: forward (+), and to his right (+), rad.
    double sink = 0;           // How much lower his hips are, m.
};
constexpr int most_keys = 7;

struct Technique {
    const char* name;          // As the book has it,
    const char* plain;         // in plain English,
    const char* book;          // and where it is.
    bool point;                // It strikes with the point; otherwise with the edge.
    int keys;
    // key[0] is where the sword is held ready, drawn back, till he lets go. The last is where it ends.
    Key key[most_keys];
    // On its way up from the guard to key[0] it may go through a place, so as to go round and not straight.
    bool winds;
    SwordPose wind;
    int meets;                 // The key at which it meets him (standing where `far` says).
    double raise, strike, recover;     // How long it takes to get ready, from letting go to the end, and to come back, s.
    double far;                // How far from him, root to root, it is meant for, m.
    double carries;            // How far it takes him forward on his feet, m.
    double force;              // Of a cut, J; of the point, how deep, m.
    bool stamps;               // The front foot comes down hard as it lands.
};

// A cut can come in from any way round him, told as an angle as the attacker sees it: 0 from above, a quarter turn from his
// right, half a turn from below. The six that are drawn lie among them; between two of them it is made out of both.
constexpr int ways_round = 24;
double way_of(Cut c);                 // (A thrust has none: 0.)
Cut cut_of(double way);               // The nearest of the six.
double turn_whole(double way);        // Brought between 0 and a whole turn.
double ways_apart(double a, double b);    // How far one is from the other, 0 to half a turn, rad.
void among(double way, Cut& a, Cut& b, double& t);   // Between which two of the six it lies, and how far on from the one to the other.

struct Style {
    // His stance: right and back of where he stands, and the feet's turn, + to the left; [0] is the right foot, ahead.
    V3 foot[2];
    double turned[2];
    double knees;              // How much lower than upright he stands, m.
    double bow, turn;          // His trunk: forward, and turned to the left (his right side to the other man), rad.
    // The hand that has no sword: shoulder girdle, upper arm, forearm, hand, and the fingers, as joint angles.
    V3 idle[8];
    // On guard the point goes where he is told; the hand goes a part of the way with it.
    V3 hand;                   // The hand with the point in the middle: right, up, back of the middle of the chest.
    double along_x, along_y;   // How far it goes with the point, m for each m,
    double low, high, left, right;     // and no farther than this.
    V3 edge;                   // The way the edge faces.
    double quick;              // How fast the point follows; 1 is plain.
    // The thrust and the lunge: the way the edge faces, and the hand's place drawn back, over the plain one.
    V3 thrust_edge, drawn_back;
    // Going out in a lunge the hand without a sword opens to this, if it `opens` at all: shoulder girdle, upper arm, forearm, hand.
    bool opens = false;
    V3 open[4] = {{0, 0, 0}, {-0.85, 0, 0.55}, {0.15, 0, 0}, {0, 0, 0}};
};

struct School {
    const char* name;
    Style style;
    Technique line[cut_count - 1];     // By Cut: from above, from the right and the left downward, level from either side, from below.
    const char *thrust_name, *thrust_plain, *thrust_book;
    const char *lunge_name, *lunge_plain, *lunge_book;
    double thrust_depth, lunge_depth;  // How deep they go, m.
    SwordPose parry[cut_count];        // Where the blade stands to stop each of his (by Cut: see drawn_parry),
    const char* parry_name[cut_count]; // and what that is called.
    const char* guard_name;
    const char* guard_book;
    double slow;                       // How long he takes over anything; 1 is plain.
};
const School& school(Sword s);
// What an attack from that way is like: its times, its distance, its force (the nearest of ways_round).
const Technique& stroke_from(Sword s, double way);
const School& sabre_school();
const School& epee_school();
const School& rapier_school();

}  // namespace misura
