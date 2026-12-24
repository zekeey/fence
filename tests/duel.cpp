// The duel as the game runs it: the same order gives the same movement in the
// same time, a right parry always stops a stroke, and nobody trips.
#include "duel.hpp"
#include "fighter.hpp"

#include <cstring>
#include <numeric>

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
    double soonest = 9, latest = 0;
    bool same = true;
    for (int s = 0; s < carried_count; ++s)
        for (int k = 0; k < 8; ++k) {
            Came c[2];
            for (auto& x : c) {
                auto d = apart(carried[s], Sword::Sabre, reaches(carried[s], k));
                d->order[1].guard = k == 5 ? Guard::High : Guard::Low;
                for (int t = 0; t < 90; ++t) d->step();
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
    check::that(through == 0 && stopped == n, "a parry on the right side stops every stroke, with every sword against every sword", "%.0f of %.0f stopped", stopped, n);
    check::that(perfect > 0 && perfect < n && his > 0, "one made just as it comes is perfect, and takes the sword from a man who put all into his stroke", "%.0f perfect, %.0f disarmed", perfect, his);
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
    check::that(fooled * 10 >= n * 9, "on the wrong side it does not help", "%.0f of %.0f got through", fooled, n);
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
                else if (j == 2) strong += c.hits == 0;
                else { turned[j - 3] += c.hits == 0; feints += j == 3; }
            }
    check::that(stopped[0] == 24 && stopped[1] == 24, hot ? "in the longest exchange too a stroke answered 0.45 s after it is begun is still parried" : "a stroke answered 0.45 s after it is begun is still parried, every kind of it", "%.0f of 24", stopped[1]);
    check::that(strong == 18, "a strong one even after 0.58 s", "%.0f of 18", strong);
    check::that(turned[0] == feints && turned[1] < feints, "one shown on one side and let go on another leaves 0.3 s to answer, and not much more", "%.0f of 18 answered in 0.3 s, %.0f in 0.4", turned[0], turned[1]);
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
    // Gathered for, a lunge goes farther and deeper, and takes longer to come.
    double depth[2];
    long when[2];
    for (int w = 0; w < 2; ++w) {
        auto d = apart(Sword::Sabre, Sword::Sabre, 2.2);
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
            (aside ? past : at_it) += aside ? c.hits > 0 : c.blocked > 0;
        }
    check::that(at_it == 3 && past == 3, "a thrust at his sword is stopped by it, one past it is not", "%.0f of 3, %.0f of 3", at_it, past);
}

static void hands() {
    // He goes at once, and stops at once.
    auto d = apart(Sword::Sabre, Sword::Sabre, 4);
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
    constexpr int kinds = 32, n = 24;
    static const char* name[kinds] = {"a cut kept raised", "backing away aslant", "nothing but lunges", "nothing but strong cuts", "nothing but one plain cut", "holding a parry", "only standing in the way of every stroke", "walking round him for ever",
                                       "skipping back for ever", "skipping aside for ever", "skipping in and lunging", "skipping aside and thrusting", "lunging at the opening in even time", "pressing everything at once",
                                       "two cuts shown and then a thrust", "a cut shown and skips and thrusts",
                                       "a cut held till he parries, and then a thrust", "a lunge gathered in full, again and again",
                                       "parrying what is shown, and always the same quick cut after it", "the same with a thrust", "the same with a lunge",
                                       "drawing back and leaving it again, for ever",
                                       "shoving, and a stroke after each", "kicking, and a stroke after each", "dust whenever he has any, and a stroke after it", "his hilt, and a stroke after each",
                                       "taking hold of him and the dagger at once, every time", "every foul he can, as fast as he can",
                                       "taking hold of him and throwing him, and a stroke after it", "showing the dagger and then throwing him, and a stroke after it",
                                       "taking hold of him and answering all he does", "making to throw him, and then the dagger"};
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
        int shown = 0, stage = 0;
        long since = 0, parries = -1;
        for (int t = 0; t < 240 * 60 && d->over < 0; ++t) {
            const Combatant &A = d->man[0], &B = d->man[1];
            const V3 to = flat(B.p.root - A.p.root);
            const double far = len(to), off = wrap_angle(datan2(-to.x, -to.z) - A.faces), at = kind == 2 ? 2.35 : 1.6;
            o.turn = clamp(off * 6, -1, 1);
            o.fwd = clamp((far - at) * 5, -1, 1);
            if (!A.armed()) { o.act = Act::TakeUp; o.hold = true; }
            else if (kind >= 18 && kind < 21) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                const bool strikes = B.doing == Doing::Raising || B.doing == Doing::Raised || B.doing == Doing::Striking || B.doing == Doing::Lunging;
                if (strikes && B.pressed != seen && far < 3) { seen = B.pressed; till = t + 84; }
                if (till && t == till) { o.act = Act::Parry; o.cut = B.act == Act::Cut ? B.cut : Cut::Thrust; o.hold = true; ++o.press; till = 0; }
                if (o.act == Act::Parry && A.open_for > 0) { o.act = kind == 18 ? Act::Cut : kind == 19 ? Act::Thrust : Act::Lunge; o.cut = kind == 18 ? Cut::RightDown : Cut::Thrust; o.hold = false; ++o.press; next = t + 100; }
                else if (o.act == Act::Parry && !strikes && !till) { o.act = Act::None; o.hold = false; }
                o.fwd = clamp((far - 1.75) * 5, -1, 1);
            }
            else if (kind >= 22) {
                if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
                o.marked = true;
                o.mark = B.opening;
                o.keep = true;
                o.kneel = kind == 24 && A.dust == 0 && far > 2.6;
                o.fwd = kind == 24 && A.dust == 0 ? clamp((far - 2.8) * 5, -1, 1) : clamp((far - (kind == 24 ? 1.9 : 1.35)) * 5, -1, 1);
                if (A.doing == Doing::Clinched) {
                    // (What the other is at he sees 0.25 s after it is begun.)
                    auto tell = [&](Lock k) {
                        if (o.act == Act::Parry && k != Lock::Pin) { o.act = Act::None; o.hold = false; }
                        if (k == Lock::Stab) { o.act = Act::Thrust; o.hold = false; ++o.press; }
                        if (k == Lock::Pin && o.act != Act::Parry) { o.act = Act::Parry; o.hold = true; ++o.press; }
                        if (k == Lock::Throw) { o.which = Foul::Shove; ++o.foul; }
                        if (k == Lock::Loose) { o.skip_x = 0; o.skip_y = -1; ++o.skip; }
                    };
                    const bool can = A.settled >= 0;
                    if (!can) stage = 0;
                    if (can && kind == 30) {
                        if (B.lock != Lock::None && B.lock_t >= 0.25 && B.lock_t < 0.25 + 1 / 240.0) tell(B.lock == Lock::Stab ? Lock::Pin : B.lock == Lock::Pin ? Lock::Throw : Lock::Loose);
                        else if (stage == 0 && A.settled > 1.1) { tell(Lock::Throw); stage = 1; }
                    } else if (can && stage == 0) { tell(kind == 28 || kind == 31 ? Lock::Throw : kind == 27 ? static_cast<Lock>(1 + static_cast<int>(r.range(0, 3.99))) : Lock::Stab); stage = 1; }
                    else if (kind == 29 && stage == 1 && A.lock == Lock::Stab && A.lock_t > 0.40) { tell(Lock::Throw); stage = 2; }
                    else if (kind == 31 && stage == 1 && A.lock == Lock::Throw && A.lock_t > 0.26) { tell(Lock::Stab); stage = 2; }
                    next = t + 8;
                    shown = 1;
                } else if (o.act == Act::Parry) { o.act = Act::None; o.hold = false; }
                else if (t >= next) {
                    if (shown == 0 && far < (kind == 24 ? 2.1 : 1.5)) {
                        static const Foul all[5] = {Foul::Shove, Foul::Kick, Foul::Dust, Foul::Hilt, Foul::Grab};
                        o.which = kind != 27 ? all[std::min(kind - 22, 4)] : all[static_cast<int>(r.range(0, 4.99))];
                        ++o.foul;
                        shown = kind < 26 ? 1 : 0;
                        next = t + (kind < 26 ? 60 : kind == 27 ? 70 : 130);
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
        check::that(w * 2 <= n && h * 10 >= n * 9, what, "%.0f won, %.0f got hurt, of 24", w, h);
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
        for (int t = 0; t < 300; ++t) {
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
    check::that(punished == carried_count, "a running lunge at nothing is answered before he can parry", "%.0f of %.0f swords", punished, static_cast<double>(carried_count));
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
    check::that(late == 0 && perfect == 0 && met >= answers - 2, "an answer in the heat of it is parried by a man who still reels, but never perfectly", "%.0f of 24 parried, %.0f perfectly", met, perfect);
}

// An exchange goes to and fro: a man whose stroke is parried can still parry an answer that
// takes its time, but not a quick one, and not after a perfect parry.
static void to_and_fro() {
    int answered[2][2] = {{0, 0}, {0, 0}};
    for (Sword s : carried)
        for (int perfect = 0; perfect < 2; ++perfect)
            for (int slow = 0; slow < 2; ++slow) {
                auto d = apart(s, s, reaches(s, 1));
                Order a = stroke(1), b;
                long met = -1;
                Came c;
                for (int t = 0; t < 700; ++t) {
                    const Combatant &A = d->man[0], &B = d->man[1];
                    if (b.press == 0 && (perfect ? A.doing == Doing::Striking && A.progress > 0.12 : A.doing == Doing::Raising && A.takes - A.t < 0.12)) { b.act = Act::Parry; b.cut = Cut::RightDown; b.hold = true; b.press = 1; }
                    if (met < 0 && B.open_for > 0) met = t;
                    if (met >= 0 && b.press == 1 && t == met + (slow ? 72 : 2)) { b.act = Act::Cut; b.cut = Cut::LeftDown; b.hold = false; ++b.press; }
                    if (met >= 0 && a.press == 1) { a.act = Act::Parry; a.cut = Cut::LeftDown; a.hold = true; ++a.press; }
                    d->order[0] = a;
                    d->order[1] = b;
                    d->step();
                    for (const auto& e : d->events) if (e.kind == Event::Hit && e.who == 0) ++c.hits;
                    d->events.clear();
                }
                answered[perfect][slow] += c.hits > 0;
            }
    check::that(answered[0][1] == 0 && answered[0][0] == 0 && answered[1][1] == 3 && answered[1][0] == 3, "an answer to a plain parry can be parried by a man quick enough, one to a perfect parry never");
}

// The side he points to chooses the attack, and the attack goes in there: at any distance it is made for.
static void from_every_side() {
    int met = 0, all = 0, grazed = 0;
    std::string lost;
    static const V3 way[6] = {{0, 1, 0}, {0.76, 0.65, 0}, {-0.76, 0.65, 0}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}};
    for (Sword s : carried)
        for (int k = 0; k < 6; ++k)
            for (double out : {0.15, 0.30, 0.42})
                for (double far = reaches(s, k) - 0.45; far < reaches(s, k) + 0.06; far += 0.1) {
                    auto d = apart(s, Sword::Sabre, far);
                    d->order[1].guard = k == 5 ? Guard::High : Guard::Low;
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
    check::that(met >= 0.97 * all && grazed < 0.12 * all, "pointed at a side of him, near or far, the attack from there goes in", "%.0f %% of them; %.0f %% only graze", 100.0 * met / all, 100.0 * grazed / all);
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

// Body to body. `tell` says to one of them what he is to do there, in the words the game uses.
static void tell(Order& o, Lock k) {
    if (k == Lock::Stab) { o.act = Act::Thrust; o.hold = false; ++o.press; }
    if (k == Lock::Pin) { o.act = Act::Parry; o.hold = true; ++o.press; }
    if (k == Lock::Throw) { o.which = Foul::Shove; ++o.foul; }
    if (k == Lock::Loose) { o.skip_x = 0; o.skip_y = -1; ++o.skip; }
}
static std::unique_ptr<Duel> locked(Sword a, Sword b, int taker, double far = 1.3) {
    auto d = apart(a, b, far);
    for (auto& m : d->man) m.tempo = 1;      // (Neither a beginner, who shows his throw.)
    d->order[taker].which = Foul::Grab;
    d->order[taker].foul = 1;
    for (int t = 0; t < 200 && !d->held.on; ++t) d->step();
    // (Till both can do as they like.)
    for (int t = 0; t < 120 && (d->man[0].settled < 0 || d->man[1].settled < 0); ++t) d->step();
    d->events.clear();
    return d;
}
struct Came_apart { Parted how = Parted::Even; int against = -2; double took = 0, lost[2] = {0, 0}; };
// One does this and the other, so many seconds after, that.
static Came_apart come_apart(Duel& d, int one, Lock does, Lock answers, double after) {
    Came_apart c;
    const double had[2] = {d.man[0].flesh.blood, d.man[1].flesh.blood};
    tell(d.order[one], does);
    const int late = static_cast<int>(after * 240 + 0.5);
    for (int t = 0; t < 800 && c.against == -2; ++t) {
        if (t == late) tell(d.order[1 - one], answers);
        d.step();
        c.took += 1 / 240.0;
        for (const auto& e : d.events) if (e.kind == Event::Parted) { c.how = static_cast<Parted>(e.how); c.against = e.strength > 0 ? e.who : -1; }
        d.events.clear();
    }
    for (int i = 0; i < 2; ++i) c.lost[i] = had[i] - d.man[i].flesh.blood;
    return c;
}
static void clinches() {
    // What beats what, whoever does it, with whatever sword, and however late the answer may come.
    struct Case { Lock does, answers; double from, to; Parted how; bool one_loses; } cases[] = {
        {Lock::Stab, Lock::Pin, 0, 0.69, Parted::Turned, true},          // The pin stops it, always.
        {Lock::Stab, Lock::None, 0, 0, Parted::Stabbed, false},
        {Lock::Stab, Lock::Throw, 0.0, 0.40, Parted::Stabbed, false},
        {Lock::Stab, Lock::Loose, 0.08, 0.60, Parted::Cut, false},
        {Lock::Throw, Lock::None, 0, 0, Parted::Thrown, false},
        {Lock::Throw, Lock::Pin, 0, 0.40, Parted::Thrown, false},
        {Lock::Throw, Lock::Loose, 0, 0.48, Parted::Slipped, true},
        {Lock::Pin, Lock::Throw, 0.05, 0.60, Parted::Thrown, true},
        {Lock::Pin, Lock::Stab, 0.05, 0.60, Parted::Turned, false},
    };
    constexpr int all = 9 * 9 * 2 * 3;
    std::vector<int> fine(all);
    side_by_side(all, [&](int i) {
        const Case& q = cases[i / 54];
        const int a = i % 3, b = i / 3 % 3, one = i / 9 % 2;
        const double after = lerp(q.from, q.to, i / 18 % 3 * 0.5);
        auto d = locked(carried[a], carried[b], (a + b) % 2);
        const Came_apart c = come_apart(*d, one, q.does, q.answers, after);
        fine[i] = c.how == q.how && c.against == (q.one_loses ? one : 1 - one);
        if (!fine[i]) std::printf("      (%s against %s after %.2f s: %d, against %d)\n", lock_name(q.does), lock_name(q.answers), after, static_cast<int>(c.how), c.against == one);
    });
    const int right = std::accumulate(fine.begin(), fine.end(), 0);
    check::that(right == all, "body to body each act beats what it should and loses to what it should, by whichever man, with whatever swords", "%.0f of %.0f", right, all);
    // However late in it an act is begun, it can still be answered.
    int late = 0;
    for (Lock k : {Lock::Stab, Lock::Throw, Lock::Pin}) {
        auto d = locked(Sword::Epee, Sword::Sabre, 0);
        while (d->held.t < (k == Lock::Stab ? 1.45 : 2.1)) d->step();
        const Came_apart c = come_apart(*d, 1, k, k == Lock::Stab ? Lock::Pin : k == Lock::Throw ? Lock::Loose : Lock::Throw, k == Lock::Pin ? 0.12 : 0.35);
        late += c.against == 1;
    }
    check::that(late == 3, "and what is begun at the very end of it can be answered as well", "%.0f of 3", late);
    // Both at once it is the same for both; and nobody is held for ever.
    int alike = 0;
    double longest = 0, near = 9;
    for (Lock k : {Lock::Stab, Lock::Pin, Lock::Throw, Lock::Loose, Lock::None}) {
        auto d = locked(Sword::Sabre, Sword::Sabre, 0);
        const double already = d->held.t;
        const Came_apart c = come_apart(*d, 0, k, k, 0);
        alike += c.against == -1 && absd(c.lost[0] - c.lost[1]) < 1e-9;
        if (c.against != -1 || absd(c.lost[0] - c.lost[1]) >= 1e-9) std::printf("      (both %s: %d against %d, %.4f and %.4f)\n", lock_name(k), static_cast<int>(c.how), c.against, c.lost[0], c.lost[1]);
        longest = max2(longest, c.took + already);
        for (int t = 0; t < 120; ++t) d->step();
        near = min2(near, len(flat(d->man[0].p.root - d->man[1].p.root)));
    }
    check::that(alike == 5 && longest < clinching::lasts + 0.1 && near > 1.0, "both at the same thing come off alike; at the longest it is over in 2.4 s, and they stand apart again", "%.2f s, %.2f m", longest, near);
    // The dagger wounds, and no more than a good stroke of the sword does; it kills nobody who was not nearly dead.
    double least = 9, most = 0, second = 0;
    int dead = 0;
    for (int b = 0; b < 3; ++b)
        for (int one = 0; one < 2; ++one) {
            auto d = locked(Sword::Sabre, carried[b], 0);
            const double lost = come_apart(*d, one, Lock::Stab, Lock::None, 0).lost[1 - one];
            least = min2(least, lost);
            most = max2(most, lost);
            for (int t = 0; t < 240 * 12; ++t) d->step();
            dead += d->man[1 - one].flesh.dead;
            // (And really a second time.)
            Order& o = d->order[one];
            o.act = Act::None;
            o.which = Foul::Grab;
            o.fwd = 1;
            ++o.foul;
            d->man[one].wind = 1;
            for (int t = 0; t < 480 && !d->held.on; ++t) { d->step(); if (t % 100 == 99) ++o.foul; }
            for (int t = 0; t < 80; ++t) d->step();
            second = max2(second, d->held.on ? come_apart(*d, one, Lock::Stab, Lock::None, 0).lost[1 - one] / lost : 9);
        }
    check::that(least > 0.04 && most < 0.11 && dead == 0 && second < 0.8, "a dagger costs him what an ordinary hit does, the second less, and it does not kill", "%.0f to %.0f of 100", least / 0.55 * 100, most / 0.55 * 100);
    // Whatever the winner strikes when they come apart, a man who sees it 0.35 s after it is begun can still parry.
    constexpr int tried = 3 * 3 * 8 * 3;
    std::vector<int> through(tried), landed(tried);
    for (int open = 0; open < 2; ++open)
        side_by_side(tried, [&](int i) {
            const Sword s = carried[i % 3];
            const int f = i / 3 % 3, k = i / 9 % 8, wait = i / 72 * 6;
            auto d = locked(s, Sword::Sabre, 0);
            if (f == 0) come_apart(*d, 1, Lock::Stab, Lock::Pin, 0.3);
            if (f == 1) come_apart(*d, 0, Lock::Throw, Lock::None, 0);
            if (f == 2) come_apart(*d, 1, Lock::Throw, Lock::Loose, 0.2);
            Order &a = d->order[0], &b = d->order[1];
            const int before = a.press;
            a.act = b.act = Act::None;
            a.hold = b.hold = false;
            b.guard = k == 5 ? Guard::High : Guard::Low;
            a.marked = true;
            long seen = -1;
            bool told = false;
            Came c;
            for (int t = 0; t < 420; ++t) {
                const Combatant& A = d->man[0];
                const double far = len(flat(d->man[1].p.root - A.p.root));
                a.mark = d->man[1].h.b(Thorax).x;
                a.fwd = clamp((far - reaches(s, k) + 0.1) * 5, -1, 1);
                if (a.press == before && t >= wait && far < reaches(s, k) + 0.1) { const Order o = stroke(k); a.act = o.act; a.cut = o.cut; ++a.press; }
                if (seen < 0 && A.doing == Doing::Raising) seen = t;
                if (open == 0 && seen >= 0 && t >= seen + 84 && !told) { b.act = Act::Parry; b.cut = static_cast<Cut>(std::min(k, 6)); b.hold = true; ++b.press; told = true; }
                d->step();
                count(*d, c);
            }
            if (open == 0) through[i] = c.hits > 0; else landed[i] = c.hits > 0;
        });
    const int struck = std::accumulate(through.begin(), through.end(), 0), lands = std::accumulate(landed.begin(), landed.end(), 0);
    check::that(struck == 0 && lands > 0.8 * tried, "what is struck as they come apart can still be parried, and lands if it is not", "%.0f got through parried, %.0f of 216 if not", struck, lands);
    // Taking hold: not from too far, not of a man who strikes or skips; and he who misses stands open.
    int taken[4] = {0, 0, 0, 0}, again = 0, hit = 0;
    double open_for = 9;
    for (Sword s : carried) {
        for (int k = 0; k < 4; ++k) {
            auto d = apart(s, Sword::Sabre, k == 1 ? 2.3 : 1.35);
            d->man[1].guard = d->order[1].guard = Guard::Low;
            Came c;
            // (The stroke is let go as he comes in.)
            if (k == 2) { d->order[1] = stroke(3); for (int t = 0; t < 66; ++t) d->step(); }
            d->order[0].which = Foul::Grab;
            d->order[0].foul = 1;
            long missed = -1, guards = -1;
            for (int t = 0; t < 420; ++t) {
                if (k == 3 && t == 60) { d->order[1].skip_y = -1; ++d->order[1].skip; }
                d->step();
                for (const auto& e : d->events) if (e.kind == Event::Foul && e.who == 0 && !e.how && missed < 0) missed = t;
                if (d->held.on) { ++taken[k]; break; }
                if (missed >= 0 && guards < 0) { d->order[0].act = Act::Parry; d->order[0].hold = true; if (t % 4 == 0) ++d->order[0].press; if (d->man[0].doing == Doing::Parrying) guards = t; }
                count(*d, c);
            }
            if (k == 1 && missed >= 0 && guards >= 0) open_for = min2(open_for, (guards - missed) / 240.0);
            if (k == 2) hit += c.hits > 0;
        }
        // Nor again at once.
        auto d = locked(s, Sword::Sabre, 0);
        come_apart(*d, 0, Lock::Loose, Lock::None, 0);
        ++d->order[0].foul;
        d->order[0].which = Foul::Grab;
        d->order[0].fwd = 1;
        for (int t = 0; t < 240; ++t) { d->step(); again += d->held.on; }
    }
    check::that(taken[0] == 3 && taken[1] + taken[2] + taken[3] == 0 && hit == 3, "he takes hold of a man near him, but not from afar, nor of one who strikes (who hits him) or skips away", "%.0f, %.0f", taken[0], taken[1] + taken[2] + taken[3]);
    check::that(open_for > 0.55 && open_for < 9 && again == 0, "he who misses can ward nothing for a good half second; and nobody takes hold twice running", "%.2f s", open_for);
    // A man without his sword can do it too. A dagger lost is lost.
    auto d = locked(Sword::Rapier, Sword::Sabre, 1);
    d->man[0].disarm(d->w, {1, 0, 0});
    const Came_apart bare = come_apart(*d, 0, Lock::Stab, Lock::None, 0);
    auto e = locked(Sword::Rapier, Sword::Sabre, 1);
    come_apart(*e, 0, Lock::Stab, Lock::Pin, 0.2);
    for (int t = 0; t < 480; ++t) e->step();
    const bool lies = e->man[0].dagger == Dagger::Lost && e->man[0].dagger_x.y < 0.05;
    check::that(bare.how == Parted::Stabbed && bare.against == 1 && lies && !e->man[0].may_lock(Lock::Stab), "a man without his sword still has his dagger; pinned, he loses that, and it lies on the floor");
    {
        // Held, he does not tear loose; caught while he was thrown back he is the slower to act, but does what he was told
        // meanwhile; no breath comes back in there; and to give up one act for another costs some.
        auto p = locked(Sword::Sabre, Sword::Sabre, 0);
        tell(p->order[0], Lock::Pin);
        for (int t = 0; t < 40; ++t) p->step();
        tell(p->order[1], Lock::Loose);
        for (int t = 0; t < 120; ++t) p->step();
        const bool fast = p->held.on && p->man[1].refused == Refused::Pinned;
        auto q = apart(Sword::Sabre, Sword::Sabre, 1.3);
        q->man[1].stop(1.05, {});
        q->order[0].which = Foul::Grab;
        q->order[0].foul = 1;
        while (!q->held.on) q->step();
        const double dazed = -q->man[1].settled;
        tell(q->order[1], Lock::Throw);
        bool throws = false;
        for (int t = 0; t < 200 && q->held.on; ++t) { q->step(); throws = throws || q->man[1].lock == Lock::Throw; }
        auto g = locked(Sword::Sabre, Sword::Sabre, 0);
        for (auto& m : g->man) m.wind = 0.5;
        for (int t = 0; t < 200; ++t) g->step();
        const bool none = g->man[0].wind <= 0.5 && g->man[1].wind <= 0.5;
        double left[2];
        for (int k = 0; k < 2; ++k) {
            auto c = locked(Sword::Sabre, Sword::Sabre, 0);
            c->man[0].wind = 0.8;
            tell(c->order[0], k ? Lock::Stab : Lock::Throw);
            for (int t = 0; t < 50; ++t) c->step();
            if (k) tell(c->order[0], Lock::Throw);
            for (int t = 0; t < 10; ++t) c->step();
            left[k] = c->man[0].wind;
        }
        check::that(fast && dazed > 0.45 && throws && none && left[0] - left[1] > 0.10, "a pin holds him who would tear loose; dazed he is slower, but what he was told he does; no breath comes back, and changing his mind costs some", "%.2f s, %.2f", dazed, left[0] - left[1]);
    }
    // How it looks. No limb leaps, neither blade goes through a head, and he who is thrown keeps his feet.
    double fastest = 0, into = 0, lowest = 9, flies = 0, turns = 0;
    const char* where = "";
    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b)
            for (int k = 0; k < 5; ++k)
                for (int one = 0; one < 2; ++one) {
                    auto g = locked(carried[a], carried[b], 0);
                    static const Lock does[5] = {Lock::Stab, Lock::Stab, Lock::Throw, Lock::Throw, Lock::Loose}, answers[5] = {Lock::None, Lock::Pin, Lock::None, Lock::Loose, Lock::None};
                    tell(g->order[one], does[k]);
                    V3 was[2] = {g->man[0].dagger_x, g->man[1].dagger_x};
                    Q lay[2] = {g->man[0].dagger_q, g->man[1].dagger_q};
                    for (int t = 0; t < 520; ++t) {
                        if (t == 60) tell(g->order[1 - one], answers[k]);
                        if (!g->held.on) for (auto& o : g->order) { o.act = Act::None; o.hold = false; }
                        g->step();
                        for (int i = 0; i < 2; ++i) {
                            const Combatant &A = g->man[i], &B = g->man[1 - i];
                            if (g->held.on && len(A.h.b(HandL).v) > fastest) { fastest = len(A.h.b(HandL).v); where = lock_name(A.lock); }
                            lowest = min2(lowest, A.h.b(Pelvis).x.y);
                            turns = max2(turns, len(A.h.b(ThighR).w));
                            flies = max2(flies, len(A.dagger_x - was[i]) * 240);
                            const Q by = A.dagger_q * conj(lay[i]);
                            turns = max2(turns, 0.25 * 2 * dacos(min2(1, absd(by.w))) * 240);      // (A small thing may turn quicker.)
                            was[i] = A.dagger_x;
                            lay[i] = A.dagger_q;
                            if (g->held.on && g->held.t > 0.3) {
                                const Body& W = g->w.bodies[A.weapon];
                                const SwordDef& d = sword_def(A.sword);
                                const V3 h0 = W.point(V3{} - d.com), h1 = W.point(V3{0, d.blade, d.curve} - d.com), head = B.h.b(Head).x;
                                const double u = clamp(dot(head - h0, h1 - h0) / len2(h1 - h0), 0, 1);
                                into = max2(into, 0.087 - len(head - (h0 + (h1 - h0) * u)));
                            }
                        }
                    }
                }
    std::printf("      (left hand at most %.1f m/s (%s), dagger %.1f m/s, turning %.0f rad/s, hips no lower than %.2f m, a blade %.3f m into a head)\n", fastest, where, flies, turns, lowest, into);
    check::that(fastest < 11 && flies < 9 && turns < 60, "body to body no hand leaps, nor the dagger, nor a leg", "%.1f m/s, %.1f m/s", fastest, flies);
    check::that(into < 0.01 && lowest > 0.62, "no blade goes through the other's head, and he who is thrown keeps his feet", "%.3f m, %.2f m", into, lowest);
    // The dagger is in the hand it is drawn with, and goes where the wound is.
    double off = 0;
    for (Sword s : carried) {
        auto g = locked(s, s, 0);
        tell(g->order[0], Lock::Stab);
        V3 point{};
        for (int t = 0; t < 400 && g->held.on; ++t) { point = g->man[0].dagger_x + rotate(g->man[0].dagger_q, V3{0, 0.17, 0}); g->step(); }
        off = max2(off, len(point - g->man[1].h.b(Abdomen).x));
    }
    check::that(off < 0.22, "and its point is in him when it wounds", "%.2f m from the middle of him", off);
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
    int back = 0, held_up = 0, blind = 0, stopped = 0, seized = 0, clean = 0;
    for (Sword s : carried) {
        for (int f = 0; f < 5; ++f) {
            auto d = with(Sword::Sabre, s, 1.4);
            Order &a = d->order[0], &b = d->order[1];
            const double x = d->man[1].p.root.z;
            if (all[f] == Foul::Hilt) { b.act = Act::Cut; b.hold = true; b.press = 1; for (int t = 0; t < 150; ++t) d->step(); d->events.clear(); }
            a.which = all[f];
            a.foul = 1;
            a.keep = true;
            const double wind = d->man[0].wind;
            bool held = false;
            for (int t = 0; t < 180; ++t) { if (all[f] == Foul::Kick && t == 60) b.fwd = -1; d->step(); held = held || d->man[1].doing == Doing::Clinched; }
            const Combatant &A = d->man[0], &B = d->man[1];
            if (all[f] == Foul::Shove) back += x - B.p.root.z > 0.35;
            if (all[f] == Foul::Kick) { auto e = with(Sword::Sabre, s, 1.4); for (int t = 0; t < 180; ++t) { if (t == 60) e->order[1].fwd = -1; e->step(); } held_up += x - B.p.root.z < 0.75 * (x - e->man[1].p.root.z); }
            if (all[f] == Foul::Dust) blind += B.blind > 0.1;
            if (all[f] == Foul::Hilt) stopped += B.doing != Doing::Raised;
            if (all[f] == Foul::Grab) seized += held;
            clean += B.flesh.wounds.empty() && A.wind < wind;
        }
    }
    check::that(back == 3 && held_up == 3 && blind == 3 && stopped == 3 && seized == 3, "a shove sends him back, a kick keeps him from getting away, dust blinds him, a hilt stops his stroke, and the last takes hold of him");
    if (back + held_up + blind + stopped + seized != 15) std::printf("      (%d %d %d %d %d of 3)\n", back, held_up, blind, stopped, seized);
    check::that(clean == 15, "none of them wounds him, and each costs breath", "%.0f of 15", clean);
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
                    a.keep = true;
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
    check::that(struck == 0, "and what is struck on the heels of any of them can still be parried", "%.0f of %.0f could not", struck, tried);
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
    int caught = 0, alike = 0, wrested = 0, armed = 0, late = 0;
    for (Sword s : carried) {
        for (Foul f : {Foul::Shove, Foul::Kick, Foul::Hilt}) {
            auto d = with(s, Sword::Sabre, 1.25);
            d->order[1].fwd = -1;
            for (int t = 0; t < 14; ++t) d->step();
            d->order[0].which = f;
            d->order[0].foul = 1;
            for (int t = 0; t < 100; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Foul) caught += e.how; d->events.clear(); }
        }
        for (int f = 0; f < 5; ++f) {
            auto d = with(s, s, 1.3);
            int met[2] = {-1, -1};
            for (auto& o : d->order) { o.which = all[f]; o.foul = 1; o.keep = true; }
            for (int t = 0; t < 100; ++t) { d->step(); for (const auto& e : d->events) if (e.kind == Event::Foul) met[e.who] = e.how; d->events.clear(); }
            // (A clinch is told once, by him who took hold; both at once have hold.)
            alike += met[0] == met[1] && d->man[0].doing == d->man[1].doing;
        }
        // Seized straight after a perfect parry the sword comes away, whatever it was he struck with.
        for (Sword his : carried)
            for (int k = 0; k < 7; ++k) {
                auto d = apart(s, his, reaches(his, k));
                Order &a = d->order[0], &b = d->order[1];
                b = stroke(k);
                bool perfect = false;
                for (int t = 0; t < 400; ++t) {
                    if (a.press == 0 && d->man[1].doing == Doing::Striking && d->man[1].should() - d->man[1].t < 0.10) { a.act = Act::Parry; a.cut = static_cast<Cut>(k); a.hold = true; a.press = 1; }
                    if (!perfect && d->man[0].wrests > 0 && d->man[1].armed()) { perfect = true; a.act = Act::None; a.hold = false; a.which = Foul::Grab; a.foul = 1; a.keep = true; a.fwd = 1; }
                    d->step();
                }
                armed += perfect;
                wrested += perfect && !d->man[1].armed();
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
    check::that(alike == 15, "and done by both at once they do the same to both", "%.0f of 15", alike);
    check::that(armed > 40 && wrested == armed, "seized straight after a perfect parry, the sword always comes away", "%.0f of %.0f", wrested, armed);
    check::that(late > 3 * 0.65 * 240, "one that meets nothing holds up his next stroke", "%.2f s", late / 720.0);
    {
        // Lunge after lunge with the same button is the same thing again, and earns nothing.
        auto e = apart(Sword::Sabre, Sword::Sabre, 4.5);
        Order o;
        int same = 0;
        for (int t = 0; t < 240 * 12; ++t) {
            const Combatant& A = e->man[0];
            if (A.doing == Doing::Guarding) { e->man[0].wind = 1; o.act = Act::Thrust; o.hold = true; if (t % 8 == 0) ++o.press; }
            if (A.doing == Doing::Raised && A.act == Act::Lunge && A.t > 0.02) o.hold = false;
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
                    const Swing a = drawn(carried[s]).attack(k, 0, 0), b = drawn(carried[o]).attack(q, 0, 0);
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
        d->start(carried[i % 3], carried[i / 3 % 3], 1, 900 + i);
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

// All of it, or with an argument one part: 1 the rules, 4 more of them, 5 what no gentleman does, 2 the players of one idea, 3 whole duels.
int main(int argc, char** argv) {
    const int part = argc > 1 ? argv[1][0] - '0' : 0;
    if (part == 0 || part == 1) {
        strokes();
        parries();
        reactions(false);
        reactions(true);
        pointing();
        moving_man();
        guards();
        hands();
        aimed();
    }
    if (part == 0 || part == 4) {
        skipping();
        exchanges();
        to_and_fro();
        from_every_side();
        never_hangs();
        their_own();
    }
    if (part == 0 || part == 5) dishonour();
    if (part == 0 || part == 6) clinches();
    if (part == 0 || part == 2) no_easy_way(0, 16);
    if (part == 0 || part == 7) no_easy_way(16, 32);
    if (part == 0 || part == 3) {
        smooth();
        taking_up();
        what_wounds();
        lodged();
        whole_duels();
    }
    return check::done();
}
