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
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(static_cast<Sword>(i % 4), static_cast<Sword>(i / 4 % 4), i % 3, 900 + i);
        d->minded[0] = true;
        for (int t = 0; t < 240 * 100 && d->over < 0; ++t) d->step();
        if (d->over >= 0) length[i] = d->over / 240.0;
        for (const auto& b : d->w.bodies) sound[i] = sound[i] && len(b.x) < 12 && len(b.v) < 60 && b.x.y > -0.2;
        // Exactly one is dead, or both, as it says.
        if (d->over >= 0) sound[i] = sound[i] && (d->winner < 0 ? d->man[0].flesh.dead && d->man[1].flesh.dead : d->man[1 - d->winner].flesh.dead && !d->man[d->winner].flesh.dead);
    });
    std::vector<double> ended;
    int well = 0;
    for (int i = 0; i < n; ++i) { if (length[i] >= 0) ended.push_back(length[i]); well += sound[i]; }
    std::sort(ended.begin(), ended.end());
    check::that(ended.size() * 4 >= n * 3, "duels between two computers end in a death", "%.0f of 24 within a hundred seconds, half of them within %.0f s", ended.size(), ended.empty() ? 0 : ended[ended.size() / 2]);
    check::that(well == n, "and nothing flies off or falls through the floor", "%.0f of %.0f", well, n);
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
    what_wounds();
    lodged();
    whole_duels();
    return check::done();
}
