// Both hands on a sword for two, or one when the other cannot be: after
// crouching and bowing, with a hand hurt, on one knee.
#include "fighter.hpp"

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

// The worst of those again and again: the greatsword hanging, a bow every ten
// seconds. A hand fetched back before is fetched back again.
static void again_and_again() {
    constexpr int n = 24, times = 5;
    std::vector<int> down(n), one(n);
    side_by_side(n, [&](int i) {
        Rng rng(8800 + i);
        const Stroke there = guard_change(Guard::Middle, Guard::Hanging, Sword::Great);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, static_cast<int>(Sword::Great), there.from);
        const double deep = rng.range(0.5, 1);
        const int lasts = static_cast<int>(rng.range(480, 720));
        for (int t = 0; t < 960 + times * 2400 && !down[i]; ++t) {
            const int u = t - 960;
            f.want = there.at((t - 60) / 240.0);
            f.in.bow = u >= 0 && u % 2400 < lasts ? deep : 0;
            f.think(w); w.step(); f.after(w);
            down[i] = f.fell || !in_hand(f);
        }
        one[i] = !down[i] && !both_on(f);
    });
    int fell = 0, off = 0;
    for (int i = 0; i < n; ++i) { fell += down[i]; off += one[i]; }
    check::that(off * 6 <= n - fell, "and after five bows in a row with it hanging, too", "all but %.0f of the %.0f still up", off, n - fell);
    check::todo(fell * 10 <= n, "without falling or losing it", "%.0f of %.0f did", fell, n);
}

// One hand hurt past use: he makes do with the other, and holds and strikes as
// he is told as well as that allows.
static void one_hand_left() {
    const Sword s = Sword::Long;
    constexpr int n = 8, m = 42;
    std::vector<double> off(guard_count * n), kept(guard_count);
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
        double speed = 0, astray = 0;
        bool bad = false;
        for (int t = 0; t < hurt + 1920 && !bad; ++t) {
            if (t == hurt) f.h.limb_strength[ForearmL] = f.h.limb_strength[HandL] = 0;
            const double u = (t - from) / 240.0 - raise;
            f.want = i < 0 ? at : u < 0 ? between(at, st.from, smoothstep(clamp(1 + u / raise, 0, 1))) : st.at(u);
            f.m.effort(f.in, i >= 0 && u >= 0 && u < st.time + 0.1);
            f.think(w); w.step(); f.after(w);
            bad = f.fell || !in_hand(f);
            if (i >= 0 && u > 0 && u < st.time + 0.1) speed = max2(speed, reaching(w, f, sword_def(s), 0, cut == Cut::Thrust));
            if (t >= hurt + 480) astray += degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), at.point) / 1440;
        }
        if (i < 0) off[j] = bad ? 180 : astray;
        else good[i] = !bad && speed > (cut == Cut::Thrust ? 2 : 8);
    });
    // Sound, but kept from the handle all the while: he tries to bring the
    // sword to it, and gives that up.
    side_by_side(guard_count, [&](int g) {
        const SwordPose at = guard_pose(static_cast<Guard>(g), s);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, 0, at);
        bool bad = false;
        for (int t = 0; t < 240 * 24 && !bad; ++t) {
            if (t > 240)
                for (auto& grip : w.grips)
                    if (grip.hand == f.h.first_body + HandL) { grip.on = false; grip.free_for = 0; }
            f.think(w); w.step(); f.after(w);
            bad = f.fell || !in_hand(f);
            if (t >= 240 * 20) kept[g] += degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), at.point) / 960;
        }
        if (bad) kept[g] = 180;
    });
    double worst = 0, most = 0;
    int well = 0;
    for (double x : kept) most = max2(most, x);
    for (double x : off) worst = max2(worst, x);
    for (int x : good) well += x;
    check::that(worst < 35, "one hand hurt past use, he still holds the longsword where he is told", "point within %.0f degrees", worst);
    check::that(most < 35, "and so he does with a sound hand that never gets there", "within %.0f degrees", most);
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
            bool bad = false, up = false;
            double nearest = 180, speed = 0;  // To the hanging guard; and of the blade where a man would be.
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
                up = up || (u > 0 && f.c.kneel_depth < 0.7);
                if (!strikes && u > in.time && u < wait) nearest = min2(nearest, degrees_between(rotate(w.bodies[f.m.weapon].q, axis_y), in.to.point));
                if (strikes && v > 0 && v < st.time + 0.1) speed = max2(speed, reaching(w, f, sword_def(s), 0, static_cast<Cut>(j % cut_count) == Cut::Thrust));
            }
            bad = bad || up || (strikes ? speed < (static_cast<Cut>(j % cut_count) == Cut::Thrust ? 2 : 8) : nearest > 25);
            (strikes ? struck[j - n] : down[j]) = bad;
        });
        int fell = 0, spoiled = 0;
        for (int x : down) fell += x;
        for (int x : struck) spoiled += x;
        const std::string name = sword_def(s).name;
        (s == Sword::Great ? check::todo : check::that)(fell * 20 <= n, ("on one knee, takes the " + name + " into the hanging guard and back").c_str(), "failed %.0f times in %.0f", fell, n);
        check::todo(spoiled * 5 <= m, "and strikes well from there, staying up", "failed %.0f times in %.0f", spoiled, m);
    }
}

int main() {
    both_hands_again();
    again_and_again();
    one_hand_left();
    on_the_knee();
    return check::done();
}
