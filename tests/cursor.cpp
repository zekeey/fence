// Cursor precision in actual exchanges. Keep the attack and guard side fixed.
#include "duel.hpp"
#include "fighter.hpp"

static std::unique_ptr<Duel> at_distance(Sword sword, double distance) {
    auto d = std::make_unique<Duel>();
    d->start(sword, Sword::Sabre, 1, 5);
    d->minded[1] = false;
    d->order[1].guard = Guard::Low;
    for (int i = 0; i < 90; ++i) {
        d->man[1].p.root = {0, 0, 1.6 - distance};
        d->step();
    }
    d->events.clear();
    return d;
}

static Event::Kind defend(double error, bool passive = false, bool late = false, bool move = false) {
    auto d = at_distance(Sword::Sabre, 1.65);
    Order &a = d->order[0], &b = d->order[1];
    a.act = Act::Cut;
    a.cut = Cut::RightDown;
    a.press = 1;
    b.guard = Guard::Left;
    b.cursor = true;
    b.cut = a.cut;
    b.hold = true;
    for (int i = 0; i < 260; ++i) {
        const Combatant& attacker = d->man[0];
        const bool released = attacker.doing == Doing::Striking;
        const double radius = move && !released ? 1.05 : 1.05 + error;
        b.ring = V3{-0.7071, 0.7071, 0} * radius;
        if (!passive && (!late || (released && attacker.should() - attacker.t <= 0.09))) {
            b.act = Act::Parry;
            b.press = 1;
        }
        d->step();
        for (const auto& e : d->events)
            if (e.kind == Event::Hit || e.kind == Event::Blocked || e.kind == Event::Parried || e.kind == Event::Perfect) return e.kind;
        d->events.clear();
    }
    return Event::Clash;
}

int main() {
    check::that(defend(0) == Event::Parried, "pointing at the mirrored upper arc stops the cut");
    // (Is his sword in the way for all that, it is steel, and stops steel: but he has not parried, and the turn is not his.)
    auto parried = [](Event::Kind k) { return k == Event::Parried || k == Event::Perfect; };
    check::that(!parried(defend(-0.46)) && !parried(defend(0.52)), "too near or too far on the same side is no parry");
    check::that(!parried(defend(0.60, false, false, true)), "moving the cursor off the mark during a held parry, it is none");
    check::that(defend(0, false, true) == Event::Perfect && defend(0.27, false, true) == Event::Parried, "a perfect parry needs both timing and precise aim");
    check::that(defend(0, true) == Event::Blocked, "a guard held on that side stops a plain cut");

    int steered = 0;
    for (Sword sword : carried)
        for (int k = 0; k < 6; ++k) {
            auto d = at_distance(sword, 2.1);
            Order& a = d->order[0];
            a.act = Act::Cut;
            a.cut = static_cast<Cut>(k);
            a.press = 1;
            a.hold = a.cursor = a.marked = true;
            a.ring = -a.offset(a.cut, way_of(a.cut), false);
            a.mark = d->man[1].h.b(Thorax).x + a.ring * 0.40;
            for (int t = 0; t < 148; ++t) d->step();
            const V3 centre = d->man[0].mark;
            a.ring.y += 0.32;
            for (int t = 0; t < 20; ++t) d->step();
            if (d->man[0].mark.y > centre.y + 0.05 && d->man[0].cut == a.cut) ++steered;
        }
    check::that(steered == 18, "the cursor can steer a held attack within its line", "%.0f of 18", steered);

    for (bool wide : {false, true}) {
        auto d = at_distance(Sword::Sabre, 1.65);
        Order& a = d->order[0];
        a.act = Act::Cut;
        a.cut = Cut::Down;
        a.press = 1;
        a.cursor = a.marked = true;
        a.ring.y = wide ? 1.85 : 1.05;
        a.mark = d->man[1].h.b(Thorax).x + a.ring * 0.40;
        bool hit = false, glanced = false;
        for (int i = 0; i < 240 && !hit; ++i) {
            d->step();
            if (d->man[0].doing == Doing::Striking) a.ring.y = wide ? 1.05 : 1.85;
            for (const auto& e : d->events) if (e.kind == Event::Hit) {
                hit = true;
                glanced = e.how & Event::Glancing;
            }
            d->events.clear();
        }
        check::that(hit && glanced == wide, wide ? "a wide cut that catches him only glances" : "a late cursor change does not spoil a well-aimed cut");
    }
    // A quick click: what the hand does after it is no longer that cut's.
    int clean = 0, tapped = 0;
    for (Sword sword : carried)
        for (int k = 0; k < 6; ++k) {
            auto d = at_distance(sword, 1.75);
            Order& a = d->order[0];
            a.act = Act::Cut;
            a.cut = static_cast<Cut>(k);
            a.press = 1;
            a.cursor = a.marked = true;
            a.ring = -a.offset(a.cut, way_of(a.cut), false);
            a.mark = d->man[1].h.b(Thorax).x + a.ring * 0.40;
            // (Not with his sword in the way.)
            d->order[1].guard = k == 5 || (k == 4 && sword == Sword::Sabre) ? Guard::High : Guard::Low;
            ++tapped;
            for (int i = 0; i < 300; ++i) {
                if (i == 48) a.ring = -a.ring;
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Hit && !(e.how & Event::Glancing)) { ++clean; i = 300; }
                d->events.clear();
            }
        }
    check::that(clean == tapped, "nor does a hand that goes on to the next thing after a quick click", "%.0f of %.0f", clean, tapped);
    return check::done();
}
