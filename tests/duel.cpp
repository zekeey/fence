// A duel as the game runs it: orders become strokes, strokes become wounds,
// and wounds end it.
#include "duel.hpp"
#include "fighter.hpp"

// The second man set so far from the first, and told nothing.
static std::unique_ptr<Duel> against_a_still_man(Sword s, double apart) {
    auto d = std::make_unique<Duel>();
    d->start(s, Sword::Long, 1, 5);
    d->minded[1] = false;
    for (int i = 0; i < static_cast<int>(d->w.bodies.size()); ++i)
        if (d->w.bodies[i].owner == 1 || i == d->man[1].m.weapon) d->w.bodies[i].x.z += 2.6 - apart;
    d->man[1].c.reset(d->man[1].h);
    return d;
}

static void orders() {
    constexpr int kinds = 8;
    std::vector<int> hit(sword_count * kinds);
    side_by_side(sword_count * kinds, [&](int i) {
        const int k = i % kinds;
        const Sword s = static_cast<Sword>(i / kinds);
        auto d = against_a_still_man(s, k == 7 ? 1.75 : 1.3);
        Order o;
        for (int t = 0; t < 900; ++t) {
            if (t == 200) { o.act = k == 7 ? Act::Lunge : k == 6 ? Act::Thrust : Act::Cut; o.cut = static_cast<Cut>(min2(k, 5)); o.press = 1; }
            d->order[0] = o;
            d->step();
        }
        for (const auto& w : d->man[1].flesh.wounds) hit[i] = hit[i] || w.kind == Wound::Cut || w.kind == Wound::Pierced;
    });
    int all = 0;
    for (int x : hit) all += x;
    check::that(all * 4 >= sword_count * kinds * 3, "a stroke made as he is told at a man standing open mostly wounds him", "%.0f of %.0f, with every sword", all, sword_count * kinds);
    // What cannot be done is refused, with the reason.
    auto d = against_a_still_man(Sword::Long, 2.6);
    Order o;
    o.act = Act::Cut;
    for (int t = 0; t < 400; ++t) {
        if (t == 100) o.press = 1;
        if (t == 330) o.press = 2;
        d->order[0] = o;
        d->step();
    }
    const bool busy = d->man[0].refused == Refused::Busy;
    for (auto& g : d->w.grips) if (g.weapon == d->man[0].m.weapon) { g.on = false; g.free_for = 0; }
    o.press = 3;
    d->order[0] = o;
    d->step();
    check::that(busy && d->man[0].refused == Refused::NoSword, "what he cannot do is refused, and he is told why");
}

// Found by the first review of the playable version.
static void on_the_move() {
    // Told to lunge as he walks, he stops and lunges, or thrusts and says why: never nothing.
    std::vector<int> out(sword_count * 3), told(sword_count * 3);
    side_by_side(sword_count * 3, [&](int i) {
        auto d = against_a_still_man(static_cast<Sword>(i / 3), 5);
        Order o;
        (i % 3 == 0 ? o.fwd : i % 3 == 1 ? o.fwd : o.side) = i % 3 == 1 ? -1 : 1;
        for (int t = 0; t < 900; ++t) {
            if (t == 240) { o.act = Act::Lunge; o.press = 1; }
            d->order[0] = o;
            d->step();
            out[i] = out[i] || d->man[0].out_there;
        }
        told[i] = d->man[0].refused == Refused::NoStep;
    });
    int went = 0, silent = 0;
    for (int i = 0; i < sword_count * 3; ++i) { went += out[i]; silent += !out[i] && !told[i]; }
    check::that(went * 3 >= sword_count * 3 * 2 && silent == 0, "told to lunge as he walks he stops and lunges", "%.0f of %.0f; the rest thrust from where they stand, and say so", went, sword_count * 3);
    // Walking back and back he comes to the edge of the court, and stays in it on his feet.
    auto d = against_a_still_man(Sword::Long, 2.6);
    Order o;
    o.fwd = -1;
    double far = 0;
    for (int t = 0; t < 240 * 20; ++t) { d->order[0] = o; d->step(); far = max2(far, d->man[0].c.com.z); }
    check::that(far > 4.5 && far < Duel::yard && d->man[0].on_feet(), "he cannot walk out of the court, and does not fall at its edge", "%.2f m from the middle", far);
}

static void held_orders() {
    // A parry pressed in the middle of a cut, and kept pressed, comes as soon as the cut is over.
    auto d = against_a_still_man(Sword::Long, 2.6);
    Order o;
    bool parried = false, refused = false;
    for (int t = 0; t < 900; ++t) {
        if (t == 100) { o.act = Act::Cut; o.press = 1; }
        if (o.press == 1 && d->man[0].doing == Doing::Striking) { o.act = Act::Parry; o.hold = true; o.press = 2; }
        d->order[0] = o;
        d->step();
        refused = refused || d->man[0].refused == Refused::Busy;
        parried = parried || d->man[0].doing == Doing::Parrying;
    }
    // A cut held raised is put down when he is told to leave it, not struck.
    auto e = against_a_still_man(Sword::Long, 2.6);
    Order p;
    bool raised = false, struck = false;
    for (int t = 0; t < 900; ++t) {
        if (t == 100) { p.act = Act::Cut; p.hold = true; p.press = 1; }
        if (t == 600) { p.act = Act::None; p.hold = false; }
        e->order[0] = p;
        e->step();
        raised = raised || e->man[0].doing == Doing::Raised;
        struck = struck || e->man[0].doing == Doing::Striking;
    }
    check::that(refused && parried && raised && !struck, "what is kept pressed is done as soon as he can, and a cut left alone is put down");
    // With no hand fit to hold it he says so, and can still walk.
    auto f = against_a_still_man(Sword::Long, 2.6);
    for (auto& g : f->w.grips) if (g.weapon == f->man[0].m.weapon) { g.on = false; g.free_for = 0; }
    f->man[0].flesh.left[HandR] = f->man[0].flesh.left[HandL] = 0.05;
    f->man[0].h.limb_strength[HandR] = f->man[0].h.limb_strength[HandL] = 0.05;
    Order q;
    q.act = Act::TakeUp;
    q.hold = true;
    const V3 from = f->man[0].c.com;
    for (int t = 0; t < 960; ++t) {
        if (t == 480) q.fwd = -1;
        f->order[0] = q;
        f->step();
    }
    check::that(f->man[0].refused == Refused::NoHand && len(flat(f->man[0].c.com - from)) > 0.5, "with no hand fit to hold his sword he is told, and can walk away");
    // The one who is left may die too: then nobody has won.
    auto g = against_a_still_man(Sword::Long, 2.6);
    for (int t = 0; t < 10; ++t) g->step();
    g->man[1].flesh.blood = 0.4;
    g->step();
    const int first = g->winner;
    for (int t = 0; t < 100; ++t) g->step();
    g->man[0].flesh.blood = 0.4;
    g->step();
    check::that(first == 0 && g->winner == -1, "if the winner dies of his wounds after all, nobody has won");
}

// The player's wish: a sword is only ever struck from the hand.
static void keeping_it() {
    // Thrown down any way, he has it still, and gets up with it.
    constexpr int n = 16;
    std::vector<int> kept(n), up_again(n), went(n);
    side_by_side(n, [&](int i) {
        auto d = against_a_still_man(static_cast<Sword>(i % 4), 4.5);
        const double a = i / 4 * half_pi + 0.3;
        kept[i] = 1;
        for (int t = 0; t < 240 * 40; ++t) {
            if (t >= 240 && t < 264) d->w.bodies[d->man[0].h.first_body + Thorax].force = V3{1300 * dsin(a), 0, 1300 * dcos(a)};
            if (t == 264) d->w.bodies[d->man[0].h.first_body + Thorax].force = {};
            d->step();
            kept[i] = kept[i] && d->man[0].armed();
            went[i] = went[i] || d->man[0].c.mode == Mode::Down;
            if (went[i] && d->man[0].on_feet() && d->man[0].doing == Doing::Guarding) up_again[i] = 1;
        }
    });
    int k = 0, u = 0, down = 0;
    for (int i = 0; i < n; ++i) { k += kept[i]; u += up_again[i]; down += went[i]; }
    check::that(k == n && down * 4 >= n * 3, "thrown down, he keeps his sword in his hand", "%.0f times, %.0f of them right down", k, down);
    // A cut met in time by the right parry often costs the cutter his sword, and never the other.
    constexpr int cuts = 48;
    std::vector<int> met(cuts), cutter(cuts), parrier(cuts);
    side_by_side(cuts, [&](int i) {
        auto e = std::make_unique<Duel>();
        const Sword s = static_cast<Sword>(i / 12);
        e->start(s, s, 1, 5 + i);
        e->minded[1] = false;
        for (int t = 0; t < 1500; ++t) {
            const Combatant &A = e->man[1], &B = e->man[0];
            Order &a = e->order[1], &b = e->order[0];
            a.fwd = len(flat(A.c.com - B.c.com)) > 1.35 ? 0.6 : 0;
            if (t == 700) { a.act = Act::Cut; a.cut = static_cast<Cut>(i % 6); a.press = 1; }
            if (b.press == 0 && (A.doing == Doing::Striking || (A.doing == Doing::Raising && A.takes - A.t < (i / 6 % 2 ? 0.05 : 0.12)))) {
                b.act = Act::Parry;
                b.cut = a.cut;
                b.hold = true;
                b.press = 1;
            }
            e->step();
            for (const auto& x : e->w.touches) met[i] = met[i] || (b.press && x.impulse > 0.3 && e->w.bodies[x.a].steel && e->w.bodies[x.b].steel);
            for (const auto& x : e->events)
                if (x.kind == Event::Dropped && !e->man[x.who].h.limp) (x.who ? cutter : parrier)[i] = 1;
            e->events.clear();
        }
    });
    int m = 0, c = 0, p = 0;
    for (int i = 0; i < cuts; ++i) { m += met[i]; c += cutter[i]; p += parrier[i]; }
    check::that(c * 6 >= m && p == 0, "a cut that runs into a parry often costs the cutter his sword", "%.0f of the %.0f that met one", c, m);
    check::that(u * 8 >= down * 7, "and gets up with it, ready again", "%.0f of %.0f", u, down);
}

static void what_wounds() {
    // How deep one longsword blow goes that comes in at such a speed, edge or flat foremost.
    auto blow = [](double speed, double turned, bool point) {
        World w;
        Human h = Human::spawn(w, make_body_plan(), {}, pi, 0);
        h.pose(standing_guard(), {}, pi);
        w.params.gravity = {};
        const int s = w.add_body(make_sword(Sword::Long));
        const SwordDef& d = sword_def(Sword::Long);
        Body& W = w.bodies[s];
        // Level, across the front of his belly; or straight at it.
        if (point) {
            W.q = from_axes({1, 0, 0}, {0, 0, -1}, {0, 1, 0});
            W.x = {0.02, 1.13, 0.14 + d.blade - d.com.y};
        } else {
            W.q = axis_angle({0, 0, -1}, 0) * from_axes({0, -1, 0}, {1, 0, 0}, {0, 0, 1}) * axis_angle(axis_y, turned);
            W.x = {-(0.75 * d.blade - d.com.y), 1.13, 0.17};
        }
        W.v = {0, 0, -speed};
        w.forget_contacts(s, 1);
        Flesh f;
        for (int t = 0; t < 60; ++t) { w.step(); f.struck(w, h); }
        double deep = 0;
        for (const auto& x : f.wounds) if (x.kind != Wound::Blunt) deep = max2(deep, x.depth);
        return deep;
    };
    const double fast = blow(16, 0, false), slow = blow(1.0, 0, false), flat_on = blow(16, half_pi, false), hard = blow(25, 0, false);
    check::that(fast > 0.01 && hard > fast, "an edge brought in fast cuts, and faster cuts deeper", "%.3f m at 16 m/s, %.3f at 25", fast, hard);
    check::that(slow < 0.001 && flat_on < 0.001, "one laid on slowly, or a blow with the flat, does not", "%.4f m, %.4f", slow, flat_on);
    const double thrust = blow(4, 0, true), lean = blow(0.4, 0, true);
    check::that(thrust > 0.03 && lean < 0.005, "a point thrust in goes in, one leant on does not", "%.3f m at 4 m/s, %.4f at 0.4", thrust, lean);
}

// A blade in a body takes nothing from nowhere: adrift, the two together keep
// their momentum, and the energy only falls.
static void lodged() {
    World w;
    w.params.gravity = {};
    Body block;
    block.x = {0, 1, 0};
    block.inv_mass = 1 / 30.0;
    block.inv_inertia = {2, 2, 2};
    block.owner = 0;
    block.seg = Abdomen;
    block.shapes.push_back({{-0.1, 0, 0}, {0.1, 0, 0}, 0.12});
    w.add_body(block);
    const int s = w.add_body(make_sword(Sword::Long));
    const SwordDef& d = sword_def(Sword::Long);
    Body& W = w.bodies[s];
    W.q = from_axes({1, 0, 0}, {0, 0, -1}, {0, 1, 0});
    W.x = {0, 1, 0.14 + d.blade - d.com.y};
    W.v = {0, 0, -6};
    W.w = {0.8, 0.5, 0};
    auto momentum = [&](V3& p, V3& l) {
        p = l = {};
        for (const auto& b : w.bodies) {
            const V3 m = b.v * (1 / b.inv_mass), a = unrotate(b.q, b.w);
            p += m;
            l += cross(b.x, m) + rotate(b.q, V3{a.x / b.inv_inertia.x, a.y / b.inv_inertia.y, a.z / b.inv_inertia.z});
        }
    };
    V3 p0, l0, p1, l1;
    momentum(p0, l0);
    double e = w.kinetic_energy(), rise = 0, deep = 0;
    for (int t = 0; t < 480; ++t) {
        w.step();
        rise = max2(rise, w.kinetic_energy() - e);
        e = w.kinetic_energy();
        for (const auto& l : w.lodged) deep = max2(deep, l.deepest);
    }
    momentum(p1, l1);
    check::that(deep > 0.05 && deep < 0.5, "a sword flying point first lodges", "%.2f m in", deep);
    check::that(len(p1 - p0) < 1e-6 && len(l1 - l0) < 0.05 && rise < 0.05, "and together they gain nothing", "%.1e kg m/s, energy up by %.3f J in a tick at most", len(p1 - p0), rise);
}

static void whole_duels() {
    constexpr int n = 24;
    std::vector<double> length(n, -1);
    std::vector<int> sound(n, 1);
    std::vector<double> lay(n);
    std::vector<int> lost(n), struck_out(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(static_cast<Sword>(i % 4), static_cast<Sword>(i / 4 % 4), i % 3, 900 + i);
        d->minded[0] = true;
        double since[2] = {0, 0};
        long met[2] = {-99, -99};
        for (int t = 0; t < 240 * 100 && d->over < 0; ++t) {
            d->step();
            for (const auto& e : d->w.touches)
                if (d->w.bodies[e.a].steel && d->w.bodies[e.b].steel) met[0] = met[1] = t;
            for (const auto& e : d->events)
                if (e.kind == Event::Dropped && !d->man[e.who].h.limp) { ++lost[i]; struck_out[i] += t - met[e.who] < 12; }
            d->events.clear();
            for (int k = 0; k < 2; ++k) {
                const Combatant& M = d->man[k];
                double legs = 1;
                for (int s : {ThighR, ThighL, ShinR, ShinL}) legs = min2(legs, M.h.limb_strength[s]);
                since[k] = M.on_feet() || M.flesh.out || legs < 0.4 || M.h.vigor < 0.75 ? 0 : since[k] + 1 / 240.0;
                lay[i] = max2(lay[i], since[k]);
            }
        }
        if (d->over >= 0) length[i] = d->over / 240.0;
        for (const auto& b : d->w.bodies) sound[i] = sound[i] && max2(absd(b.x.x), absd(b.x.z)) < Duel::yard + 0.1 && len(b.v) < 60 && b.x.y > -0.2;
        // Exactly one is dead, or both, as it says.
        if (d->over >= 0) sound[i] = sound[i] && (d->winner < 0 ? d->man[0].flesh.dead && d->man[1].flesh.dead : d->man[1 - d->winner].flesh.dead && !d->man[d->winner].flesh.dead);
    });
    std::vector<double> ended;
    int well = 0;
    for (int i = 0; i < n; ++i) { if (length[i] >= 0) ended.push_back(length[i]); well += sound[i]; }
    std::sort(ended.begin(), ended.end());
    check::that(ended.size() * 4 >= n * 3, "duels between two computers end in a death", "%.0f of 24 within a hundred seconds, half of them within %.0f s", ended.size(), ended.empty() ? 0 : ended[ended.size() / 2]);
    check::that(well == n, "and nothing leaves the court or falls through the floor", "%.0f of %.0f", well, n);
    int out = 0, by_steel = 0;
    for (int i = 0; i < n; ++i) { out += lost[i]; by_steel += struck_out[i]; }
    check::that(out == by_steel && out > 0 && out < 2 * n, "a sword leaves a living hand only when it is struck out of it", "%.0f times in %.0f duels", out, n);
    const double longest = *std::max_element(lay.begin(), lay.end());
    check::that(longest < 40, "a man with blood and legs enough gets up again", "%.0f s at the longest", longest);
    uint64_t twice[2];
    side_by_side(2, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(Sword::Long, Sword::Rapier, 2, 77);
        d->minded[0] = true;
        for (int t = 0; t < 240 * 20; ++t) d->step();
        twice[i] = d->w.hash();
    });
    check::that(twice[0] == twice[1], "the same duel comes out the same");
}

int main() {
    orders();
    on_the_move();
    held_orders();
    keeping_it();
    what_wounds();
    lodged();
    whole_duels();
    return check::done();
}
