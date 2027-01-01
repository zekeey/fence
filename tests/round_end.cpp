// Scoring stops at first blood, but the fighters are still animated at 240 Hz.
// Inspect the poses and the solver's contacts, not just the number of hits.
#include "duel.hpp"
#include "fighter.hpp"
#include <memory>

static bool clear_of_opponent(const Duel& d) {
    for (int i = 0; i < 2; ++i) {
        const Combatant& m = d.man[i];
        if (!m.armed()) continue;
        const Body& s = d.w.bodies[m.weapon];
        for (int k = 0; k < seg_count; ++k)
            if (blade_near(s, s.x, s.q, d.man[1 - i].h.b(k), 0)) return false;
    }
    return true;
}

// His blade is in the other man still, or has just come out: that takes as long as it takes, but not long.
static bool drawing_out(const Duel& d, int t, int most) { return t < most && (t < 30 || d.man[0].caught.on || d.man[1].caught.on || d.man[0].caught.eases > 0 || d.man[1].caught.eases > 0); }

static bool touched(const Duel& d) {
    for (const auto& e : d.w.touches) {
        for (int i = 0; i < 2; ++i) {
            const Combatant& m = d.man[i];
            if (!m.armed() || (e.a != m.weapon && e.b != m.weapon)) continue;
            const bool first = e.a == m.weapon;
            const Body& other = d.w.bodies[first ? e.b : e.a];
            if (other.owner == 1 - i && !other.steel && d.w.bodies[m.weapon].shapes[first ? e.sa : e.sb].half_a > 0) return true;
        }
    }
    return false;
}

static bool in_hand(const Duel& d) {
    for (const auto& g : d.w.grips) {
        if (!g.on) continue;
        if (len(d.w.bodies[g.hand].point(g.at_hand) - d.w.bodies[g.weapon].point(g.nominal_at)) > 1e-5) return false;
    }
    return true;
}

static void place(Duel& d, double gap, double z) {
    d.minded[1] = false;
    for (int i = 0; i < 2; ++i) {
        auto& m = d.man[i];
        m.p.place(d.w, m.h, {0, 0, z - i * gap}, i ? pi : 0, m.sword);
    }
    d.order[1].guard = Guard::High;
    for (int k = 0; k < 100; ++k) d.step();
}

static Order thrust(const Combatant& target) {
    Order o;
    o.act = Act::Thrust;
    o.cut = Cut::Thrust;
    o.press = 1;
    o.marked = true;
    o.mark = target.h.b(Thorax).x;
    return o;
}

// Cuts, lunges and simultaneous attacks can leave a blade between the
// opponent's hands. Check every tick as both arms come back.
static void varied_strokes() {
    constexpr int n = 9 * 8 * 5;
    std::atomic<int> scored{}, doubles{}, errors{};
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 1, 5, Terms::FirstBlood);
        const int pose = i / 72, k = i / 9 % 8;
        place(*d, pose == 4 ? 1.4 : 0.78 + 0.205 * pose, 1.6);
        Order& attack = d->order[0];
        attack = thrust(d->man[1]);
        if (k < 6) { attack.act = Act::Cut; attack.cut = static_cast<Cut>(k); }
        if (k == 7) attack.act = Act::Lunge;
        Order& other = d->order[1];
        if (pose == 1) other.kneel = true;
        if (pose == 2) { other.lean = 1; other.guard = Guard::Left; }
        if (pose == 3) { other.crouch = true; other.guard = Guard::Right; }
        if (pose == 4) { d->man[1].tempo = 1; other = thrust(d->man[0]); }
        for (int t = 0; t < 300 && d->fights(); ++t) d->step();
        if (d->fights()) return;
        ++scored;
        if (d->drew < 0) ++doubles;
        int last = 0;
        for (int t = 0; t < 260; ++t) {
            if (drawing_out(*d, t, 190)) last = t;
            // (As it struck he is seen for a moment; then the blade is drawn out, in a tenth of a second.)
            if ((t && touched(*d)) || (!drawing_out(*d, t, 190) && t >= last + 30 && !clear_of_opponent(*d)) || !in_hand(*d)) {
                std::printf("      weapons %d/%d, stroke %d, pose %d, tick %d\n", i % 3, i / 3 % 3, k, pose, t);
                ++errors;
                break;
            }
            d->step();
        }
    });
    check::that(scored > n / 2 && doubles > 0 && errors == 0, "blades come clear against a kneel, lean, crouch or counterattack", "%.0f scores, %.0f errors", scored, errors);
}

int main() {
    varied_strokes();
    constexpr int n = carried_count * carried_count * 4;
    struct Result { bool scored = false, clear = true, grip = true, quiet = true, reset = false; int contacts = 0; };
    Result result[n];
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 1, 5, Terms::FirstBlood);
        place(*d, 0.85 + 0.22 * (i / 9), 1.6);
        d->order[0] = thrust(d->man[1]);
        for (int t = 0; t < 300 && d->fights(); ++t) d->step();
        auto& r = result[i];
        r.scored = d->halted == d->w.tick && d->won[0] == 1 && d->won[1] == 0;
        r.grip = in_hand(*d);
        d->events.clear();
        Order late = thrust(d->man[0]);
        late.skip = late.foul = 1;
        late.which = Foul::Shove;
        // The same frame can include ticks on both sides of the restart.
        int last = 0;
        for (int t = 0; t < int(Duel::rests * 240) + 8; ++t) {
            if (t > 50) d->order[1] = late;
            d->step();
            r.contacts += touched(*d);
            if (drawing_out(*d, t, 190)) last = t;
            else if (t >= last + 30) r.clear &= clear_of_opponent(*d);
            r.grip &= in_hand(*d);
            for (const auto& e : d->events)
                if (e.kind == Event::Hit || e.kind == Event::Skip || e.kind == Event::Foul) r.quiet = false;
            d->events.clear();
        }
        r.reset = d->bout == 2 && d->fights() && d->man[1].doing == Doing::Guarding && d->man[1].skips == 0;
    });
    int scored = 0, clear = 0, contacts = 0, grip = 0, quiet = 0;
    for (auto r : result) {
        scored += r.scored; clear += r.clear; contacts += r.contacts; grip += r.grip; quiet += r.quiet && r.reset;
    }
    check::that(scored == n, "the scoring thrust still counts, with all nine weapon pairs", "%.0f of %.0f", scored, n);
    check::that(clear == n && contacts == 0, "neither blade enters the opponent after the touch", "%.0f clear bouts, %.0f contact ticks", clear, contacts);
    check::that(grip == n, "both hilts stay in the hands throughout withdrawal and reset");
    check::that(quiet == n, "late attacks, skips and fouls cannot cross the restart", "%.0f of %.0f", quiet, n);

    for (int test = 0; test < 3; ++test) {
        auto d = std::make_unique<Duel>();
        d->start(Sword::Rapier, Sword::Epee, 1, 7, test == 2 ? Terms::Death : Terms::FirstBlood);
        place(*d, 1.05, Duel::yard - 0.40);
        if (test == 2) d->man[1].flesh.blood = 0.44;
        else {
            if (test == 0) d->won[0] = 3;
            if (test == 1) d->man[1].disarm(d->w, axis_x);
            d->order[0] = thrust(d->man[1]);
        }
        for (int t = 0; t < 300 && d->fights(); ++t) d->step();
        bool clear_at_wall = !d->fights();
        int last = 0;
        for (int t = 0; t < 900; ++t) {
            d->step();
            if (drawing_out(*d, t, 190)) last = t;
            // (A sword a hand's breadth in him takes a quarter of a second more to be drawn out of him.)
            clear_at_wall &= (t < last + 75 || clear_of_opponent(*d)) && d->man[0].p.root.z < Duel::yard;
            if (test == 1) {
                if (d->halted >= 0) clear_at_wall &= !d->man[1].armed();
                else clear_at_wall &= d->w.held(d->man[1].weapon) && in_hand(*d);
            }
        }
        if (test == 1) check::that(clear_at_wall && d->bout == 2 && d->man[1].armed(), "a dropped sword is left alone until the next bout");
        else check::that(clear_at_wall && d->over >= 0 && d->winner == 0, test == 0 ? "the deciding bout stays clear at the wall" : "the survivor keeps his blade clear of a falling opponent");
    }
    return check::done();
}
