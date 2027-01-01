// Keeping the sword from one thing to the next: strokes after a turn and one
// after another, kneeling and rising.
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

int main() {
    after_turning_and_kneeling();
    one_after_another();
    return check::done();
}
