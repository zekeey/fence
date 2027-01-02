// The strokes of every sword: how fast, edge leading, the sword kept and
// himself unhurt; at one set moment, and at any. Draws build/visual/cuts.png.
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
    sketch::write_png(sheet.im, "build/visual/cuts.png");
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

int main() {
    cuts();
    cuts_at_any_moment();
    return check::done();
}
