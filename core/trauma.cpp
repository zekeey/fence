// See trauma.hpp.
#include "trauma.hpp"

namespace misura {
namespace {
// At the beginning of each stage from Hurt on: see Toll.
constexpr double at[] = {0, 0.28, 0.54, 0.79, 1.0};
// (How he stands is the worse from the first. What he can do with a sword is not: pain and fear drive him, and till he reels there is as
// much behind a stroke as ever, and it comes as soon. So a fight is not decided by who is hit first.)
constexpr Toll tolls[] = {
    // pace  force bears slow   late   bow   crouch nod   droop sways
    {1.00, 1.00, 1.00, 0.00, 0.000, 0.00, 0.00, 0.00, 0.00, 0.000},
    {0.97, 1.05, 0.97, -0.04, 0.000, 0.12, 0.08, 0.05, 0.08, 0.015},
    {0.88, 1.10, 0.84, -0.04, 0.004, 0.36, 0.28, 0.16, 0.28, 0.045},
    {0.66, 1.00, 0.56, 0.06, 0.020, 0.60, 0.48, 0.30, 0.52, 0.090},
    {0.48, 0.85, 0.36, 0.14, 0.040, 0.78, 0.62, 0.42, 0.72, 0.120},
};
constexpr double heals = 0.020;        // A bruise is got over, so much of a man in a second; a wound is not.
constexpr double bled_free = 0.20, bled_tells = 2.6;      // So much blood he can lose and hardly know it; after that it tells so much.
constexpr double tells_in = 0.9;       // All of a man's worth of harm is to be seen on him in so long, s.

Toll between(const Toll& a, const Toll& b, double t) {
    return {lerp(a.pace, b.pace, t), lerp(a.force, b.force, t), lerp(a.bears, b.bears, t), lerp(a.slow, b.slow, t), lerp(a.late, b.late, t),
            lerp(a.bow, b.bow, t), lerp(a.crouch, b.crouch, t), lerp(a.nod, b.nod, t), lerp(a.droop, b.droop, t), lerp(a.sways, b.sways, t)};
}
}  // namespace

const char* stage_name(Stage s) {
    static const char* n[] = {"whole", "hurt", "bent", "reeling", "kneeling", "down"};
    return n[static_cast<int>(s)];
}

void Trauma::takes(const Harm& h) {
    const double much = max2(0, h.much) * lerp(fresh, worn, min2(1, all_));
    (h.by == Means::Blunt || h.by == Means::Hold ? bruises_ : wounds_) += much;
    all_ += much;
    // (Nobody is brought down by bruises alone who was sound before: they bring him to his knees.)
    bruises_ = min2(bruises_, 0.85);
}

void Trauma::live(double bled, double dt) {
    bruises_ = max2(0, bruises_ - heals * dt);
    all_ = min2(most, wounds_ + bruises_ + max2(0, bled - bled_free) * bled_tells);
    if (down_ >= 0) down_ += dt;
    else if (all_ >= 1) down_ = 0;
    shown_ = move_to(shown_, min2(1, all_), dt / tells_in);
    int k = 0;
    while (k < 3 && shown_ > at[k + 1]) ++k;
    toll_ = between(tolls[k], tolls[k + 1], clamp((shown_ - at[k]) / (at[k + 1] - at[k]), 0, 1));
}

Stage Trauma::stage() const {
    if (down()) return Stage::Down;
    int s = 0;
    while (s < 4 && all_ >= from[s + 1]) ++s;
    return static_cast<Stage>(s);
}

void Trauma::eased(double leaves) {
    wounds_ *= leaves;
    bruises_ = 0;
}

}  // namespace misura
