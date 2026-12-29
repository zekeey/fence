// Read the opponent's attack from the moving skeleton and steel alone.
#include "duel.hpp"
#include "fighter.hpp"

static bool readable(const Duel& d, Cut cut) {
    const Combatant& m = d.man[1];
    const SwordDef& sword = sword_def(m.sword);
    // In front of the defender, the opponent's right is on screen left.
    const V3 chest = m.h.b(Thorax).x;
    const V3 hand = m.h.b(HandR).x - chest;
    const V3 tip = d.w.bodies[m.weapon].point(V3{0, sword.blade, sword.curve} - sword.com) - chest;
    switch (cut) {
        case Cut::Down: return hand.y > 0.22 && absd(hand.x) < 0.18 && tip.y > 0.75 && absd(tip.x) < 0.30;
        case Cut::Rising: return hand.y < -0.12 && tip.y < -0.55 && absd(tip.x) < 0.50 && tip.y + chest.y > 0;
        case Cut::Thrust: return absd(tip.x) < 0.32 && absd(tip.y) < 0.30 && hand.z < tip.z - 0.60;
        default: {
            const bool high = cut == Cut::RightDown || cut == Cut::LeftDown;
            const int side = cut == Cut::RightDown || cut == Cut::RightLevel ? -1 : 1;
            return hand.x * side > 0.10 && tip.x * side > 0.60 &&
                   (high ? hand.y > 0.13 && tip.y > 0.45 : absd(hand.y) < 0.12 && absd(tip.y) < 0.30);
        }
    }
}

// Check every tick, including the transition to a charged attack.
static bool shows(Duel& d, double after) {
    const Combatant& m = d.man[1];
    bool seen = false;
    for (int t = 0; t < 240; ++t) {
        d.step();
        if (m.doing == Doing::Raising && m.t >= after * m.takes) seen = true;
        if (seen && !readable(d, d.order[1].cut)) return false;
        if (m.doing == Doing::Raised && m.t >= 0.12) return seen;
    }
    return false;
}

int main() {
    for (Sword sword : carried) {
        for (int k = 0; k < 8; ++k) {
            int direct = 0, changed = 0;
            for (Guard guard : {Guard::Middle, Guard::High, Guard::Low, Guard::Right, Guard::Left}) {
                auto d = std::make_unique<Duel>();
                d->start(Sword::Sabre, sword, 1, 5);
                d->minded[1] = false;
                Order& o = d->order[1];
                o.guard = guard;
                for (int t = 0; t < 90; ++t) d->step();
                o.act = k == 7 ? Act::Lunge : k == 6 ? Act::Thrust : Act::Cut;
                o.cut = k < 6 ? static_cast<Cut>(k) : Cut::Thrust;
                o.hold = true;
                o.press = 1;
                direct += shows(*d, 0.50);
                if (k < 6) {
                    // Change sides from a held attack. The new line should be clear by the end of the draw.
                    constexpr Cut opposite[] = {Cut::Rising, Cut::LeftDown, Cut::RightDown, Cut::LeftLevel, Cut::RightLevel, Cut::Down};
                    o.cut = opposite[k];
                    ++o.press;
                    changed += shows(*d, 0.65);
                }
            }
            const School& style = school(sword);
            const char* name = k < 6 ? style.line[k].name : k == 6 ? style.thrust_name : style.lunge_name;
            check::that(direct == 5, name, "direction visible from halfway through the raise to the hold from %.0f of 5 guards", direct);
            if (k < 6) check::that(changed == 5, name, "feint shows the new direction from %.0f of 5 guards", changed);
        }
    }
    return check::done();
}
