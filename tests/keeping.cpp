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
    after_turning_and_kneeling();
    one_after_another();
    both_hands_again();
    return check::done();
}
