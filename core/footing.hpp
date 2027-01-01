// What bears a man, and how well: his two legs as he stands, his hands and knees when he is down on them.
//
// Nothing here knows of bodies and joints. It is a few sums on how much each limb can still do, 0 (nothing) .. 1 (whole):
//   Footing   his weight over his feet, a pendulum standing on its point; the feet push under it, as far as the legs behind them can.
//   Fours     a table on four springs, one of which may be lifted or hurt; it sags there, and is turned about by what pushes the floor.
#pragma once
#include "math.hpp"

namespace misura {

enum Limb { ArmR, ArmL, LegR, LegL, limb_count };
struct Limbs {
    double s[limb_count] = {1, 1, 1, 1};
    double legs() const { return min2(s[LegR], s[LegL]); }
    // How well he turns on his feet, to his left (+1) or right (-1): it is the leg on the other side that pushes him round.
    double turns(double way) const { const double out = way > 0 ? s[LegR] : s[LegL], in = way > 0 ? s[LegL] : s[LegR]; return 0.10 + 0.90 * (0.62 * out + 0.38 * in); }
};

class Footing {
public:
    static constexpr double whole = 0.14;      // So far from under him sound legs hold him, m.
    // One tick. `change`: how his speed changed in it, m/s; `right`: to his right; which foot is off the floor.
    void step(const V3& change, const V3& right, const bool (&air)[2], const Limbs& limbs, double dt);
    void blow(const V3& push) { v_ += flat(push) * 0.09; }
    V3 lean() const { return e_; }             // How far his weight is from where it belongs, m, world.
    // What is to be seen of it in his trunk, rad, and how far it takes his hips, m: with sound legs nothing.
    V3 tilts() const { return e_ * (3.9 * shows_); }
    V3 shifts() const { return e_ * (0.45 * shows_); }
    V3 staggers() const { return staggers_; }  // And how fast it carries him that way, m/s.
    double unsteady() const { return unsteady_; }      // 0 .. 1.
    // His leg gives under him, and his knee goes to the floor. (Once; then he has so long to find his feet, s.)
    bool gives(double rests = 4);
    int gave = 0;                              // How often so far.
    void stands() { e_ = v_ = staggers_ = {}; unsteady_ = 0; gives_ = false; }
    template <class D> void digest(D& mix) const { mix(e_); mix(v_); mix(staggers_); mix(rests_); }

private:
    V3 e_, v_, staggers_;
    double unsteady_ = 0, rests_ = 0, shows_ = 0;
    bool gives_ = false;
};

class Fours {
public:
    struct Prop {
        V3 at, from, to;
        double turned = 0, turned_from = 0, turned_to = 0, t = 0, takes = 0.15;
        bool air = false;
    };
    // How much of his weight comes on each, N, as it was in the last tick.
    double bears[limb_count] = {};
    double roll = 0, pitch = 0, drop = 0;      // How he hangs: down to his right, head down, rad; and lower by so much, m.
    void begin(const V3 (&home)[limb_count], double yaw);
    // One tick: he wants to go and to turn so. What he does is in `vel` and `spin`, and where his hands and knees are in `prop`.
    void step(const V3 (&home)[limb_count], const V3& middle, double yaw, V3& vel, const V3& wants, double turn, const Limbs& limbs, double quick, double dt);
    double spin = 0;                           // rad/s, + to his left.
    Prop prop[limb_count];
    bool on = false;
    template <class D> void digest(D& mix) const { mix(roll); mix(pitch); mix(drop); mix(spin); for (const Prop& p : prop) mix(p.at); }

private:
    double roll_v_ = 0, pitch_v_ = 0, drop_v_ = 0;
};

// How much all four do together for a pace; and for turning to his left (+1) or right (-1).
double paces(const Limbs& l);
double wheels(const Limbs& l, double way);

}  // namespace misura
