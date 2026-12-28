#pragma once
// What comes out of a belly that is cut open: a loop of bowel, both its ends inside him, that
// slips out under its own weight, hangs, swings, and lies on the floor when he does.
//
// It is in the duel's own state, a chain of points in the same steps as everything else, so that it
// may one day be taken hold of. So far nothing in the rules asks for it: it pulls at nobody.
#include "human.hpp"

namespace misura {

struct Bowel {
    static constexpr int links = 26, third = 9;     // (It is held at this one as well.)
    static constexpr double radius = 0.015;     // m.
    static constexpr double most = 1.15;        // So much of it can come out, m,
    static constexpr double slips = 0.15, back = 0.55;      // so fast, and so fast it is put back by a hand, m/s.
    bool on = false;
    int seg = -1;
    V3 at, in, along;              // The opening, as Wound has it.
    double out = 0;                // How much has come out, m.
    bool closed = false;           // Bound: it goes back in, and stays.
    V3 x[links];
    void open(const Human& h, int seg, const V3& at, const V3& in, const V3& along);
    // One tick. A hand on the wound puts it back.
    void step(const World& w, const Human& h, bool hand);

private:
    V3 was_[links];
};

}  // namespace misura
