// The duel as the game runs it: the same order gives the same movement in the
// same time, a right parry always stops a stroke, and nobody trips.
#include "duel.hpp"
#include "fighter.hpp"

// Two men so far apart, neither with a mind of his own.
static std::unique_ptr<Duel> apart(Sword a, Sword b, double far) {
    auto d = std::make_unique<Duel>();
    d->start(a, b, 1, 5);
    d->minded[1] = false;
    d->man[1].p.root = {0, 0, 1.6 - far};
    d->order[1].guard = Guard::High;
    for (int t = 0; t < 60; ++t) { d->man[1].p.root = {0, 0, 1.6 - far}; d->step(); }
    d->events.clear();
    return d;
}
struct Came { int hits = 0, parried = 0, perfect = 0, blocked = 0, broken = 0, dropped[2] = {0, 0}; long at = -1; double depth = 0; int seg = -1; };
static void count(Duel& d, Came& c) {
    for (const auto& e : d.events) {
        if (e.kind == Event::Hit) { ++c.hits; if (c.at < 0) { c.at = e.tick; c.depth = e.wound.depth; c.seg = e.wound.seg; } }
        c.parried += e.kind == Event::Parried;
        c.perfect += e.kind == Event::Perfect;
        c.blocked += e.kind == Event::Blocked;
        c.broken += e.kind == Event::Broken;
        if (e.kind == Event::Dropped) ++c.dropped[e.who];
    }
    d.events.clear();
}
static double reaches(Sword s, int k) { return (k == 7 ? 2.2 : 1.55) + sword_def(s).blade - 0.93; }
static Order stroke(int k, bool strong = false) {
    Order o;
    o.act = k == 7 ? Act::Lunge : k == 6 ? Act::Thrust : Act::Cut;
    o.cut = static_cast<Cut>(k > 6 ? 6 : k);
    o.strong = strong;
    o.press = 1;
    return o;
}

// Every stroke reaches a man at its distance, and always at the same moment.
static void strokes() {
    int land = 0, all = 0;
    double soonest = 9, latest = 0;
    bool same = true;
    for (int s = 0; s < sword_count; ++s)
        for (int k = 0; k < 8; ++k) {
            Came c[2];
            for (auto& x : c) {
                auto d = apart(static_cast<Sword>(s), Sword::Long, reaches(static_cast<Sword>(s), k));
                if (k == 0) d->order[1].guard = Guard::Low;
                const long from = d->w.tick;
                d->order[0] = stroke(k);
                for (int t = 0; t < 240; ++t) { d->step(); count(*d, x); }
                x.at -= from;
            }
            ++all;
            land += c[0].hits == 1;
            same = same && c[0].at == c[1].at && c[0].depth == c[1].depth && c[0].seg == c[1].seg;
            if (c[0].hits) { soonest = min2(soonest, c[0].at / 240.0); latest = max2(latest, c[0].at / 240.0); }
        }
    check::that(land == all, "every stroke with every sword wounds a man standing open at its distance, once", "%.0f of %.0f", land, all);
    check::that(same, "and the same stroke lands in the same place at the same moment every time");
    check::that(soonest > 0.50 && latest < 0.85, "slow enough to be seen and answered, quick enough to matter", "%.2f to %.2f s from the order to the blow", soonest, latest);
}

// The rule the whole game rests on.
static void parries() {
    constexpr int n = 16 * 8 * 6;
    std::vector<Came> right(n), wrong(n);
    side_by_side(n, [&](int i) {
        const Sword a = static_cast<Sword>(i % 4), b = static_cast<Sword>(i / 4 % 4);
        const int k = i / 16 % 8, how = i / 128;
        for (int w = 0; w < 2; ++w) {
            auto d = apart(a, b, reaches(a, k) - 0.12 * (how % 3));
            d->order[0] = stroke(k, how % 2 == 1 && k < 6);
            for (int t = 0; t < 360; ++t) {
                const Combatant& A = d->man[0];
                // Begun as the stroke itself begins, or well before it.
                if (d->order[1].press == 0 && (how < 3 ? A.doing == Doing::Striking || A.doing == Doing::Lunging : A.doing == Doing::Raising && A.takes - A.t < 0.10)) {
                    Order& o = d->order[1];
                    o.act = Act::Parry;
                    o.cut = static_cast<Cut>(w ? (std::min(k, 6) + 3) % 7 : std::min(k, 6));
                    o.hold = true;
                    o.press = 1;
                }
                d->step();
                count(*d, (w ? wrong : right)[i]);
            }
        }
    });
    int through = 0, stopped = 0, perfect = 0, lost = 0, fooled = 0, his = 0;
    for (int i = 0; i < n; ++i) {
        through += right[i].hits > 0;
        stopped += right[i].parried + right[i].perfect > 0;
        perfect += right[i].perfect > 0;
        lost += right[i].dropped[1];
        his += right[i].dropped[0];
        fooled += wrong[i].hits > 0;
    }
    check::that(through == 0 && stopped == n, "a parry on the right side stops every stroke, with every sword against every sword", "%.0f of %.0f stopped", stopped, n);
    check::that(perfect > 0 && perfect < n && his > 0, "one made just as it comes is perfect, and takes the sword from a man who put all into his stroke", "%.0f perfect, %.0f disarmed", perfect, his);
    check::that(lost == 0, "and nobody loses his sword while he parries");
    // Pressing it again while he holds it changes nothing.
    int hole = 0;
    for (int k = 0; k < 8; ++k)
        for (int early = 0; early < 60; early += 3) {
            auto d = apart(Sword::Long, Sword::Long, reaches(Sword::Long, k));
            Order& o = d->order[1];
            d->order[0] = stroke(k);
            o.act = Act::Parry;
            o.cut = static_cast<Cut>(std::min(k, 6));
            o.hold = true;
            o.press = 1;
            Came c;
            for (int t = 0; t < 220; ++t) { if (t == 60 + early) o.press = 2; d->step(); count(*d, c); }
            hole += c.hits;
        }
    check::that(hole == 0, "nor does pressing the parry again open a gap in it");
    // An idle press beforehand does not make a stroke quicker.
    long at[2];
    for (int w = 0; w < 2; ++w) {
        auto d = apart(Sword::Long, Sword::Long, 1.5);
        Came c;
        if (w) { d->order[0] = stroke(2); d->step(); }
        const long from = d->w.tick;
        d->order[0] = stroke(1);
        d->order[0].press = 2;
        for (int t = 0; t < 200; ++t) { d->step(); count(*d, c); }
        at[w] = c.at - from;
    }
    check::that(at[1] >= at[0] - 1, "and a press thrown away beforehand makes no stroke quicker", "%.3f s, %.3f s", at[0] / 240.0, at[1] / 240.0);
    check::that(fooled * 10 >= n * 9, "on the wrong side it does not help", "%.0f of %.0f got through", fooled, n);
}

// Whoever watches can answer: a man who sees a stroke begun, takes so long to
// make out from where, and then moves his hand and presses.
static void reactions() {
    const int late[3] = {static_cast<int>(0.40 * 240), static_cast<int>(0.45 * 240), static_cast<int>(0.60 * 240)};
    int stopped[3] = {0, 0, 0}, strong = 0;
    for (int j = 0; j < 3; ++j)
        for (int k = 0; k < 14; ++k) {
            const bool heavy = k >= 8;
            auto d = apart(Sword::Long, Sword::Long, reaches(Sword::Long, heavy ? k - 8 : k));
            d->order[0] = stroke(heavy ? k - 8 : k, heavy);
            int seen = -1;
            Came c;
            for (int t = 0; t < 320; ++t) {
                if (seen < 0 && d->man[0].doing == Doing::Raising) seen = t;
                if (seen >= 0 && t == seen + late[j]) {
                    d->order[1].act = Act::Parry;
                    d->order[1].cut = static_cast<Cut>(std::min(heavy ? k - 8 : k, 6));
                    d->order[1].hold = true;
                    d->order[1].press = 1;
                }
                d->step();
                count(*d, c);
            }
            (heavy ? strong : stopped[j]) += c.hits == 0;
        }
    check::that(stopped[0] == 8 && stopped[1] == 8, "a stroke answered 0.45 s after it is begun is still parried, every kind of it", "%.0f of 8", stopped[1]);
    check::that(strong == 18, "a strong cut even after 0.60 s", "%.0f of 18", strong);
}

// The sword's point goes where the player points, a little after him; and a
// thrust goes to the place he means.
static void pointing() {
    double off = 0, soon = 0, later = 9, leap = 0;
    for (int s = 0; s < sword_count; ++s) {
        auto d = apart(static_cast<Sword>(s), Sword::Long, 4);
        Order& o = d->order[0];
        o.points = true;
        const Combatant& A = d->man[0];
        auto tip = [&] { V3 q = A.p.tip(d->w, A.weapon, A.sword); q.z = 0; return q; };
        for (int i = 0; i < 12; ++i) {
            const V3 from = tip();
            o.x = 0.75 * dsin(i * 2.4);
            o.y = -0.05 + 0.62 * dcos(i * 1.7);
            const V3 to{o.x, o.y, 0};
            V3 was = from, v{};
            for (int t = 0; t < 200; ++t) {
                d->step();
                const V3 now = tip();
                if (t == 11) soon = max2(soon, 1 - len(to - now) / max2(len(to - from), 0.05));
                if (t == 71) later = min2(later, 1 - len(to - now) / max2(len(to - from), 0.05));
                leap = max2(leap, len(now - was - v));
                v = now - was;
                was = now;
            }
            off = max2(off, len(to - tip()));
        }
    }
    check::that(off < 0.05, "the point goes where he points, with every sword", "%.3f m off at most", off);
    check::that(soon < 0.35 && later > 0.80, "after him, not with him: neither at once nor slowly", "%.0f %% of the way after 0.05 s at most, %.0f %% after 0.3 s at least", 100 * soon, 100 * later);
    check::that(leap < 0.03, "and never at a jump", "%.3f m", leap);
    // Chest, belly and head, from in front and a little to either side.
    int right = 0, all = 0;
    double astray = 0;
    static const int parts[3] = {Thorax, Abdomen, Head};
    for (int s = 0; s < sword_count; ++s)
        for (int k = 0; k < 6; ++k) {
            const bool lunge = k >= 3;
            auto d = apart(static_cast<Sword>(s), Sword::Long, (lunge ? 2.2 : 1.7) + sword_def(static_cast<Sword>(s)).blade - 0.93);
            // (His sword low, so that his arms are not before him.)
            d->order[1].guard = Guard::Low;
            for (int t = 0; t < 120; ++t) d->step();
            Order o = stroke(lunge ? 7 : 6);
            o.points = o.marked = true;
            Came c;
            V3 at{};
            for (int t = 0; t < 360; ++t) {
                o.mark = d->man[1].h.b(parts[k % 3]).x;
                d->order[0] = o;
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Hit) { at = e.at; astray = max2(astray, len(V3{at.x - o.mark.x, at.y - o.mark.y, 0})); }
                count(*d, c);
            }
            ++all;
            right += c.hits == 1;
        }
    check::that(right == all && astray < 0.13, "a thrust and a lunge meet him where they are meant", "%.0f of them, %.2f m off at most", right, astray);
    // Gathered for, a lunge goes farther and deeper, and takes longer to come.
    double depth[2];
    long when[2];
    for (int w = 0; w < 2; ++w) {
        auto d = apart(Sword::Long, Sword::Long, 2.2);
        d->order[1].guard = Guard::Low;
        for (int t = 0; t < 120; ++t) d->step();
        const long from = d->w.tick;
        Order o = stroke(7);
        o.hold = true;
        o.marked = true;
        o.mark = d->man[1].h.b(Thorax).x;
        Came c;
        for (int t = 0; t < 600; ++t) {
            if (t == (w ? 280 : 10)) o.hold = false;
            d->order[0] = o;
            d->step();
            count(*d, c);
        }
        depth[w] = c.depth;
        when[w] = c.at - from;
    }
    check::that(depth[1] > depth[0] * 1.3 && when[1] > when[0] + 100, "one he has gathered himself for goes deeper, and shows longer", "%.2f m against %.2f", depth[1], depth[0]);
}

static void moving_man() {
    // Pointed at all the while, a man who walks aside is met by a thrust all the same.
    int met = 0;
    for (int i = 0; i < 24; ++i) {
        const bool lunge = i % 2;
        auto d = apart(static_cast<Sword>(i / 2 % 4), Sword::Long, (lunge ? 2.1 : 1.6) + sword_def(static_cast<Sword>(i / 2 % 4)).blade - 0.93);
        d->order[1].guard = Guard::Low;
        d->order[1].side = i / 8 % 2 ? 1 : -1;
        for (int t = 0; t < 50; ++t) d->step();
        Order o = stroke(lunge ? 7 : 6);
        o.points = o.marked = true;
        Came c;
        for (int t = 0; t < 300; ++t) {
            const V3 to = flat(d->man[1].p.root - d->man[0].p.root);
            o.mark = d->man[1].h.b(Thorax).x;
            o.turn = clamp(wrap_angle(datan2(-to.x, -to.z) - d->man[0].faces) * 6, -1, 1);
            o.fwd = clamp((len(to) - (lunge ? 2.1 : 1.6)) * 5, -1, 1);
            d->order[1].turn = clamp(wrap_angle(datan2(to.x, to.z) - d->man[1].faces) * 6, -1, 1);
            d->order[0] = o;
            d->step();
            count(*d, c);
        }
        met += c.hits > 0;
    }
    check::that(met >= 20, "a thrust meets a man who walks aside, if he is pointed at", "%.0f of 24", met);
}

static void guards() {
    int blocked = 0, broken = 0;
    static const Guard against[7] = {Guard::High, Guard::Left, Guard::Right, Guard::Left, Guard::Right, Guard::Low, Guard::Middle};
    for (int s = 0; s < sword_count; ++s)
        for (int k = 0; k < 7; ++k)
            for (int strong = 0; strong < (k < 6 ? 2 : 1); ++strong) {
                auto d = apart(static_cast<Sword>(s), Sword::Long, reaches(static_cast<Sword>(s), k));
                d->order[1].guard = against[k];
                for (int t = 0; t < 60; ++t) d->step();
                d->order[0] = stroke(k, strong);
                Came c;
                for (int t = 0; t < 360; ++t) { d->step(); count(*d, c); }
                if (strong) broken += c.broken == 1 && c.hits == 0;
                else blocked += c.blocked == 1 && c.hits == 0;
            }
    check::that(blocked == 28 && broken == 24, "standing in the guard on that side stops a plain stroke, and is broken by a strong one", "%.0f of 28, %.0f of 24", blocked, broken);
}

static void hands() {
    // He goes at once, and stops at once.
    auto d = apart(Sword::Long, Sword::Long, 4);
    d->order[0].fwd = -1;
    int up_to = 0, down = 0;
    while (len(d->man[0].p.vel) < 1.8 && up_to < 240) { d->step(); ++up_to; }
    d->order[0].fwd = 0;
    while (len(d->man[0].p.vel) > 0.05 && down < 240) { d->step(); ++down; }
    check::that(up_to < 40 && down < 40, "he is off and stopped again as soon as he is told", "%.2f s, %.2f s", up_to / 240.0, down / 240.0);
    d->order[0].fwd = -1;
    double far = 0;
    for (int t = 0; t < 240 * 8; ++t) { d->step(); far = max2(far, d->man[0].p.root.z); }
    check::that(far < Duel::yard - 0.3 && far > 4.5, "and cannot walk out of the court", "%.2f m from the middle", far);
    // A parry pressed a little early in a stroke comes as soon as it can.
    auto e = apart(Sword::Long, Sword::Long, 3);
    e->order[0] = stroke(1);
    bool parried = false, raised = false, struck = false;
    for (int t = 0; t < 400; ++t) {
        if (e->order[0].press == 1 && e->man[0].doing == Doing::Striking) { e->order[0].act = Act::Parry; e->order[0].hold = true; e->order[0].press = 2; }
        e->step();
        parried = parried || e->man[0].doing == Doing::Parrying;
    }
    // A cut kept raised, then left, is put down and not struck.
    auto f = apart(Sword::Long, Sword::Long, 3);
    f->order[0] = stroke(3);
    f->order[0].hold = true;
    for (int t = 0; t < 400; ++t) {
        if (t == 200) { f->order[0].act = Act::None; f->order[0].hold = false; }
        f->step();
        raised = raised || f->man[0].doing == Doing::Raised;
        struck = struck || f->man[0].doing == Doing::Striking;
    }
    check::that(parried && raised && !struck, "what is pressed too soon is kept in mind, and a cut left alone is put down");
    // Out of breath he is told so.
    auto g = apart(Sword::Long, Sword::Long, 3);
    g->man[0].wind = 0.02;
    g->order[0] = stroke(1);
    g->step();
    check::that(g->man[0].refused == Refused::Spent && g->man[0].doing == Doing::Guarding, "what he cannot do is refused, with the reason");
}

// Nothing he does makes any part of him, or his blade, jump.
static void no_easy_way() {
    // One trick alone does not beat a master: a cut kept raised; giving ground for ever; one stroke over and over.
    constexpr int kinds = 8, n = 24;
    static const char* name[kinds] = {"a cut kept raised", "backing away aslant", "nothing but lunges", "nothing but strong cuts", "nothing but one plain cut", "holding a parry", "only standing in the way of every stroke", "walking round him for ever"};
    std::vector<int> won(kinds * n), hurt(kinds * n);
    side_by_side(kinds * n, [&](int i) {
        const int kind = i / n;
        auto d = std::make_unique<Duel>();
        d->start(Sword::Long, Sword::Long, 2, 700 + i);
        Rng r(i);
        Order o;
        long next = 200, till = 0;
        for (int t = 0; t < 240 * 60 && d->over < 0; ++t) {
            const Combatant &A = d->man[0], &B = d->man[1];
            const V3 to = flat(B.p.root - A.p.root);
            const double far = len(to), off = wrap_angle(datan2(-to.x, -to.z) - A.faces), at = kind == 2 ? 2.35 : 1.6;
            o.turn = clamp(off * 6, -1, 1);
            o.fwd = clamp((far - at) * 5, -1, 1);
            if (!A.armed()) { o.act = Act::TakeUp; o.hold = true; }
            else if (kind == 1) { o.act = Act::None; o.fwd = -1; o.side = 1; }
            else if (kind == 7) { o.act = Act::None; o.fwd = 0; o.side = 1; }
            else if (kind == 6) {
                // His point goes to the side of each stroke a quarter of a second after it is begun; he does nothing else.
                o.act = Act::None;
                o.fwd = 0;
                const bool strikes = B.doing == Doing::Raising || B.doing == Doing::Raised || B.doing == Doing::Striking || B.doing == Doing::Lunging;
                if (!strikes) till = t + 60;
                else if (t >= till)
                    for (int g = 0; g < 5; ++g) if (guard_covers(static_cast<Guard>(g), B.cut)) o.guard = static_cast<Guard>(g);
            }
            else if (kind == 5) { o.fwd = 0; if (t >= next) { o.act = Act::Parry; o.cut = static_cast<Cut>(r.range(0, 6.99)); o.hold = true; ++o.press; next = t + 240; } }
            else if (kind == 0) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                if (!o.hold && t >= next) { o.act = Act::Cut; o.cut = static_cast<Cut>(r.range(0, 5.99)); o.hold = true; ++o.press; till = t + 150; }
                if (o.hold) { if (t < till) o.fwd = clamp((far - 2.5) * 5, -1, 1); else if (far < 1.65) { o.hold = false; next = t + 200; } }
            } else if (t >= next && far < at + 0.05) {
                o.act = kind == 2 ? Act::Lunge : Act::Cut;
                o.cut = kind == 4 ? Cut::RightDown : static_cast<Cut>(r.range(0, 5.99));
                o.strong = kind == 3;
                o.hold = false;
                ++o.press;
                next = t + 150;
            }
            d->order[0] = o;
            d->step();
        }
        won[i] = d->winner == 0 && d->over >= 0;
        hurt[i] = !d->man[0].flesh.wounds.empty();
    });
    for (int k = 0; k < kinds; ++k) {
        int w = 0, h = 0;
        for (int i = 0; i < n; ++i) { w += won[k * n + i]; h += hurt[k * n + i]; }
        char what[96];
        std::snprintf(what, sizeof what, "a master is not beaten by %s", name[k]);
        check::that(w * 2 <= n && h * 10 >= n * 9, what, "%.0f won, %.0f got hurt, of 24", w, h);
    }
}

static void smooth() {
    constexpr int n = 24;
    std::vector<double> blade(n), head(n), hand_(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(static_cast<Sword>(i % 4), static_cast<Sword>(i / 4 % 4), i % 3, 40 + i);
        d->minded[0] = true;
        Rng r(i);
        V3 was[2][3], v[2][3];
        for (int t = 0; t < 240 * 40 && d->over < 0; ++t) {
            d->step();
            for (int m = 0; m < 2; ++m) {
                const Combatant& M = d->man[m];
                const SwordDef& s = sword_def(M.sword);
                const V3 now[3] = {d->w.bodies[M.weapon].point(V3{0, s.blade, 0} - s.com), M.h.b(Head).x, M.h.b(HandR).x};
                for (int k = 0; k < 3; ++k) {
                    const V3 went = now[k] - was[m][k];
                    // A jump is a tick that goes far beyond the one before it.
                    if (t > 2 && !M.flesh.out && (k || M.armed())) (k == 0 ? blade : k == 1 ? head : hand_)[i] = max2((k == 0 ? blade : k == 1 ? head : hand_)[i], len(went - v[m][k]));
                    v[m][k] = went;
                    was[m][k] = now[k];
                }
            }
        }
    });
    const double b = *std::max_element(blade.begin(), blade.end()), h = *std::max_element(head.begin(), head.end()), a = *std::max_element(hand_.begin(), hand_.end());
    check::that(b < 0.30 && h < 0.05 && a < 0.10, "nothing of him jumps from one moment to the next", "at most %.2f m for the point, %.3f m for the hand", b, a);
    std::printf("      (and %.3f m for the head)\n", h);
}

static void taking_up() {
    double longest = 0;
    int have = 0;
    for (int i = 0; i < 16; ++i) {
        auto d = apart(static_cast<Sword>(i % 4), Sword::Long, 4);
        const double a = i * 0.39 * 2;
        d->man[0].disarm(d->w, {dsin(a) * (0.5 + 0.1 * (i / 4)), 0, dcos(a) * (0.5 + 0.1 * (i / 4))});
        d->order[0].act = Act::TakeUp;
        d->order[0].hold = true;
        int t = 0;
        while (!d->man[0].armed() && t < 1200) { d->step(); ++t; }
        have += d->man[0].armed();
        longest = max2(longest, t / 240.0);
    }
    check::that(have == 16 && longest < 3, "his sword struck from his hand, he has it again soon", "%.0f of 16, %.1f s at the longest", have, longest);
}

// The older physics of steel and flesh, still used by the tests of the simulated body.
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
    constexpr int n = 48;
    std::vector<double> length(n, -1), gap(n), slide(n), feet(n), lowest(n, 9), hold(n);
    std::vector<int> sound(n, 1), lost(n), won(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(static_cast<Sword>(i % 4), static_cast<Sword>(i / 4 % 4), 1, 900 + i);
        d->minded[0] = true;
        d->mind[0].level = i % 2 ? 0 : 2;
        d->mind[1].level = i % 2 ? 2 : 0;
        bool down[2][2] = {{true, true}, {true, true}};
        for (int t = 0; t < 240 * 100 && d->over < 0; ++t) {
            d->step();
            for (int m = 0; m < 2; ++m) {
                const Combatant& M = d->man[m];
                if (M.flesh.out) continue;
                lowest[i] = min2(lowest[i], M.h.b(Pelvis).x.y);
                for (int s = 1; s < seg_count; ++s) gap[i] = max2(gap[i], len(M.h.joint_world(s) - M.h.b(M.h.plan.seg[s].parent).point(M.h.plan.anchor_parent(s))));
                for (int s = 0; s < 2; ++s) {
                    // A foot that is down stays where it is.
                    const V3 ball = M.h.joint_world(toes(s));
                    const V3 v = d->w.bodies[M.h.first_body + toes(s)].velocity_at(ball);
                    const bool stood = M.p.planted(s) && down[m][s];   // (Not the tick it lands.)
                    down[m][s] = M.p.planted(s);
                    feet[i] += stood;
                    slide[i] += stood && len(flat(v)) > 0.05;
                }
                if (M.armed())
                    for (const auto& g : d->w.grips)
                        if (g.weapon == M.weapon && g.hand == M.h.first_body + HandR && M.t > 0.2)
                            hold[i] = max2(hold[i], len(M.h.b(HandR).point(g.at_hand) - d->w.bodies[M.weapon].point(g.nominal_at)));
            }
            for (const auto& b : d->w.bodies)
                sound[i] = sound[i] && max2(absd(b.x.x), absd(b.x.z)) < Duel::yard + 1.3 && b.x.y > -0.2 && b.x.y < 4 && len2(b.x) == len2(b.x);
        }
        if (d->over >= 0) length[i] = d->over / 240.0;
        // Does the better man win?
        won[i] = d->winner == (i % 2 ? 1 : 0);
        if (d->over >= 0) sound[i] = sound[i] && (d->winner < 0 ? d->man[0].flesh.dead && d->man[1].flesh.dead : d->man[1 - d->winner].flesh.dead && !d->man[d->winner].flesh.dead);
    });
    std::vector<double> ended;
    int well = 0, better = 0;
    double worst_gap = 0, slid = 0, stood = 0, low = 9, off = 0;
    for (int i = 0; i < n; ++i) {
        if (length[i] >= 0) ended.push_back(length[i]);
        well += sound[i];
        better += won[i];
        worst_gap = max2(worst_gap, gap[i]);
        slid += slide[i];
        stood += feet[i];
        low = min2(low, lowest[i]);
        off = max2(off, hold[i]);
    }
    std::sort(ended.begin(), ended.end());
    check::that(static_cast<int>(ended.size()) == n, "every duel between two computers ends in a death", "%.0f of 48; half of them within %.0f s", ended.size(), ended.empty() ? 0 : ended[ended.size() / 2]);
    check::that(well == n, "and nothing leaves the court or falls through the floor", "%.0f of %.0f", well, n);
    check::that(low > 0.40, "nobody who is alive ever falls", "hips never under %.2f m", low);
    check::that(worst_gap < 0.004 && off < 0.004, "his limbs hang together and his hand stays on his sword", "%.4f m, %.4f m", worst_gap, off);
    check::that(slid < 0.004 * stood, "a foot that is down stays where it is", "all but %.2f %% of the time, in the longest lunges", 100 * slid / stood);
    check::that(better * 10 >= n * 7, "a master mostly beats an apprentice", "%.0f of %.0f", better, n);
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
    strokes();
    parries();
    reactions();
    pointing();
    moving_man();
    guards();
    hands();
    no_easy_way();
    smooth();
    taking_up();
    what_wounds();
    lodged();
    whole_duels();
    return check::done();
}
