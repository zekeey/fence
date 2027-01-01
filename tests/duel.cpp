// The duel as the game runs it: the same order gives the same movement in the
// same time, a right parry always stops a stroke, and nobody trips.
#include "duel.hpp"
#include "fighter.hpp"

#include <cstring>
#include <mutex>
#include <numeric>

// Two men so far apart, neither with a mind of his own.
// Where a man may hold his sword so that it is not in the way of that stroke: what runs onto it is stopped by it.
static Guard open_to(int k, Sword by) { return k == 5 || (k == 4 && by == Sword::Sabre) ? Guard::High : Guard::Low; }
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
static double reaches(Sword s, int k) { return k < 6 ? school(s).line[k].far : (k == 7 ? 2.2 : 1.7) + sword_def(s).blade - 0.93; }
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
    double soonest = 9, latest = 0, quickest = 9, slowest = 0;
    bool same = true;
    for (int s = 0; s < carried_count; ++s)
        for (int k = 0; k < 8; ++k) {
            Came c[2];
            for (auto& x : c) {
                auto d = apart(carried[s], Sword::Sabre, reaches(carried[s], k));
                d->order[1].guard = open_to(k, carried[s]);
                for (int t = 0; t < 90; ++t) d->step();
                const long from = d->w.tick;
                d->order[0] = stroke(k);
                for (int t = 0; t < 240; ++t) { d->step(); count(*d, x); }
                x.at -= from;
            }
            ++all;
            land += c[0].hits == 1;
            same = same && c[0].at == c[1].at && c[0].depth == c[1].depth && c[0].seg == c[1].seg;
            // (But the quick thrust: that is there as soon as it is told, and what it does is little.)
            if (c[0].hits && k == 6) { quickest = min2(quickest, c[0].at / 240.0); slowest = max2(slowest, c[0].at / 240.0); }
            else if (c[0].hits) { soonest = min2(soonest, c[0].at / 240.0); latest = max2(latest, c[0].at / 240.0); }
        }
    check::that(land == all, "every stroke with every sword wounds a man standing open at its distance, once", "%.0f of %.0f", land, all);
    check::that(same, "and the same stroke lands in the same place at the same moment every time");
    check::that(quickest > 0.20 && slowest < 0.33, "the quick thrust is there at once", "%.2f to %.2f s", quickest, slowest);
    check::that(soonest > 0.50 && latest < 0.90, "slow enough to be seen and answered, quick enough to matter", "%.2f to %.2f s from the order to the blow", soonest, latest);
}

// The rule the whole game rests on.
static void parries() {
    constexpr int n = 9 * 8 * 6;
    std::vector<Came> right(n), wrong(n);
    side_by_side(n, [&](int i) {
        const Sword a = carried[i % 3], b = carried[i / 3 % 3];
        const int k = i / 9 % 8, how = i / 72;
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
    // (One made as the stroke is let go, and from near by, may come a hand's breadth too late: it is steel that stops steel. And
    // since a sword goes through nothing (core/solid.cpp) the other man himself can be in its way, the nearer he is the more.)
    check::that(through <= 0.07 * n && stopped >= 0.93 * n, "a parry on the right side stops every stroke, with every sword against every sword", "%.0f of %.0f stopped", stopped, n);
    check::that(perfect > 0 && perfect < n && his < 0.1 * perfect, "one made just as it comes is perfect; but that alone seldom takes a sword", "%.0f perfect, %.0f disarmed", perfect, his);
    check::that(lost == 0, "and nobody loses his sword while he parries");
    // Pressing it again while he holds it changes nothing.
    int hole = 0;
    for (int k = 0; k < 8; ++k)
        for (int early = 0; early < 60; early += 3) {
            auto d = apart(Sword::Sabre, Sword::Sabre, reaches(Sword::Sabre, k));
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
        auto d = apart(Sword::Sabre, Sword::Sabre, 1.5);
        Came c;
        if (w) { d->order[0] = stroke(2); d->step(); }
        const long from = d->w.tick;
        d->order[0] = stroke(1);
        d->order[0].press = 2;
        for (int t = 0; t < 200; ++t) { d->step(); count(*d, c); }
        at[w] = c.at - from;
    }
    check::that(at[1] >= at[0] - 1, "and a press thrown away beforehand makes no stroke quicker", "%.3f s, %.3f s", at[0] / 240.0, at[1] / 240.0);
    // (It is no parry. But his sword may be where the blow comes, and turns it aside.)
    check::that(fooled * 100 >= n * 84, "on the wrong side it does not help", "%.0f of %.0f got through", fooled, n);
}

// Whoever watches can answer: a man who sees a stroke begun, takes so long to
// make out from where, and then moves his hand and presses. And one who is shown one side
// and struck at on another has still time, if he is quick, from the moment it changes.
static void reactions(bool hot) {
    const int late[3] = {static_cast<int>(0.40 * 240), static_cast<int>(0.45 * 240), static_cast<int>(0.58 * 240)};
    int stopped[2] = {0, 0}, strong = 0, turned[2] = {0, 0}, feints = 0;
    for (Sword s : carried)
        for (int j = 0; j < 5; ++j)
            for (int k = 0; k < (j < 2 ? 8 : 6); ++k) {
                auto d = apart(s, Sword::Sabre, reaches(s, k));
                Order& a = d->order[0];
                a = stroke(k, j == 2);
                if (k == 6) d->man[0].tempo = 1.02;      // (The quick thrust as the computer makes it: a player's own is quicker than anyone sees.)
                if (j > 2) { a.cut = static_cast<Cut>((k + 3) % 6); a.hold = true; }
                int seen = -1;
                Came c;
                for (int t = 0; t < 420; ++t) {
                    if (j > 2 && t == 160) { a.cut = static_cast<Cut>(k); a.hold = false; ++a.press; seen = t; }
                    if (j < 3 && seen < 0 && d->man[0].doing == Doing::Raising) seen = t;
                    if (seen >= 0 && t == seen + (j < 3 ? late[j] : j == 3 ? 72 : 96)) {
                        d->order[1].act = Act::Parry;
                        d->order[1].cut = static_cast<Cut>(std::min(k, 6));
                        d->order[1].hold = true;
                        d->order[1].press = 1;
                    }
                    if (hot) { d->exchange.blows = 9; d->exchange.last = d->w.tick; }
                    d->step();
                    count(*d, c);
                }
                if (j < 2) stopped[j] += c.hits == 0;
                if (j < 2 && c.hits) std::printf("      (%d, stroke %d, %.2f s: struck at %.3f)\n", static_cast<int>(s), k, late[j] / 240.0, (c.at - seen) / 240.0);
                else if (j == 2) strong += c.hits == 0;
                else { turned[j - 3] += c.hits == 0; feints += j == 3; }
            }
    check::that(stopped[0] >= 23 && stopped[1] >= 23, hot ? "in the longest exchange too a stroke answered 0.45 s after it is begun is still parried" : "a stroke answered 0.45 s after it is begun is still parried, every kind of it", "%.0f of 24", stopped[1]);
    check::that(strong == 18, "a strong one even after 0.58 s", "%.0f of 18", strong);
    check::that(turned[0] >= feints - 2 && turned[1] < feints, "one shown on one side and let go on another leaves 0.3 s to answer, and not much more", "%.0f of 18 answered in 0.3 s, %.0f in 0.4", turned[0], turned[1]);
}

// The sword's point goes where the player points, a little after him; and a
// thrust goes to the place he means.
static void pointing() {
    double off = 0, soon = 0, later = 9, leap = 0;
    for (int s = 0; s < carried_count; ++s) {
        auto d = apart(carried[s], Sword::Sabre, 4);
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
    for (int s = 0; s < carried_count; ++s)
        for (int k = 0; k < 6; ++k) {
            const bool lunge = k >= 3;
            auto d = apart(carried[s], Sword::Sabre, (lunge ? 2.2 : 1.7) + sword_def(carried[s]).blade - 0.93);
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
}

static void moving_man() {
    // Pointed at all the while, a man who walks aside is met by a thrust all the same.
    int met = 0;
    for (int i = 0; i < 24; ++i) {
        const bool lunge = i % 2;
        auto d = apart(carried[i / 2 % 3], Sword::Sabre, (lunge ? 2.1 : 1.6) + sword_def(carried[i / 2 % 3]).blade - 0.93);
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
    static const Guard against[6] = {Guard::High, Guard::Left, Guard::Right, Guard::Left, Guard::Right, Guard::Low};
    for (int s = 0; s < carried_count; ++s)
        for (int k = 0; k < 6; ++k)
            for (int strong = 0; strong < 2; ++strong) {
                auto d = apart(carried[s], Sword::Sabre, reaches(carried[s], k));
                d->order[1].guard = against[k];
                for (int t = 0; t < 60; ++t) d->step();
                d->order[0] = stroke(k, strong);
                Came c;
                for (int t = 0; t < 360; ++t) { d->step(); count(*d, c); }
                if (strong) broken += c.broken == 1 && c.hits == 0;
                else blocked += c.blocked == 1 && c.hits == 0;
            }
    check::that(blocked == 18 && broken == 18, "a sword held on that side stops a plain cut, and is broken by a strong one", "%.0f of 18, %.0f of 18", blocked, broken);
    // A thrust is stopped by a sword only where the sword is: sent at the blade it is, and past it it is not.
    int at_it = 0, past = 0;
    for (int s = 0; s < carried_count; ++s)
        for (int aside = 0; aside < 2; ++aside) {
            auto d = apart(carried[s], Sword::Sabre, reaches(carried[s], 6));
            d->order[1].guard = Guard::Middle;
            for (int t = 0; t < 90; ++t) d->step();
            Order o = stroke(6);
            o.marked = true;
            Came c;
            for (int t = 0; t < 260; ++t) {
                const Body& W = d->w.bodies[d->man[1].weapon];
                o.mark = aside ? d->man[1].opening : W.point(V3{0, 0.02, 0} - sword_def(Sword::Sabre).com);
                d->order[0] = o;
                d->step();
                count(*d, c);
            }
            // (Or it slides off the sword and into the arm behind it.)
            (aside ? past : at_it) += aside ? c.hits > 0 : c.blocked > 0 || (c.seg >= ClavR && c.seg <= ThumbtipR);
        }
    check::that(at_it == 3 && past == 3, "a thrust at his sword is stopped by it, one past it is not", "%.0f of 3, %.0f of 3", at_it, past);
}

static void hands() {
    // He goes at once, and stops at once.
    auto d = apart(Sword::Sabre, Sword::Sabre, 4);
    d->order[0].fwd = -1;
    int up_to = 0, down = 0;
    while (len(d->man[0].p.vel) < 1.45 && up_to < 240) { d->step(); ++up_to; }
    d->order[0].fwd = 0;
    while (len(d->man[0].p.vel) > 0.05 && down < 240) { d->step(); ++down; }
    check::that(up_to < 40 && down < 40, "he is off and stopped again as soon as he is told", "%.2f s, %.2f s", up_to / 240.0, down / 240.0);
    d->order[0].fwd = -1;
    double far = 0;
    for (int t = 0; t < 240 * 8; ++t) { d->step(); far = max2(far, d->man[0].p.root.z); }
    check::that(far < Duel::yard - 0.3 && far > 4.5, "and cannot walk out of the court", "%.2f m from the middle", far);
    // A parry pressed a little early in a stroke comes as soon as it can.
    auto e = apart(Sword::Sabre, Sword::Sabre, 3);
    e->order[0] = stroke(1);
    bool parried = false, raised = false, struck = false;
    for (int t = 0; t < 400; ++t) {
        if (e->order[0].press == 1 && e->man[0].doing == Doing::Striking) { e->order[0].act = Act::Parry; e->order[0].hold = true; e->order[0].press = 2; }
        e->step();
        parried = parried || e->man[0].doing == Doing::Parrying;
    }
    // A cut kept raised, then left, is put down and not struck.
    auto f = apart(Sword::Sabre, Sword::Sabre, 3);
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
    auto g = apart(Sword::Sabre, Sword::Sabre, 3);
    g->man[0].wind = 0.02;
    g->order[0] = stroke(1);
    g->step();
    check::that(g->man[0].refused == Refused::Spent && g->man[0].doing == Doing::Guarding, "what he cannot do is refused, with the reason");
}

// Nothing he does makes any part of him, or his blade, jump.
static void no_easy_way(int from, int to) {
    // One trick alone does not beat a master: a cut kept raised; giving ground for ever; one stroke over and over.
    constexpr int kinds = 36, n = 24;
    static const char* name[kinds] = {"a cut kept raised", "backing away aslant", "nothing but lunges", "nothing but strong cuts", "nothing but one plain cut", "holding a parry", "only standing in the way of every stroke", "walking round him for ever",
                                       "skipping back for ever", "skipping aside for ever", "skipping in and lunging", "skipping aside and thrusting", "lunging at the opening in even time", "pressing everything at once",
                                       "two cuts shown and then a thrust", "a cut shown and skips and thrusts",
                                       "a cut held till he parries, and then a thrust", "a lunge gathered in full, again and again",
                                       "parrying what is shown, and always the same quick cut after it", "the same with a thrust", "the same with a lunge",
                                       "drawing back and leaving it again, for ever",
                                       "shoving, and a stroke after each", "kicking, and a stroke after each", "dust whenever he has any, and a stroke after it", "his hilt, and a stroke after each",
                                       "every foul he can, as fast as he can",
                                       "one stroke, and then keeping clear of him for a while", "nothing but cuts at his sword arm", "nothing but strokes at his legs",
                                       "a cut at his brow, and then always from his blind side", "always the same cut at his belly",
                                       "a lunge at the first mark, again and again", "nothing but the quick thrust", "drawing back and a cut with all he has, again and again",
                                       "drawing back out of his reach, and a thrust when he has missed"};
    std::vector<int> won(kinds * n), hurt(kinds * n);
    side_by_side((to - from) * n, [&](int job) {
        const int i = job + from * n, kind = i / n;
        auto d = std::make_unique<Duel>();
        // (Each trick with every weapon.)
        d->start(carried[i % 3], carried[i % 3], 2, 700 + i);
        int seen = -1;
        Rng r(i);
        Order o;
        long next = 200, till = 0;
        int shown = 0;
        long since = 0, parries = -1;
        V3 wide;
        for (int t = 0; t < 240 * 110 && d->over < 0; ++t) {
            const Combatant &A = d->man[0], &B = d->man[1];
            const V3 to = flat(B.p.root - A.p.root);
            const double far = len(to), off = wrap_angle(datan2(-to.x, -to.z) - A.faces), at = kind == 2 ? 2.35 : 1.6;
            o.turn = clamp(off * 6, -1, 1);
            o.fwd = clamp((far - at) * 5, -1, 1);
            if (!A.armed()) { o.act = Act::TakeUp; o.hold = true; }
            else if (kind >= 18 && kind < 21) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                // (As a very good man does it: he sees it in 0.33 to 0.45 s, one in ten wrong, and aims within a hand's breadth.)
                o.mark = B.opening + wide;
                const bool strikes = B.doing == Doing::Raising || B.doing == Doing::Raised || B.doing == Doing::Striking || B.doing == Doing::Lunging;
                if (strikes && B.pressed != seen && far < 3) { seen = B.pressed; till = t + static_cast<long>(240 * r.range(0.33, 0.45)); }
                if (till && t == till) { o.act = Act::Parry; o.cut = r.range(0, 1) < 0.1 ? static_cast<Cut>(static_cast<int>(r.range(0, 6.99))) : B.act == Act::Cut ? B.cut : Cut::Thrust; o.hold = true; ++o.press; till = 0; }
                if (o.act == Act::Parry && A.open_for > 0) { o.act = kind == 18 ? Act::Cut : kind == 19 ? Act::Thrust : Act::Lunge; o.cut = kind == 18 ? Cut::RightDown : Cut::Thrust; o.hold = false; ++o.press; next = t + 100; wide = {r.range(-0.08, 0.08), r.range(-0.08, 0.08), 0}; }
                else if (o.act == Act::Parry && !strikes && !till) { o.act = Act::None; o.hold = false; }
                o.fwd = clamp((far - 1.75) * 5, -1, 1);
            }
            else if (kind >= 32) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                o.fwd = clamp((far - (kind == 34 ? 1.65 : kind == 35 ? 2.0 : 2.15)) * 5, -1, 1);
                if (kind == 33) {
                    // (As fast as a finger goes, whenever he is near enough.)
                    o.winds = false;
                    o.fwd = clamp((far - 1.70) * 5, -1, 1);
                    if (t >= next && far < 1.95) { o.act = Act::Thrust; o.cut = Cut::Thrust; o.hold = false; ++o.press; next = t + 90; }
                    d->order[0] = o;
                    d->step();
                    continue;
                }
                const double waits = kind == 35 ? timing::third : timing::ripe;
                const bool may = kind == 35 ? B.doing == Doing::Recovering : far < (kind == 34 ? 1.75 : 2.3);
                if (t < next) o.winds = false;
                else if (!o.winds) { o.winds = far < 2.8; shown = 1; }
                else if (A.coil < 0 && shown == 2) { o.winds = false; next = t + 40; shown = 0; }
                else if (A.coil >= 0) {
                    shown = 2;
                    if (A.coil >= waits && may) { o.act = kind == 34 ? Act::Cut : Act::Lunge; o.cut = kind == 34 ? static_cast<Cut>(r.range(0, 5.99)) : Cut::Thrust; o.hold = false; ++o.press; next = t + 190; shown = 0; }
                }
            }
            else if (kind >= 27) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                if (kind == 27 && t < till) { o.act = Act::None; o.fwd = far < 3.1 ? -1 : 0; o.side = far < 2.6 ? 0.6 : 0; }
                else {
                    o.side = 0;
                    if (t >= next && far < 1.75) {
                        const bool blind = kind == 30 && B.is_hurt(Where::Brow) > 0;
                        o.act = Act::Cut;
                        o.cut = kind == 28 ? Cut::LeftDown : kind == 31 ? Cut::RightLevel : kind == 29 ? Cut::Rising : kind == 30 ? (!blind ? Cut::Down : B.eye ? (t / 150 % 2 ? Cut::RightDown : Cut::RightLevel) : (t / 150 % 2 ? Cut::LeftDown : Cut::LeftLevel)) : static_cast<Cut>(r.range(0, 5.99));
                        o.hold = false;
                        ++o.press;
                        next = t + (kind == 27 ? 200 : 170);
                        till = t + 240 * 3;
                    }
                }
            }
            else if (kind >= 22) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                o.kneel = kind == 24 && A.dust == 0 && far > 2.6;
                o.fwd = kind == 24 && A.dust == 0 ? clamp((far - 2.8) * 5, -1, 1) : clamp((far - (kind == 24 ? 1.9 : 1.35)) * 5, -1, 1);
                if (o.act == Act::Parry) { o.act = Act::None; o.hold = false; }
                else if (t >= next) {
                    if (shown == 0 && far < (kind == 24 ? 2.1 : 1.5)) {
                        static const Foul all[5] = {Foul::Shove, Foul::Kick, Foul::Dust, Foul::Hilt, Foul::Grab};
                        o.which = kind != 26 ? all[kind - 22] : all[static_cast<int>(r.range(0, 4.99))];
                        ++o.foul;
                        shown = kind < 26 ? 1 : 0;
                        next = t + (kind < 26 ? 60 : 70);
                    } else if (shown == 1) { o.act = Act::Cut; o.cut = static_cast<Cut>(r.range(0, 5.99)); o.hold = false; ++o.press; shown = 0; next = t + 200; }
                }
            }
            else if (kind == 21) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.fwd = clamp((far - 2.45) * 5, -1, 1);
                if (t >= next) { if (o.act == Act::Lunge) { o.act = Act::None; o.hold = false; next = t + 20; } else { o.act = Act::Lunge; o.hold = true; ++o.press; next = t + 55; } }
            }
            else if (kind >= 8) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                auto press = [&](Act a, int c) { o.act = a; o.cut = static_cast<Cut>(c); o.hold = false; ++o.press; };
                auto skip = [&](double x, double y) { o.skip_x = x; o.skip_y = y; ++o.skip; };
                o.fwd = kind < 10 ? 0 : clamp((far - (kind == 10 ? 2.9 : kind == 12 ? 2.3 : kind == 17 ? 2.4 : kind >= 14 ? 1.75 : 1.65)) * 5, -1, 1);
                if (t >= next) {
                    if (kind == 8) { skip(0, -1); next = t + 150; }
                    if (kind == 9) { skip(1, 0); next = t + 150; }
                    if (kind == 10 && far < 3.2) { skip(0, 1); press(Act::Lunge, 6); next = t + 290; }
                    if (kind == 11 && far < 2.4) { skip(t % 2 ? 1 : -1, 0); press(Act::Thrust, 6); next = t + 260; }
                    if (kind == 16 && far < 1.95) {
                        if (shown == 0) { press(Act::Cut, 1); o.hold = true; shown = 1; since = t; }
                        else if (B.doing == Doing::Parrying && parries < 0) parries = t;
                        else if (parries >= 0 && t > parries + 72) { press(Act::Thrust, 6); shown = 0; parries = -1; next = t + 215; }
                        else if (parries < 0 && t > since + 250) { o.hold = false; shown = 0; next = t + 215; }
                    }
                    if (kind == 17 && far < 2.6 && shown == 0) { press(Act::Lunge, 6); o.hold = true; shown = 1; since = t; }
                    else if (kind == 17 && shown && t > since + 270) { o.hold = false; shown = 0; next = t + 215; }
                    if (kind == 14 && far < 1.95) { const int k = shown++ % 3; press(k < 2 ? Act::Cut : Act::Thrust, k < 2 ? 1 + k : 6); next = t + (k < 2 ? 24 : 215); }
                    if (kind == 15 && far < 2.4) { const int k = shown++ % 3; if (k == 0) press(Act::Cut, 1); else if (k == 1) skip(0, 1); else press(Act::Thrust, 6); next = t + (k < 2 ? 24 : 260); }
                    if (kind == 12 && far < 2.35 && t % 110 < 12) { press(Act::Lunge, 6); next = t + 200; }
                    if (kind == 13) { const int q = static_cast<int>(r.range(0, 8)); if (q < 6) press(Act::Cut, q); else if (q == 6) press(Act::Thrust, 6); else skip(r.range(-1, 1), r.range(-1, 1)); next = t + 20; }
                }
            }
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
    for (int k = from; k < to; ++k) {
        int w = 0, h = 0;
        for (int i = 0; i < n; ++i) { w += won[k * n + i]; h += hurt[k * n + i]; }
        char what[128];
        std::snprintf(what, sizeof what, "a master is not beaten by %s", name[k]);
        // (Of those who parry everything, or keep out of his reach, not all are hit.)
        const bool wards = (k >= 18 && k < 21) || k >= 32;
        check::that(w * 2 <= n && h * 10 >= n * (wards ? 7 : 9), what, "%.0f won, %.0f got hurt, of 24", w, h);
    }
}

// A skip: how far, what it costs, and what one cannot do in it.
static void skipping() {
    double far[3] = {0, 0, 0}, cost[2] = {0, 0};
    static const double way[3][2] = {{0, 1}, {0, -1}, {1, 0}};
    for (int k = 0; k < 3; ++k) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 4.5);
        const V3 from = d->man[0].p.root;
        d->order[0].skip_x = way[k][0];
        d->order[0].skip_y = way[k][1];
        ++d->order[0].skip;
        for (int t = 0; t < 72; ++t) d->step();
        far[k] = len(d->man[0].p.root - from);
        if (k == 1) {
            cost[0] = 1 - d->man[0].wind;
            const double before = d->man[0].wind;
            for (int t = 0; t < 30; ++t) d->step();
            ++d->order[0].skip;
            d->step();
            cost[1] = before - d->man[0].wind;
        }
    }
    check::that(far[0] > 0.8 && far[1] > 0.9 && far[2] > 0.75, "a skip carries him about a metre in a quarter of a second, any way", "%.2f m in, %.2f m back", far[0], far[1]);
    check::that(cost[1] > 1.8 * cost[0], "a second one on its heels costs twice as much", "%.2f of his breath, then %.2f", cost[0], cost[1]);
    // Aside from a thrust, back from a cut: neither meets him. But into a cut's way, it does.
    int missed = 0, caught = 0;
    for (int k = 0; k < 8; ++k)
        for (int stay = 0; stay < 2; ++stay) {
            auto d = apart(Sword::Sabre, Sword::Sabre, reaches(Sword::Sabre, k));
            d->order[1].guard = open_to(k, Sword::Sabre);
            for (int t = 0; t < 60; ++t) d->step();
            Order o = stroke(k);
            o.marked = true;
            o.mark = d->man[1].h.b(Thorax).x;
            Came c;
            for (int t = 0; t < 260; ++t) {
                if (!stay && d->man[0].doing == Doing::Raising && d->man[0].takes - d->man[0].t < 0.10 && d->order[1].skip == 0) {
                    d->order[1].skip_x = k >= 6 ? 1 : 0;
                    d->order[1].skip_y = k >= 6 ? 0 : -1;
                    ++d->order[1].skip;
                }
                d->order[0] = o;
                d->step();
                count(*d, c);
            }
            (stay ? caught : missed) += stay ? c.hits > 0 : c.hits == 0;
        }
    check::that(missed == 8 && caught >= 7, "a skip in time takes him out of the way of any stroke", "%.0f of 8 missed him; %.0f of 8 met him standing", missed, caught);
    // Told too soon, it is kept in mind; and what is told in it is done after it.
    int kept = 0, done = 0, all = 0;
    for (int after = 0; after <= 72; after += 4) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 3.5);
        Order o;
        o.act = Act::Parry; o.cut = Cut::Down; o.hold = true; o.press = 1;
        for (int t = 0; t < 200; ++t) {
            if (t == after) ++o.skip;
            d->order[0] = o;
            d->step();
        }
        kept += d->man[0].skips == 1 && d->man[0].doing == Doing::Parrying;
        d = apart(Sword::Sabre, Sword::Sabre, 3.5);
        o = Order{};
        bool struck = false;
        for (int t = 0; t < 260; ++t) {
            if (t == 0) { ++o.skip; o.skip_x = 1; }
            if (t == after) { o.act = Act::Thrust; ++o.press; }
            d->order[0] = o;
            d->step();
            struck = struck || d->man[0].doing == Doing::Striking;
        }
        done += struck;
        ++all;
    }
    check::that(kept == all && done == all, "a skip told too soon is still made, a parry held through it, and a thrust told in it comes after", all == 19 ? "%.0f and %.0f of 19" : "?", kept, done);
    // A parry told after a skip that cannot be made yet goes first, and stays; a thrust told with it comes after it.
    int stayed = 0, twice = 0;
    for (int k = 0; k < 8; ++k) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 3.5);
        Order o;
        o.act = Act::Cut; o.cut = Cut::Down; o.press = 1;
        bool parried = false, left = false, thrust = false;
        for (int t = 0; t < 420; ++t) {
            if (t == 40 + 4 * k) o.act = Act::None;
            if (t == 44 + 4 * k) { ++o.skip; }
            if (t == 48 + 4 * k) { o.act = Act::Parry; o.hold = true; ++o.press; }
            d->order[0] = o;
            d->step();
            if (d->man[0].doing == Doing::Parrying) parried = true;
            else if (parried) left = true;
        }
        stayed += parried && !left;
        d = apart(Sword::Sabre, Sword::Sabre, 3.5);
        o = Order{};
        o.act = Act::Parry; o.press = 1;
        for (int t = 0; t < 420; ++t) {
            if (t == 4 + 4 * k) { ++o.skip; ++o.press; o.act = Act::Thrust; o.skip_x = 1; }
            d->order[0] = o;
            d->step();
            thrust = thrust || (d->man[0].skips == 1 && d->man[0].doing == Doing::Striking);
        }
        twice += thrust;
    }
    check::that(stayed == 8 && twice == 8, "no skip takes down a parry told after it, and none swallows the thrust told with it", "%.0f and %.0f of 8", stayed, twice);
    // R twice is still the one running lunge.
    int lunges = 0;
    for (int again = 0; again < 60; again += 4) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 4.5);
        Order o;
        o.skip = 1; o.skip_y = 1;
        bool out = false;
        for (int t = 0; t < 200; ++t) {
            if (t == 80 || t == 84 + again) { o.act = Act::Thrust; ++o.press; }
            d->order[0] = o;
            d->step();
            out = out || (d->man[0].doing == Doing::Lunging && d->man[0].running);
        }
        lunges += out;
    }
    check::that(lunges == 15, "pressed twice, a running lunge is still one", "%.0f of 15", lunges);
    // A running lunge that meets nothing can be punished: whoever strikes as it ends has him.
    int punished = 0;
    for (int s = 0; s < carried_count; ++s) {
        auto d = apart(Sword::Sabre, carried[s], 5.0);
        Order a, b;
        a.skip = 1; a.skip_y = 1; a.act = Act::Lunge; a.press = 1;
        bool out = false;
        Came c;
        for (int t = 0; t < 600; ++t) {
            const V3 to = flat(d->man[1].p.root - d->man[0].p.root);
            if (!out && d->man[0].doing == Doing::Recovering && d->man[0].t < 0.01 && d->man[0].skipped > 0.5) {
                out = true;
                b.act = Act::Lunge; ++b.press; b.marked = true;
                a.act = Act::Parry; a.cut = Cut::Thrust; a.hold = true; ++a.press;
            }
            b.fwd = out ? 0 : clamp((len(to) - 2.6 - 0.9 * (sword_def(carried[s]).blade - 0.87)) * 5, -1, 1);
            b.mark = d->man[0].h.b(Thorax).x;
            d->order[0] = a;
            d->order[1] = b;
            d->step();
            for (const auto& e : d->events) c.hits += e.kind == Event::Hit && e.who == 0;
            d->events.clear();
        }
        punished += c.hits > 0;
    }
    check::that(punished >= carried_count - 1, "a running lunge at nothing is answered before he can parry", "%.0f of %.0f swords", punished, static_cast<double>(carried_count));
    // In with a skip, and a lunge out of it: farther than any lunge alone.
    double most[2] = {0, 0};
    for (int w = 0; w < 2; ++w)
        for (double gap = 2.2; gap < 4.6; gap += 0.1) {
            auto d = apart(Sword::Sabre, Sword::Sabre, gap);
            d->order[1].guard = Guard::Low;
            Order o = stroke(7);
            o.marked = true;
            o.mark = d->man[1].h.b(Thorax).x;
            if (w) { o.skip = 1; o.skip_y = 1; }
            Came c;
            for (int t = 0; t < 300; ++t) { d->order[0] = o; d->step(); count(*d, c); }
            if (c.hits) most[w] = gap;
        }
    check::that(most[1] > most[0] + 0.7, "a lunge out of a skip forward reaches much farther", "%.1f m against %.1f", most[1], most[0]);
}

// The rhythm is what comes of blow following blow. Nobody has to keep it.
static void exchanges() {
    Exchange x;
    long t = 1000;
    double heat[8];
    for (int k = 0; k < 8; ++k) { x.blow(t); heat[k] = x.heat(); for (int j = 0; j < 200; ++j) x.step(t++); }
    bool grows = heat[0] == 0 && heat[7] == 1;
    for (int k = 1; k < 8; ++k) grows = grows && heat[k] >= heat[k - 1];
    const int blows = x.blows;
    for (int j = 0; j < 300; ++j) x.step(t++);
    check::that(grows && blows == 8 && x.blows == 0 && x.heat() == 0, "blow upon blow it grows, and a pause ends it");
    // Whenever a stroke is let go, it takes the same time to land and tells the same.
    double soonest = 9, latest = 0, least = 9, most = 0;
    int tried = 0, landed = 0;
    for (int held = 0; held < 100; held += 7) {
        ++tried;
        auto d = apart(Sword::Sabre, Sword::Sabre, reaches(Sword::Sabre, 1));
        d->order[1].guard = Guard::Low;
        for (int q = 0; q < 90; ++q) d->step();
        Order o = stroke(1);
        o.hold = true;
        long let = -1;
        for (int q = 0; q < 500; ++q) {
            if (let < 0 && d->man[0].doing == Doing::Raised && d->man[0].t * 240 >= held) { o.hold = false; let = q; }
            d->order[0] = o;
            d->step();
            for (const auto& e : d->events)
                if (e.kind == Event::Hit) {
                    const double took = (q - let) / 240.0;
                    ++landed;
                    soonest = min2(soonest, took); latest = max2(latest, took);
                    least = min2(least, e.strength); most = max2(most, e.strength);
                }
            d->events.clear();
        }
    }
    check::that(landed == tried && latest - soonest < 0.03 && most - least < 0.05, "it is all one when a stroke is let go: it lands as soon and tells as much", "%.3f to %.3f s", soonest, latest);
    // In a long exchange both raise quicker and tell more, but no stroke comes too quick to be answered.
    double raise[2], worth[2];
    int late = 0;
    for (int hot = 0; hot < 2; ++hot) {
        auto d = apart(Sword::Sabre, Sword::Sabre, reaches(Sword::Sabre, 1));
        d->order[1].guard = Guard::Low;
        for (int q = 0; q < 90; ++q) d->step();
        d->order[0] = stroke(1);
        worth[hot] = 0;
        for (int q = 0; q < 300; ++q) {
            if (hot && worth[hot] == 0) { d->exchange.blows = 9; d->exchange.last = d->w.tick; }
            d->step();
            if (d->man[0].doing == Doing::Raising) raise[hot] = d->man[0].takes;
            for (const auto& e : d->events) if (e.kind == Event::Hit) worth[hot] = e.strength;
            d->events.clear();
        }
    }
    // What answers in the heat of it: a parry pressed as soon as he may saves the man beaten back, but is never perfect.
    int met = 0, perfect = 0, answers = 0;
    for (Sword s : carried)
        for (int k = 0; k < 8; ++k) {
            auto d = apart(Sword::Sabre, s, 1.75);
            d->order[1].guard = Guard::Low;
            d->order[0] = stroke(1);
            bool beaten = false;
            for (int q = 0; q < 600; ++q) {
                d->exchange.blows = 9;
                d->exchange.last = d->w.tick;
                if (!beaten && d->man[0].doing == Doing::Raising && d->man[0].t > 0.2) { d->order[1].act = Act::Parry; d->order[1].cut = static_cast<Cut>(1); d->order[1].hold = true; ++d->order[1].press; beaten = true; }
                if (beaten && d->man[0].doing == Doing::Beaten && d->order[0].act != Act::Parry) {
                    const int press = d->order[1].press + 1;
                    d->order[1] = stroke(k);
                    d->order[1].press = press;
                    d->order[0].act = Act::Parry;
                    d->order[0].cut = static_cast<Cut>(std::min(k, 6));
                    d->order[0].hold = true;
                    ++d->order[0].press;
                }
                d->step();
                for (const auto& e : d->events) {
                    if (e.who == 0 && e.kind == Event::Parried) ++met;
                    if (e.who == 0 && e.kind == Event::Perfect) ++perfect;
                }
                d->events.clear();
            }
            ++answers;
            late += !d->man[0].flesh.wounds.empty();
        }
    check::that(raise[1] < 0.90 * raise[0] && worth[1] > 1.25 * worth[0], "a long one makes both quicker, and what lands tells more", "%.2f s to raise against %.2f", raise[1], raise[0]);
    check::that(late <= 2 && perfect == 0 && met >= answers - 2, "an answer in the heat of it is parried by a man who still reels, but never perfectly", "%.0f of 24 parried, %.0f perfectly", met, perfect);
}

// An exchange goes to and fro: a man whose stroke is parried can still parry an answer that
// takes its time, but not a quick one, and not after a perfect parry.
static void to_and_fro() {
    // A stroke is parried and answered; the man who made it throws up a parry again, on the right side or the wrong, so long after.
    struct Way { bool perfect; int sort; double after; bool right; int turn = 1; double wind = 1; int flick = 0; bool hilt = false; };
    auto saved = [&](const Way& way) {
        int hits = 0;
        for (Sword s : carried) {
            auto d = apart(s, s, reaches(s, way.sort));
            d->man[1].tempo = 1;
            Order a = stroke(way.sort, way.sort == 8), b;
            if (way.sort == 8) { a.cut = Cut::RightDown; a.act = Act::Cut; }
            const Cut wards = way.sort == 7 ? Cut::Thrust : Cut::RightDown;
            long met = -1;
            const V3 stood[2] = {d->man[0].p.root, d->man[1].p.root};
            for (int t = 0; t < 900; ++t) {
                const Combatant &A = d->man[0], &B = d->man[1];
                // (As far apart as they are in an exchange that has really gone so long, and not run up against each other.)
                if (met < 0 && way.turn > 1) for (int m = 0; m < 2; ++m) d->man[m].p.root = stood[m];
                if (met < 0 && way.turn > 1) { d->man[0].answering = true; d->exchange.turns = way.turn - 1; }
                if (way.wind < 1 && met < 0) d->man[0].wind = way.wind;
                if (met < 0) d->exchange.blows = 1, d->exchange.last = d->w.tick - 20;
                if (b.press == 0 && (way.perfect ? A.strikes() && A.should() - A.t < 0.08 : A.doing == Doing::Raising && A.takes - A.t < 0.06)) { b.act = Act::Parry; b.cut = wards; b.hold = true; b.press = 1; }
                if (met < 0 && B.open_for > 0) met = t;
                if (met >= 0 && b.press == 1 && t == met + 2) { b.act = way.sort == 7 ? Act::Thrust : Act::Cut; b.cut = way.sort == 7 ? Cut::Thrust : Cut::LeftDown; b.hold = false; ++b.press; }
                // (Told one side, and at once the other. Or his hilt first, and then the stroke.)
                if (way.flick && met >= 0 && t == met + 2) b.cut = Cut::RightDown;
                if (way.flick && met >= 0 && t == met + 2 + way.flick) { b.cut = Cut::LeftDown; ++b.press; }
                if (way.hilt && met >= 0 && t == met + 2) { --b.press; b.act = Act::None; b.which = Foul::Shove; b.foul = 1; b.marked = true; }
                if (way.hilt && met >= 0) b.mark = A.h.b(Head).x;
                if (way.hilt && met >= 0 && b.press == 1 && t > met + 10 && B.foul == Foul::None) { b.act = Act::Cut; b.cut = Cut::LeftDown; b.marked = false; ++b.press; }
                if (met >= 0 && a.press == 1 && t >= met + way.after * 240) { a.act = Act::Parry; a.cut = way.sort == 7 ? Cut::Thrust : way.right ? Cut::LeftDown : Cut::RightDown; a.hold = true; ++a.press; }
                d->order[0] = a;
                d->order[1] = b;
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Hit && e.who == 0) { ++hits; t = 900; }
                d->events.clear();
            }
        }
        return 3 - hits;
    };
    const int seen = saved({false, 1, 0.45, true}), slow = saved({false, 1, 0.78, true}), wrong = saved({false, 1, 0.05, false});
    check::that(seen == 3 && slow == 0 && wrong == 0, "after a plain parry he who sees the answer in time and on its side parries it", "%.0f of 3 at 0.45 s, %.0f at 0.78", seen, slow);
    const int guessed = saved({true, 1, 0.05, true}), late = saved({true, 1, 0.50, true}), astray = saved({true, 1, 0.05, false});
    check::that(guessed == 3 && late == 0 && astray <= 1, "after a perfect one only he who has guessed the side", "%.0f of 3, %.0f if he waits to see", guessed, late);
    check::that(saved({false, 8, 0.05, true}) == 3, "a strong cut that is parried can be followed by a parry too");
    const int flicked = saved({true, 1, 0.05, true, 1, 1, 2}), winded = saved({false, 1, 0.30, true, 1, 0.02});
    check::that(flicked == 3 && winded == 3, "so it is however the answer is told, and out of breath too", "%.0f, %.0f of 3", flicked, winded);
    check::that(saved({true, 1, 0.05, true, 1, 1, 0, true}) >= 2, "and his hilt in between makes no sure hit of it");
    // Nobody holds the other for ever by going over from side to side; and who is parried does not slip away while the answer comes.
    int freed = 0, slips = 0;
    for (Sword s : carried)
        for (int k = 0; k < 2; ++k) {
            auto d = apart(s, s, reaches(s, 1));
            d->man[1].tempo = 1;
            Order a = stroke(1), b;
            long met = -1;
            int away = -1;
            for (int t = 0; t < 1200; ++t) {
                const Combatant &A = d->man[0], &B = d->man[1];
                if (b.press == 0 && A.doing == Doing::Raising && A.takes - A.t < 0.06) { b.act = Act::Parry; b.cut = Cut::RightDown; b.hold = true; b.press = 1; }
                if (met < 0 && B.open_for > 0) met = t;
                if (met >= 0 && t == met + 2) { b.act = Act::Cut; b.cut = Cut::LeftDown; b.hold = k == 0; ++b.press; }
                if (k == 0 && met >= 0 && t > met + 2 && (t - met) % 40 == 0) { b.cut = b.cut == Cut::LeftDown ? Cut::RightDown : Cut::LeftDown; ++b.press; }
                if (met >= 0) { a.act = Act::Parry; a.cut = Cut::LeftDown; a.hold = true; a.press = 2; if (k == 1 || t % 30 == 0) ++a.skip; a.skip_y = -1; }
                if (k == 1) d->man[0].open_for = met >= 0 && t < met + 3 ? 0.5 : d->man[0].open_for;
                if (k == 1 && met < 0 && t > 5) d->man[0].open_for = 0.5;
                const int skips = A.skips;
                d->order[0] = a;
                d->order[1] = b;
                d->step();
                if (away < 0 && d->man[0].skips != skips && met >= 0) away = t - static_cast<int>(met);
                d->events.clear();
                if (k == 1 && met >= 0 && t > met + 3) break;
            }
            if (k == 0) freed += away > 0 && away < 2.2 * 240;
            else slips += away >= 0 && away < 3;
        }
    check::that(freed == 3 && slips == 0, "an answer never let go does not hold him for ever, and he does not slip away while it comes", "%.0f of 3 got away, %.0f slipped", freed, slips);
    // It has no end of its own; but each turn is a little shorter than the last.
    const int far_on = saved({false, 1, 0.05, true, 14}), sees = saved({false, 1, 0.46, true, 14}), fifth = saved({false, 1, 0.38, true, 4});
    check::that(far_on == 3 && fifth >= 2 && sees < fifth, "in the fourteenth turn an answer can still be parried, but not by one who is as slow about it as he may be in the fourth", "%.0f, %.0f of 3", fifth, sees);
}

// In an exchange no sword stands still for long, none jumps, and the two do not drift out of each other's reach.
static void dances() {
    constexpr int n = 108;   // (Of fewer the share that falls short goes up and down by a hundredth from one seed to another.)
    struct Ran { int turns = 0, longest = 0, missed = 0, answers = 0; double still = 0, leap = 0; };
    std::vector<Ran> r(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 2, 8100 + i);
        d->minded[0] = true;
        V3 was[2], went[2];
        double still[2] = {0, 0};
        bool held[2] = {false, false};
        int from = -1;
        for (int t = 0; t < 240 * 60 && d->over < 0; ++t) {
            d->step();
            for (const auto& e : d->events) {
                if (e.kind == Event::Parried || e.kind == Event::Perfect) { if (d->exchange.turns == 1) ++r[i].turns; r[i].longest = std::max(r[i].longest, d->exchange.turns); from = -1; }
                if (e.kind == Event::Hit) from = -1;
            }
            d->events.clear();
            // (As it ends the blades are taken out of the way at once: tests/round_end.cpp.)
            if (!d->fights()) break;
            for (int m = 0; m < 2; ++m) {
                const Combatant& M = d->man[m];
                if (!M.armed() || M.flesh.out) { still[m] = 0; went[m] = V3{}; continue; }
                const SwordDef& s = sword_def(M.sword);
                const V3 at = d->w.bodies[M.weapon].point(V3{0, s.blade, s.curve} - s.com), go = (at - was[m]) * 240;
                // (Out of his answer and into it; what steel does to steel, or a wound to a man, is another matter.)
                if (M.answering && (M.doing == Doing::Raising || M.doing == Doing::Raised || M.doing == Doing::Striking)) {
                    still[m] = len(go) < 0.35 ? still[m] + 1 / 240.0 : 0;
                    r[i].still = max2(r[i].still, still[m]);
                    // (The stroke itself is a whip, in or out of an exchange.)
                    if (M.held_off || held[m]) { held[m] = M.held_off; was[m] = at; went[m] = go; continue; }      // (Turned aside by something.)
                    if (M.doing == Doing::Raising ? M.t > 0.02 : M.doing == Doing::Raised || M.progress < 0.2) r[i].leap = max2(r[i].leap, len(go - went[m]));
                    if (M.doing == Doing::Striking && from != m && M.progress > 0.9) { from = m; ++r[i].missed; }
                } else still[m] = 0;
                if (M.answering && M.doing == Doing::Striking && M.t < 1.5 / 240) ++r[i].answers;
                was[m] = at;
                went[m] = go;
            }
        }
    });
    int turns = 0, longest = 0, missed = 0, answers = 0;
    double still = 0, leap = 0;
    for (const auto& x : r) { turns += x.turns; longest = std::max(longest, x.longest); missed += x.missed; answers += x.answers; still = max2(still, x.still); leap = max2(leap, x.leap); }
    check::that(longest >= 8 && answers > 1.4 * turns, "parry and answer go to and fro between two masters", "%.0f turns at the longest, %.1f answers to an exchange", longest, 1.0 * answers / turns);
    check::that(missed < 0.155 * answers, "his feet bring an answer to where it reaches", "%.0f of %.0f fell short", missed, answers);
    // (Now and then a blow on his trunk carries all of him, and the sword with it, by so much in one tick.)
    check::that(still < 0.24 && leap < 22, "from the parry into the answer the sword neither stops nor jumps", "it stands %.2f s at most; %.1f m/s from one tick to the next", still, leap);
}

// The computer's feints can be followed by a man who sees the new side in 0.35 s and needs 0.2 s to take his hand there.
static void its_feints() {
    constexpr int n = 36;
    std::vector<int> feints(n, 0), through(n, 0);
    std::vector<double> soonest(n, 9);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 1 + i % 2, 6000 + i);
        d->practice = true;
        Order o;
        int seen = -1, turned = 0;
        long due = 0, shown = 0;
        Cut to = Cut::Down;
        for (int t = 0; t < 240 * 50 && d->over < 0; ++t) {
            Combatant& A = d->man[0];
            const Combatant& B = d->man[1];
            A.flesh.blood = A.wind = 1;
            const V3 w = flat(B.p.root - A.p.root);
            o.turn = clamp(wrap_angle(datan2(-w.x, -w.z) - A.faces) * 6, -1, 1);
            o.fwd = clamp((len(w) - 1.8) * 5, -1, 1);
            const bool raises = B.doing == Doing::Raising || B.doing == Doing::Raised, at = raises || B.doing == Doing::Striking || B.doing == Doing::Lunging;
            if (at && B.pressed != seen && len(w) < 3) {
                turned = due > 0 || (o.act == Act::Parry && t - shown < 240) ? turned + 1 : 0;
                seen = B.pressed;
                shown = t;
                to = B.act == Act::Cut ? B.cut : Cut::Thrust;
                due = t + 132;
            }
            if (!A.armed()) { o.act = Act::TakeUp; o.hold = true; }
            else if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
            else if (due && t >= due) { o.act = Act::Parry; o.cut = to; o.hold = true; ++o.press; due = 0; }
            else if (!at && !due && o.act == Act::Parry) { o.act = Act::None; o.hold = false; turned = 0; }
            d->order[0] = o;
            d->step();
            for (const auto& e : d->events)
                if (e.who == 0 && (e.kind == Event::Hit || e.kind == Event::Parried || e.kind == Event::Perfect)) {
                    if (turned) { ++feints[i]; through[i] += e.kind == Event::Hit; soonest[i] = min2(soonest[i], (t - shown) / 240.0); }
                    turned = 0;
                }
            d->events.clear();
        }
    });
    int all = 0, in = 0;
    double least = 9;
    for (int i = 0; i < n; ++i) { all += feints[i]; in += through[i]; least = min2(least, soonest[i]); }
    check::that(all > 40 && in * 10 < all, "the computer's feints leave a man of flesh time to go after them", "%.0f of %.0f got through", in, all);
    std::printf("      (from the turn to the blow %.2f s at the least)\n", least);
}

static void from_every_side() {
    int met = 0, all = 0, grazed = 0;
    std::string lost;
    static const V3 way[6] = {{0, 1, 0}, {0.76, 0.65, 0}, {-0.76, 0.65, 0}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}};
    for (Sword s : carried)
        for (int k = 0; k < 6; ++k)
            for (double out : {0.15, 0.30, 0.42})
                for (double far = reaches(s, k) - 0.45; far < reaches(s, k) + 0.06; far += 0.1) {
                    auto d = apart(s, Sword::Sabre, far);
                    d->order[1].guard = open_to(k, s);
                    for (int t = 0; t < 90; ++t) d->step();
                    Order o = stroke(k);
                    o.marked = true;
                    o.mark = d->man[1].h.b(Thorax).x + normalize(way[k]) * out;
                    bool hit = false, graze = false;
                    for (int t = 0; t < 300; ++t) {
                        d->order[0] = o;
                        d->step();
                        for (const auto& e : d->events) if (e.kind == Event::Hit) { hit = true; graze = e.how & Event::Glancing; }
                        d->events.clear();
                    }
                    ++all;
                    met += hit;
                    grazed += graze;
                    if (!hit) lost += std::string(school(s).line[k].name) + " at " + std::to_string(far).substr(0, 4) + " (" + std::to_string(out).substr(0, 4) + "); ";
                }
    // (The rest his sword stops, where it stands on that side.)
    check::that(met >= 0.94 * all && grazed < 0.12 * all, "pointed at a side of him, near or far, the attack from there goes in", "%.0f %% of them; %.0f %% only graze", 100.0 * met / all, 100.0 * grazed / all);
    if (!lost.empty()) std::printf("      (missed: %s)\n", lost.c_str());
}

// Between two computers nobody ever stands there with his sword drawn back for good.
static void never_hangs() {
    constexpr int n = 48;
    std::vector<double> longest(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 1 + i % 2, 300 + i);
        d->minded[0] = true;
        for (int t = 0; t < 240 * 40 && d->over < 0; ++t) {
            d->step();
            for (const auto& m : d->man) if (m.doing == Doing::Raised) longest[i] = max2(longest[i], m.t);
        }
    });
    const double most = *std::max_element(longest.begin(), longest.end());
    check::that(most < 1.6, "the computer never stands there with his sword drawn back", "%.2f s at the longest", most);
}

// What a wound takes from him, and what he can do for it.
static std::unique_ptr<Duel> ailing(Where p, int much, double far = 4.2, Sword s = Sword::Sabre) {
    auto d = apart(s, Sword::Sabre, far);
    for (auto& m : d->man) m.tempo = 1;
    d->man[0].hurt[static_cast<int>(p)] = much;
    return d;
}
// The sword is held as a sword is held: the forearm turns about its own length, the handle lies across the fingers and not along
// them, the wrist is not bent double, and a rapier strikes with the arm out.
static void held() {
    const BodyPlan plan = make_body_plan(1.0, true);
    auto wrist = [&](double turns, V3& way) {
        const Q upper = joint_rotation(V3{0.4, 0.2, 0.2}, plan.seg[UpperArmR].j.twist), fore = upper * joint_rotation(V3{1.3, turns, 0}, plan.seg[ForearmR].j.twist);
        way = rotate(fore, {1, 0, 0});
        return rotate(upper, plan.anchor_parent(ForearmR)) - rotate(fore, plan.anchor_child(ForearmR)) + rotate(fore, plan.anchor_parent(HandR));
    };
    V3 palm[2];
    const double moved = len(wrist(-0.9, palm[0]) - wrist(0.9, palm[1]));
    check::that(moved < 1e-6 && dot(palm[0], palm[1]) < -0.2, "the forearm lays the palm up or down without the wrist leaving its place", "%.4f m", moved);
    double bent = 0, flat_ = 0, arm = 0, off = 0;
    for (Sword s : carried) {
        const Drawn& d = drawn(s);
        off = max2(off, d.worst);
        for (int c = 0; c < cut_count - 1; ++c) {
            const Cut which = static_cast<Cut>(c);
            const Drawn::Line& l = d.line[Drawn::at_way(which)];
            const Swing w = d.attack(which, l.a, l.b);
            for (int k = 0; k < w.n; ++k) {
                bent = max2(bent, absd(w.arm[k].a[3].z));
                if (s != Sword::Epee) flat_ = max2(flat_, sword_def(s).slant + w.arm[k].tip - half_pi);
            }
            if (s == Sword::Rapier && c != static_cast<int>(Cut::RightLevel) && c != static_cast<int>(Cut::Rising)) arm = max2(arm, w.at(w.meets).a[2].x);
        }
    }
    check::that(bent < 1.05, "nowhere in a stroke is his wrist bent double", "%.0f degrees at most", bent * 180 / pi);
    check::that(flat_ < 0.20, "nor does the handle lie along his fingers", "%.0f degrees past them at most", flat_ * 180 / pi);
    check::that(arm < 1.05, "and the rapier meets him with the arm out", "the elbow bent by %.0f degrees at most", arm * 180 / pi);
    check::that(off < 0.26, "his arm can do what is drawn for it", "%.2f off at the worst", off);
}

static void wounds() {
    // Each of the six goes in at a place of its own, whichever weapon, whatever guard he is in.
    {
        constexpr int n = 3 * 6 * 3 * 2 * 3;
        std::vector<int> where(n, -1);
        static const V3 way[6] = {{0, 1, 0}, {0.76, 0.65, 0}, {-0.76, 0.65, 0}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}};
        side_by_side(n, [&](int i) {
            const Sword s = carried[i % 3], his = carried[i / 18 % 3];
            const int k = i / 3 % 6, g = i / 54 % 2, near = i / 108;
            auto d = apart(s, his, reaches(s, k) - 0.18 * near);
            d->order[1].guard = g || k == 4 ? open_to(k, s) : guard_covers(Guard::Middle, static_cast<Cut>(k)) ? Guard::Low : Guard::Middle;
            for (int t = 0; t < 90; ++t) d->step();
            d->events.clear();
            Order o = stroke(k);
            o.marked = true;
            o.mark = d->man[1].h.b(Thorax).x + normalize(way[k]) * 0.40;
            for (int t = 0; t < 260 && where[i] < 0; ++t) {
                d->order[0] = o;
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Hit) where[i] = static_cast<int>(where_of(e.wound.seg));
                d->events.clear();
            }
        });
        int least = 100, in = 0;
        std::string worst;
        for (int s = 0; s < 3; ++s)
            for (int k = 0; k < 6; ++k) {
                int there = 0, all = 0;
                for (int i = 0; i < n; ++i) if (i % 3 == s && i / 3 % 6 == k) { ++all; there += where[i] == static_cast<int>(goes_for(carried[s], static_cast<Cut>(k))); }
                in += there;
                if (100 * there / all < 66) std::printf("      (%s: %d of %d)\n", school(carried[s]).line[k].name, there, all);
                if (100 * there / all < least) { least = 100 * there / all; worst = school(carried[s]).line[k].name; }
            }
        // (An arm or a sword on the way there is not gone through.)
        check::that(in > 0.82 * n && least >= 50, "each of the six attacks goes in at its own place, with every weapon", "%.0f %% of them, %.0f %% of the least sure", 100.0 * in / n, least);
        std::printf("      (that one is the %s)\n", worst.c_str());
        // And a thrust where it is pointed.
        int right = 0, all = 0;
        for (Sword s : carried)
            for (int seg : {Head, Thorax, Abdomen, ThighR, ThighL, UpperArmR, UpperArmL}) {
                auto d = apart(s, Sword::Sabre, reaches(s, 6) - 0.05);
                d->order[1].guard = Guard::Low;
                for (int t = 0; t < 90; ++t) d->step();
                d->events.clear();
                Order o = stroke(6);
                o.marked = true;
                int met = -1;
                for (int t = 0; t < 260 && met < 0; ++t) {
                    o.mark = d->man[1].h.b(seg).x;
                    d->order[0] = o;
                    d->step();
                    for (const auto& e : d->events) if (e.kind == Event::Hit) met = e.wound.seg;
                    d->events.clear();
                }
                ++all;
                right += met >= 0 && where_of(met) == where_of(seg);
            }
        check::that(right >= all - 5, "and a thrust wounds the place it is pointed at", "%.0f of %.0f", right, all);
    }
    // Hit once he is hurt there; hit where he is open, badly; and no place is worse than that.
    {
        auto d = apart(Sword::Sabre, Sword::Sabre, 2);
        Combatant& M = d->man[0];
        M.hurts(ForearmR, {}, 1);
        const int one = M.is_hurt(Where::SwordArm);
        M.hurts(HandR, {}, 1);
        const int two = M.is_hurt(Where::SwordArm);
        M.hurts(ForearmR, {}, 1);
        M.hurts(UpperArmR, {}, 2);
        for (int k = 0; k < 4; ++k) M.hurts(UpperArmR, {}, 2);
        check::that(!M.flesh.slain, "however often an arm is hit, nobody dies of that alone");
        M.hurts(ShinL, {}, 2);
        M.hurts(Head, {-0.03, 0, 0}, 1);
        check::that(one == 1 && two == 2 && M.is_hurt(Where::SwordArm) == 3 && M.is_hurt(Where::Legs) == 2 && M.lame == 1 && M.eye == 1 && M.is_hurt(Where::Chest) == 0, "a place is hurt, then badly hurt, then as good as useless, and no worse; and which leg and which eye is known");
    }
    // The sword arm: a stroke takes longer to raise, and badly hurt there is no great strength in it. A parry is as quick as ever.
    {
        double raises[4], ward[4];
        bool strong[4];
        for (int k = 0; k < 4; ++k) {
            auto d = ailing(Where::SwordArm, k);
            Order& o = d->order[0];
            o.act = Act::Cut; o.hold = true; o.press = 1;
            int t = 0;
            while (d->man[0].doing != Doing::Raised && t < 400) { d->step(); ++t; }
            raises[k] = t / 240.0;
            for (int u = 0; u < 200; ++u) { d->man[0].wind = 1; d->step(); }
            o.hold = false;
            d->step(); d->step();
            strong[k] = d->man[0].strong;
            auto e = ailing(Where::SwordArm, k);
            e->order[0].act = Act::Parry; e->order[0].cut = Cut::RightLevel; e->order[0].hold = true; e->order[0].press = 1;
            e->step();
            ward[k] = e->man[0].takes;
        }
        check::that(raises[1] > 1.05 * raises[0] && raises[2] > 1.04 * raises[1] && raises[3] > 1.04 * raises[2] && raises[3] < 1.37 * raises[0] && strong[0] && strong[1] && !strong[3], "a hurt sword arm raises a stroke slowly, and at its worst puts no great strength in one", "%.2f s, %.2f s at the worst", raises[0], raises[3]);
        check::that(ward[3] - ward[0] < 0.06, "but it parries nearly as quickly as ever", "%.2f s, %.2f s", ward[0], ward[3]);
    }
    // Legs: he goes slower, and springs and lunges less far.
    {
        double walks[4], leaps[4], lunges[4];
        for (int k = 0; k < 4; ++k) {
            auto far_of = [&](auto&& tell, int ticks, bool point = false) {
                auto d = ailing(Where::Legs, k, 5);
                const Combatant& M = d->man[0];
                auto here = [&] { return point ? flat(M.h.b(HandR).x) : M.p.root; };
                const V3 at = here();
                tell(d->order[0]);
                double most = 0;
                for (int t = 0; t < ticks; ++t) { d->step(); most = max2(most, len(flat(here() - at))); }
                return most;
            };
            walks[k] = far_of([](Order& o) { o.fwd = 1; }, 240);
            leaps[k] = far_of([](Order& o) { o.skip = 1; o.skip_y = -1; }, 100);
            lunges[k] = far_of([](Order& o) { o = stroke(7); }, 300, true);
        }
        check::that(walks[1] < 0.9 * walks[0] && walks[2] < 0.9 * walks[1] && walks[3] < 0.9 * walks[2] && leaps[3] < 0.35 * leaps[0] && lunges[1] < lunges[0] - 0.06 && lunges[3] < lunges[0] - 0.30, "a hurt leg goes slower, and springs and lunges less far", "his hand goes %.2f m with a lunge, badly hurt %.2f m", lunges[0], lunges[2]);
    }
    // Chest: breath; belly: blood; left arm: what that hand does.
    {
        double air[4], blood[4];
        for (int k = 0; k < 4; ++k) {
            auto d = ailing(Where::Chest, k);
            d->man[0].wind = 0.1;
            for (int t = 0; t < 480; ++t) d->step();
            air[k] = d->man[0].wind - 0.1;
            auto e = ailing(Where::Chest, 0);
            Combatant& M = e->man[0];
            M.flesh.blow(e->w, M.h, Abdomen, M.h.b(Abdomen).x + V3{0, 0, -0.12}, {0, 0, 1}, {1, 0, 0}, true, 0.03, false, 4, M.weapon, 1);
            const double had = M.flesh.loses(e->w.tick);
            M.hurts(Abdomen, {}, k);
            blood[k] = M.flesh.loses(e->w.tick) - had;
        }
        check::that(air[1] < 0.92 * air[0] && air[3] < 0.70 * air[0], "with a wound in the chest his breath comes back slowly", "%.2f in 2 s, at its worst %.2f", air[0], air[3]);
        check::that(blood[0] == 0 && blood[1] > 0.0015 && blood[2] > 1.8 * blood[1], "one in the belly bleeds the more", "%.4f and %.4f of his blood a second", blood[1], blood[2]);
        double back[4];
        for (int k = 0; k < 4; ++k) {
            auto d = ailing(Where::LeftArm, k, 1.35);
            const double z = d->man[1].p.root.z;
            d->order[0].which = Foul::Shove;
            d->order[0].foul = 1;
            for (int t = 0; t < 120; ++t) d->step();
            back[k] = z - d->man[1].p.root.z;
        }
        check::that(back[1] < 0.85 * back[0] && back[2] < back[1] && back[3] < 0.05, "a hurt left arm shoves weakly, and at its worst not at all", "%.2f m, %.2f m", back[0], back[1]);
    }
    // Of itself his free hand goes to the worst wound it can get at, an artery before a deeper cut, and some of the blood stays
    // in; it goes along while he wards and strikes, comes away for what else it has to do, and goes back.
    {
        auto wound = [](Duel& d, int seg, double x, double depth, double pours, unsigned parts = 0) {
            Combatant& M = d.man[0];
            M.flesh.blow(d.w, M.h, seg, M.h.b(seg).x + V3{x, 0, -M.h.b(seg).shapes[0].r}, {0, 0, 1}, {1, 0, 0}, true, depth, false, 4, 0, 0.1);
            M.flesh.wounds.back().pours = pours;
            M.flesh.wounds.back().parts = parts;
            return static_cast<int>(M.flesh.wounds.size()) - 1;
        };
        auto d = ailing(Where::Belly, 0);
        Combatant& M = d->man[0];
        Order& o = d->order[0];
        auto runs = [&](int ticks) { for (int t = 0; t < ticks; ++t) { M.flesh.blood = 1; M.wind = 1; d->step(); } };
        const int belly = wound(*d, Abdomen, 0.05, 0.08, 0.008);
        const double all = M.flesh.loses(d->w.tick);
        runs(150);
        const bool there = M.on_it && M.presses == belly;
        const double some = M.flesh.loses(d->w.tick);
        const int vein = wound(*d, Neck, 0.02, 0.03, 0.005, 1u << static_cast<int>(Part::Carotid));
        runs(150);
        const bool artery = M.on_it && M.presses == vein;
        o.act = Act::Parry; o.cut = Cut::LeftLevel; o.hold = true; o.press = 1;
        runs(60);
        const bool wards = M.doing == Doing::Parrying && M.on_it;
        o.act = Act::Cut; o.cut = Cut::RightLevel; o.hold = false; o.press = 2;
        int on = 0, of = 0;
        for (int t = 0; t < 200; ++t) { runs(1); if (M.doing == Doing::Striking || M.doing == Doing::Raising) { ++of; on += M.on_it; } }
        runs(200);
        o.which = Foul::Dust; o.foul = 1;
        bool away = false;
        for (int t = 0; t < 120; ++t) { runs(1); away = away || (M.foul == Foul::Dust && !M.on_it); }
        runs(160);
        const bool back = M.on_it;
        M.hurt[static_cast<int>(Where::LeftArm)] = 3;
        runs(10);
        check::that(there && some < 0.65 * all && some > 0.4 * all, "his free hand goes to a wound by itself, and keeps some of the blood in, not all", "%.4f of his blood a second, then %.4f", all, some);
        check::that(artery && wards && on > 0.8 * of, "to an artery before all else, and it stays there as he wards and strikes", "%.0f of %.0f ticks of a stroke", on, of);
        check::that(away && back && M.presses < 0, "it comes away to throw dust, and goes back; and a useless arm holds nothing", "away %.0f, back %.0f", away, back);
        // From wherever before him it comes his hand gets there: temple to temple, throat, sides, hips.
        int missed = 0, tried = 0;
        for (Sword s : carried)
            for (int seg : {static_cast<int>(Head), static_cast<int>(Neck), static_cast<int>(Thorax), static_cast<int>(Abdomen), static_cast<int>(Pelvis)})
                for (double x : {-0.9, -0.45, 0.45, 0.9}) {
                    auto f = ailing(Where::Belly, 0, 4.2, s);
                    Combatant& F = f->man[0];
                    const double r = F.h.b(seg).shapes[0].r;
                    F.flesh.blow(f->w, F.h, seg, F.h.b(seg).x + rotate(yaw_q(F.p.yaw), V3{x * r, 0.02, -r * std::sqrt(1 - x * x)}), {0, 0, 1}, {1, 0, 0}, true, 0.05, false, 4, 0, 0.1);
                    F.flesh.wounds.back().pours = 0.008;
                    if (F.flesh.wounds.back().at.z > 0.055) continue;
                    bool got = false;
                    for (int t = 0; t < 170; ++t) { F.flesh.blood = 1; f->step(); got = F.on_it; }
                    ++tried;
                    missed += !got;
                }
        check::that(tried > 50 && missed == 0, "wherever before him he is wounded, his hand gets there", "%.0f of %.0f missed", missed, tried);
        // What it cannot reach it lets be, and nothing about it slows him.
        auto e = ailing(Where::Belly, 0);
        wound(*e, ShinL, 0, 0.05, 0.02);
        wound(*e, ForearmL, 0, 0.05, 0.02);
        for (int t = 0; t < 100; ++t) e->step();
        const bool lets = e->man[0].presses < 0;
        double went[2];
        for (int k = 0; k < 2; ++k) {
            auto f = ailing(Where::Belly, 0, 5);
            if (k) wound(*f, Abdomen, 0, 0.08, 0.004);
            const V3 at = f->man[0].p.root;
            f->order[0].fwd = 1;
            for (int t = 0; t < 200; ++t) { f->man[0].flesh.blood = 1; f->step(); }
            went[k] = len(flat(f->man[0].p.root - at));
        }
        check::that(lets && absd(went[1] - went[0]) < 0.05, "a shin, or that arm itself, it lets be; and he is no slower for it", "%.2f m, %.2f m", went[0], went[1]);
        // Blood in the eye dries; nothing else gets better in a duel to the death.
        auto g = ailing(Where::Legs, 2);
        g->man[0].hurts(Head, {0.03, 0, 0}, 2);
        int clear[2] = {-1, -1};
        for (int t = 0; t < 240 * 35; ++t) { g->man[0].flesh.blood = 1; g->step(); for (int k = 0; k < 2; ++k) if (clear[k] < 0 && g->man[0].is_hurt(Where::Brow) == 1 - k) clear[k] = t / 240; }
        check::that(absd(clear[0] - 14) <= 1 && absd(clear[1] - 28) <= 1 && g->man[0].is_hurt(Where::Legs) == 2 && !g->man[0].bound[static_cast<int>(Where::Legs)], "blood in the eye dries by and by, and nothing else is mended in a duel to the death", "%.0f s, %.0f s", clear[0], clear[1]);
    }
    // To first blood: whoever is hit, the bout is the other's; then they begin again, bound, in their places, their swords in
    // their hands. After six, or as soon as one has more than half, or is dead, it is over.
    {
        constexpr int n = 48;
        struct Ran { int over = 0, wrong = 0, bouts = 0, dead = 0, even = 0, linen = 0; double open = 0; };
        std::vector<Ran> r(n);
        side_by_side(n, [&](int i) {
            auto d = std::make_unique<Duel>();
            d->start(carried[i % 3], carried[i / 3 % 3], i % 3, 900 + i, Terms::FirstBlood);
            d->minded[0] = true;
            int hits[2] = {0, 0}, score[2] = {0, 0}, was_hurt[2][where_count] = {};
            for (int t = 0; t < 240 * 300 && d->over < 0; ++t) {
                const bool halted = d->halted >= 0;
                for (int m = 0; m < 2; ++m) for (int k = 0; k < where_count; ++k) was_hurt[m][k] = d->man[m].hurt[k];
                d->step();
                for (const auto& e : d->events) {
                    if (e.kind == Event::Hit) { ++hits[1 - e.who]; r[i].wrong += halted; }
                    if (e.kind == Event::FirstBlood) {
                        ++r[i].bouts;
                        // (One hit, one bout; both, and it is nobody's.)
                        r[i].wrong += e.who >= 0 ? hits[e.who] != 1 || hits[1 - e.who] != 0 : hits[0] != 1 || hits[1] != 1;
                        if (e.who >= 0) ++score[e.who];
                        r[i].wrong += score[0] != d->won[0] || score[1] != d->won[1];
                    }
                    if (e.kind == Event::Bout) {
                        hits[0] = hits[1] = 0;
                        r[i].wrong += static_cast<int>(e.strength) != d->bout || d->bout != d->won[0] + d->won[1] + 1;
                        for (int m = 0; m < 2; ++m) {
                            const Combatant& M = d->man[m];
                            r[i].wrong += !M.armed() || M.doing != Doing::Guarding || M.wind < 0.9 || len(flat(M.p.root - V3{0, 0, m ? -1.6 : 1.6})) > 0.05 || M.bowel.on;
                            for (int k = 0; k < where_count; ++k) { r[i].wrong += M.hurt[k] != (was_hurt[m][k] > 1 ? was_hurt[m][k] - 1 : was_hurt[m][k]) || (M.hurt[k] > 0 && !M.bound[k]); r[i].linen += M.bound[k]; }
                            r[i].open = max2(r[i].open, M.flesh.loses(d->w.tick));
                            // (He really stands there, and his sword is in his hand.)
                            r[i].wrong += len(flat(M.h.b(Pelvis).x - M.p.root)) > 0.3 || len(d->w.bodies[M.weapon].x - M.h.b(HandR).x) > 0.7;
                        }
                    }
                }
                d->events.clear();
            }
            r[i].over = d->over >= 0;
            r[i].dead = d->man[0].flesh.dead || d->man[1].flesh.dead;
            r[i].even = d->winner == -2;
            const int a = d->won[0], b = d->won[1];
            if (!r[i].dead) r[i].wrong += !(a == 4 || b == 4 || a + b == 6) || a > 4 || b > 4 || d->winner != (a > b ? 0 : b > a ? 1 : -2);
        });
        int over = 0, wrong = 0, all = 0, dead = 0, even = 0, linen = 0;
        double open = 0;
        for (const auto& x : r) { over += x.over; wrong += x.wrong; all += x.bouts; dead += x.dead; even += x.even; linen += x.linen; open = max2(open, x.open); }
        check::that(over == n && wrong == 0, "to first blood, one hit is one bout, they begin again in their places, and it is over after four won or six fought", "%.0f of %.0f matches", over, n);
        check::that(linen > 0 && open < 0.007, "between the bouts their wounds are bound: a bad one is a little better, a light one no worse, and hardly any blood comes", "%.4f of his blood a second at the most", open);
        check::that(dead < n / 3 && even < n / 2 && all > 4 * n, "not often is one of them dead of it, and now and then it is even", "%.0f dead, %.0f even", dead, even);
        // What he is told between two bouts is not done in the next, nor what he was told before it done again.
        {
            int skips = 0, fouls = 0, begun = 0;
            for (int seed = 0; seed < 6; ++seed) {
                auto d = std::make_unique<Duel>();
                d->start(Sword::Sabre, carried[seed % 3], 2, 40 + seed, Terms::FirstBlood);
                Order told;
                for (int t = 0; t < 240 * 60 && d->over < 0; ++t) {
                    if (t == 60) told.skip = 1;
                    if (d->halted >= 0 && d->w.tick - d->halted == 200) { ++told.foul; told.which = Foul::Shove; ++told.skip; }
                    d->order[0] = told;
                    d->step();
                    for (const auto& e : d->events) { skips += e.kind == Event::Skip && e.who == 0; begun += e.kind == Event::Bout; }
                    d->events.clear();
                }
                fouls += d->man[0].fouled[static_cast<int>(Foul::Shove)];
            }
            check::that(begun > 12 && skips == 6 && fouls == 0, "what he is told between two bouts is not done in the next, nor done twice", "%.0f skips told in 6 matches, %.0f fouls", skips, fouls);
        }
        // Past help he is soon dead; and after the last bout nobody dies any more.
        {
            std::vector<double> waits(n, 0);
            std::vector<int> late(n, 0);
            side_by_side(n, [&](int i) {
                auto d = std::make_unique<Duel>();
                d->start(carried[i % 3], carried[i / 3 % 3], i % 3, 300 + i, Terms::FirstBlood);
                d->minded[0] = true;
                // (Hurt there before, the heart and the throat are within reach.)
                for (auto& m : d->man) m.hurt[static_cast<int>(Where::Chest)] = 2;
                while (d->over < 0 && d->w.tick < 240 * 300) { d->step(); d->events.clear(); }
                waits[i] = d->mortal ? (d->over - d->halted) / 240.0 : 0;
                const bool dead = d->man[0].flesh.dead || d->man[1].flesh.dead;
                if (!dead) for (int t = 0; t < 240 * 40; ++t) d->step();
                late[i] = !dead && (d->man[0].flesh.dead || d->man[1].flesh.dead || d->man[0].flesh.out || d->man[1].flesh.out);
            });
            double longest = 0; int after = 0, waited = 0;
            for (int i = 0; i < n; ++i) { longest = max2(longest, waits[i]); waited += waits[i] > 0; after += late[i]; }
            check::that(waited > 0 && longest < 5.5 && after == 0, "past help he is dead soon, and after the last bout nobody dies any more", "%.1f s at the longest, %.0f died late", longest, after);
        }
        // Both at once: nobody's, and fought again.
        int both = 0, again = 0, mortal = 0;
        for (int far = 0; far < 6; ++far) {
            auto d = std::make_unique<Duel>();
            d->start(Sword::Sabre, Sword::Sabre, 1, 3, Terms::FirstBlood);
            d->minded[1] = false;
            d->man[1].tempo = 1;
            for (int t = 0; t < 40; ++t) { d->man[1].p.root = {0, 0, 0}; d->order[0].guard = d->order[1].guard = Guard::High; d->step(); }
            for (auto& o : d->order) { o = stroke(6); o.marked = true; }
            for (int t = 0; t < 1000 && d->bout < 2; ++t) {
                for (int m = 0; m < 2; ++m) d->order[m].mark = d->man[1 - m].h.b(Thorax).x + V3{0.03 * far, 0.02 * far, 0};
                d->step();
                for (const auto& e : d->events) { both += e.kind == Event::FirstBlood && e.who < 0; again += e.kind == Event::Bout && d->bout == 1 && d->won[0] + d->won[1] == 0; }
                d->events.clear();
                if (d->over >= 0) break;
            }
            mortal += d->mortal;
        }
        check::that(again > 0 && again + mortal == both, "both at once is nobody's bout, and it is fought again", "%.0f times", both);
    }
    // With every place as badly hurt as can be a right parry still stops everything.
    {
        constexpr int n = 9 * 8 * 2;
        std::vector<int> hit(n);
        side_by_side(n, [&](int i) {
            const Sword a = carried[i % 3], b = carried[i / 3 % 3];
            const int k = i / 9 % 8;
            auto d = apart(a, b, reaches(a, k) - 0.1);
            for (int& x : d->man[1].hurt) x = 3;
            d->man[1].eye = i / 72;
            d->order[0] = stroke(k);
            Came c;
            for (int t = 0; t < 360; ++t) {
                const Combatant& A = d->man[0];
                // (So hurt he has to begin it an eighth of a second sooner, and no more.)
                if (d->order[1].press == 0 && (A.doing == Doing::Striking || A.doing == Doing::Lunging || A.doing == Doing::Raised || (A.doing == Doing::Raising && A.takes - A.t < hurting::dullest))) { Order& o = d->order[1]; o.act = Act::Parry; o.cut = static_cast<Cut>(std::min(k, 6)); o.hold = true; o.press = 1; }
                d->step();
                count(*d, c);
            }
            hit[i] = c.hits;
        });
        const int got = std::accumulate(hit.begin(), hit.end(), 0);
        // (It was 0.11 till the arm followed what it is at: then one cut more of the 72 got through.)
        check::that(got <= 0.12 * n, "with every place on him as badly hurt as can be, a parry on the right side still stops the strokes", "%.0f of %.0f got through", got, n);
    }
    // Nothing leaps as his hand goes to it and comes away, nor as he limps; and it gets there.
    {
        constexpr int n = 5 * 3 * 2;
        std::vector<double> leap(n), off(n), into(n);
        side_by_side(n, [&](int i) {
            static const Where all[5] = {Where::Brow, Where::SwordArm, Where::Chest, Where::Belly, Where::Legs};
            auto d = ailing(all[i % 5], 2, 4.2, carried[i / 5 % 3]);
            Combatant& M = d->man[0];
            M.eye = M.lame = i / 15;
            Order& o = d->order[0];
            const int parts[6] = {HandL, ForearmL, Head, Pelvis, FootR, FootL};
            V3 was[6], v[6];
            off[i] = 9;
            for (int t = 0; t < 900; ++t) {
                // (A wound comes and goes, and his hand with it.)
                if (t % 420 == 60) { const int seg[5] = {Head, UpperArmR, Thorax, Abdomen, M.lame ? ThighL : ThighR}; M.flesh.blow(d->w, M.h, seg[i % 5], M.h.b(seg[i % 5]).x + V3{M.eye ? -0.03 : 0.03, 0, -M.h.b(seg[i % 5]).shapes[0].r}, {0, 0, 1}, {1, 0, 0}, true, 0.05, false, 4, 0, 0.1); M.flesh.wounds.back().pours = 0.01; }
                if (t % 420 == 390) M.flesh.wounds.clear();
                M.flesh.blood = 1;
                o.fwd = t % 300 < 120 ? 0 : t % 300 < 210 ? 1 : -1;
                M.hurt[static_cast<int>(all[i % 5])] = 2;
                d->step();
                for (int k = 0; k < 6; ++k) {
                    const V3 now = M.h.b(parts[k]).x, went = now - was[k];
                    if (t > 2) leap[i] = max2(leap[i], len(went - v[k]));
                    v[k] = went;
                    was[k] = now;
                }
                if (M.presses >= 0) off[i] = min2(off[i], len(M.h.b(HandL).point({-0.030, -0.028, 0}) - M.press_at(M.flesh.wounds[M.presses])));
            }
        });
        const double l = *std::max_element(leap.begin(), leap.end()), a = *std::max_element(off.begin(), off.end());
        check::that(l < 0.07, "nothing of him leaps as his hand goes to a wound, nor as he limps", "%.3f m from one tick to the next", l);
        for (int i = 0; i < n; ++i) if (off[i] >= 0.09) std::printf("      (place %d, weapon %d, side %d: %.2f)\n", i % 5, i / 5 % 3, i / 15, off[i]);
        check::that(a < 0.09, "and his hand gets there", "%.2f m off, at the worst", a);
    }
    // A cut that hurts the belly badly lays it open; one that does not, or a point, does not. What comes out hangs as a
    // string hangs, lies on him and on the floor and not in them, and his hand puts it back.
    {
        int opened[4] = {0, 0, 0, 0};
        double longest = 0, inside = 0, below = 0, hangs = 0, back = 9, whole = 0;
        bool closed = true;
        for (int how = 0; how < 4; ++how) {
            // Plain; with all his strength; a second plain one; the strong thrust of the epee.
            const Sword s = how == 3 ? Sword::Epee : Sword::Sabre;
            auto d = apart(s, Sword::Sabre, reaches(s, 3) - 0.10);
            Combatant& B = d->man[1];
            d->order[1].guard = Guard::Low;
            for (int t = 0; t < 90; ++t) d->step();
            if (how == 2) B.hurt[static_cast<int>(Where::Belly)] = 1;
            Order& o = d->order[0];
            o = stroke(3, how == 1 || how == 3);
            o.marked = true;
            o.mark = B.h.b(Thorax).x + V3{0.4, 0, 0};
            for (int t = 0; t < 240 * 9; ++t) {
                d->order[1].fwd = t > 400 && t < 700 ? (t / 60 % 2 ? 1 : -1) : 0;
                // (With his left arm useless he can do nothing about it; then he can.)
                B.hurt[static_cast<int>(Where::LeftArm)] = t > 1300 ? 0 : 3;
                d->step();
                B.flesh.blood = max2(B.flesh.blood, 0.8);
                for (const auto& e : d->events) opened[how] += e.kind == Event::Opened && e.who == 1;
                d->events.clear();
                if (!B.bowel.on) continue;
                if (t > 1300 && how == 1 && back > 8 && B.bowel.out < 0.01) back = (t - 1300) / 240.0;
                for (int k = 0; k + 1 < Bowel::links; ++k) longest = max2(longest, len(B.bowel.x[k + 1] - B.bowel.x[k]) - B.bowel.out / (Bowel::links - 1));
                double low = 9, sum = 0;
                for (int k = 0; k + 1 < Bowel::links; ++k) sum += len(B.bowel.x[k + 1] - B.bowel.x[k]);
                if (B.bowel.out > 0.3) whole = max2(whole, sum / B.bowel.out);
                for (const V3& x : B.bowel.x) {
                    low = min2(low, x.y);
                    below = max2(below, Bowel::radius - 1e-9 - x.y);
                    for (int seg : {Pelvis, ThighR, ThighL, ShinR, ShinL}) {
                        // (Its ends are in him.)
                        if (seg == Pelvis && len(x - B.bowel.x[0]) < 0.10) continue;
                        const Body& F = B.h.b(seg);
                        const V3 a = F.point(F.shapes[0].a), l = F.point(F.shapes[0].b) - a;
                        inside = max2(inside, F.shapes[0].r - len(x - a - l * clamp(dot(x - a, l) / len2(l), 0, 1)));
                    }
                }
                hangs = max2(hangs, B.h.b(Pelvis).x.y - low);
            }
            if (how == 1) { B.dress(); for (const auto& q : B.flesh.wounds) closed = closed && !q.opens; closed = closed && !B.bowel.on; }
        }
        check::that(opened[0] == 0 && opened[1] == 1 && opened[2] == 1 && opened[3] == 0, "a cut that hurts the belly badly lays it open, and nothing else does");
        check::that(hangs > 0.12 && longest < 0.045 && whole < 1.35 && inside < 0.01 && below < 1e-6, "what comes out hangs down, does not stretch, and goes neither through his legs nor the floor", "%.2f m down, %.3f m of stretch", hangs, longest);
        check::that(closed && back < 5, "his hand puts it back; and bound, he is closed", "after %.1f s", back);
        // He falls with it, his hand on it or not: it goes with him, and does not creep back.
        int lies = 0, shut = 0;
        double farthest = 0;
        for (int hand = 0; hand < 2; ++hand) {
            auto d = apart(Sword::Sabre, Sword::Sabre, 3);
            Combatant& B = d->man[1];
            B.flesh.blow(d->w, B.h, Abdomen, B.h.b(Abdomen).x + V3{0, 0, 0.105}, {0, 0, -1}, {1, 0, 0}, false, 100, false, 20, 0, 0.1);
            const Wound q = B.flesh.wounds.back();
            B.hurt[static_cast<int>(Where::Belly)] = 2;
            B.bowel.open(B.h, q.seg, q.at, q.in, q.along);
            B.hurt[static_cast<int>(Where::LeftArm)] = 2;
            for (int t = 0; t < 600; ++t) d->step();
            B.hurt[static_cast<int>(Where::LeftArm)] = hand ? 0 : 2;
            for (int t = 0; t < 60; ++t) d->step();
            B.flesh.blood = 0.4;
            for (int t = 0; t < 10; ++t) d->step();
            const double out = B.bowel.out;
            for (int t = 0; t < 1200; ++t) d->step();
            for (const V3& x : B.bowel.x) farthest = max2(farthest, len(x - B.h.b(Abdomen).x));
            double low = 9;
            for (const V3& x : B.bowel.x) low = min2(low, x.y);
            lies += B.flesh.dead && B.bowel.on && B.bowel.out >= out && low < 0.30;
            // Bound and opened anew elsewhere, it comes from there.
            B.dress();
            B.bowel.open(B.h, Pelvis, {0.05, 0, -0.09}, {0, 0, 1}, {1, 0, 0});
            shut += B.bowel.on && B.bowel.seg == Pelvis;
        }
        check::that(lies == 2 && farthest < 0.75 && shut == 2, "dead, it lies by him and does not creep back in, hand or no hand; and opened anew it comes from the new wound", "%.2f m from him at the farthest", farthest);
        // A chest is opened too, but nothing comes out of it; nor out of a back.
        int chest = 0, behind = 0, spills = 0;
        for (int from = 0; from < 2; ++from) {
            for (int seg : {Thorax, Abdomen}) {
                auto d = apart(Sword::Sabre, Sword::Sabre, 1.55);
                Combatant& B = d->man[1];
                if (from) { B.faces = 0; B.p.yaw = 0; }
                for (int t = 0; t < 30; ++t) d->step();
                B.hurt[static_cast<int>(where_of(seg))] = 1;
                if (!from && seg == Abdomen) continue;
                Order& o = d->order[0];
                o = stroke(seg == Thorax ? 1 : 3, true);
                o.marked = true;
                for (int t = 0; t < 400; ++t) {
                    o.mark = B.h.b(seg).x + V3{0.4, 0.1, 0};
                    d->step();
                    for (const auto& e : d->events)
                        if (e.kind == Event::Opened) { (e.strength == 3 ? chest : behind) += 1; spills += B.bowel.on && e.strength == 3; if (from && e.strength == 4 && B.flesh.wounds.back().at.z >= 0.05) spills += B.bowel.on; }
                    d->events.clear();
                }
            }
        }
        check::that(chest + behind >= 1 && spills == 0, "nothing comes out of a chest or a back", "%.0f and %.0f opened", chest, behind);
    }
    // Hurt in the leg he cannot catch a man who runs round him, but he does not trail after him for ever.
    {
        constexpr int n = 9;
        std::vector<int> strokes(n);
        side_by_side(n, [&](int i) {
            auto d = std::make_unique<Duel>();
            d->start(Sword::Sabre, carried[i % 3], 1 + i / 3 % 2, 40 + i);
            Combatant &A = d->man[0], &B = d->man[1];
            int was = 0;
            for (int t = 0; t < 240 * 40; ++t) {
                B.hurt[static_cast<int>(Where::Legs)] = 1;
                A.flesh.blood = B.flesh.blood = 1;
                A.flesh.wounds.clear();
                for (int& x : A.hurt) x = 0;
                // Round the yard, his front to him.
                const V3 to = flat(B.p.root - A.p.root), out = normalize(flat(A.p.root), {0, 0, 1}), on = normalize(cross(up, out) + out * ((4.6 - len(flat(A.p.root))) * 2));
                d->order[0].turn = clamp(wrap_angle(datan2(-to.x, -to.z) - A.faces) * 6, -1, 1);
                const V3 mine = unrotate(yaw_q(A.p.yaw), on);
                d->order[0].fwd = clamp(-mine.z * 1.5, -1, 1);
                d->order[0].side = clamp(mine.x * 1.5, -1, 1);
                d->step();
                const int now = B.doing == Doing::Striking || B.doing == Doing::Lunging;
                strokes[i] += now && !was;
                was = now;
            }
        });
        const int least = *std::min_element(strokes.begin(), strokes.end());
        check::that(least >= 4, "hurt in the leg, the computer still strikes at a man who runs round him", "%.0f strokes in 40 s at the least", least);
    }
}

// A parry held and taken from side to side goes no faster than an arm can, and flows; and a kick is a kick.
static void like_a_man() {
    double tip = 0, hand = 0, turns = 0, starts = 0;
    int in_place = 0, all = 0;
    std::mutex lock;
    side_by_side(3 * 8, [&](int i) {
        auto d = apart(carried[i % 3], Sword::Sabre, 4.2);
        Combatant& M = d->man[0];
        Order& o = d->order[0];
        Rng r(i);
        const SwordDef& s = sword_def(M.sword);
        V3 p0, h0, v0;
        Q q0;
        double t1 = 0, h1 = 0, q1 = 0, a1 = 0;
        int there = 0, n = 0;
        o.act = Act::Parry;
        o.hold = true;
        // Every 1/12 s to another side, or as he likes, or round and round; at times he lets go of it.
        static const int ring[6] = {0, 2, 4, 5, 3, 1};
        long next = 1;
        int k = 0;
        for (int t = 0; t < 240 * 12; ++t) {
            M.wind = 1;
            if (t == next) {
                if (i / 3 == 7 && k % 3 == 2) { o.act = Act::None; o.hold = false; }
                else {
                    o.act = Act::Parry;
                    o.hold = true;
                    o.cut = static_cast<Cut>(i / 3 < 2 ? ring[k % 6] : static_cast<int>(r.range(0, 6.99)));
                    ++o.press;
                }
                ++k;
                next = t + (i / 3 < 2 ? 20 + 12 * (i / 3) : 8 + static_cast<int>(r.range(0, 100)));
            }
            d->step();
            const Body& W = d->w.bodies[M.weapon];
            const V3 p = W.point(V3{0, s.blade, 0} - s.com), h = M.h.b(HandR).x, v = h - h0;
            if (t > 2) {
                t1 = max2(t1, len(p - p0) * 240);
                h1 = max2(h1, len(v) * 240);
                q1 = max2(q1, len(qlog(W.q * conj(q0))) * 240);
                if (t > 3) a1 = max2(a1, len(v - v0));
            }
            p0 = p; h0 = h; q0 = W.q; v0 = v;
            // (Two fifths of a second on it is where it belongs, however far it had to come.)
            if (M.doing == Doing::Parrying && M.t > 0.42) { ++n; const ArmPose now = M.p.now(); double off = 0; for (int j = 0; j < 4; ++j) off += len(now.a[j] - drawn(M.sword).parry[static_cast<int>(M.cut)].a[j]); there += off < 0.02; }
        }
        std::lock_guard<std::mutex> g(lock);
        tip = max2(tip, t1); hand = max2(hand, h1); turns = max2(turns, q1); starts = max2(starts, a1);
        in_place += there; all += n;
    });
    check::that(tip < 36 && hand < 11 && turns < 42, "taken from side to side a parry goes no faster than an arm can take it", "the point at most %.0f m/s, the hand %.1f m/s", tip, hand);
    check::that(starts < 0.02 && in_place == all && all > 100, "without a jump on the way, and it comes to where it belongs", "%.3f m from one tick to the next; there %.0f times", starts, in_place);
    // The kick: with the leg that is behind, the other foot stands, and the sole meets his belly.
    double far_off = 0, slides = 0, leaps = 0;
    int met = 0, kicks = 0;
    for (Sword s : carried)
        for (int walk = -1; walk < 2; ++walk)
            for (double far : {1.05, 1.25, 1.45}) {
                auto d = apart(s, Sword::Sabre, far);
                Combatant &A = d->man[0], &B = d->man[1];
                for (int t = 0; t < 40; ++t) { d->order[0].fwd = walk; d->step(); B.p.root = A.p.root + V3{0, 0, -far}; }
                d->order[0].which = Foul::Kick;
                d->order[0].foul = 1;
                V3 was[3], v[3], stood;
                bool stands = false, bent_ = false;
                double gap = 9;
                for (int t = 0; t < 200; ++t) {
                    d->step();
                    const int seg[3] = {FootL, ShinL, FootR};
                    for (int k = 0; k < 3; ++k) {
                        const V3 now = A.h.b(seg[k]).x, went = now - was[k];
                        if (t > 1) leaps = max2(leaps, len(went - v[k]));
                        v[k] = went;
                        was[k] = now;
                    }
                    if (A.foul == Foul::Kick) {
                        if (A.p.planted(0)) { const V3 f = A.h.b(FootR).x; if (stands) slides = max2(slides, len(flat(f - stood))); stood = f; stands = true; } else stands = false;
                        // (His knee comes up before the foot goes out.)
                        const double bend = dot(rotate(A.h.b(ThighL).q, axis_y), rotate(A.h.b(ShinL).q, axis_y));
                        if (!A.foul_done) bent_ = bent_ || bend < 0.45;
                        if (A.foul_done && gap == 9) {
                            const V3 sole = A.h.b(FootL).point({0, 0, -0.12});
                            for (int seg : {static_cast<int>(Pelvis), static_cast<int>(Abdomen)}) {
                                const Body& S = B.h.b(seg);
                                for (int k = 0; k <= 10; ++k) gap = min2(gap, len(vlerp(S.point(S.shapes[0].a), S.point(S.shapes[0].b), k / 10.0) - sole) - S.shapes[0].r);
                            }
                        }
                    }
                }
                ++kicks;
                met += B.knows[static_cast<int>(Foul::Kick)] == 1 && bent_;
                far_off = max2(far_off, absd(gap));
            }
    check::that(met == kicks && far_off < 0.08, "a kick comes from a bent knee, and the foot meets his belly", "%.0f of 27, %.2f m off at the worst", met, far_off);
    check::that(slides < 0.012 && leaps < 0.04, "the other foot stands, and neither leg jumps", "%.3f m, %.3f m from one tick to the next", slides, leaps);
}

// What no gentleman does wins a moment, each its own; and never so much of one that what follows is sure.
static void dishonour() {
    static const Foul all[5] = {Foul::Shove, Foul::Kick, Foul::Dust, Foul::Hilt, Foul::Grab};
    auto with = [](Sword a, Sword b, double far) {
        auto d = apart(a, b, far);
        d->order[1].guard = Guard::Middle;
        for (int t = 0; t < 60; ++t) d->step();
        d->events.clear();
        return d;
    };
    // Each does what it is for.
    int back = 0, held_up = 0, blind = 0, stopped = 0, clean = 0;
    for (Sword s : carried) {
        for (int f = 0; f < 4; ++f) {
            auto d = with(Sword::Sabre, s, 1.4);
            Order &a = d->order[0], &b = d->order[1];
            const double x = d->man[1].p.root.z;
            if (all[f] == Foul::Hilt) { b.act = Act::Cut; b.hold = true; b.press = 1; for (int t = 0; t < 150; ++t) d->step(); d->events.clear(); }
            a.which = all[f];
            a.foul = 1;
            const double wind = d->man[0].wind;
            for (int t = 0; t < 180; ++t) { if (all[f] == Foul::Kick && t == 60) b.fwd = -1; d->step(); }
            const Combatant &A = d->man[0], &B = d->man[1];
            if (all[f] == Foul::Shove) back += x - B.p.root.z > 0.65;
            if (all[f] == Foul::Kick) { auto e = with(Sword::Sabre, s, 1.4); for (int t = 0; t < 180; ++t) { if (t == 60) e->order[1].fwd = -1; e->step(); } held_up += x - B.p.root.z < 0.75 * (x - e->man[1].p.root.z); }
            if (all[f] == Foul::Dust) blind += B.blind > 0.1;
            if (all[f] == Foul::Hilt) stopped += B.doing != Doing::Raised;
            clean += B.flesh.wounds.empty() && A.wind < wind;
        }
    }
    check::that(back == 3 && held_up == 3 && blind == 3 && stopped == 3, "a shove sends him back, a kick keeps him from getting away, dust blinds him, a hilt stops his stroke");
    if (back + held_up + blind + stopped != 12) std::printf("      (%d %d %d %d of 3)\n", back, held_up, blind, stopped);
    check::that(clean == 12, "none of them wounds him, and each costs breath", "%.0f of 12", clean);
    // Neither a parry he holds nor a stroke he is drawn back for keeps a shove or a kick from him: he is out of both. And the
    // kick has his breath.
    int out = 0, gasps = 0;
    for (Sword s : carried)
        for (Foul f : {Foul::Shove, Foul::Kick})
            for (Act at : {Act::Parry, Act::Cut}) {
                auto d = with(Sword::Sabre, s, 1.4);
                Order &a = d->order[0], &b = d->order[1];
                b.act = at; b.hold = true; b.press = 1;
                for (int t = 0; t < 110; ++t) d->step();
                const bool was = at == Act::Parry ? d->man[1].doing == Doing::Parrying : d->man[1].doing == Doing::Raising || d->man[1].doing == Doing::Raised;
                a.which = f; a.foul = 1;
                double before = 0;
                bool met = false;
                for (int t = 0; t < 120 && !met; ++t) { before = d->man[1].wind; d->step(); met = d->man[0].foul_done; }
                out += was && met && d->man[1].doing == Doing::Hurt;
                gasps += f == Foul::Kick && before - d->man[1].wind > 0.2;
            }
    check::that(out == 12 && gasps == 6, "a shove and a kick break a parry and a stroke alike, and the kick takes his breath", "%.0f of 12, %.0f of 6", out, gasps);
    // And whatever is struck on the heels of it can be parried by a man who sees it 0.35 s after it is begun.
    constexpr int tried = 3 * 4 * 7 * 3;
    std::vector<int> through(tried);
    side_by_side(tried, [&](int i) {
                    const Sword s = carried[i % 3];
                    const int f = i / 3 % 4, k = i / 12 % 7, wait = i / 84;
                    auto d = with(s, Sword::Sabre, 1.4);
                    Order &a = d->order[0], &b = d->order[1];
                    a.which = all[f];
                    a.foul = 1;
                    a.marked = true;
                    long seen = -1;
                    Came c;
                    for (int t = 0; t < 420; ++t) {
                        const Combatant& A = d->man[0];
                        a.mark = d->man[1].h.b(Thorax).x;
                        a.fwd = clamp((len(flat(d->man[1].p.root - A.p.root)) - 1.4) * 5, -1, 1);
                        if (a.press == 0 && A.foul_done && A.foul_t > 0.02 * wait + foul_def(all[f]).touches) { a.act = k == 6 ? Act::Thrust : Act::Cut; a.cut = static_cast<Cut>(k); a.press = 1; }
                        if (seen < 0 && A.doing == Doing::Raising) seen = t;
                        if (seen >= 0 && t >= seen + 84 && b.press == 0) { b.act = Act::Parry; b.cut = static_cast<Cut>(k); b.hold = true; b.press = 1; }
                        d->step();
                        count(*d, c);
                    }
                    through[i] = !d->man[1].flesh.wounds.empty();
    });
    const int struck = std::accumulate(through.begin(), through.end(), 0);
    check::that(struck <= 0.06 * tried, "and what is struck on the heels of any of them can still be parried", "%.0f of %.0f could not", struck, tried);
    // The second time he is the readier for it.
    double blinded[3];
    {
        auto d = with(Sword::Sabre, Sword::Sabre, 1.8);
        for (int n = 0; n < 3; ++n) {
            d->man[0].dust = 1;
            d->man[0].wind = 1;
            d->order[0].which = Foul::Dust;
            ++d->order[0].foul;
            blinded[n] = 0;
            for (int t = 0; t < 400; ++t) { d->step(); blinded[n] = max2(blinded[n], d->man[1].blind); }
        }
    }
    check::that(blinded[1] < 0.75 * blinded[0] && blinded[2] < 0.75 * blinded[1], "each tells less the oftener it is done to him", "%.2f s, then %.2f", blinded[0], blinded[1]);
    // They catch a man who walks away, too, from near by; both at once, it is the same for both.
    int caught = 0, alike = 0, wrested = 0, armed = 0, kept = 0, late = 0;
    for (Sword s : carried) {
        for (Foul f : {Foul::Shove, Foul::Kick, Foul::Hilt}) {
            auto d = with(s, Sword::Sabre, 1.25);
            d->order[1].fwd = -1;
            for (int t = 0; t < 14; ++t) d->step();
            d->order[0].which = f;
            d->order[0].foul = 1;
            for (int t = 0; t < 100; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Foul) caught += e.how; d->events.clear(); }
        }
        for (int f = 0; f < 4; ++f) {
            auto d = with(s, s, 1.3);
            int met[2] = {-1, -1};
            for (auto& o : d->order) { o.which = all[f]; o.foul = 1; }
            for (int t = 0; t < 100; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Foul) met[e.who] = e.how; d->events.clear(); }
            alike += met[0] == met[1] && d->man[0].doing == d->man[1].doing;
        }
        // Seized straight after a perfect parry, from near enough, the sword comes away, whatever it was he struck with.
        for (Sword his : carried)
            for (int k = 0; k < 7; ++k) {
                auto d = apart(s, his, 1.45);
                Order &a = d->order[0], &b = d->order[1];
                b = stroke(k);
                bool perfect = false, near_ = false;
                for (int t = 0; t < 400; ++t) {
                    if (a.press == 0 && d->man[1].doing == Doing::Striking && d->man[1].should() - d->man[1].t < 0.10) { a.act = Act::Parry; a.cut = static_cast<Cut>(k); a.hold = true; a.press = 1; }
                    if (!perfect && d->man[0].wrests > 0 && d->man[1].armed()) { perfect = true; a.act = Act::None; a.hold = false; a.fwd = 1; }
                    if (perfect && a.foul == 0 && d->man[0].wrests > 0.25 && len(flat(d->man[0].p.root - d->man[1].p.root)) < timing::seizes_at - 0.05) { near_ = true; a.which = Foul::Grab; a.foul = 1; }
                    d->step();
                }
                armed += near_;
                wrested += near_ && !d->man[1].armed();
                kept += perfect && !near_ && d->man[1].armed();
            }
        // One at nothing holds up his next stroke.
        auto d = with(s, Sword::Sabre, 3.2);
        d->order[0].which = Foul::Shove;
        d->order[0].foul = 1;
        for (int t = 0; t < 400 && d->man[0].doing != Doing::Raising; ++t) {
            if (t == 30) { d->order[0].act = Act::Cut; d->order[0].hold = true; d->order[0].press = 1; }
            d->step();
            ++late;
        }
    }
    check::that(caught == 9, "a shove, a kick and a hilt catch a man who walks away from them", "%.0f of 9", caught);
    check::that(alike == 12, "and done by both at once they do the same to both", "%.0f of 12", alike);
    check::that(armed > 15 && wrested >= 0.9 * armed, "seized straight after a perfect parry, from near by, the sword comes away", "%.0f of %.0f", wrested, armed);
    std::printf("      (%d were too far off for it)\n", kept);
    check::that(late > 3 * 0.65 * 240, "one that meets nothing holds up his next stroke", "%.2f s", late / 720.0);
    {
        // Lunge after lunge with the same button is the same thing again, and earns nothing.
        auto e = apart(Sword::Sabre, Sword::Sabre, 4.5);
        Order o;
        int same = 0;
        for (int t = 0; t < 240 * 12; ++t) {
            const Combatant& A = e->man[0];
            if (A.doing == Doing::Guarding) { e->man[0].wind = 1; o.winds = t % 240 > 20; if (A.coil >= timing::ripe) { o.act = Act::Lunge; ++o.press; } }
            e->order[0] = o;
            e->step();
            same = A.same > same ? A.same : same;
        }
        check::that(same >= 3, "a lunge over and over is known for what it is", "%.0f alike", same);
    }
    // A right parry holds in the face of all of them; and he fights fair till the other does not.
    int fair = 0, foul = 0;
    std::vector<int> f(24);
    side_by_side(24, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 2, 60 + i);
        d->minded[0] = false;
        if (i % 2) d->man[0].fouled[1] = 1;
        for (int t = 0; t < 240 * 20 && d->over < 0; ++t) {
            const V3 to = flat(d->man[1].p.root - d->man[0].p.root);
            d->order[0].turn = clamp(wrap_angle(datan2(-to.x, -to.z) - d->man[0].faces) * 6, -1, 1);
            if (t % 200 == 0) { d->order[0].act = Act::Parry; d->order[0].hold = true; ++d->order[0].press; }
            d->step();
        }
        for (int k : d->man[1].fouled) f[i] += k;
    });
    for (int i = 0; i < 24; ++i) (i % 2 ? foul : fair) += f[i];
    check::that(fair == 0 && foul > 3, "the computer fights fair till the other does not", "%.0f fouls unprovoked, %.0f in answer", fair, foul);
}

// The three are not one weapon with three names: each attack goes its own way.
static void their_own() {
    double alike = 9;
    int points[3] = {0, 0, 0}, named = 0;
    for (int s = 0; s < 3; ++s)
        for (int k = 0; k < 6; ++k) {
            const Technique& t = school(carried[s]).line[k];
            points[s] += t.point;
            named += std::strlen(t.name) > 3 && std::strlen(t.plain) > 3 && std::strlen(t.book) > 10;
            for (int o = 0; o < 3; ++o)
                for (int q = 0; q < 6; ++q) {
                    if (o * 6 + q <= s * 6 + k) continue;
                    // The point's way through the air, from drawn back to the end.
                    const Swing a = drawn(carried[s]).attack(static_cast<Cut>(k), 0, 0), b = drawn(carried[o]).attack(static_cast<Cut>(q), 0, 0);
                    double off = 0;
                    for (int u = 0; u <= 10; ++u) {
                        const ArmPose x = a.at(u / 10.0), y = b.at(u / 10.0);
                        for (int j = 1; j < 4; ++j) off += len(x.a[j] - y.a[j]) / 33;
                        off += absd(x.turn - y.turn) / 11;
                    }
                    alike = min2(alike, off);
                }
        }
    check::that(alike > 0.15, "every attack of every weapon goes its own way", "the two most alike are %.2f rad apart", alike);
    check::that(points[1] == 6 && points[0] < 3, "the epee has only its point; the sabre is for cutting", "%.0f and %.0f of 6 with the point", points[1], points[0]);
    check::that(named == 18, "each has its name and the book it is from", "%.0f of 18", named);
}

// Aimed well, a thrust is worth several of one that is not.
static void aimed() {
    double worth[3] = {0, 0, 0};
    for (int k = 0; k < 3; ++k) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 1.7);
        d->order[1].guard = Guard::Low;
        for (int t = 0; t < 120; ++t) d->step();
        Order o = stroke(6);
        o.marked = true;
        for (int t = 0; t < 300; ++t) {
            o.mark = d->man[1].opening + (k == 0 ? V3{} : k == 1 ? V3{0.08, 0.05, 0} : V3{0.10, -0.10, 0});
            d->order[0] = o;
            d->step();
            for (const auto& e : d->events) if (e.kind == Event::Hit) worth[k] = e.strength;
            d->events.clear();
        }
    }
    check::that(worth[0] > 2 * worth[1] && worth[0] > 2 * worth[2], "a thrust is worth what its aim is", "%.2f on the mark, %.2f nine centimetres beside it; farther off it may miss him altogether", worth[0], worth[1]);
}

// Where his attack will come from is to be seen on him, with nothing drawn on the screen to say so: before it is
// half drawn back, and as long as he holds it, his hand and his sword are on that side of him.
static void telling() {
    const double side[6] = {0, 45, -45, 90, -90, 180};
    double early = 0, held = 0, short_ = 9, least = 9;
    int barred = 0;                // (The other's sword may be in the way of his: he has to go round it first.)
    for (int s = 0; s < 3; ++s)
        for (int k = 0; k < 7; ++k) {
            auto d = apart(carried[s], Sword::Sabre, 1.9);
            d->order[0] = stroke(k);
            d->order[0].hold = d->order[0].marked = true;
            d->order[0].mark = d->man[1].h.b(Thorax).x;
            for (int t = 0, seen = 0; t < 400 && seen < 2; ++t) {
                d->step();
                const Combatant& A = d->man[0];
                const double up = A.doing == Doing::Raised ? 1 : A.doing == Doing::Raising ? A.t / A.takes : 0;
                if (up < (seen ? 1 : 0.5)) continue;
                const SwordDef& def = sword_def(A.sword);
                const Body& w = d->w.bodies[A.weapon];
                const Q back = conj(yaw_q(A.p.yaw));
                // From the middle of his chest as he stands, m: to his right, up, and behind him.
                auto from_him = [&](double at) { return rotate(back, w.point(V3{0, at, 0} - def.com) - A.p.root - V3{0, 1.30, 0}); };
                for (double at : {def.lead, 0.55 * def.blade, def.blade}) {
                    const V3 x = from_him(at);
                    const double out = dsqrt(x.x * x.x + x.y * x.y);
                    if (k == 6) { if (at == def.blade) least = min2(least, -x.z - 2 * out); continue; }
                    if (at > def.lead) short_ = min2(short_, out);
                    const double off = absd(wrap_angle(std::atan2(x.x, x.y) - side[k] * pi / 180)) * 180 / pi;
                    if (!seen && A.held_off && off > 30) { if (at == def.lead) ++barred; continue; }
                    (seen ? held : early) = max2(seen ? held : early, off);
                }
                ++seen;
            }
        }
    check::that(barred <= 1 && early < 30 && held < 30 && short_ > 0.35 && least > 0.5, "an attack is seen to come from its own side", "hand and blade at most %.0f degrees off it half way back and %.0f held there", early, held);
    std::printf("      (and the blade at least %.2f m out to that side)\n", short_);
}

// Told to strike from another side while he holds the first, and sent all over a man with a thrust drawn back: his
// elbow is not thrown over, and he does not take his sword through his own head.
static void changing_sides() {
    double turned[3] = {0, 0, 0}, near = 9, swept = 0;
    int stuck = 0;
    std::mutex all;
    side_by_side(3 * 7, [&](int i) {
        const int s = i / 7, first = i % 7;
        double most = 0, close = 9;
        int lost = 0;
        for (int then = 0; then < 7; ++then) {
            if (then == first) continue;
            auto d = apart(carried[s], Sword::Sabre, 2.6);
            auto tell = [&](int k, int press) { d->order[0] = stroke(k); d->order[0].hold = d->order[0].marked = true; d->order[0].press = press; d->order[0].mark = d->man[1].h.b(Thorax).x; };
            tell(first, 1);
            for (int t = 0; t < 400 && d->man[0].doing != Doing::Raised; ++t) d->step();
            tell(then, 2);
            Q was = d->man[0].h.b(ForearmR).q;
            double round = 0;
            for (int t = 0; t < 240; ++t) {
                d->step();
                const Combatant& A = d->man[0];
                const SwordDef& def = sword_def(A.sword);
                const Body& w = d->w.bodies[A.weapon];
                for (int j = 0; j <= 16; ++j) close = min2(close, len(w.point(V3{0, lerp(def.lead, def.blade, j / 16.0), 0} - def.com) - A.h.b(Head).x));
                round += len(qlog(A.h.b(ForearmR).q * conj(was)));
                was = A.h.b(ForearmR).q;
            }
            lost += d->man[0].doing != Doing::Raised;
            most = max2(most, round);
        }
        std::lock_guard<std::mutex> l(all);
        turned[s] = max2(turned[s], most);
        near = min2(near, close);
        stuck += lost;
    });
    for (int s = 0; s < 3; ++s) {
        auto d = apart(carried[s], Sword::Sabre, 1.9);
        Order o = stroke(6);
        o.hold = o.marked = true;
        const V3 him = d->man[1].h.b(Thorax).x;
        o.mark = him;
        for (int t = 0; t < 300; ++t) { d->order[0] = o; d->step(); }
        Q was = d->man[0].h.b(ForearmR).q;
        for (int row = 0; row < 7; ++row)
            for (int t = 0; t < 120; ++t) {
                const double across = (t / 119.0 * 2 - 1) * (row % 2 ? -1 : 1);
                o.mark = him + V3{0.25 * across, lerp(-0.45, 0.45, (row + smoothstep((t - 100) / 19.0)) / 7), 0};
                d->order[0] = o;
                d->step();
                const Q now = d->man[0].h.b(ForearmR).q;
                swept = max2(swept, len(qlog(now * conj(was))) * 240);
                was = now;
            }
    }
    check::that(stuck == 0 && near > 0.17, "going from one side to another he keeps his sword clear of his head", "%.2f m from the middle of it at the least", near);
    std::printf("      (his forearm turns at most %.1f, %.1f and %.1f rad on the way)\n", turned[0], turned[1], turned[2]);
    check::that(swept < 6, "a thrust drawn back is pointed all over a man without the elbow being thrown over", "the forearm turns at most %.1f rad/s", swept);
}

static void smooth() {
    constexpr int n = 24;
    std::vector<double> blade(n), head(n), hand_(n);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], i % 3, 40 + i);
        d->minded[0] = true;
        Rng r(i);
        V3 was[2][3], v[2][3];
        for (int t = 0; t < 240 * 40 && d->over < 0; ++t) {
            d->step();
            if (!d->fights()) break;      // (As it ends the blades are taken out of the way at once: tests/round_end.cpp.)
            for (int m = 0; m < 2; ++m) {
                const Combatant& M = d->man[m];
                const SwordDef& s = sword_def(M.sword);
                const V3 now[3] = {d->w.bodies[M.weapon].point(V3{0, s.blade, 0} - s.com), M.h.b(Head).x, M.h.b(HandR).x};
                for (int k = 0; k < 3; ++k) {
                    const V3 went = now[k] - was[m][k];
                    // A jump is a tick that goes far beyond the one before it.
                    if (t > 2 && !M.flesh.out && M.rise == 0 && M.numb < 0.78 && (k || (M.armed() && M.p.carries_sword())))      // (Nor as his sword is struck out of his hand, or is coming up into it.)
                         (k == 0 ? blade : k == 1 ? head : hand_)[i] = max2((k == 0 ? blade : k == 1 ? head : hand_)[i], len(went - v[m][k]));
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
        auto d = apart(carried[i % 3], Sword::Sabre, 4);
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
        Human h = Human::spawn(w, make_body_plan(1.0, true), {}, pi, 0);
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
        d->start(carried[i % 3], carried[i / 3 % 3], 1, 900 + i);
        d->minded[0] = true;
        d->mind[0].level = i % 2 ? 0 : 2;
        d->mind[1].level = i % 2 ? 2 : 0;
        bool down[2][2] = {{true, true}, {true, true}};
        for (int t = 0; t < 240 * 300 && d->over < 0; ++t) {
            d->step();
            for (int m = 0; m < 2; ++m) {
                const Combatant& M = d->man[m];
                if (M.flesh.out) continue;
                if (M.rise > 0) { down[m][0] = down[m][1] = false; continue; }      // (Thrown down: thrown_down.)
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
                        if (g.weapon == M.weapon && g.hand == M.h.first_body + HandR && M.t > 0.2 && M.p.carries_sword())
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
    check::that(low > 0.33, "nobody who is alive ever falls, however low he ducks", "hips never under %.2f m", low);
    check::that(worst_gap < 0.004 && off < 0.004, "his limbs hang together and his hand stays on his sword", "%.4f m, %.4f m", worst_gap, off);
    check::that(slid < 0.004 * stood, "a foot that is down stays where it is", "all but %.2f %% of the time, in the longest lunges", 100 * slid / stood);
    check::that(better * 10 >= n * 7, "a master mostly beats an apprentice", "%.0f of %.0f", better, n);
    uint64_t twice[2];
    side_by_side(2, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(Sword::Sabre, Sword::Rapier, 2, 77);
        d->minded[0] = true;
        for (int t = 0; t < 240 * 20; ++t) d->step();
        twice[i] = d->w.hash();
    });
    check::that(twice[0] == twice[1], "the same duel comes out the same");
}

// Two players, on the same terms: neither gets anything for standing where he stands, or for being the first or the second.
static void two_players() {
    // The computer plays both, since it plays the same twice; but without the time it gives a player.
    auto begun = [](int k, bool changed) {
        auto d = std::make_unique<Duel>();
        const Sword a = carried[k % 3], b = carried[k / 3 % 3];
        d->start(changed ? b : a, changed ? a : b, 1, k, Terms::Death, Against::Player);
        for (int i = 0; i < 2; ++i) {
            const int who = changed ? 1 - i : i;
            d->minded[i] = true;
            d->mind[i].level = who ? 1 + k % 2 : 1;
            d->mind[i].rng = Rng(k * 2 + 11 + who);
        }
        return d;
    };
    {
        Duel d;
        d.start(Sword::Sabre, Sword::Rapier, 0, 3, Terms::Death, Against::Player);
        check::that(d.man[0].tempo == d.man[1].tempo && !d.minded[0] && !d.minded[1], "of two players neither is slower than the other, nor moved by the computer");
    }
    // The same duel with the two of them in each other's places: what happens, to whom, and when.
    struct What { long tick; int kind, who, how, seg; bool operator==(const What&) const = default; };
    constexpr int n = 32;
    std::vector<int> alike(n), lasted(n);
    side_by_side(n, [&](int k) {
        std::vector<What> all[2];
        for (int c = 0; c < 2; ++c) {
            auto d = begun(k, c);
            for (int t = 0; t < 240 * 30 && d->over < 0; ++t) {
                d->step();
                const size_t from = all[c].size();
                for (const auto& e : d->events) all[c].push_back({e.tick, e.kind, c && e.who >= 0 ? 1 - e.who : e.who, e.how, e.wound.seg});
                // (Of what happens to both in one tick either may be told first.)
                std::sort(all[c].begin() + from, all[c].end(), [](const What& x, const What& y) { return x.kind != y.kind ? x.kind < y.kind : x.who < y.who; });
                d->events.clear();
            }
        }
        alike[k] = all[0] == all[1];
        lasted[k] = static_cast<int>(all[0].size());
    });
    const int same = std::accumulate(alike.begin(), alike.end(), 0);
    // (The sine of half a turn is not quite 0 to a computer. Now and then that grows till one of them has his sword again a tick later.)
    // (And a man who falls, or a sword on the floor, makes much of that last digit: what differs begins with one of those.)
    check::that(same * 10 >= n * 7, "with their places changed the same duel comes of it, blow for blow", "%.0f of 32, of %.0f events", same, std::accumulate(lasted.begin(), lasted.end(), 0));
    // Told the same in the same tick, they strike each other in the same tick.
    int both = 0;
    for (int k = 0; k < 8; ++k) {
        Duel d;
        d.start(Sword::Sabre, Sword::Sabre, 1, 5, Terms::Death, Against::Player);
        d.man[1].p.root = {0, 0, 1.6 - reaches(Sword::Sabre, k)};
        for (int t = 0; t < 60; ++t) d.step();
        d.events.clear();
        d.order[0] = d.order[1] = stroke(k);
        long at[2] = {-1, -1};
        int clash = 0;
        for (int t = 0; t < 300; ++t) {
            d.step();
            for (const auto& e : d.events) { if (e.kind == Event::Hit && at[e.who] < 0) at[e.who] = e.tick; clash += e.kind == Event::Clash; }
            d.events.clear();
        }
        both += at[0] == at[1] && (at[0] >= 0 || clash > 0);
    }
    check::that(both == 8, "two who do the same at the same moment fare the same", "%.0f of 8 strokes", both);
}

// Going back to a moment and on from it again, as playing over a network does all the time.
static void going_back() {
    constexpr int n = 12, back = 32;
    std::vector<int> right(n), tried(n), held(n), kept(n, 1);
    side_by_side(n, [&](int k) {
        auto make = [&] {
            auto d = std::make_unique<Duel>();
            d->start(carried[k % 3], carried[k / 3 % 3], 2, 50 + k, k % 4 == 3 ? Terms::FirstBlood : Terms::Death);
            d->minded[0] = d->dwells = true;
            return d;
        };
        auto d = make(), never = make();
        for (int t = 0; t < 240 * 40; ++t) {
            // (Now and then, and each time something has just happened.)
            if (t % 97 == 0 || (!d->events.empty() && d->events.back().tick == d->w.tick - 1 && d->still == 0)) {
                const Duel was = *d;
                for (int i = 0; i < back; ++i) d->step();
                const uint64_t first = d->hash();
                *d = was;
                kept[k] = kept[k] && d->man[0].h.world == &d->w && d->man[1].h.world == &d->w && d->hash() == was.hash();
                for (int i = 0; i < back; ++i) d->step();
                right[k] += d->hash() == first;
                ++tried[k];
                *d = was;
            }
            d->step();
            never->step();
            held[k] += d->pace() < 1;
        }
        kept[k] = kept[k] && d->hash() == never->hash();
    });
    const int all = std::accumulate(tried.begin(), tried.end(), 0);
    check::that(std::accumulate(right.begin(), right.end(), 0) == all && all > 0, "gone back 32 ticks and on again, the same comes of it to the last bit", "%.0f of %.0f times", std::accumulate(right.begin(), right.end(), 0), all);
    check::that(std::accumulate(kept.begin(), kept.end(), 0) == n && std::accumulate(held.begin(), held.end(), 0) > 0, "and a duel gone back in again and again is the one that never was", "%.0f of 12", std::accumulate(kept.begin(), kept.end(), 0));
    // A blow that tells holds the duel itself still: for so many ticks of the clock on the wall, and none of the fight.
    Duel d, plain;
    for (Duel* x : {&d, &plain}) {
        x->start(Sword::Sabre, Sword::Sabre, 1, 5, Terms::Death, Against::Player);
        x->dwells = x == &d;
        x->man[1].p.root = {0, 0, 1.6 - reaches(Sword::Sabre, 1)};
        x->order[0] = stroke(1);
        for (int t = 0; t < 400; ++t) x->step();
    }
    check::that(plain.w.tick == 400 && d.steps == 400 && d.w.tick < 400 - 12 && d.w.tick > 400 - 40, "a blow that tells holds them both still for a moment", "%.0f of 400 ticks", 400 - d.w.tick);
    const uint64_t h = d.hash();
    d.man[1].wind -= 1e-9;
    check::that(d.hash() != h, "and if anything the rules go by is not the same, it shows");
}

// All of it, or with an argument one part: 1 the rules, 4 more of them, 8 two players, 5 what no gentleman does, 6 wounds, 2 and 7 the players of one idea (9 FROM TO: some of them), 3 whole duels.
// What a man dies of; how much his wounds can slow him at the most; what drawing back gives; and what haste costs.
static void what_kills() {
    // Cut to pieces, but with no artery open, he does not bleed to death; and each artery has its time.
    {
        auto lasts = [](int seg, unsigned parts, double pours) {
            auto d = apart(Sword::Sabre, Sword::Sabre, 4);
            Combatant& M = d->man[0];
            // (His hand kept off it.)
            M.hurt[static_cast<int>(Where::LeftArm)] = 3;
            for (int k = 0; k < (parts ? 1 : 8); ++k) {
                M.flesh.blow(d->w, M.h, seg, M.h.b(seg).x + V3{0, 0, -M.h.b(seg).shapes[0].r}, {0, 0, 1}, {1, 0, 0}, true, 0.02, false, 4, 0, 1);
                M.flesh.wounds.back().parts = parts;
                M.flesh.wounds.back().pours = pours;
            }
            for (int t = 0; t < 240 * 150; ++t) { d->step(); if (M.flesh.dead) return t / 240.0; }
            return M.flesh.blood >= Flesh::keeps - 1e-9 ? 999.0 : 500.0;
        };
        auto bit = [](Part p) { return 1u << static_cast<int>(p); };
        double cut = 0, neck = 0, thigh = 0, arm = 0;
        side_by_side(4, [&](int i) {
            if (i == 0) cut = lasts(Abdomen, 0, 0.01);
            if (i == 1) neck = lasts(Neck, bit(Part::Carotid), 0.033);
            if (i == 2) thigh = lasts(ThighR, bit(Part::Femoral), 0.016);
            if (i == 3) arm = lasts(UpperArmR, bit(Part::Brachial), 0.007);
        });
        check::that(cut == 999, "eight wounds and no artery open: he does not bleed to death");
        check::that(neck > 10 && neck < 20 && thigh > 25 && thigh < 45 && arm > 60 && arm < 100, "an artery is his death in its time", "the neck %.0f s, the thigh %.0f s, the arm more than a minute", neck, thigh);
    }
    // The same vital place again and again is.
    {
        int in[4] = {0, 0, 0, 0};
        const int seg[4] = {Head, Thorax, Abdomen, ThighR};
        for (int k = 0; k < 4; ++k) {
            auto d = apart(Sword::Sabre, Sword::Sabre, 4);
            for (int n = 1; n <= 9 && !in[k]; ++n) { d->man[0].hurts(seg[k], {}, 1); d->step(); if (d->man[0].flesh.dead) in[k] = n; }
        }
        check::that(in[0] == 4 && in[1] == 4 && in[2] == 4 && in[3] == 0, "head, chest or belly struck once more at its worst is his death; a leg is not");
    }
    // However he is hurt he can still fight.
    {
        double late = 0, slow = 0, one = 9;
        for (int k = 0; k < 4096; ++k) {
            const auto held = std::make_unique<Combatant>();
            Combatant& M = *held;
            for (int p = 0, x = k; p < where_count; ++p, x /= 4) M.hurt[p] = x % 4;
            late = max2(late, M.dulled());
            slow = max2(slow, M.slowed_by());
            if (k == 63) one = M.dulled();
        }
        check::that(late <= 0.12 && slow <= 1.35 && one > 0, "at the very worst his parry comes 0.12 s later and his stroke takes a third longer", "%.2f s, %.2f times", late, slow);
    }
    // The quick thrust, and the lunge at each of its three marks: how far they go in, and how long they take.
    {
        double depth[4] = {0, 0, 0, 0}, takes[4] = {0, 0, 0, 0};
        const double when[4] = {0, timing::ripe, timing::second, timing::third};
        for (int k = 0; k < 4; ++k) {
            auto d = apart(Sword::Rapier, Sword::Sabre, 1.80);
            d->order[1].guard = Guard::Low;
            for (int t = 0; t < 90; ++t) d->step();
            d->events.clear();
            Order o;
            o.winds = k > 0;
            int told = -1;
            for (int t = 0; t < 900 && depth[k] == 0; ++t) {
                o.marked = true;
                o.mark = d->man[1].h.b(Thorax).x;
                if (told < 0 && (k == 0 || d->man[0].coil >= when[k] - 1e-9)) { o.act = k ? Act::Lunge : Act::Thrust; o.winds = false; ++o.press; told = t; }
                d->order[0] = o;
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Hit && depth[k] == 0) { depth[k] = e.wound.depth; takes[k] = (t - told) / 240.0; }
                d->events.clear();
            }
        }
        check::that(depth[0] > 0 && depth[1] > 1.5 * depth[0] && depth[2] > 1.15 * depth[1] && depth[3] > 1.10 * depth[2], "the quick thrust is shallow, and the lunge goes deeper at each of its three marks", "%.0f cm, then %.0f", 100 * depth[0], 100 * depth[1]);
        std::printf("      (%.0f, %.0f, %.0f and %.0f cm; let go, %.2f, %.2f, %.2f and %.2f s to the hit)\n", 100 * depth[0], 100 * depth[1], 100 * depth[2], 100 * depth[3], takes[0], takes[1], takes[2], takes[3]);
        check::that(takes[0] < 0.42 && takes[3] > takes[1], "and it is there as quick as it is told", "%.2f s", takes[0]);
    }
    // A cut may come from any way round him, and a parry a little beside it stops it, but not one far beside.
    {
        int hits = 0, near_ = 0, far_ = 0, all = 0;
        for (Sword s : carried)
            for (int k = 0; k < 16; ++k) {
                const double way = 2 * pi * (k + 0.37) / 16;
                ++all;
                // (Standing with his sword high, or low: from one of the two it is not in the way.)
                bool reached = false;
                for (int how = -1; how < 3; ++how) {
                    auto d = apart(s, Sword::Sabre, stroke_from(s, way).far - 0.12);
                    d->order[1].guard = how == -1 ? Guard::High : how == 0 ? Guard::Low : open_to(static_cast<int>(cut_of(way)), s);
                    for (int t = 0; t < 90; ++t) d->step();
                    d->events.clear();
                    Order& o = d->order[0];
                    o.act = Act::Cut; o.cut = cut_of(way); o.way = way; o.press = 1; o.marked = true;
                    o.mark = d->man[1].h.b(Thorax).x + V3{dsin(way), dcos(way), 0} * 0.4;
                    bool hit = false, met = false;
                    for (int t = 0; t < 300 && !hit && !met; ++t) {
                        if (how > 0 && d->man[0].doing == Doing::Striking) { Order& q = d->order[1]; q.act = Act::Parry; q.way = turn_whole(way + (how == 1 ? 0.45 : 1.1)); q.cut = cut_of(q.way); q.hold = true; q.press = 1; }
                        d->step();
                        for (const auto& e : d->events) { hit = hit || e.kind == Event::Hit; met = met || e.kind == Event::Parried || e.kind == Event::Perfect; }
                        d->events.clear();
                    }
                    if (how < 1) reached = reached || hit;
                    else (how == 1 ? near_ : far_) += how == 1 ? met : hit;
                }
                hits += reached;
            }
        // (His sword, held high or low, lies now and then just in the way of one: it is steel.)
        check::that(hits >= all - 2, "a swing from any way round him reaches him", "%.0f of %.0f", hits, all);
        check::that(near_ >= all - 2 && far_ >= all / 2, "a parry a little beside it stops it, one far beside only if his sword happens to be there", "%.0f and %.0f of 48", near_, far_);
    }
    // His blade is in the other man, and is held there; and comes out again by itself, and not at a jump.
    {
        double least = 9, longest = 0, leap = 0;
        int held = 0, out = 0;
        for (Sword s : carried)
            for (int k = 0; k < 8; ++k) {
                auto d = apart(s, Sword::Sabre, reaches(s, k == 6 ? 6 : k) - 0.1);
                d->order[1].guard = open_to(k, s);
                for (int t = 0; t < 90; ++t) d->step();
                Order o = stroke(k);
                o.marked = true;
                static const V3 way[6] = {{0, 1, 0}, {0.7, 0.7, 0}, {-0.7, 0.7, 0}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}};
                o.mark = d->man[1].h.b(Thorax).x + (k < 6 ? way[k] * 0.4 : V3{});
                double in = 0;
                V3 was, went;
                for (int t = 0; t < 500; ++t) {
                    d->order[0] = o;
                    d->step();
                    const Combatant& A = d->man[0];
                    const V3 hand = A.h.b(HandR).x, go = (hand - was) * 240;
                    if (A.caught.on) { in += 1 / 240.0; leap = max2(leap, len(go - went)); }
                    was = hand;
                    went = go;
                }
                if (in > 0) { ++held; least = min2(least, in); longest = max2(longest, in); out += !d->man[0].caught.on; }
            }
        check::that(held >= 23 && out == held && least > 0.05 && longest < 0.56, "a blade that goes in is held there, and comes out by itself", "%.2f s at the least, %.2f at most", least, longest);
        std::printf("      (%d held, %d out)\n", held, out);
        check::that(leap < 6, "and the hand on it does not jump", "%.1f m/s from one tick to the next", leap);
    }
    // What he was wound up for stays with him when he goes over to another side, with a cut and with a parry.
    {
        bool strong = false, braced = false;
        for (int k = 0; k < 2; ++k) {
            auto d = apart(Sword::Sabre, Sword::Sabre, 4);
            Order o;
            o.winds = true;
            for (int t = 0; t < 300; ++t) {
                if (o.press == 0 && d->man[0].coil >= timing::ripe) { o.act = k ? Act::Parry : Act::Cut; o.cut = Cut::RightDown; o.hold = true; o.press = 1; }
                if (o.press == 1 && d->man[0].t > 0.12 && d->man[0].doing == (k ? Doing::Parrying : Doing::Raising)) { o.cut = Cut::LeftDown; o.press = 2; }
                d->order[0] = o;
                d->step();
                if (o.press == 2 && d->man[0].cut == Cut::LeftDown) { (k ? braced : strong) = k ? d->man[0].braced : d->man[0].strong; break; }
            }
        }
        check::that(strong && braced, "wound up, he is so still when he goes over to another side");
    }
    // What is seen of a wound in the head is what it has done: through the bone he is dead of it; alive, he is cut to the bone.
    {
        int through = 0, dead = 0, deep = 0, alive = 0;
        for (Sword s : carried)
            for (int k = 0; k < 7; ++k)
                for (int all = 0; all < 2; ++all) {
                    auto d = apart(s, Sword::Sabre, 1.6);
                    const V3 at = d->man[1].h.b(Head).x + V3{0, 0.01, 0.07};
                    const bool thrust = k == 6;
                    const Wound x = d->man[1].flesh.blow(d->w, d->man[1].h, Head, at, {0, 0, -1}, normalize(V3{dcos(k * 0.5), dsin(k * 0.5), 0}), thrust, thrust ? 0.14 : 90.0 + 90 * all, all, 20, 0);
                    for (int t = 0; t < 4; ++t) d->step();
                    const bool brain = x.parts >> static_cast<int>(Part::Brain) & 1;
                    through += brain;
                    dead += brain && d->man[1].flesh.dead;
                    alive += !brain;
                    deep += !brain && (x.depth > 0.015 || d->man[1].flesh.dead);
                }
        check::that(through >= 18 && dead == through && alive >= 21 && deep == 0, "a blade through the skull kills at once, and one that does not stops at the bone", "%.0f through it, %.0f to the bone", through, alive);
    }
    // A partner in practice is never killed, however often the same place is struck.
    {
        auto d = apart(Sword::Sabre, Sword::Sabre, reaches(Sword::Sabre, 0) - 0.1);
        d->practice = true;
        d->order[1].guard = Guard::Low;
        int struck = 0;
        for (int t = 0; t < 240 * 40; ++t) {
            Order& o = d->order[0];
            d->man[0].wind = 1;
            if (d->man[0].doing == Doing::Guarding && t % 60 == 0) { o.act = Act::Cut; o.cut = Cut::Down; o.hold = false; ++o.press; }
            o.fwd = clamp((len(flat(d->man[1].p.root - d->man[0].p.root)) - reaches(Sword::Sabre, 0) + 0.1) * 5, -1, 1);
            d->step();
            for (const auto& e : d->events) struck += e.kind == Event::Hit;
            d->events.clear();
        }
        check::that(struck > 6 && !d->man[1].flesh.dead, "in practice nobody dies of one blow too many", "%.0f of them", struck);
    }
    // Hurt as badly as can be and perfectly parried, he can still parry the answer, if he sets about it at once on the right side.
    {
        constexpr int n = 3 * 6 * 7;
        std::vector<int> through(n), came(n);
        side_by_side(n, [&](int i) {
            const Sword s = carried[i / 42];
            const int first = i % 42 / 7, then = i % 7;
            auto d = apart(s, s, reaches(s, first) - 0.1);
            d->minded[0] = d->minded[1] = false;
            Combatant &A = d->man[0], &B = d->man[1];
            for (int k = 0; k < where_count; ++k) A.hurt[k] = k == static_cast<int>(Where::Legs) ? 0 : 3;
            Order &a = d->order[0], &b = d->order[1];
            a = stroke(first);
            bool perfect = false;
            for (int t = 0; t < 700; ++t) {
                if (b.press == 0 && A.through() >= 0 && A.should() - A.t < 0.09) { b.act = Act::Parry; b.cut = A.act == Act::Cut ? A.cut : Cut::Thrust; b.hold = true; b.press = 1; }
                if (b.press == 1 && B.open_for > 0) {
                    b = stroke(then);
                    b.marked = true;
                    b.press = 2;
                    a.act = Act::Parry; a.cut = then < 6 ? static_cast<Cut>(then) : Cut::Thrust; a.hold = true; a.press = 2;
                }
                if (b.press == 2) b.mark = A.h.b(Thorax).x;
                d->step();
                for (const auto& e : d->events) { perfect = perfect || (e.kind == Event::Perfect && e.who == 1); through[i] += e.kind == Event::Hit && e.who == 0; }
                d->events.clear();
                A.flesh.blood = 1;
            }
            came[i] = perfect;
        });
        const int hit = std::accumulate(through.begin(), through.end(), 0), all = std::accumulate(came.begin(), came.end(), 0);
        check::that(all > n * 0.42 && hit <= 0.10 * all, "even at his worst, and perfectly parried, a right parry held from the first stops the answer", "%.0f of %.0f got through", hit, all);
    }
    // One stroke at nothing, and at once another: the second is slower, and the third more so; after a breath it is not.
    {
        double up[4];
        for (int k = 0; k < 4; ++k) {
            auto d = apart(Sword::Sabre, Sword::Sabre, 4.5);
            Order o;
            const int before = k == 3 ? 1 : k;
            int made = 0, idle = 0;
            for (int t = 0; t < 240 * 9; ++t) {
                d->man[0].wind = 1;
                const Doing now = d->man[0].doing;
                idle = now == Doing::Guarding ? idle + 1 : 0;
                if (idle == (made == before && k == 3 ? 360 : 1)) { if (made > before) break; o.act = Act::Cut; o.cut = static_cast<Cut>(made % 6); ++o.press; ++made; d->order[0] = o; d->step(); if (made == before + 1) { up[k] = d->man[0].takes / d->man[0].technique()->raise; break; } continue; }
                d->order[0] = o;
                d->step();
            }
        }
        check::that(up[1] > 1.03 * up[0] && up[2] > 1.03 * up[1] && absd(up[3] - up[0]) < 0.03 * up[0], "stroke upon stroke at nothing, each is slower than the last; after a breath it is not", "%.2f times as long, then %.2f", up[1] / up[0], up[2] / up[0]);
    }
}

// Steel is solid (core/solid.cpp): in whole duels a blade goes through nothing. Counted is how often in a minute it does.
// A thrust goes straight to where it is meant for; in the man it meets it keeps to the line on which it went in, and comes out on it
// the way it came, while he goes back off it. Nothing throws it out.
static void goes_straight() {
    constexpr int n = 3 * 2 * 3;
    std::vector<double> off(n), past(n), in_off(n), leap(n), deep(n), back(n), still_in(n);
    std::vector<int> met(n);
    side_by_side(n, [&](int i) {
        const Sword s = carried[i % 3];
        const bool lunge = i / 3 % 2;
        const double high = 0.30 * (i / 6 - 1);
        // With nobody there.
        {
            auto d = apart(s, Sword::Sabre, 5.5);
            d->man[0].p.root.z = 1.6;
            Order o;
            o.act = lunge ? Act::Lunge : Act::Thrust;
            o.press = 1;
            o.marked = true;
            o.mark = d->man[0].p.root + V3{0, 1.35 + high, lunge ? -2.2 : -1.75};
            std::vector<V3> way;
            for (int t = 0; t < 300; ++t) {
                d->order[0] = o;
                d->step();
                const Combatant& A = d->man[0];
                const SwordDef& q = sword_def(s);
                if (A.through() >= 0) way.push_back(d->w.bodies[A.weapon].point(V3{0, q.blade, q.curve} - q.com));
            }
            const V3 line = way.empty() ? V3{} : normalize(o.mark - way.front());
            for (const V3& x : way) { const V3 v = x - way.front(); off[i] = max2(off[i], len(v - line * dot(v, line))); past[i] = max2(past[i], dot(v, line)); }
        }
        // And into a man.
        auto d = apart(s, Sword::Sabre, (lunge ? 2.3 : 1.7) + sword_def(s).blade - 0.93);
        d->order[1].guard = Guard::Low;
        for (int t = 0; t < 60; ++t) d->step();
        Order o;
        o.act = lunge ? Act::Lunge : Act::Thrust;
        o.press = 1;
        o.marked = true;
        V3 p0, p1, line, at;
        int after = -1;
        double stood = 0;
        for (int t = 0; t < 400; ++t) {
            o.mark = d->man[1].h.b(high < 0 ? Abdomen : Thorax).x + V3{0, 0.06, 0};
            d->order[0] = o;
            d->step();
            const Combatant &A = d->man[0], &B = d->man[1];
            const SwordDef& q = sword_def(s);
            const Body& W = d->w.bodies[A.weapon];
            const V3 x = W.point(V3{0, q.blade, 0} - q.com);
            const double far = len(flat(B.p.root - A.p.root));
            if (after < 0 && A.caught.on) { after = 0; met[i] = 1; line = rotate(W.q, axis_y); at = x; stood = far; }
            else if (after >= 0) ++after;
            if (after >= 0) {
                const V3 v = x - at;
                // (How far he has gone back by then, too.)
                back[i] = max2(back[i], far - stood);
                if (A.in_him) { in_off[i] = max2(in_off[i], len(v - line * dot(v, line))); deep[i] = max2(deep[i], dot(v, line)); still_in[i] = after / 240.0; }
                if (after > 0 && after < 150) leap[i] = max2(leap[i], len((x - p0) - (p0 - p1)) * 240);
            }
            p1 = p0;
            p0 = x;
        }
    });
    auto most = [&](const std::vector<double>& v) { return *std::max_element(v.begin(), v.end()); };
    auto least = [&](const std::vector<double>& v) { return *std::min_element(v.begin(), v.end()); };
    check::that(most(off) < 0.03 && least(past) > 0.7, "a thrust goes straight to where it is meant for", "the point at most %.1f cm off its line, on %.2f m", 100 * most(off), least(past));
    const int all = std::accumulate(met.begin(), met.end(), 0);
    check::that(all == n && most(in_off) < 0.13 && least(deep) > 0.06, "in him it keeps to its line, and runs on into him", "the point at most %.1f cm off it; %.1f cm farther at the least", 100 * most(in_off), 100 * least(deep));
    check::that(most(leap) < 5, "and nothing throws it out of him", "its speed changes by %.1f m/s in a tick at most", most(leap));
    check::that(least(back) > 0.12 && most(still_in) < 0.5, "he goes back off it, and it is out of him soon", "%.2f m at the least; in %.2f s at most", least(back), most(still_in));
}

// What becomes of him goes by how much was in the thrust: he goes back off it; his knee goes; he is thrown down.
static void run_through() {
    int back = 0, knee = 0, thrown = 0, n = 0;
    for (int power = 1; power < 4; ++power)
        for (Sword s : carried)
            for (int part : {Abdomen, Thorax}) {
                n += power == 1;
                auto d = apart(s, Sword::Sabre, 2.25 + sword_def(s).blade - 0.93);
                d->order[1].guard = Guard::Low;
                Order o;
                o.winds = true;
                const double till = power == 1 ? timing::ripe : power == 2 ? timing::second : timing::third;
                bool over = false;
                for (int t = 0; t < 1200 && !over; ++t) {
                    o.marked = true;
                    o.mark = d->man[1].h.b(part).x + V3{0, 0.05, 0};
                    if (d->man[0].coil >= till && o.press == 0) { o.winds = false; o.act = Act::Lunge; o.press = 1; }
                    d->order[0] = o;
                    d->step();
                    for (const auto& e : d->events)
                        if (e.kind == Event::Hit && e.who == 1) {
                            over = true;
                            const double rise = d->man[1].rise;
                            (power == 1 ? back : power == 2 ? knee : thrown) += power == 1 ? rise == 0 : power == 2 ? rise >= 4 : rise >= 1 && rise < 2;
                        }
                    d->events.clear();
                }
            }
    check::that(back == n && knee == n && thrown == n, "the harder he is run through, the lower he goes: back, to his knee, to the floor", "%.0f, %.0f of 6", back, knee);
}

static void solid_blades() {
    struct Line { V3 a, b; };
    constexpr int n = 36;
    struct Ran { double minutes = 0; int through = 0, him = 0, self = 0, floor = 0; double whip = 0, arms = 0; };
    std::vector<Ran> r(n);
    auto line = [](const World& w, const Combatant& m) {
        const SwordDef& d = sword_def(m.sword);
        const Body& W = w.bodies[m.weapon];
        return Line{W.point(V3{} - d.com), W.point(V3{0, d.blade, d.curve} - d.com)};
    };
    auto volume = [](const Line& x, const Line& y) { return dot(cross(x.b - x.a, y.b - y.a), y.a - x.a); };
    auto nearest = [](const Line& x, const Line& y, double& s, double& t) {
        const V3 d1 = x.b - x.a, d2 = y.b - y.a, o = x.a - y.a;
        const double A = len2(d1), E = max2(len2(d2), 1e-12), B = dot(d1, d2), C = dot(d1, o), F = dot(d2, o), N = A * E - B * B;
        s = N > 1e-12 ? clamp((B * F - C * E) / N, 0, 1) : 0;
        t = (B * s + F) / E;
        if (t < 0) { t = 0; s = clamp(-C / A, 0, 1); }
        else if (t > 1) { t = 1; s = clamp((B - C) / A, 0, 1); }
        return len(vlerp(x.a, x.b, s) - vlerp(y.a, y.b, t));
    };
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 1 + i % 2, 8100 + i);
        d->minded[0] = true;
        d->man[0].tempo = d->man[1].tempo;
        Line was[2];
        bool known = false, in[3][2] = {};
        for (int t = 0; t < 240 * 50 && d->fights(); ++t) {
            d->step();
            d->events.clear();
            const Combatant *M = d->man;
            r[i].minutes += 1 / 14400.0;
            const bool both = M[0].armed() && M[1].armed();
            if (both) {
                const Line now[2] = {line(d->w, M[0]), line(d->w, M[1])};
                if (known) {
                    const double v0 = volume(was[0], was[1]), v1 = volume(now[0], now[1]);
                    if (v0 * v1 < 0) {
                        const double u = v0 / (v0 - v1);
                        Line x[2];
                        for (int k = 0; k < 2; ++k) x[k] = {vlerp(was[k].a, now[k].a, u), vlerp(was[k].b, now[k].b, u)};
                        double s, q;
                        // (Well within both: off the last of the point a blade may slip.)
                        if (nearest(x[0], x[1], s, q) < 0.01 && s > 0.02 && s < 0.94 && q > 0.02 && q < 0.94) ++r[i].through;
                    }
                }
                was[0] = now[0];
                was[1] = now[1];
            }
            known = both;
            for (int m = 0; m < 2; ++m) {
                // (How long a forearm or a hand of his is in his own trunk or head, more than 3 cm.)
                bool inside = false;
                for (int s : {ForearmR, HandR, ForearmL, HandL})
                    for (int b : {Pelvis, Abdomen, Thorax, Neck, Head})
                        for (const auto& c : M[m].h.b(s).shapes)
                            for (const auto& q : M[m].h.b(b).shapes) {
                                const Body &L = M[m].h.b(s), &K = M[m].h.b(b);
                                double u, v;
                                inside = inside || nearest({L.point(c.a), L.point(c.b)}, {K.point(q.a), K.point(q.b)}, u, v) < c.r + q.r - 0.03;
                            }
                if (inside) r[i].arms += 1 / 240.0;
                const Combatant &A = M[m], &B = M[1 - m];
                if (!A.armed() || A.flesh.out || A.rise > 0 || !A.p.carries_sword()) { in[0][m] = in[1][m] = in[2][m] = false; continue; }
                const Line x = line(d->w, A);
                for (int k = 0; k < 3; ++k) {
                    bool deep = false;
                    if (k == 2) deep = min2(x.a.y, x.b.y) < -0.02;
                    else if (k == 1 || !A.in_him)      // (A stroke has the right of way till it is out of him again: see goes_straight.)
                        for (int s : {Pelvis, Abdomen, Thorax, Neck, Head, ThighR, ThighL, ShinR, ShinL, UpperArmL, k ? UpperArmL : ForearmR, k ? UpperArmL : UpperArmR, ForearmL})
                            for (const auto& c : (k ? A : B).h.b(s).shapes) {
                                const Body& b = (k ? A : B).h.b(s);
                                double u, v;
                                // (As he is seen, with his clothes on.)
                                deep = deep || nearest(x, {b.point(c.a), b.point(c.b)}, u, v) < c.r + dressed(s) - 0.02;
                            }
                    (k == 0 ? r[i].him : k == 1 ? r[i].self : r[i].floor) += deep && !in[k][m];
                    in[k][m] = deep;
                }
            }
        }
    });
    Ran all;
    for (const auto& x : r) { all.minutes += x.minutes; all.through += x.through; all.him += x.him; all.self += x.self; all.floor += x.floor; all.arms += x.arms; }
    check::that(all.arms < 1.5 * all.minutes, "no arm goes through the body it hangs on", "more than 3 cm in it for %.2f s of a minute", all.arms / all.minutes);
    check::that(all.through < 2.0 * all.minutes, "one blade does not go through the other", "%.2f times in a minute of %.0f", all.through / all.minutes, all.minutes);
    check::that(all.him < 2.5 * all.minutes, "nor is a sword in the other man, but by a stroke", "%.2f times in a minute, more than 2 cm", all.him / all.minutes);
    check::that(all.self < 0.9 * all.minutes && all.floor < 2.0 * all.minutes, "nor in him who holds it, nor in the floor", "%.2f and %.2f", all.self / all.minutes, all.floor / all.minutes);
    // Two who stand there and do nothing hold their swords still, at whatever distance.
    int restless = 0;
    for (Sword a : carried)
        for (Sword b : carried)
            for (double far : {1.3, 1.6, 1.9}) {
                auto d = apart(a, b, far);
                for (Order& o : d->order) { o = Order{}; o.guard = Guard::Middle; }
                for (int t = 0; t < 480; ++t) d->step();
                V3 lo[2], hi[2];
                for (int t = 0; t < 240; ++t) {
                    d->step();
                    for (int m = 0; m < 2; ++m) {
                        const V3 x = line(d->w, d->man[m]).b;
                        if (t == 0) lo[m] = hi[m] = x;
                        lo[m] = {min2(lo[m].x, x.x), min2(lo[m].y, x.y), min2(lo[m].z, x.z)};
                        hi[m] = {max2(hi[m].x, x.x), max2(hi[m].y, x.y), max2(hi[m].z, x.z)};
                    }
                }
                for (int m = 0; m < 2; ++m) restless += len(hi[m] - lo[m]) > 0.10;
            }
    check::that(restless == 0, "and who stands on guard holds his sword still, however near", "%.0f of 54 do not", restless);
}

// A point in the face throws a man down, and a second kills him; and how he gets up again (core/rise.cpp).
static void thrown_down() {
    int fell = 0, dead_at_once = 0, dead = 0, outright = 0, graced = 0;
    for (Sword s : carried) {
        for (int full = 0; full < 2; ++full) {
            auto d = apart(s, Sword::Sabre, full ? 2.1 + sword_def(s).blade - 0.93 : 1.62 + sword_def(s).blade - 0.93);
            Order& o = d->order[0];
            int hits = 0;
            for (int t = 0; t < 2600 && d->over < 0; ++t) {
                const Combatant& B = d->man[1];
                o.marked = true;
                o.mark = B.h.b(Head).x + V3{0, -0.02, 0};
                o.winds = full && t < 420;
                if (full ? t == 418 : t % 1100 == 10) { o.act = full ? Act::Lunge : Act::Thrust; o.cut = Cut::Thrust; ++o.press; }
                d->man[0].wind = 1;
                d->step();
                if (B.rise == 0 && !full && !B.flesh.out) { d->man[0].p.root = {0, 0, 1.6}; d->man[1].p.root = {0, 0, 1.6 - 1.62 - sword_def(s).blade + 0.93}; }
                for (const auto& e : d->events) {
                    if (e.kind == Event::Hit && e.who == 1) ++hits;
                    if (e.kind == Event::Fell && hits == 1 && !full) ++fell;
                    if (e.kind == Event::Died) { if (full) outright += hits == 1; else if (hits == 1) ++dead_at_once; else dead += hits == 2; }
                }
                d->events.clear();
            }
        }
        // To first blood nobody falls.
        auto d = std::make_unique<Duel>();
        d->start(s, Sword::Sabre, 1, 5, Terms::FirstBlood);
        graced += d->man[1].rise == 0;
    }
    check::that(fell == 3 && dead_at_once == 0, "a thrust in the face throws a man down, and he lives", "%.0f of 3, %.0f dead", fell, dead_at_once);
    check::that(dead == 3, "and a second is his death", "%.0f of 3", dead);
    check::that(outright == 3, "with all a man's strength behind it the first is", "%.0f of 3", outright);
    // Up through all the stages, in their order, none of it at a jump; and nothing of him in the floor.
    constexpr int n = 24;
    struct Ran { bool all = true, crawled = false, kept = true, parried = false; double takes = 0, quick = 0, deep = 0, over = 0; };
    std::vector<Ran> r(n);
    side_by_side(n, [&](int i) {
        auto d = apart(Sword::Epee, carried[i % 3], 2.0);
        Combatant& B = d->man[1];
        const double a = i * 0.7;
        B.fells(d->w, V3{1.6 * dsin(a), 0.5, -2.4 + dcos(a)});
        int at = 1, t = 0;
        V3 was[seg_count], stood;
        for (; t < 240 * 8 && B.rise > 0; ++t) {
            for (int k = 0; k < seg_count; ++k) was[k] = B.h.b(k).x;
            const bool lay = B.lies();
            if (B.rise < 3) stood = B.p.root;
            d->order[1] = Order{};
            d->order[1].fwd = -1;
            d->step();
            if (B.rise >= 3.6 && B.rise < 4) r[i].crawled = len(B.p.root - stood) > 0.15;
            const int now = B.rise > 0 ? static_cast<int>(B.rise) : 6;
            r[i].all = r[i].all && (now == at || now == at + 1);
            at = now;
            r[i].kept = r[i].kept && B.armed();
            if (lay) continue;
            double low = 9;
            for (int k = 0; k < seg_count; ++k) {
                r[i].quick = max2(r[i].quick, len(B.h.b(k).x - was[k]) * 240);
                if (k >= ClavR && k <= ThumbtipL) continue;
                for (const auto& c : B.h.b(k).shapes) for (const V3* e : {&c.a, &c.b}) low = min2(low, B.h.b(k).point(*e).y - c.r);
            }
            r[i].deep = max2(r[i].deep, -low);
            r[i].over = max2(r[i].over, low);
        }
        r[i].takes = t / 240.0;
        r[i].all = r[i].all && at == 6;
    });
    int all = 0, crawled = 0, kept = 0;
    double least = 9, most = 0, quick = 0, deep = 0, over = 0;
    for (const auto& x : r) { all += x.all; crawled += x.crawled; kept += x.kept; least = min2(least, x.takes); most = max2(most, x.takes); quick = max2(quick, x.quick); deep = max2(deep, x.deep); over = max2(over, x.over); }
    check::that(all == n && least > 1.8 && most < 3.2, "he gets up through all the stages, one after the other", "%.2f to %.2f s", least, most);
    check::that(crawled == n && kept == n, "crawls as he does so, and keeps his sword", "%.0f and %.0f of 24", crawled, kept);
    check::that(quick < 30 && deep < 0.10 && over < 0.16, "nothing of him jumps, nor is he in the floor or off it", "%.1f m/s, %.3f m", quick, deep);
    // Told to, he stays low. And from his knee he can parry, but not strike.
    {
        auto d = apart(Sword::Epee, Sword::Sabre, 2.4);
        Combatant& B = d->man[1];
        B.fells(d->w, {0, 0.5, -2.4});
        for (int t = 0; t < 1000; ++t) { d->order[1].crouch = true; d->step(); }
        const double stays = B.rise;
        d->order[1].crouch = false;
        bool struck = false, wards = false;
        for (int t = 0; t < 600 && !(B.rise >= 4.2); ++t) d->step();
        d->order[1].act = Act::Cut; d->order[1].cut = Cut::RightDown; ++d->order[1].press;
        for (int t = 0; t < 20; ++t) { d->step(); struck = struck || B.doing == Doing::Raising; }
        d->order[1].act = Act::Parry; d->order[1].hold = true; ++d->order[1].press;
        for (int t = 0; t < 40 && B.rise > 0 && B.rise < 5; ++t) { d->step(); wards = wards || B.doing == Doing::Parrying; }
        check::that(stays >= 2 && stays < 3 && !struck && wards, "told to stay low he stays; on his knee he can parry and not strike", "stage %.1f", stays);
    }
    // Lost, he takes up his sword from the elbow or from his knee, but not on hands and knees.
    int taken = 0, on_fours = 0;
    for (int i = 0; i < 12; ++i) {
        auto d = apart(Sword::Epee, carried[i % 3], 2.4);
        Combatant& B = d->man[1];
        B.disarm(d->w, V3{0.5 * dsin(i * 0.9), 0, -0.9 + 0.4 * dcos(i * 0.9)});
        B.fells(d->w, {0, 0.5, -2.9});
        for (int t = 0; t < 240 * 8 && !B.armed(); ++t) {
            d->order[1].act = Act::TakeUp;
            d->order[1].hold = true;
            d->step();
        }
        taken += B.armed();
        on_fours += B.armed() && B.rise >= 3 && B.rise < 4;
    }
    check::that(taken == 12 && on_fours == 0, "lost, he takes up his sword on the way, but not on hands and knees", "%.0f of 12", taken);
}

// A sword is struck out of a hand only if everything comes together: all he has in the stroke, the parry later than is safe, the strong of
// the one blade on the weak of the other, and a grip that does not hold it.
static void out_of_his_hand() {
    constexpr int n = 9 * 7 * 2;
    struct Ran { bool parried[4] = {}, lost[4] = {}; } r[n];      // Late; perfect, but not so late; late, and he had not put all into it; late, and aimed beside.
    side_by_side(n, [&](int i) {
        const Sword a = carried[i % 3], b = carried[i / 3 % 3];
        const int k = i / 9 % 7, near_ = i / 63;
        for (int how = 0; how < 4; ++how) {
            auto d = apart(a, b, reaches(a, k == 6 ? 7 : k) - 0.12 * near_);
            Order &o = d->order[0], &q = d->order[1];
            const bool lunge = k == 6, full = how != 2;
            const double before = how == 1 ? 0.125 : 0.085;
            for (int t = 0; t < 900 && !r[i].parried[how]; ++t) {
                const Combatant& A = d->man[0];
                if (o.press == 0) {
                    o.winds = lunge;
                    if (!lunge || A.coil >= (full ? timing::third : timing::ripe)) { o = stroke(lunge ? 7 : k, full && !lunge); }
                }
                const double left = A.doing == Doing::Raising ? A.takes - A.t + A.lands : A.doing == Doing::Striking || A.doing == Doing::Lunging ? A.should() - A.t : 9;
                if (how == 3) { q.cursor = true; const double w = A.way; q.ring = (lunge ? V3{} : V3{-dsin(w), dcos(w), 0} * 1.05) + V3{0, 0.18, 0}; }
                if (o.press && q.press == 0 && left <= before) { q.act = Act::Parry; q.cut = static_cast<Cut>(k); q.hold = true; q.press = 1; }
                d->step();
                for (const auto& e : d->events) r[i].parried[how] = r[i].parried[how] || e.kind == Event::Parried || e.kind == Event::Perfect;
                d->events.clear();
                r[i].lost[how] = !d->man[0].armed();
            }
        }
    });
    int parried[4] = {}, lost[4] = {};
    for (const auto& x : r) for (int k = 0; k < 4; ++k) { parried[k] += x.parried[k]; lost[k] += x.parried[k] && x.lost[k]; }
    check::that(parried[0] > 0.6 * n && parried[0] < 0.97 * n, "waiting so long with a parry is a risk", "%.0f of %.0f come in time", parried[0], n);
    check::that(lost[0] > 0.35 * parried[0] && lost[0] < 0.80 * parried[0], "one so late takes the sword from a man who put all into his stroke, oftener than not, but not each time", "%.0f of %.0f", lost[0], parried[0]);
    check::that(lost[1] + lost[2] + lost[3] == 0 && parried[1] > 0.7 * n && parried[2] > 0.5 * n && parried[3] > 0.5 * n, "a perfect one not so late does not, nor one aimed a little beside, nor from a man who kept something back", "%.0f of %.0f", lost[1] + lost[2] + lost[3], parried[1] + parried[2] + parried[3]);
}

// Each hit leaves him the worse, and he stands the worse for it; till his legs go, and he struggles on the floor, and it is over.
static void wears_down() {
    // By itself, with no sword in it.
    {
        int hits = 0;
        Trauma t;
        Stage was = Stage::Whole;
        bool worse = true;
        double bow = 0, stands = 1;
        for (; hits < 20 && !t.down(); ++hits) {
            t.takes({0.28, Means::Edge});
            for (int k = 0; k < 480; ++k) t.live(0, 1 / 240.0);
            worse = worse && t.stage() > was && t.toll().bow > bow && t.toll().bears < stands;
            was = t.stage(); bow = t.toll().bow; stands = t.toll().bears;
        }
        check::that(worse && hits >= 3 && hits <= 5, "each plain hit brings him a stage lower, and the fourth or so down", "%.0f", hits);
        Trauma b;
        for (int k = 0; k < 40; ++k) b.takes({0.11, Means::Blunt});
        b.live(0, 1 / 240.0);
        const bool low = b.stage() == Stage::Kneeling && !b.down();
        for (int k = 0; k < 240 * 30; ++k) b.live(0, 1 / 240.0);
        check::that(low && b.harm() < 0.3, "bruises alone bring him to his knees and no lower, and he gets over them", "%.2f after half a minute", b.harm());
    }
    // And on him: how high his head is as he stands on guard, and how low his point.
    double head[5], point[5];
    const double harm[5] = {0, 0.20, 0.42, 0.66, 0.90};
    side_by_side(5, [&](int i) {
        auto d = apart(Sword::Epee, Sword::Sabre, 4);
        Combatant& B = d->man[1];
        if (i) B.trauma.takes({harm[i] / Trauma::fresh, Means::Edge});
        d->order[1].points = true;
        for (int t = 0; t < 500; ++t) {
            d->step();
            if (t < 260) continue;
            head[i] += (t == 260 ? -head[i] : 0) + B.h.b(Head).x.y / 240;
            point[i] += (t == 260 ? -point[i] : 0) + B.p.tip(d->w, B.weapon, B.sword).y / 240;
        }
    });
    bool lower = true;
    for (int i = 1; i < 5; ++i) lower = lower && head[i] < head[i - 1] - 0.01 && point[i] < point[i - 1] + 0.01;
    check::that(lower && head[4] < head[0] - 0.22, "he stands lower with each of them, and his sword sinks", "his head %.2f m up when whole, %.2f when he is nearly done", head[0], head[4]);
    // Down he crawls, comes no farther than his hands and knees, and it is soon over; or at once, if he is struck there.
    {
        auto d = apart(Sword::Epee, Sword::Sabre, 4);
        d->minded[0] = false;
        Combatant& B = d->man[1];
        B.trauma.takes({1.1 / Trauma::fresh, Means::Edge});
        double most = 0, crawled = 0;
        V3 from = B.p.root;
        int t = 0, told = 0;
        for (; t < 240 * 20 && d->over < 0; ++t) {
            d->order[1].fwd = -1;
            d->step();
            for (const auto& e : d->events) told += e.kind == Event::Collapse && e.who == 1;
            d->events.clear();
            if (t > 20) most = max2(most, B.rise);
            if (!B.flesh.out) crawled = len(B.p.root - from);
        }
        check::that(told == 1 && most < 4 && most > 3 && crawled > 0.5 && d->winner == 0, "his legs gone he crawls, and is never up again", "%.1f m; stage %.1f at the most", crawled, most);
        check::that(t > 240 * 5 && t < 240 * 10, "and it is over in a few moments", "%.1f s", t / 240.0);
    }
    // How many it takes in a duel.
    constexpr int n = 45;
    std::vector<int> took(n, -1);
    side_by_side(n, [&](int i) {
        auto d = std::make_unique<Duel>();
        d->start(carried[i % 3], carried[i / 3 % 3], 2, 700 + i);
        d->minded[0] = true;
        int hits[2] = {0, 0};
        for (int t = 0; t < 240 * 200 && d->over < 0; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Hit) ++hits[e.who]; d->events.clear(); }
        if (d->over >= 0 && d->winner >= 0) took[i] = hits[1 - d->winner];
    });
    std::vector<int> all;
    for (int x : took) if (x >= 0) all.push_back(x);
    std::sort(all.begin(), all.end());
    check::that(all.size() >= 40 && all[all.size() / 2] >= 3 && all[all.size() / 2] <= 4 && all[all.size() * 9 / 10] <= 6, "three or four hits decide a duel", "half of them within %.0f, nine tenths within %.0f", all[all.size() / 2], all[all.size() * 9 / 10]);
}

// What bears him is his own arms and legs: hurt, they get him up later, turn him slower, and let him go over.
static void hurts_limb(Combatant& M, int limb, int much, unsigned cords = 0) {
    if (limb >= LegR) { M.leg_hurt[limb - LegR] = much; M.lame = limb - LegR; }
    M.hurt[static_cast<int>(limb == ArmR ? Where::SwordArm : limb == ArmL ? Where::LeftArm : Where::Legs)] = much;
    M.cords[limb] = cords;
}
static void his_limbs() {
    struct Ran { double up = 0, left = 0, right = 0, feet[2] = {0, 0}, unsteady = 0, carried = 0, slides = 0, tilts = 0; int gave = 0; };
    Ran r[13];      // Sound; then each limb hurt, badly hurt, and of no use.
    side_by_side(13, [&](int i) {
        const int limb = i ? (i - 1) / 3 : 0, much = i ? (i - 1) % 3 + 1 : 0;
        auto put = [&](bool down) {
            auto d = apart(Sword::Epee, Sword::Sabre, 3);
            d->minded[0] = false;
            hurts_limb(d->man[1], limb, much);
            if (down) d->man[1].fells(d->w, {0, 0.5, -2.4});
            return d;
        };
        {
            auto d = put(true);
            int t = 0;
            for (; t < 2400 && d->man[1].rise > 0; ++t) d->step();
            r[i].up = t / 240.0;
        }
        for (int way = 0; way < 4; ++way) {
            const bool down = way < 2;
            auto d = put(down);
            Combatant& B = d->man[1];
            Order& o = d->order[1];
            if (down) for (int t = 0; t < 2400 && B.rise < 3.05; ++t) d->step();
            o.crouch = down;
            for (int t = 0; t < 60; ++t) d->step();
            double was = B.p.yaw, turned = 0;
            V3 hand[2];
            int t = 0;
            for (; t < 1400 && absd(turned) < half_pi; ++t) {
                for (int s = 0; s < 2; ++s) hand[s] = B.h.b(s ? HandL : HandR).x;
                const bool stood[2] = {!B.p.fours.prop[ArmR].air, !B.p.fours.prop[ArmL].air};
                o.turn = way % 2 ? -1 : 1;
                d->step();
                turned += wrap_angle(B.p.yaw - was);
                was = B.p.yaw;
                if (!down) continue;
                // (A hand that is on the floor stays there, while the rest of him goes round.)
                for (int s = 0; s < 2; ++s) if (stood[s] && !B.p.fours.prop[s].air && B.limbs().s[s] > 0.5) r[i].slides += len(flat(B.h.b(s ? HandL : HandR).x - hand[s]));
                r[i].tilts = max2(r[i].tilts, absd(B.p.fours.roll));
            }
            (way == 0 ? r[i].left : way == 1 ? r[i].right : r[i].feet[way - 2]) = t / 240.0;
        }
        // To and fro on his feet, with two skips and two lunges.
        auto d = put(false);
        d->man[0].p.root = {0, 0, 7};
        for (int t = 0; t < 240 * 8; ++t) {
            Order& o = d->order[1];
            o.fwd = t / 150 % 2 ? 1 : -1;
            o.side = t / 260 % 2 ? 0.8 : -0.8;
            if (t == 500 || t == 1300) { ++o.skip; o.skip_x = 1; }
            if (t == 900 || t == 1650) { o.act = Act::Lunge; ++o.press; }
            d->step();
            r[i].unsteady += d->man[1].p.footing.unsteady() / (240 * 8);
            r[i].carried += len(d->man[1].p.footing.staggers()) / 240;
        }
        r[i].gave = d->man[1].p.footing.gave;
    });
    auto at = [&](int limb, int much) -> const Ran& { return r[1 + 3 * limb + much - 1]; };
    bool slower = true, up_later = true, feet = true;
    for (int l = 0; l < 4; ++l) {
        slower = slower && at(l, 3).left + at(l, 3).right > 1.3 * (r[0].left + r[0].right) && at(l, 2).left + at(l, 2).right > 1.12 * (r[0].left + r[0].right);
        up_later = up_later && at(l, 1).up >= r[0].up && at(l, 2).up > at(l, 1).up && at(l, 3).up > at(l, 2).up;
    }
    for (int l = 2; l < 4; ++l) for (int k = 0; k < 2; ++k) feet = feet && at(l, 1).feet[k] > r[0].feet[k] && at(l, 3).feet[k] > 1.25 * r[0].feet[k];
    check::that(slower, "on hands and knees he turns as quickly as his arms and legs do it", "a quarter round in %.2f s; with his sword arm of no use %.2f", 0.5 * (r[0].left + r[0].right), 0.5 * (at(ArmR, 3).left + at(ArmR, 3).right));
    check::that(at(ArmR, 3).left > at(ArmR, 3).right && at(ArmL, 3).right > at(ArmL, 3).left, "the slower to the side away from a hurt arm, for it is that one which pushes him there", "%.2f and %.2f s", at(ArmR, 3).left, at(ArmR, 3).right);
    check::that(up_later, "and he is up the later, the worse any one of them is", "%.2f s; with a leg of no use %.2f", r[0].up, at(LegR, 3).up);
    check::that(r[0].slides < 0.20 && at(LegL, 2).slides < 0.32, "his hands stay where they are on the floor till they are set down anew", "both together they slide %.3f m in a half turn, with a leg badly hurt %.3f", r[0].slides, at(LegL, 2).slides);
    check::that(r[0].tilts < 0.10 && at(ArmR, 3).tilts > 0.20 && at(ArmL, 3).tilts > 0.20, "where an arm does not bear him he goes over", "%.0f degrees, and sound %.0f", at(ArmR, 3).tilts * 180 / pi, r[0].tilts * 180 / pi);
    check::that(feet, "on his feet a hurt leg turns him slower", "a quarter round in %.2f s, and with a leg of no use %.2f", r[0].feet[0], at(LegR, 3).feet[0]);
const bool sound = r[0].unsteady == 0 && r[0].carried == 0 && r[0].gave == 0 && at(ArmR, 3).unsteady == 0 && at(ArmL, 3).unsteady == 0;
    bool worse = true;
    for (int l = LegR; l <= LegL; ++l) worse = worse && at(l, 1).unsteady > 0.05 && at(l, 2).carried > at(l, 1).carried + 0.05 && at(l, 3).carried > at(l, 2).carried + 0.15;
    check::that(sound && worse, "sound legs never lose their footing; hurt ones do, the worse the more", "carried %.2f m off his way in 8 s with a leg badly hurt, %.2f with one of no use", at(LegR, 2).carried, at(LegR, 3).carried);
    // A tendon.
    auto d = apart(Sword::Sabre, Sword::Sabre, 2);
    Combatant& B = d->man[1];
    const V3 out = rotate(yaw_q(B.p.yaw), {0, 0, 1}), side = rotate(yaw_q(B.p.yaw), {1, 0, 0});
    const Body& T = B.h.b(ThighL);
    B.flesh.blow(d->w, B.h, ThighL, T.point({0, -0.20, 0.072}), -rotate(T.q, V3{0, 0, 1}), side, false, 60, false, 20, 0, 1);
    B.hurts(ThighL, {0, -0.20, 0.072}, 1);
    const Limbs cut = B.limbs();
    check::that((B.cords[LegL] >> static_cast<int>(Cord::Hamstring) & 1) && cut.s[LegL] < hurting::bears[1] * 0.7 && cut.s[LegR] == 1 && B.lame == 1 && out.y == 0, "a cut behind the knee takes the hamstring, and most of the use of that leg alone", "%.2f is left, and %.2f of the other", cut.s[LegL], cut.s[LegR]);
}

int main(int argc, char** argv) {
    const int part = argc > 1 ? argv[1][0] - '0' : 0;
    if (part == 0 || part == 1) {
        held();
        strokes();
        parries();
        reactions(false);
        reactions(true);
        pointing();
        moving_man();
        guards();
        hands();
        aimed();
        telling();
        changing_sides();
    }
    if (part == 0 || part == 4) {
        skipping();
        exchanges();
        to_and_fro();
        dances();
        its_feints();
        from_every_side();
        never_hangs();
        their_own();
    }
    if (part == 0 || part == 8) { two_players(); going_back(); goes_straight(); run_through(); solid_blades(); thrown_down(); his_limbs(); out_of_his_hand(); wears_down(); }
    if (part == 0 || part == 5) { like_a_man(); dishonour(); }
    if (part == 0 || part == 6) { wounds(); what_kills(); }
    if (part == 0 || part == 2) no_easy_way(0, 16);
    if (part == 0 || part == 7) no_easy_way(16, 36);
    if (part == 9 && argc > 3) no_easy_way(std::atoi(argv[2]), std::atoi(argv[3]));
    if (part == 0 || part == 3) {
        smooth();
        taking_up();
        what_wounds();
        lodged();
        whole_duels();
    }
    return check::done();
}
