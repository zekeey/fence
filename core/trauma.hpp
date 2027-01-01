// What all his hurts together have made of him.
//
// This knows nothing of swords, duels, bodies or wounds. Whatever does a man harm, an edge, a point, a hilt, and later a fist or a hold,
// tells it how much (Trauma::takes), and whatever he does asks it how well he still does it (Trauma::toll). Nothing else goes between.
// So a new way of fighting needs no change here, and a change here none in the ways of fighting. Where the harm of a blow comes from is
// the business of who deals it: for swords see harm_of in duel.cpp, for shoves, kicks and the hilt foul.cpp.
//
//   Whole      nothing is the matter with him
//   Hurt       he stands nearly as he did
//   Bent       he is bent over it, his guard sinks, his feet are not quite his own
//   Reeling    nearly doubled up; he staggers, and his knee may go
//   Kneeling   he can hardly be kept off his knee
//   Down       his legs have gone. He struggles on the floor, on hands and knees, on his elbow, and then no more
#pragma once
#include "math.hpp"

namespace misura {

enum class Stage { Whole, Hurt, Bent, Reeling, Kneeling, Down };
constexpr int stage_count = 6;
const char* stage_name(Stage s);

// What has done it. (Nothing depends on it yet but how long he is the worse for it: see Trauma::live.)
enum class Means { Edge, Point, Blunt, Hold };
struct Harm {
    double much = 0;           // 1 would bring a whole man down by itself.
    Means by = Means::Edge;
};

// What he has left, and how he carries himself. All of it goes evenly from one stage to the next.
struct Toll {
    double pace = 1;           // How fast he goes,
    double force = 1;          // how much is behind what he does,
    double bears = 1;          // how well his arms and legs hold him,
    double slow = 0;           // by how much longer he takes to begin anything, a share of it,
    double late = 0;           // and by how much later he is with a parry, s.
    double bow = 0, crouch = 0, nod = 0;       // Bent forward, rad; into his knees, 0..1; his head hanging, rad;
    double droop = 0;          // his guard sunk, 0..1;
    double sways = 0;          // and how he sways where he stands, rad.
};

class Trauma {
public:
    static constexpr double from[stage_count] = {0, 1e-9, 0.28, 0.54, 0.79, 1.0};      // The harm each stage begins at.
    static constexpr double crawls = 3.6, lies = 4.2;      // Down, he is on his hands and knees for so long at the most, s, and then on his side and his elbow.

    // A whole man shrugs off the first of it. The worse he is already, the more the next does to him: so much of it tells at either end.
    static constexpr double fresh = 0.58, worn = 1.42;
    void takes(const Harm& h);
    // Time goes by. `bled`: how much of his blood he has lost, 0..1: for that wears him down as a blow does.
    void live(double bled, double dt);

    double harm() const { return all_; }
    Stage stage() const;
    const Toll& toll() const { return toll_; }
    bool down() const { return down_ >= 0; }
    double down_for() const { return down_; }              // s, or less than 0.
    bool spent() const { return down_ > crawls + lies; }   // There is nothing left in him.
    bool may_crawl() const { return down_ < crawls; }
    // Seen to between two bouts.
    void eased(double leaves);
    // (To be learned on, or to first blood only, he is never brought so low.)
    double most = 9;
    template <class D> void digest(D& mix) const { mix(wounds_); mix(bruises_); mix(all_); mix(down_); mix(shown_); }

private:
    double wounds_ = 0, bruises_ = 0, all_ = 0;
    double shown_ = 0;         // It tells on him in a moment, not at once.
    double down_ = -1;
    Toll toll_;
};

}  // namespace misura
