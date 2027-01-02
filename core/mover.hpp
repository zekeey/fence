#pragma once
// The new movement (docs/movement/PLAN.md): everybody asks, one answers.
//
// Whatever poses a man (the stroke as it is drawn, the parry that seeks the blade, the arm that keeps off his own body) only asks where
// a joint is to be. Here is the one place that knows where it is and how fast it goes, and from that and what is asked says where it
// goes in this tick:
//
//   - Where what is asked does not leap, it is followed exactly, angle and speed. This is no spring that runs after the pose.
//   - Where it leaps (another system takes over, a stroke is stopped, a hand is sent elsewhere), the joint goes on as it went, but
//     for as much as an arm can change its speed in a tick; how far that is from what is asked, and how fast the two part, is kept
//     and dies away in about a tenth of a second. So it is continuous in place and in speed, whoever asks. No list of such moments
//     is needed: a leap is seen by holding what is asked against where the asking was going.
//   - What steel or his own body does to a joint (solid.cpp, Performer::bends) is told here, and stays in its speed.
//
// So far it has the joints of both arms, the turn of the chest and the sword in the hand: Performer (motion.hpp) asks and is
// answered joint by joint, for the chest has to be known before the legs are drawn and the sword arm only after the blades have met.
// Only while World::params.mover is set.
#include "anatomy.hpp"

namespace misura {

class Mover {
public:
    // What it moves: the joints of the plan by their parts (anatomy.hpp), each as joint_rotation() has it; and three that are no
    // joints of his, told in `x` alone: the turn of the chest, and the sword let forward and rolled in the fist (ArmPose).
    enum { Turn = seg_count, Tip, Roll, count };
    // An offset is gone in so long: 1/s, as the stiffness of what brings it back without going beyond. (4.7 / dies s to a twentieth.)
    static constexpr double dies = 45;

    bool knows(int i) const { return one_[i].known; }
    // Placed there, not moved.
    void begins(int i, const V3& at);
    // One tick with nothing in its way: what is asked now, and where it goes for that. No farther beyond its ends (`lo`, `hi`) than
    // what is asked is itself. `part`: of how much faster or slower what is asked goes than it did, so much is followed and the rest
    // kept (1: as much as this joint may by itself, `leap`). For joints that move one thing together, a sword's point, say, it is
    // whoever has them that knows how much that is: he looks with `going` and `more`, and gives them all the same part. `rate`: what
    // it is off dies away as fast as that, 1/s; no faster than `dies`.
    V3 follows(int i, const V3& asked, double dt, const V3* lo = nullptr, const V3* hi = nullptr, double part = 1, double rate = dies);
    // Where what is asked would be by now had it gone on as it went; and how much faster it goes than that, rad/s.
    V3 going(int i, double dt) const { return one_[i].asked + one_[i].asked_goes * dt; }
    V3 more(int i, const V3& asked, double dt) const;
    // So much a joint's speed may change in a tick as it is asked, rad/s; and more than `no_speed` is not speed at all but another
    // place asked for, of which nothing is followed.
    static double leap(int i) { return i == Turn ? 7 : i == Tip || i == Roll ? 4 : 6; }
    static constexpr double no_speed = 60;
    // What asks next has gone by where he is, and not by what was asked of him last (a sword drawn back along itself from where it
    // lies): he is nowhere else than that, and only goes on as fast as he went. Before `follows`.
    void from_here(int i) { one_[i].asked = one_[i].at; one_[i].off = {}; }
    // Something was in its way, and after `follows` it has come to be there instead.
    void met(int i, const V3& is, double dt);
    // It is put elsewhere, and what is asked of it with it (an arm turned clear of the other man when all is over).
    void shifts(int i, const V3& by);
    // Taken over from a body that went by itself, or that another hand drew: it begins there, with the speed it finds.
    void takes(int i, const V3& at, const V3& goes);
    void forgets() { *this = Mover{}; }

    const V3& at(int i) const { return one_[i].at; }
    const V3& asked(int i) const { return one_[i].asked; }
    const V3& goes(int i) const { return one_[i].goes; }
    const V3& went(int i) const { return one_[i].went; }      // In the tick before this one.
    V3 off(int i) const { return one_[i].at - one_[i].asked; }
    const V3& off_goes(int i) const { return one_[i].off_goes; }
    void digest(Digest& mix) const;

private:
    struct One {
        V3 at, goes;               // The truth: its angle, and how fast it turns, rad/s.
        V3 was, went;              // The same a tick ago.
        V3 asked, asked_goes;      // What was asked last, and how fast that went.
        V3 off, off_goes;          // How far it is from what is asked, and how fast the two part or close.
        bool known = false;
    } one_[count];
};

}  // namespace misura
