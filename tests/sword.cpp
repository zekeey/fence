// A fighter with a sword: guards held, cuts and thrusts made, a cut parried
// by blades meeting, a sword knocked out of a loose hand. Everything goes
// through the muscles and the grip.
#include "fighter.hpp"

static void guards() {
    struct R { double off = 0, still = 0, place = 0; bool good = true; } r[sword_count][guard_count];
    side_by_side(sword_count * guard_count, [&](int i) {
        int k = i / guard_count, g = i % guard_count;
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, guard_pose(static_cast<Guard>(g), static_cast<Sword>(k)));
        R& o = r[k][g];
        for (int t = 0; t < 240 * 4; ++t) {
            f.think(w); w.step(); f.after(w);
            // (Hanging, the second hand may need a moment to close, as he is put there.)
            if ((!both_on(f) && (g != static_cast<int>(Guard::Hanging) || t > 24)) || on_himself(w, f)) o.good = false;
            if (t < 480) continue;
            const Body &W = w.bodies[f.m.weapon], &T = f.h.b(Thorax);
            o.off = max2(o.off, degrees_between(rotate(W.q, axis_y), f.want.point));
            o.still = max2(o.still, len(W.w));
            o.place = max2(o.place, len(f.h.b(HandR).point({-0.03, -0.028, 0}) - T.x - f.want.at));
        }
        o.good = o.good && !f.fell && f.c.steps == 0;
    });
    for (int k = 0; k < sword_count; ++k) {
        double off = 0, still = 0, place = 0;
        bool good = true;
        for (int g = 0; g < guard_count; ++g) {
            const R& x = r[k][g];
            if (sword_def(static_cast<Sword>(k)).off != 0 && g == static_cast<int>(Guard::Hanging)) {
                check::that(x.good && x.off < 8 && x.still < 0.25, "holds a two-handed sword hanging with both hands", "point within %.0f degrees", x.off);
                check::todo(x.place < 0.06, "and as high as he means to", "%.2f m off", x.place);
                continue;
            }
            off = max2(off, x.off); still = max2(still, x.still); place = max2(place, x.place); good = good && x.good; }
        std::string what = std::string("holds its guards with the ") + sword_def(static_cast<Sword>(k)).name + ", every hand on it, clear of himself";
        check::that(good && off < 8 && still < 0.25 && place < 0.06, what.c_str(), "point within %.0f degrees, hand within %.3f m", off, place);
    }
    // From guard to guard, every one to every other. A hand that cannot
    // follow may open on the way, but never both at once, and both are on the
    // handle again soon after, the blade clear of himself.
    constexpr int ways = guard_count * guard_count;
    constexpr int moments = 4;  // Each begun at four different moments.
    std::vector<std::atomic<int>> lost(sword_count * ways), slow(sword_count * ways), fell(sword_count * ways), leant(sword_count * ways);
    std::vector<double> miss(sword_count * ways * moments);
    side_by_side(sword_count * ways * moments, [&](int all) {
        const int i = all / moments, wait = 24 + 97 * (all % moments);
        int k = i / ways, a = i % ways / guard_count, b = i % guard_count;
        if (a == b) return;
        Sword s = static_cast<Sword>(k);
        SwordPose from = guard_pose(static_cast<Guard>(a), s), to = guard_pose(static_cast<Guard>(b), s);
        Stroke move = guard_change(static_cast<Guard>(a), static_cast<Guard>(b), s);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, from);
        bool off = false;
        int leaning = 0;
        for (int t = 0; t < 816 + wait; ++t) {
            f.want = move.at((t - wait) / 240.0);
            f.think(w); w.step(); f.after(w);
            off = off || !in_hand(f);
            if (t >= 576 + wait) leaning += on_himself(w, f);
        }
        lost[i] += off;
        slow[i] += !both_on(f);
        leant[i] += leaning > 60;
        fell[i] += f.fell;
        miss[all] = off ? 0 : degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), to.point);
    });
    for (int k = 0; k < sword_count; ++k) {
        // The hanging guard apart: two hands cannot follow a sword straight
        // into or out of it; that wants a path of its own.
        int l = 0, sl = 0, fe = 0, hl = 0;
        double worst = 0;
        bool two = sword_def(static_cast<Sword>(k)).off != 0;
        for (int i = k * ways; i < (k + 1) * ways; ++i) {
            bool hanging = i % ways / guard_count == static_cast<int>(Guard::Hanging) || i % guard_count == static_cast<int>(Guard::Hanging);
            if (two && hanging) { hl += max2(max2(lost[i], slow[i]), leant[i]); fe += fell[i]; continue; }
            l += lost[i]; sl += slow[i] + leant[i]; fe += fell[i];
            for (int q = 0; q < moments; ++q) worst = max2(worst, miss[i * moments + q]);
        }
        std::string what = std::string("goes from any guard to any other with the ") + sword_def(static_cast<Sword>(k)).name;
        check::that(l == 0 && fe == 0 && sl <= 1 && worst < 25, what.c_str(), "within %.0f degrees", worst);
        check::todo(worst < 10, "and comes to it exactly, the handle not left askew in his fists", "within %.0f degrees", worst);
        if (two) check::that(hl <= 1, "and into and out of the hanging guard with both hands", "%.0f of 40 times a hand comes off for good, or the blade rests on him", hl);
    }
}

struct Meeting {
    double steel = 0, body = 0;    // Impulses, N s, of the attacker's blade, up to a moment after the first touch.
    double steel_at = 9, body_at = 9;
    bool attacker_holds = false, defender_holds = false, fell = false;
};
// The defender: 0 unarmed, 1 parrying, 2 holding his guard; with a longsword
// in the middle guard unless told otherwise.
static Meeting meet(int sword, Cut cut, int defence, double grip, double apart, double aside = 0, sketch::Sheet* sheet = nullptr, int row = 0,
                    Guard guard = Guard::Middle, Sword with = Sword::Long) {
    World w;
    const SwordPose ready = guard_pose(guard, with);
    Fighter a, b;
    // A thrust is made with a lunge, from out of reach.
    const bool lunge = cut == Cut::Thrust;
    Stroke s = lunge ? lunge_thrust(static_cast<Sword>(sword)) : cut_stroke(cut, static_cast<Sword>(sword));
    int from = lunge ? 9999 : 60;
    a.enter(w, 0, {aside, 0, 0}, 0, sword, s.from);
    b.enter(w, 1, {0, 0, -apart}, pi, defence ? static_cast<int>(with) : -1, ready);
    Meeting m;
    for (int t = 0; t < 420; ++t) {
        if (lunge) {
            a.in.lunge = t > 30 && t < 330 ? 0.5 : 0;
            if (from > 999 && a.c.lunging && a.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(static_cast<Sword>(sword)) * 240);
        }
        double u = (t - from) / 240.0;
        a.want = s.at(max2(u, 0));
        a.m.effort(a.in, u >= 0 && u < (lunge ? 1.1 : s.time + 0.1));
        b.in.grip = grip;
        if (defence == 1) {
            b.want = parry_stroke(cut, ready).at(max2(u, 0));
            b.m.effort(b.in, u >= 0 && u < 0.5);
        }
        a.think(w); b.think(w);
        w.step();
        a.after(w); b.after(w);
        for (const auto& e : w.touches) {
            if (e.a != a.m.weapon && e.b != a.m.weapon) continue;
            int o = e.a == a.m.weapon ? e.b : e.a;
            // Only the blow: what comes after its first moment is leaning, and so
            // is a blade that comes to rest on him after the stroke is over. One
            // that still arrives with some speed then has struck him all the same.
            const bool late = u > (lunge ? 1.0 : s.time + 0.1) + 0.05;
            if (u > m.body_at + 0.05 || (late && m.body_at > 8 && (u > s.time + 0.8 || absd(dot(e.speed, e.n)) < 2))) continue;
            if (b.armed && o == b.m.weapon) { m.steel += e.impulse; m.steel_at = min2(m.steel_at, u); }
            else if (w.bodies[o].owner == 1) {
                // Of a thrust only the point is a hit; a blade turned aside may lie along him.
                if (cut == Cut::Thrust && ((e.a == a.m.weapon ? e.ta : e.tb) < 0.9 || (e.a == a.m.weapon ? e.sa : e.sb) != 0)) continue;
                m.body += e.impulse;
                m.body_at = min2(m.body_at, u);
            }
        }
        // A point that has gone in pushes little: it has landed all the same.
        for (const auto& l : w.lodged)
            if (l.weapon == a.m.weapon && w.bodies[l.body].owner == 1 && l.deepest > 0.02) {
                m.body = max2(m.body, 5);
                m.body_at = min2(m.body_at, u);
            }
        if (sheet && t >= 60 && (t - 60) % 12 == 0 && (t - 60) / 12 < sheet->cols)
            sheet->panel(row * sheet->cols + (t - 60) / 12, w, {0, 0, -apart / 2});
    }
    m.attacker_holds = a.h.holds(0) >= 0;
    m.defender_holds = b.armed && b.h.holds(0) >= 0;
    m.fell = a.fell || b.fell;
    return m;
}

// Every cut and the thrust, against an open man and against one who moves
// his blade from the middle guard into its way as it starts, at distances
// and offsets the parries were not searched on. Stopped means the blades
// meet first, he keeps his sword and his feet, and little reaches him.
static void parries() {
    constexpr int tries = 24;
    static Meeting open[cut_count][tries], shut[cut_count][tries], still[cut_count][tries];
    double apart[tries], aside[tries];
    Rng rng(4242);
    for (int k = 0; k < tries; ++k) { apart[k] = rng.range(1.22, 1.38); aside[k] = rng.range(-0.08, 0.1); }
    side_by_side(cut_count * tries * 3, [&](int i) {
        int c = i / (tries * 3), k = i / 3 % tries, d = i % 3;
        Cut cut = static_cast<Cut>(c);
        // (The lunge carries a thrust from out of reach.)
        double far = apart[k] + (cut == Cut::Thrust ? 0.42 : 0);
        (d == 0 ? open : d == 1 ? shut : still)[c][k] = meet(0, cut, d, 0.6, far, aside[k]);
    });
    int good = 0, least = tries, all = 0, idle = 0, better = 0, points = 0, worst = tries;
    for (int c = 0; c < cut_count; ++c) {
        double mean = 0, left = 0;
        int stops = 0, stood = 0, land = 0;
        for (auto& m : open[c]) { mean += m.body / tries; land += m.body > 0.5; }
        if (static_cast<Cut>(c) != Cut::Thrust) least = static_cast<int>(min2(least, land));
        auto stopped = [&](const Meeting& m) {
            return m.steel_at < m.body_at && m.defender_holds && !m.fell && m.body < 0.25 * max2(mean, 2);
        };
        for (auto& m : shut[c]) { left += m.body / tries; stops += stopped(m); }
        for (auto& m : still[c]) stood += stopped(m);
        std::printf("      %-28s open %5.1f N s on the body, landing %d; parried %5.1f, stopped %d of %d (holding the middle guard, %d)\n",
                    cut_name(static_cast<Cut>(c)), mean, land, left, stops, tries, stood);
        if (static_cast<Cut>(c) == Cut::Thrust) { points = stops; continue; }
        good += stops;
        idle += stood;
        better += stops > stood;
        worst = static_cast<int>(min2(worst, stops));
        all += tries;
    }
    sketch::Sheet sheet(12, 2, 190, 200, 70);
    meet(0, Cut::Down, 0, 0.6, 1.3, 0, &sheet, 0);
    meet(0, Cut::Down, 1, 0.6, 1.3, 0, &sheet, 1);
    sketch::write_png(sheet.im, "build/visual/parry.png");
    check::that(least * 10 >= tries * 8, "every cut lands on an open man", "%.0f times in %.0f at worst", least, tries);
    // (A thrust carried by a lunge lands some four times in five: 24 tries are too few to tell that from less.)
    constexpr int many = 96;
    std::vector<int> lands(many);
    Rng more(4243);
    double off[many], from[many];
    for (int k = 0; k < many; ++k) { from[k] = more.range(1.22, 1.38) + 0.42; off[k] = more.range(-0.08, 0.1); }
    side_by_side(many, [&](int k) { lands[k] = meet(0, Cut::Thrust, 0, 0.6, from[k], off[k]).body > 0.5; });
    int went_in = 0;
    for (int x : lands) went_in += x;
    check::that(went_in * 10 >= many * 7, "and at least seven thrusts in ten, out of a lunge", "%.0f of %.0f", went_in, many);
    check::that(good * 3 >= all * 2, "and two cuts in three are stopped by a blade brought into their way", "%.0f of %.0f", good, all);
    check::that(better == cut_count - 1, "more than by only standing on guard", "for %.0f of %.0f strokes", better, cut_count - 1);
    check::that(worst * 3 >= tries, "and of each kind one in three at least", "%.0f of %.0f at worst", worst, tries);
    check::that(points * 2 >= tries, "and half the thrusts", "%.0f of %.0f", points, tries);
    std::printf("      (standing on guard stops %d of %d)\n", idle, all);
    // The parries were found for a longsword against a longsword, from the
    // middle guard. How far they serve otherwise:
    struct Other { const char* what; Guard guard; Sword mine, his; };
    const Other others[] = {
        {"parries as well from the high guard", Guard::High, Sword::Long, Sword::Long},
        {"from the right guard", Guard::Right, Sword::Long, Sword::Long},
        {"from the left guard", Guard::Left, Sword::Long, Sword::Long},
        {"with the greatsword", Guard::Middle, Sword::Great, Sword::Long},
        {"with the rapier", Guard::Middle, Sword::Rapier, Sword::Long},
        {"against the greatsword", Guard::Middle, Sword::Long, Sword::Great},
        {"against the rapier", Guard::Middle, Sword::Long, Sword::Rapier},
    };
    constexpr int kinds = sizeof others / sizeof others[0], each = 8;
    std::vector<std::atomic<int>> stops(kinds);
    side_by_side(kinds * (cut_count - 1) * each, [&](int i) {
        const Other& o = others[i / each / (cut_count - 1)];
        const Cut cut = static_cast<Cut>(i / each % (cut_count - 1));
        const Meeting m = meet(static_cast<int>(o.his), cut, 1, 0.6, apart[i % each], aside[i % each], nullptr, 0, o.guard, o.mine);
        stops[&o - others] += m.steel_at < m.body_at && m.defender_holds && !m.fell && m.body < 1.5;
    });
    for (int k = 0; k < kinds; ++k) check::todo(stops[k] * 2 >= (cut_count - 1) * each, others[k].what, "%.0f of %.0f cuts", stops[k], (cut_count - 1) * each);
}

static void disarms() {
    // The same strokes beaten into a sword held loosely, and firmly. Only
    // those that really struck the steel are counted.
    std::atomic<int> loose{0}, firm{0}, n{0};
    side_by_side(48, [&](int i) {
        Rng rng(40 + i);
        Cut c = static_cast<Cut>(i % 3);
        double aside = rng.range(-0.15, 0.15), apart = rng.range(1.25, 1.5);
        int d = i % 2 ? 2 : 3;
        Meeting x = meet(0, c, d, 0.12, apart, aside), y = meet(0, c, d, 0.95, apart, aside);
        if (x.steel < 3 || y.steel < 3) return;
        ++n;
        loose += !x.defender_holds;
        firm += !y.defender_holds;
    });
    check::that(n >= 12 && loose * 4 >= n, "a hard beat knocks a sword from a loose hand", "%.0f of %.0f times", loose, n);
    check::that(loose > 3 && firm * 3 <= loose, "far less often from a firm one", "%.0f of %.0f times", firm, n);
}

static void let_go() {
    World w;
    Fighter f;
    f.enter(w, 0, {}, 0, 0, guard_pose(Guard::Middle));
    for (int t = 0; t < 240; ++t) { f.think(w); w.step(); f.after(w); }
    bool had = f.h.holds(0) >= 0 && f.h.holds(1) >= 0;
    f.h.limb_strength[forearm(0)] = f.h.limb_strength[forearm(1)] = 0;
    for (int t = 0; t < 480; ++t) { f.think(w); w.step(); f.after(w); }
    check::that(had && f.h.holds(0) < 0 && f.h.holds(1) < 0 && w.bodies[f.m.weapon].x.y < 0.3,
                "with the forearms spent the sword falls from both hands", "it lies %.2f m up", w.bodies[f.m.weapon].x.y);
    check::that(!f.fell, "and he stays on his feet without it");
}

// Made ready in the middle of fetching, or with a hand on the other man's
// blade: he stands in guard, and the other's sword stays where it was.
static void interrupted() {
    World w;
    Fighter a, b;
    a.enter(w, 0, {}, 0, 1, guard_pose(Guard::Middle, Sword::Rapier));
    b.enter(w, 1, {0, 0, -1.2}, pi, 0, guard_pose(Guard::Middle, Sword::Long));
    bool has = false;
    for (int t = 0; t < 600 && !has; ++t) {
        a.m.aim(w, a.h, a.c, a.want, a.in);
        b.m.aim(w, b.h, b.c, b.want, b.in);
        if (t > 120) has = a.m.seize(w, a.h, b.m.weapon, Sword::Long, V3{-1, 0, 0}, a.in);
        a.c.update(a.h, a.in, w.params.dt);
        b.c.update(b.h, b.in, w.params.dt);
        w.step();
        a.after(w); b.after(w);
    }
    V3 was = w.bodies[b.m.weapon].x;
    a.m.ready(w, a.h, a.c, a.want, {0, 0, 3}, 0, a.in);
    check::that(has && len(w.bodies[b.m.weapon].x - was) < 1e-9 && b.h.holds(0) == b.m.weapon, "made ready while he has hold of a blade, he leaves the other's sword be");
    // (The other man goes on standing where he is.)
    auto both = [&] { b.think(w); w.step(); a.after(w); b.after(w); };
    for (auto& g : w.grips) if (g.weapon == a.m.weapon) { g.on = false; g.free_for = 9; }
    Body& W = w.bodies[a.m.weapon];
    W.x = {0.4, 0.09, 2.4};  // (Not with its cup in the floor.)
    W.q = from_axes({0, 1, 0}, {0, 0, -1}, {-1, 0, 0});
    W.v = W.w = {};
    for (int t = 0; t < 240 * 20 && a.c.bow_now < 0.6; ++t) {
        a.m.fetch(w, a.h, a.c, a.want, a.in);
        a.c.update(a.h, a.in, w.params.dt);
        both();
    }
    const bool bent = a.c.bow_now >= 0.6;
    a.m.ready(w, a.h, a.c, a.want, {0, 0, 3}, 0, a.in);
    a.fell = false;
    for (int t = 0; t < 480; ++t) { a.think(w); both(); }
    std::printf("      (bent %d, fell %d, %s, pelvis %.2f, holds %d)\n", bent, a.fell, mode_name(a.c.mode), a.h.b(Pelvis).x.y, a.h.holds(0));
    check::that(bent && !a.fell && a.c.mode == Mode::Stand && a.h.b(Pelvis).x.y > 0.88 && a.h.holds(0) == a.m.weapon, "made ready while bent to the floor, he stands in guard");
}

// The next bout starts as clean as the first.
static void second_round() {
    int same = 0;
    for (int k = 0; k < sword_count; ++k) {
        World w;
        Fighter f;
        Stroke s = cut_stroke(Cut::RightDown, static_cast<Sword>(k));
        f.enter(w, 0, {}, 0, k, s.from);
        uint64_t h[2];
        for (auto& x : h) {
            for (int t = 0; t < 360; ++t) {
                f.want = s.at((t - 60) / 240.0);
                f.m.effort(f.in, t >= 60 && t < 180);
                f.think(w); w.step(); f.after(w);
            }
            x = w.hash();
            w.tick = 0;
            f.m.ready(w, f.h, f.c, s.from, {}, 0, f.in);
        }
        same += h[0] == h[1];
    }
    check::that(same == sword_count, "a second round goes exactly as the first", "%.0f of 4 swords", same);
}

static void same_twice() {
    uint64_t h[2];
    int met = 0;
    for (auto& x : h) {
        World w;
        Fighter a, b;
        Stroke s = cut_stroke(Cut::RightDown, Sword::Long);
        a.enter(w, 0, {}, 0, 0, s.from);
        b.enter(w, 1, {0, 0, -1.1}, pi, 3, guard_pose(Guard::Left));
        for (int t = 0; t < 300; ++t) { a.want = s.at(t / 240.0); a.think(w); b.think(w); w.step(); a.after(w); b.after(w); met += !w.touches.empty(); }
        x = w.hash();
    }
    check::that(h[0] == h[1] && met > 0, "the same fight comes out the same");
}

int main() {
    guards();
    parries();
    disarms();
    let_go();
    interrupted();
    second_round();
    same_twice();
    return check::done();
}
