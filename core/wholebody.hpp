#pragma once
// Whole-body muscle coordination: from how every segment should move and
// where the body bears on the floor, the torque each joint has to give.
//
// This is inverse dynamics of a floating body. The pelvis has no motor of
// its own, so not every motion can be had: with the centre of pressure
// given, the floor's push has no moment about it but a twist, and that
// fixes the horizontal acceleration of the body. The solve finds it, taking
// into account everything else that moves (a swinging leg, the arms, the
// trunk coming upright), and then reads each joint's torque from the forces
// its outer side needs. What a person learns as anticipation: the stance
// leg braces for the leg being swung.
//
// The result is only a request to the muscles (feed-forward torques, capped
// by strength, with a light position servo under them). Physics decides.
#include "human.hpp"

namespace misura {

enum class Track {
    Relative,  // Toward a rotation relative to the parent segment.
    World,     // Toward an orientation in the world.
    Stance,    // Bears weight: moves only as the floor and the pelvis let it.
};

struct SegTrack {
    Track kind = Track::Relative;
    Q q;                 // Wanted rotation (relative or world, by kind).
    V3 w;                // Its speed: in the parent's frame, or world.
    double wn = 14;      // How briskly it is sought, rad/s.
    double wn_yaw = 0;   // The same about the vertical, if different (0: the same).
    double servo = 0.12; // Stiffness of the position servo beneath, as a fraction (see drive_rel).
    bool torque = true;  // Give it a computed torque; off for the digits, which the servo holds.
};

struct Support {
    int seg;             // The segment on the floor.
    V3 p;                // Its centre of pressure.
    double share;        // Fraction of the push it carries; they add to 1.
};

struct WholeBody {
    SegTrack t[seg_count];
    double twist_arm = 0.008; // Turning moment the feet may be asked to hold, per newton of load, m.
    double floor_grip = 0.72; // How far from the upright the push may slope, as a part of it: less than the soles hold.
    double lift = 0;     // Wanted vertical acceleration of the pelvis.
    // Results.
    V3 floor_push;       // The whole push asked of the floor.
    V3 alpha_out[seg_count], acc_out[seg_count];  // The accelerations planned, per segment.
    V3 accel;            // Horizontal acceleration of the pelvis that goes with it.

    void solve(Human& h, const Support* s, int n);
};

// Set a joint's position servo; see the definition.
void drive_rel(Human& h, int seg, const Q& rel, double stiff, double tc = 0.03, double dt = 0);
void drive_angles(Human& h, int seg, const V3& a, double stiff, double tc = 0.03, double dt = 0);

}  // namespace misura
