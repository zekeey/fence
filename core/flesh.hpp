#pragma once
// What steel does to a body: the first, plain version of it.
//
// A blow is judged by what the physics says of it: how fast the blade came in,
// how squarely its edge or its point led, how much of its mass was behind it,
// and what lay under the place it struck. That gives a depth. What the cut or
// the channel crosses on the way down (muscle, bone, vessels, organs) gives
// the bleeding and what strength is left. Nothing is decided by the name of
// the part that was hit.
//
// A thrust goes in (Lodged, in physics.hpp) and its wound is where the blade
// has been. Not here yet: a cut is stopped at the skin and only reckoned; no
// part comes off.
#include <vector>

#include "human.hpp"
#include "weapon.hpp"

namespace misura {

// What a wound can reach, in the reference pose.
enum class Part { Brain, Spine, Heart, Aorta, Carotid, Subclavian, Brachial, Radial, Femoral, Tibial, Windpipe, Lung, Liver, Stomach, Bowel, Count };
const char* part_name(Part p);
// The cords a limb is moved by, where a blade may find them: over and behind the knee, above the heel, on the instep; at the elbow, the wrist.
enum class Cord { Kneecap, Hamstring, Heel, Instep, Elbow, Wrist, Count };
const char* cord_name(Cord c);

struct Wound {
    enum Kind { Scratch, Cut, Pierced, Blunt } kind = Scratch;
    int seg = -1;
    V3 at, in, along;          // Where on the segment, the way it went in, and the way the cut lies; segment's frame.
    double depth = 0;          // m.
    double shed = 0;           // What it cost him at once, as a share of all his blood: of what he had to lose, or not.
    double length = 0;         // Of the cut, m.
    double bleeds = 0;         // Share of all his blood a second, when fresh, from the flesh,
    double pours = 0;          // and from vessels and organs, which do not close.
    unsigned parts = 0;        // Which Parts it reached, a bit each.
    unsigned cords = 0;        // And which Cords it cut.
    bool bone = false;
    bool opens = false;        // It lays the trunk open: one sees in (Duel::meet), till it is bound.
    double leaks = 1;          // So much of its blood comes: less with a hand on it.
    long beyond = 0;           // Till then he does not try again to get his hand to it.
    double speed = 0;          // Of the blade as it struck, m/s.
    long tick = 0, grew = 0;   // When it was made, and last made worse.
    int by = -1;               // The weapon.
};

// One man's hurts, and what they leave of him.
struct Flesh {
    double blood = 1;          // The share he has left.
    double breath = 1;         // What his lungs still give, 0..1.
    double left[seg_count];    // What strength the wounds will leave each limb.
    std::vector<Wound> wounds;
    double still = 0;              // How long he has been senseless, s.
    bool out = false, dead = false;
    bool slain = false;            // Struck once too often in a vital place.
    unsigned cause = 0;        // The Parts that killed him, 0 for loss of blood.

    Flesh() { for (double& x : left) x = 1; }
    double loses(long tick) const;   // Share of his blood a second, now,
    double spurts(long tick) const;  // and so much of it from arteries and from the heart.
    // Cuts bleed, and stop: from them alone nobody dies, and nobody is down to less than this. An artery does not stop.
    static constexpr double keeps = 0.74, faints = 0.45;
    // After World::step: what every weapon did to him this tick. Returns how
    // many times a wound was added or deepened (Wound::grew says which).
    int struck(World& w, Human& h);
    // One blow by the rules of the duel: a cut with so much energy behind it (J), or
    // a thrust so deep (m), to the part `seg`, at that place, that way (world).
    // `worth` is how well it was struck: it multiplies what it costs him at once.
    // Only a `deadly` one, with all a man has behind it, can kill outright.
    // `spared`, it passes by the heart, the great artery and that of the neck.
    // He loses some blood at once, and more by what it opens. The wound it made.
    const Wound& blow(World& w, Human& h, int seg, const V3& at, const V3& in, const V3& along, bool thrust, double force, bool deadly, double speed, int by, double worth = 1, bool spared = false);
    // The course of it: blood, breath, strength, and in the end his life.
    void live(Human& h, long tick, double dt);

private:
    struct Met { int weapon, seg; long tick; double energy; int wound; double blow = 0, drawn = 0; bool cuts = false; };
    std::vector<Met> met_;     // Blows still in contact: one blow is one wound.
    struct Thrust { int weapon, seg; long since; int wound; double depth; };
    std::vector<Thrust> thrusts_;
    void reach(Wound& now, const Human& h, double radius, bool spared = false);
    void add(const Wound& now, int& place, long tick);
};

// How deep an edge goes into a round part of that radius with so much energy
// behind it, m; `bone` is the radius of the bone in its middle.
double edge_depth(double energy, double radius, double bone, bool* reached_bone = nullptr);

}  // namespace misura
