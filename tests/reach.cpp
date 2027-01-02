// What takes him out of his stance with a sword: the lunge, and seizing the
// other man's blade. Draws two sheets in build/visual.
#include "fighter.hpp"

static void lunges() {
    double reach[2][sword_count];
    std::vector<int> fell(sword_count), armed(sword_count);
    sketch::Sheet sheet(14, 1, 190, 210, 70);
    side_by_side(sword_count * 2, [&](int i) {
        int k = i / 2, out = i % 2;
        World w;
        Fighter f;
        Sword s = static_cast<Sword>(k);
        Stroke st = lunge_thrust(s);
        f.enter(w, 0, {}, 0, k, st.from);
        const SwordDef& d = sword_def(s);
        int from = out ? -1 : 240, p = 0;
        double far = 0;
        for (int t = 0; t < 240 * 6; ++t) {
            f.in.lunge = out && t > 240 && t < 510 ? 0.5 : 0;
            if (out && from < 0 && f.c.lunging && f.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(s) * 240);
            double u = from < 0 ? 0 : (t - from) / 240.0;
            f.want = st.at(max2(u, 0));
            f.m.effort(f.in, u > 0 && u < 1.1);
            f.think(w); w.step(); f.after(w);
            // How far the point gets at the height of a man's trunk, pointing at him.
            const Body& W = w.bodies[f.m.weapon];
            V3 pt = W.point(V3{0, d.blade, 0} - d.com);
            if (u > 0 && u < 1.2 && absd(pt.y - 1.2) < 0.3 && absd(pt.x) < 0.25 && rotate(W.q, axis_y).z < -0.93) far = max2(far, -pt.z);
            if (k == 1 && out && t >= 240 && t % 20 == 0 && p < 14) sheet.panel(p++, w, {0, 0, -0.4});
        }
        reach[out][k] = far;
        if (out) { fell[k] = f.fell; armed[k] = in_hand(f); }
    });
    sketch::write_png(sheet.im, "build/visual/lunge.png");
    int down = 0, held = 0;
    double gain = 9;
    for (int k = 0; k < sword_count; ++k) { down += fell[k]; held += armed[k]; gain = min2(gain, reach[1][k] - reach[0][k]); }
    check::that(down == 0 && held == sword_count, "lunges with a thrust, sword in hand", "%.0f of 4 still held it, %.0f fell", held, down);
    check::that(gain > 0.1, "and his point goes farther than the same thrust standing", "%.2f m at least; %.2f m with the rapier", gain, reach[1][1]);
    // Held for half a second or for ten, he comes back to stand.
    constexpr int m = 240;
    std::vector<int> stands(m), lost(m), fallen(m);
    side_by_side(m, [&](int i) {
        Rng rng(6100 + i);
        World w;
        Fighter f;
        Sword s = static_cast<Sword>(i % 4);
        Stroke st = lunge_thrust(s);
        f.enter(w, 0, {}, 0, i % 4, st.from);
        int at = 200 + static_cast<int>(rng.range(0, 60)), till = at + static_cast<int>(rng.range(0, 1) < 0.5 ? rng.range(150, 330) : rng.range(330, 2400)), from = -1;
        for (int t = 0; t < till + 960; ++t) {
            f.in.lunge = t > at && t < till ? 0.5 : 0;
            if (from < 0 && f.c.lunging && f.c.mode == Mode::Step) from = t + static_cast<int>(lunge_lead(s) * 240);
            double u = from < 0 ? 0 : (t - from) / 240.0;
            f.want = st.at(max2(u, 0));
            f.m.effort(f.in, u > 0 && u < 1.1);
            f.think(w); w.step(); f.after(w);
        }
        lost[i] = !in_hand(f);
        fallen[i] = f.fell;
        stands[i] = !f.fell && f.c.mode == Mode::Stand && in_hand(f);
    });
    int back_up[2] = {}, dropped[2] = {}, felled = 0;  // With the greatsword, and with the others.
    for (int i = 0; i < m; ++i) { int g = i % 4 == static_cast<int>(Sword::Great) ? 0 : 1; back_up[g] += stands[i]; dropped[g] += lost[i]; felled += fallen[i]; }
    check::that(back_up[1] * 10 >= m * 3 / 4 * 9, "and recovers from it to stand, sword in hand", "%.0f of %.0f, longsword, rapier and scimitar", back_up[1], m * 3 / 4);
    check::that(back_up[0] * 10 >= m / 4 * 9, "and with the greatsword", "%.0f of %.0f", back_up[0], m / 4);
    std::printf("      (sword dropped by the end: %d times with the greatsword, %d with the others)\n", dropped[0], dropped[1]);
    // (Till his muscles were made to tire as slowly as a man's it was one lunge in a hundred.)
    const int spoilt = felled + dropped[0] + dropped[1];
    check::that(spoilt * 100 <= m * 7, "and seldom falls or drops it for a lunge", "%.0f times in %.0f", spoilt, m);
    check::todo(spoilt * 50 <= m, "and hardly ever", "fell %.0f times", felled);
    // With other orders before, during and after.
    constexpr int n = 64;
    std::vector<int> bad(n);
    side_by_side(n, [&](int i) {
        Rng rng(80 + i);
        World w;
        Fighter f;
        f.enter(w, 0, {}, 0, i % 4, guard_pose(static_cast<Guard>(i / 4 % 4), static_cast<Sword>(i % 4)));
        int at = 200 + static_cast<int>(rng.range(0, 60)), what = i / 16;
        for (int t = 0; t < 240 * 7; ++t) {
            f.in.lunge = t > at && t < at + 260 ? 0.5 : 0;
            if (what == 1) f.in.crouch = t > 30 ? 0.7 : 0;
            if (what == 2) f.in.move = t > at + 130 && t < at + 600 ? V3{0, 0, 0.5} : V3{};
            if (what == 3) f.in.face = t > 60 ? 1.5 : 0;
            f.think(w); w.step(); f.after(w);
        }
        bad[i] = f.fell;
    });
    int falls = 0;
    for (int b : bad) falls += b;
    check::that(falls * 10 <= n, "crouched, turning or drawing back as well, he mostly keeps his feet", "fell %.0f of %.0f", falls, n);
}

static void seizing() {
    // The second half do the same, but for drawing at it: how far does it go by itself?
    constexpr int n = 64;
    std::vector<int> got(2 * n), fell(2 * n);
    std::vector<double> drawn(2 * n);
    sketch::Sheet sheet(14, 1, 170, 210, 80);
    side_by_side(2 * n, [&](int i) {
        Rng rng(6100 + i % n);
        const V3 pull = i < n ? V3{-1, 0, 0.3} : V3{};
        World w;
        Fighter a, b;
        double apart = rng.range(1.15, 1.45), aside = rng.range(-0.15, 0.15);
        a.enter(w, 0, {aside, 0, 0}, 0, 1, guard_pose(Guard::Middle, Sword::Rapier));
        b.enter(w, 1, {0, 0, -apart}, pi, 0, guard_pose(Guard::Middle, Sword::Long));
        V3 at{};
        for (int t = 0; t < 240 * 3; ++t) {
            a.m.aim(w, a.h, a.c, a.want, a.in);
            b.m.aim(w, b.h, b.c, b.want, b.in);
            bool has = t > 120 && t < 480 && a.m.seize(w, a.h, b.m.weapon, Sword::Long, pull, a.in);
            if (t == 480) a.m.let_blade_go(w, a.h);
            a.c.update(a.h, a.in, w.params.dt);
            b.c.update(b.h, b.in, w.params.dt);
            w.step();
            a.after(w); b.after(w);
            V3 pt = w.bodies[b.m.weapon].point({0, 0.8, 0});
            if (has && !got[i]) { got[i] = 1; at = pt; }
            if (has) drawn[i] = max2(drawn[i], at.x - pt.x);
            if (i == 1 && t >= 100 && (t - 100) % 40 == 0 && (t - 100) / 40 < 14) sheet.panel((t - 100) / 40, w, {0, 0, -apart / 2});
        }
        fell[i] = a.fell;
    });
    sketch::write_png(sheet.im, "build/visual/seizing-a-blade.png");
    int caught = 0, down = 0;
    int far[2] = {};
    std::vector<double> how;
    for (int i = 0; i < n; ++i) { caught += got[i]; down += fell[i]; if (got[i]) how.push_back(drawn[i]); }
    for (int i = 0; i < 2 * n; ++i) far[i / n] += drawn[i] > 0.3;
    std::sort(how.begin(), how.end());
    check::that(caught * 2 >= n, "seizes the other man's blade with his free hand", "%.0f of %.0f", caught, n);
    check::that(far[0] >= 8 && far[0] >= 3 * far[1], "and can sometimes draw it well aside", "more than 0.3 m %.0f times; %.0f when he does not try", far[0], far[1]);
    check::todo(!how.empty() && how[how.size() / 2] > 0.3, "and mostly does", "half the time %.2f m or less", how.empty() ? 0 : how[how.size() / 2]);
    check::that(down * 4 <= n, "mostly keeping his feet in the struggle", "%.0f of %.0f fell", down, n);
}

// The hand he seizes with is off his own handle: he holds his own sword where
// he is told with the other, and does not wait for it.
static void own_sword_meanwhile() {
    constexpr int n = 24;
    std::vector<double> off(n);
    side_by_side(n, [&](int i) {
        Rng rng(7300 + i);
        World w;
        Fighter a, b;
        a.enter(w, 0, {rng.range(-0.1, 0.1), 0, 0}, 0, 0, guard_pose(static_cast<Guard>(i % 5)));
        b.enter(w, 1, {0, 0, -rng.range(1.15, 1.4)}, pi, 0, guard_pose(Guard::Middle));
        for (int t = 0; t < 240 * 6; ++t) {
            a.m.aim(w, a.h, a.c, a.want, a.in);
            b.m.aim(w, b.h, b.c, b.want, b.in);
            if (t > 120) a.m.seize(w, a.h, b.m.weapon, Sword::Long, V3{-1, 0, 0.3}, a.in);
            a.c.update(a.h, a.in, w.params.dt);
            b.c.update(b.h, b.in, w.params.dt);
            w.step();
            a.after(w); b.after(w);
            if (t >= 960) off[i] += degrees_between(rotate(w.bodies[a.m.weapon].q, axis_y), a.want.point) / 480;
        }
        if (a.fell || !in_hand(a)) off[i] = 180;
    });
    int well = 0;
    for (double x : off) well += x < 30;
    check::that(well * 10 >= n * 9, "his own longsword held in its guard meanwhile", "%.0f of %.0f", well, n);
}

int main() {
    lunges();
    seizing();
    own_sword_meanwhile();
    return check::done();
}
