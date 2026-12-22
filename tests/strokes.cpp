// The strokes of every sword: how fast, edge leading, the sword kept and
// himself unhurt; at one set moment, and at any. Draws docs/visual/cuts.png.
#include "fighter.hpp"

static void cuts() {
    struct R { double speed = 0, edge = 0, off = 9, himself = 0; int slips = 0; bool kept = false, up = false, gone = false; } r[sword_count][cut_count];
    sketch::Sheet sheet(12, cut_count, 150, 200, 70);
    side_by_side(sword_count * cut_count, [&](int i) {
        int k = i / cut_count, ci = i % cut_count;
        const SwordDef& d = sword_def(static_cast<Sword>(k));
        Stroke s = cut_stroke(static_cast<Cut>(ci), static_cast<Sword>(k));
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, s.from);
        R& o = r[k][ci];
        double best = 0;
        bool was = true;
        for (int t = 0; t < 240 * 8; ++t) {
            double u = (t - 60) / 240.0;
            f.want = s.at(max2(u, 0));
            f.m.effort(f.in, u >= 0 && u < s.time + 0.1);
            f.think(w); w.step(); f.after(w);
            // Held on to for seconds afterwards, and never into himself. (A hand may
            // open and take a better hold, once or twice, the other holding on.)
            o.gone = o.gone || (f.h.holds(0) != f.m.weapon && f.h.holds(1) != f.m.weapon);
            if (u > s.time + 0.5) { bool now = both_on(f); o.slips += was && !now; was = now; }
            for (const auto& e : w.touches) {
                int b = e.a == f.m.weapon ? e.b : e.a;
                if (w.bodies[b].owner == 0) o.himself = max2(o.himself, absd(dot(e.speed, e.n)));
            }
            if (u > 0 && u < s.time + 0.1) {
                const Body& W = w.bodies[f.m.weapon];
                V3 y = rotate(W.q, axis_y), p = W.point(V3{0, d.blade * 0.85, 0} - d.com), v = W.velocity_at(p);
                bool thrust = static_cast<Cut>(ci) == Cut::Thrust;
                double along = dot(v, y);
                double sp = thrust ? along : len(v - y * along);
                // In front of him, where a man would be.
                double off = max2(absd(p.x) - 0.25, max2(0, absd(p.y - 1.2) - 0.35));
                if (p.z < -0.7 && off <= 0 && sp > best) {
                    best = o.speed = sp;
                    o.edge = thrust ? degrees_between(v, y) : degrees_between(v - y * along, rotate(W.q, -axis_z));
                    o.off = off;
                }
            }
            if (k == 0 && t >= 60 && (t - 60) % 12 == 0 && (t - 60) / 12 < 12) sheet.panel(ci * 12 + (t - 60) / 12, w, flat(f.c.com));
        }
        o.kept = both_on(f);
        o.up = !f.fell;
    });
    sketch::write_png(sheet.im, "docs/visual/cuts.png");
    for (int k = 0; k < sword_count; ++k)
        for (int c = 0; c < cut_count; ++c) {
            const R& o = r[k][c];
            bool thrust = static_cast<Cut>(c) == Cut::Thrust;
            std::string what = std::string(sword_def(static_cast<Sword>(k)).name) + ": " + cut_name(static_cast<Cut>(c));
            bool ok = o.kept && o.up && !o.gone && o.slips <= 2 && o.himself < 1.5 && o.speed > (thrust ? 2.5 : 9) && o.edge < 25;
            check::that(ok, what.c_str(), thrust ? "%.1f m/s, %.0f degrees off its line" : "%.1f m/s, the edge %.0f degrees off its path", o.speed, o.edge);
            if (!ok) std::printf("      (slips afterwards %d, meets himself at %.1f m/s, kept %d, up %d)\n", o.slips, o.himself, o.kept, o.up);
        }
}

// How fast the blade goes, edge leading, where it would meet a man who stands
// before him at striking distance; 0 anywhere else.
static double reaching(const World& w, const Fighter& f, const SwordDef& d, double face, bool thrust) {
    const Body& W = w.bodies[f.m.weapon];
    const Q back = yaw_q(-face);
    const V3 at = flat(f.h.b(Pelvis).x), going = flat(f.h.b(Pelvis).v);
    const V3 y = rotate(back, rotate(W.q, axis_y));
    double best = 0;
    for (double part : {0.85, 0.95}) {
        const V3 q = W.point(V3{0, d.blade * (thrust ? 1 : part), 0} - d.com);
        const V3 p = rotate(back, q - at), v = rotate(back, W.velocity_at(q) - going);
        const double along = dot(v, y), sp = thrust ? along : len(v - y * along);
        const double edge = thrust ? degrees_between(v, y) : degrees_between(v - y * along, rotate(back, rotate(W.q, -axis_z)));
        if (p.z < -1.08 && absd(p.x) < 0.25 && absd(p.y - 1.17) < 0.35 && edge < 30) best = max2(best, sp);
    }
    return best;
}

// The same strokes at any moment: begun sooner or later, from a guard or
// ready drawn back, facing a little off, now and then while walking or crouched.
static void cuts_at_any_moment() {
    constexpr int n = 40;
    struct R { bool good = false, fell = false, gone = false, hit = false; double speed = 0; };
    std::vector<R> r(sword_count * cut_count * n);
    side_by_side(sword_count * cut_count * n, [&](int j) {
        const int k = j / n / cut_count, ci = j / n % cut_count;
        Rng rng(8800 + 13 * j);
        const Sword s = static_cast<Sword>(k);
        const SwordDef& d = sword_def(s);
        const Stroke st = cut_stroke(static_cast<Cut>(ci), s);
        const bool thrust = static_cast<Cut>(ci) == Cut::Thrust, guarded = rng.range(0, 1) < 0.3, walks = rng.range(0, 1) < 0.25;
        const SwordPose first = guarded ? guard_pose(static_cast<Guard>(static_cast<int>(rng.range(0, 4.99))), s) : st.from;
        const int at = static_cast<int>(rng.range(24, 240)) + (guarded ? 260 : 0);
        const double face = rng.range(-0.2, 0.2), bearing = rng.range(-pi, pi);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, k, first);
        f.in.face = face;
        if (!walks && rng.range(0, 1) < 0.25) f.in.crouch = rng.range(0.3, 0.9);
        if (walks) f.in.move = V3{dsin(bearing), 0, -dcos(bearing)} * 0.5;
        R& o = r[j];
        double himself = 0;
        for (int t = 0; t < at + 720 && !f.fell && !o.gone; ++t) {
            double u = (t - at) / 240.0;
            f.want = u < 0 ? between(first, st.from, smoothstep(u + 1.05)) : st.at(u);
            f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
            f.think(w); w.step(); f.after(w);
            o.gone = !in_hand(f);
            for (const auto& e : w.touches) {
                int b = e.a == f.m.weapon ? e.b : e.a;
                if (u > 0 && w.bodies[b].owner == 0) himself = max2(himself, absd(dot(e.speed, e.n)));
            }
            if (u <= 0 || u > st.time + 0.1) continue;
            o.speed = max2(o.speed, reaching(w, f, d, face, thrust));
        }
        o.fell = f.fell;
        o.hit = himself >= 2;
        o.good = !o.fell && !o.gone && !o.hit && o.speed > (thrust ? 2 : 8);
    });
    for (int k = 0; k < sword_count; ++k) {
        int good = 0, fell = 0, gone = 0, hit = 0, least = n, worst = 0;
        for (int c = 0; c < cut_count; ++c) {
            int g = 0;
            for (int i = 0; i < n; ++i) { const R& o = r[(k * cut_count + c) * n + i]; g += o.good; fell += o.fell; gone += o.gone; hit += o.hit; }
            good += g;
            if (g < least) { least = g; worst = c; }
        }
        std::string what = std::string("and at any moment, with the ") + sword_def(static_cast<Sword>(k)).name;
        check::that(good >= 0.75 * n * cut_count && least >= n / 2, what.c_str(), "%.0f strokes in %.0f good", good, n * cut_count);
        std::printf("      (he fell %d times, lost it %d, struck himself %d; worst the %s, %d of %d)\n", fell, gone, hit, cut_name(static_cast<Cut>(worst)), least, n);
    }
}

// A stroke right after a turn, while a long sword may still be drawn in for
// it; and down on one knee and up again in every guard.
static void after_turning_and_kneeling() {
    constexpr int n = 72;
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        const Sword s = static_cast<Sword>(k);
        const SwordDef& d = sword_def(s);
        // Standing still; turned, and raised from the middle guard to strike;
        // and turned already holding it ready.
        std::vector<int> good(3 * n), bad(3 * n), down(guard_count * 8);
        side_by_side(3 * n, [&](int j) {
            const int how = j / n;
            Rng rng(8300 + j);
            const Stroke st = cut_stroke(static_cast<Cut>(j % 6), s);
            const SwordPose mid = guard_pose(Guard::Middle, s);
            const double to = how == 0 ? 0 : (j / 6 % 2 ? 1 : -1) * rng.range(0.6, 1.4);
            // He is told to turn, a second and a half later he strikes.
            const int turn = 240 + static_cast<int>(rng.range(0, 60)), at = turn + 360;
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, how == 2 ? st.from : mid);
            double speed = 0;
            for (int t = 0; t < at + 480 && !bad[j]; ++t) {
                double u = (t - at) / 240.0;
                f.in.face = t > turn ? to : 0;
                f.want = how == 2 ? st.at(max2(u, 0)) : u < 0 ? between(mid, st.from, smoothstep(u + 1.05)) : st.at(u);
                f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
                f.think(w); w.step(); f.after(w);
                bad[j] = f.fell || !in_hand(f);
                if (u > 0 && u < st.time + 0.1) speed = max2(speed, reaching(w, f, d, to, false));
            }
            good[j] = !bad[j] && speed > 8;
        });
        int well[3] = {}, lost = 0;
        for (int i = 0; i < 3 * n; ++i) { well[i / n] += good[i]; if (i >= n) lost += bad[i]; }
        std::string name = sword_def(s).name;
        check::that(well[1] * 4 >= n * 3 && well[2] * 4 >= n * 3, ("cuts well soon after a turn with the " + name).c_str(),
                    "%.0f of 72 raising it to strike, %.0f holding it ready", well[1], well[2]);
        std::printf("      (%d of %d with no turn; after one, sword or feet lost in %d of %d)\n", well[0], n, lost, 2 * n);
        side_by_side(guard_count * 8, [&](int j) {
            Rng rng(8500 + j);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, guard_pose(static_cast<Guard>(j / 8), s));
            int a = 240 + static_cast<int>(rng.range(0, 60)), b = a + static_cast<int>(rng.range(400, 1300));
            for (int t = 0; t < b + 1300 && !down[j]; ++t) {
                f.in.kneel = t > a && t < b;
                f.think(w); w.step(); f.after(w);
                down[j] = f.fell || !in_hand(f);
            }
        });
        int fell = 0;
        for (int x : down) fell += x;
        check::that(fell <= 1, ("kneels and rises in every guard with the " + name).c_str(), "%.0f of %.0f times fell or lost it", fell, guard_count * 8);
    }
}

// One stroke after another, as in a fight, with time between them to raise the
// sword again: eight, or till it is out of his hands.
static void one_after_another() {
    constexpr int n = 40, strokes = 8;
    for (int k = 0; k < sword_count; ++k) {
        const Sword s = static_cast<Sword>(k);
        const double pace = s == Sword::Great ? 1.6 : 1;  // The great one is not to be hurried.
        std::vector<int> made(n);
        side_by_side(n, [&](int i) {
            Rng rng(8600 + i + 100 * k);
            const SwordPose mid = guard_pose(Guard::Middle, s);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, mid);
            bool bad = false;
            for (int b = 0; b < strokes && !bad; ++b) {
                const Stroke st = cut_stroke(static_cast<Cut>(static_cast<int>(rng.range(0, 6.99))), s);
                const double raise = pace * rng.range(1.05, 1.4), back = pace * rng.range(0.8, 1.3), hold = st.time + 0.5;
                for (int t = 0; t < 240 * (raise + hold + back) && !bad; ++t) {
                    const double u = t / 240.0 - raise;
                    f.want = u < 0 ? between(mid, st.from, smoothstep(1 + u / raise)) : u < hold ? st.at(u) : between(st.to, mid, smoothstep((u - hold) / back));
                    f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
                    f.think(w); w.step(); f.after(w);
                    bad = f.fell || !in_hand(f);
                }
                made[i] += !bad;
            }
        });
        int four = 0, all = 0;
        for (int m : made) { four += m >= 4; all += m == strokes; }
        std::string name = sword_def(s).name;
        check::that(four * 10 >= n * 8, ("makes four strokes in a row with the " + name + ", and keeps it").c_str(), "%.0f of %.0f", four, n);
        check::todo(all * 10 >= n * 8, "and eight", "%.0f of %.0f", all, n);
    }
}

// Two hands on it again soon after a crouch or a bow, whatever the guard.
static void both_hands_again() {
    constexpr int n = 24;
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        const Sword s = static_cast<Sword>(k);
        std::vector<int> off(guard_count * n);
        side_by_side(guard_count * n, [&](int j) {
            Rng rng(8900 + j);
            const Guard g = static_cast<Guard>(j / n);
            const Stroke there = guard_change(Guard::Middle, g, s);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, there.from);
            const double deep = rng.range(0.4, 1);
            const int down = 840 + static_cast<int>(rng.range(0, 60)), up = down + static_cast<int>(rng.range(480, 960));
            int one = 0;
            for (int t = 0; t < up + 1440 && !f.fell; ++t) {
                f.want = g == Guard::Middle ? there.from : there.at((t - 60) / 240.0);
                (j % 3 ? f.in.crouch : f.in.bow) = t > down && t < up ? deep : 0;
                f.think(w); w.step(); f.after(w);
                if (t >= up + 1200) one += !both_on(f);
            }
            off[j] = f.fell || one > 120;
        });
        int bad = 0, hanging = 0;
        for (int j = 0; j < guard_count * n; ++j) (j / n == static_cast<int>(Guard::Hanging) ? hanging : bad) += off[j];
        std::string name = sword_def(s).name;
        check::that(bad <= 1 && hanging * 5 <= n, ("has both hands on the " + name + " again after a crouch or a bow").c_str(),
                    "all but %.0f times; in the hanging guard, all but %.0f of 24", bad, hanging);
    }
}

int main() {
    cuts();
    cuts_at_any_moment();
    after_turning_and_kneeling();
    one_after_another();
    both_hands_again();
    return check::done();
}
