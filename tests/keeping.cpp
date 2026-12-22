// Keeping the sword, and both hands on it, from one thing to the next: strokes
// after a turn and one after another, kneeling, crouching, bowing.
#include "fighter.hpp"

// A stroke right after a turn, while a long sword may still be drawn in for
// it; and down on one knee and up again in every guard.
static void after_turning_and_kneeling() {
    constexpr int n = 72;
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        const Sword s = static_cast<Sword>(k);
        const SwordDef& d = sword_def(s);
        // Standing still; turned, and raised from the middle guard to strike;
        // and turned already holding it ready.
        std::vector<int> good(3 * n), bad(3 * n), down(guard_count * 8), knelt(guard_count * 8);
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
            int a = 240 + static_cast<int>(rng.range(0, 60)), b = a + static_cast<int>(rng.range(960, 1700));
            for (int t = 0; t < b + 1700 && !down[j]; ++t) {
                f.in.kneel = t > a && t < b;
                f.think(w); w.step(); f.after(w);
                down[j] = f.fell || !in_hand(f);
                knelt[j] = knelt[j] || f.c.kneel_depth > 0.95;
            }
            knelt[j] = knelt[j] && !down[j] && f.c.mode == Mode::Stand;
        });
        // (The greatsword held high is counted by itself: see below.)
        const int high = static_cast<int>(Guard::High);
        int fell = 0, whole = 0, over = 0;
        for (int j = 0; j < guard_count * 8; ++j) (s == Sword::Great && j / 8 == high ? over : fell) += down[j];
        for (int x : knelt) whole += x;
        check::that(fell <= 1, ((s == Sword::Great ? "kneels and rises in every guard but the high one with the " : "kneels and rises in every guard with the ") + name + ", and keeps it").c_str(), "%.0f of %.0f times fell or lost it", fell, (s == Sword::Great ? guard_count - 1 : guard_count) * 8);
        if (s == Sword::Great) check::todo(over == 0, "and with it held high over his head", "%.0f of 8 times fell or lost it", over);
        check::that(whole * 10 >= guard_count * 8 * 9, "his knee right down, and standing again at the end", "%.0f of %.0f", whole, guard_count * 8);
    }
}

// One stroke after another, as in a fight, with time between them to raise the
// sword again: eight, or till it is out of his hands.
static void one_after_another() {
    constexpr int n = 40, strokes = 8;
    for (int k = 0; k < sword_count; ++k) {
        const Sword s = static_cast<Sword>(k);
        const double pace = s == Sword::Great ? 1.6 : 1;  // The great one is not to be hurried.
        const SwordDef& d = sword_def(s);
        std::vector<int> made(n), told(n);  // Strokes kept, and those that would have met a man, in a row.
        side_by_side(n, [&](int i) {
            Rng rng(8600 + i + 100 * k);
            const SwordPose mid = guard_pose(Guard::Middle, s);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, mid);
            bool bad = false;
            for (int b = 0; b < strokes && !bad; ++b) {
                const Cut cut = static_cast<Cut>(static_cast<int>(rng.range(0, 6.99)));
                const Stroke st = cut_stroke(cut, s);
                double speed = 0;
                const double raise = pace * rng.range(1.05, 1.4), back = pace * rng.range(0.8, 1.3), hold = st.time + 0.5;
                for (int t = 0; t < 240 * (raise + hold + back) && !bad; ++t) {
                    const double u = t / 240.0 - raise;
                    f.want = u < 0 ? between(mid, st.from, smoothstep(1 + u / raise)) : u < hold ? st.at(u) : between(st.to, mid, smoothstep((u - hold) / back));
                    f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
                    f.think(w); w.step(); f.after(w);
                    bad = f.fell || !in_hand(f);
                    if (u > 0 && u < st.time + 0.1) speed = max2(speed, reaching(w, f, d, 0, cut == Cut::Thrust));
                }
                made[i] += !bad;
                told[i] += !bad && told[i] == b && speed > (cut == Cut::Thrust ? 2 : 8);
            }
        });
        int four = 0, all = 0, true_four = 0, true_all = 0;
        for (int m : made) { four += m >= 4; all += m == strokes; }
        for (int m : told) { true_four += m >= 4; true_all += m == strokes; }
        std::string name = sword_def(s).name;
        check::that(four * 10 >= n * 8, ("keeps the " + name + " through four strokes in a row").c_str(), "%.0f of %.0f", four, n);
        (s == Sword::Great ? check::todo : check::that)(true_four * 10 >= n * 8, "every one of them such as would strike a man", "%.0f of %.0f", true_four, n);
        check::todo(all * 10 >= n * 8, "and keeps it through eight", "%.0f of %.0f", all, n);
        check::todo(true_all * 10 >= n * 8, "all of them such", "%.0f of %.0f", true_all, n);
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

// One hand hurt past use: he makes do with the other, and holds and strikes as
// he is told as well as that allows.
static void one_hand_left() {
    const Sword s = Sword::Long;
    constexpr int n = 8, m = 42;
    std::vector<double> off(guard_count * n);
    std::vector<int> good(m);
    side_by_side(guard_count * n + m, [&](int j) {
        Rng rng(9100 + j);
        const int i = j - guard_count * n;
        const SwordPose at = guard_pose(i < 0 ? static_cast<Guard>(j / n) : Guard::Middle, s);
        const Cut cut = static_cast<Cut>(i < 0 ? 0 : i % cut_count);
        const Stroke st = cut_stroke(cut, s);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, 0, at);
        const int hurt = 120 + static_cast<int>(rng.range(0, 240)), from = hurt + static_cast<int>(rng.range(480, 840));
        const double raise = rng.range(1.05, 1.4);
        double speed = 0;
        bool bad = false;
        for (int t = 0; t < hurt + 1920 && !bad; ++t) {
            if (t == hurt) f.h.limb_strength[ForearmL] = f.h.limb_strength[HandL] = 0;
            const double u = (t - from) / 240.0 - raise;
            f.want = i < 0 ? at : u < 0 ? between(at, st.from, smoothstep(clamp(1 + u / raise, 0, 1))) : st.at(u);
            f.m.effort(f.in, i >= 0 && u >= 0 && u < st.time + 0.1);
            f.think(w); w.step(); f.after(w);
            bad = f.fell || !in_hand(f);
            if (i >= 0 && u > 0 && u < st.time + 0.1) speed = max2(speed, reaching(w, f, sword_def(s), 0, cut == Cut::Thrust));
        }
        if (i < 0) off[j] = bad ? 180 : degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), at.point);
        else good[i] = !bad && speed > (cut == Cut::Thrust ? 2 : 8);
    });
    double worst = 0;
    int well = 0;
    for (double x : off) worst = max2(worst, x);
    for (int x : good) well += x;
    check::that(worst < 35, "one hand hurt past use, he still holds the longsword where he is told", "point within %.0f degrees", worst);
    check::that(well * 10 >= m * 7, "and strikes with it", "%.0f of %.0f", well, m);
}

// On one knee with a sword for two hands.
static void on_the_knee() {
    constexpr int n = 40, m = 42;
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        const Sword s = static_cast<Sword>(k);
        const double pace = s == Sword::Great ? 1.6 : 1;
        std::vector<int> down(n), struck(m);
        side_by_side(n + m, [&](int j) {
            Rng rng(9300 + j);
            const bool strikes = j >= n;
            const Guard g = strikes ? Guard::Middle : static_cast<Guard>(j % 5);
            const Stroke in = guard_change(g, Guard::Hanging, s, true), out = guard_change(Guard::Hanging, g, s, true);
            const Stroke st = cut_stroke(static_cast<Cut>(j % cut_count), s);
            const double knee = rng.range(3.2, 4.2), wait = in.time + rng.range(0.2, 1), raise = pace * rng.range(1.05, 1.4);
            World w;
            Fighter f;
            f.enter(w, 0, {}, 0, k, in.from);
            bool bad = false;
            for (int t = 0; t < 240 * (knee + (strikes ? raise + st.time + 3 : wait + out.time + 4)) && !bad; ++t) {
                const double u = t / 240.0 - knee, v = u - raise;
                f.in.kneel = t > 60;
                if (strikes) {
                    f.want = v < 0 ? between(in.from, st.from, smoothstep(clamp(u / raise, 0, 1))) : v < st.time + 0.5 ? st.at(v) : between(st.to, in.from, smoothstep(clamp((v - st.time - 0.5) / raise, 0, 1)));
                    f.m.effort(f.in, v >= 0 && v < st.time + 0.1);
                } else {
                    f.want = u < wait ? in.at(u) : out.at(u - wait);
                }
                f.think(w); w.step(); f.after(w);
                bad = f.fell || !in_hand(f);
            }
            (strikes ? struck[j - n] : down[j]) = bad;
        });
        int fell = 0, spoiled = 0;
        for (int x : down) fell += x;
        for (int x : struck) spoiled += x;
        const std::string name = sword_def(s).name;
        (s == Sword::Great ? check::todo : check::that)(fell * 20 <= n, ("on one knee, takes the " + name + " into the hanging guard and back").c_str(), "fell or lost it %.0f times in %.0f", fell, n);
        check::todo(spoiled * 5 <= m, "and strikes from there, staying up", "fell or lost it %.0f times in %.0f", spoiled, m);
    }
}

int main() {
    after_turning_and_kneeling();
    one_after_another();
    both_hands_again();
    one_hand_left();
    on_the_knee();
    return check::done();
}
