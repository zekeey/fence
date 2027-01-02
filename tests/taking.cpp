// Taking a sword up from the floor: standing, walking by, thrown down and
// falling; and the help he has in it. Draws build/visual/taking-up-the-sword.png.
#include "fighter.hpp"

// Lays his sword on the floor, the handle at x, z, pointing any way, either side up.
static void lay(World& w, const Fighter& f, Rng& rng, double x, double z) {
    const SwordDef& d = sword_def(f.m.kind);
    for (auto& g : w.grips) { g.on = false; g.free_for = 9; }
    Body& W = w.bodies[f.m.weapon];
    W.q = yaw_q(rng.range(-pi, pi)) * (rng.range(0, 1) < 0.5 ? from_axes({0, -1, 0}, {0, 0, -1}, {1, 0, 0}) : from_axes({0, 1, 0}, {0, 0, -1}, {-1, 0, 0}));
    const V3 off = rotate(W.q, V3{0, d.lead, 0} - d.com);
    W.x = {x - off.x, d.cup ? 0.09 : 0.05, z - off.z};
    W.v = W.w = {};
    w.forget_contacts(f.m.weapon, 1);
}
// How near the sword on the floor comes to his feet.
static double from_feet(const World& w, const Fighter& f) {
    const SwordDef& d = sword_def(f.m.kind);
    const Body& W = w.bodies[f.m.weapon];
    const V3 a = flat(W.point(V3{0, -d.grip_len - 0.05, 0} - d.com)), l = flat(W.point(V3{0, d.blade, 0} - d.com)) - a;
    double least = 9;
    for (int s = 0; s < 2; ++s) {
        const V3 p = f.c.sole(f.h, s) - a;
        least = min2(least, len(p - l * clamp(dot(p, l) / len2(l), 0, 1)));
    }
    return least;
}
struct Taking {
    double took = -1, ready = -1;   // Seconds from when he is told to.
    double least = 9;               // How near his hand it came while he was dropping, m.
    bool falling = false, fell = false, good = false;  // Had it in the air, not when he lay there.
};
// In what circumstances he is to take it up.
enum class How { Standing, Over, Passing, ThrownDown, Falling };
static Taking take_up(How how, Sword s, int seed, bool strike = false, sketch::Sheet* sheet = nullptr, int row = 0, double from = 0) {
    Rng rng(31000 + 7 * seed);
    const SwordPose mid = guard_pose(Guard::Middle, s);
    World w;
    Fighter f;
    f.enter(w, 0, {}, 0, static_cast<int>(s), mid);
    Taking o;
    V3 going{}, push{};
    int told = 120;
    if (how == How::Standing) {
        do {
            const double a = rng.range(-pi, pi), far = rng.range(0.2, 1.6);
            lay(w, f, rng, dsin(a) * far, -dcos(a) * far);
        } while (from_feet(w, f) < 0.24);
    } else if (how == How::Over) {
        // He walks till it lies between his feet.
        lay(w, f, rng, rng.range(-0.2, 0.2), -1.6);
        going = {0, 0, -0.6};
        told = 99999;
    } else if (how == How::Passing) {
        going = {0, 0, -rng.range(0.5, 1.1)};
        lay(w, f, rng, rng.range(-0.1, 0.5), 3 * going.z - 0.8);
        told = 240;
    } else {
        const double a = rng.range(-pi, pi), far = rng.range(0.6, 1.1);
        push = V3{dsin(a), 0, -dcos(a)} * (how == How::Falling ? rng.range(700, 1100) : rng.range(1100, 1900));
        if (how == How::Falling) lay(w, f, rng, dsin(a) * far, -dcos(a) * far);
    }
    const Cut cut = static_cast<Cut>(seed % cut_count);
    const Stroke st = cut_stroke(cut, s);
    const double raise = (s == Sword::Great ? 1.6 : 1) * 1.2;
    double speed = 0;
    int then = 0, shown = 0;
    bool without = false;
    for (int t = 0; t < told + 240 * 40 && !(o.ready >= 0 && !strike); ++t) {
        w.bodies[f.h.first_body + Thorax].force = t >= 120 && t < 144 ? push : V3{};
        const V3 feet = (f.c.sole(f.h, 0) + f.c.sole(f.h, 1)) * 0.5;
        if (how == How::Over && told > 9999 && (feet.z < -1.5 || t > 1400)) { told = t; going = {}; }
        const bool lost = !in_hand(f);
        without = without || lost;
        if (how == How::ThrownDown && told == 120 && t > 144 && lost) told = t;
        f.in.move = t > 60 ? going : V3{};
        if (o.ready < 0 && t >= told && (how != How::ThrownDown || lost || f.m.fetching)) {
            const bool busy = f.m.fetch(w, f.h, f.c, mid, f.in, how == How::Passing ? going : V3{});
            if (!busy && in_hand(f) && t > told) { o.ready = (t - told) / 240.0; then = t; }
        } else {
            const double u = (t - then) / 240.0 - raise;
            f.want = !then ? mid : u < 0 ? between(mid, st.from, smoothstep(1 + u / raise)) : st.at(u);
            if (then) f.m.effort(f.in, u >= 0 && u < st.time + 0.1);
            f.m.aim(w, f.h, f.c, f.want, f.in);
            if (then && u > 0 && u < st.time + 0.1) speed = max2(speed, reaching(w, f, sword_def(s), f.c.yaw, cut == Cut::Thrust));
            if (then && u > st.time + 0.5) { o.good = in_hand(f) && !f.fell && speed > (cut == Cut::Thrust ? 2 : 8); break; }
        }
        f.c.update(f.h, f.in, w.params.dt);
        w.step();
        f.after(w);
        const bool dropping = f.c.mode == Mode::Fall && f.c.com.y > 0.3 && f.c.com_vel.y < -0.5;
        if (dropping && o.took < 0)
            for (const auto& g : w.grips)
                if (g.weapon == f.m.weapon) o.least = min2(o.least, len(w.bodies[g.weapon].point(g.nominal_at) - w.bodies[g.hand].point(g.at_hand)));
        if (t >= told && without && o.took < 0 && in_hand(f)) {
            o.took = (t - told) / 240.0;
            o.falling = dropping;
        }
        const int every = how == How::Falling ? 16 : 48, first = told + static_cast<int>(from * 240);
        if (sheet && t >= first && (t - first) % every == 0 && shown < sheet->cols) sheet->panel(row * sheet->cols + shown++, w, flat(f.c.com));
    }
    o.fell = f.fell;
    return o;
}
static double part_of(std::vector<double> v, double p) {
    if (v.empty()) return 99;
    std::sort(v.begin(), v.end());
    return v[static_cast<size_t>(p * (v.size() - 1))];
}

// His sword on the floor: he stoops, leans, steps and reaches for it as he
// happens to be, and has it. No kneeling, and no set way of doing it.
static void picking_up() {
    struct Case { How how; const char* what; int least; double soon; };  // In a hundred, and half of them within so long, s.
    const Case cases[] = {
        {How::Standing, "takes up a sword lying anywhere within 1.6 m, and has it in guard", 95, 5},
        {How::Over, "or lying between his feet", 80, 8},
        {How::Passing, "or lying by his way, without stopping", 70, 8},
        {How::ThrownDown, "thrown down, he rises and has it again", 80, 20},
        {How::Falling, "or falls where it lies, and has it", 75, 20},
    };
    constexpr int n = 48, kinds = sizeof cases / sizeof cases[0];
    std::vector<Taking> r(kinds * n);
    side_by_side(kinds * n, [&](int i) { r[i] = take_up(cases[i / n].how, static_cast<Sword>(i % 4), i % n); });
    for (int c = 0; c < kinds; ++c) {
        std::vector<double> took, ready;
        int falls = 0, midway = 0, near = 0;
        for (int i = 0; i < n; ++i) {
            const Taking& o = r[c * n + i];
            if (o.took >= 0) took.push_back(o.took);
            if (o.ready >= 0) ready.push_back(o.ready);
            falls += o.fell;
            midway += o.falling;
            near += o.least < 0.5;
        }
        const double half = part_of(ready, 0.5);
        check::that(static_cast<int>(ready.size()) * 100 >= n * cases[c].least && half < cases[c].soon, cases[c].what, "%.0f of 48, half of them within %.1f s",
                    ready.size(), half);
        std::printf("      (in his hand after %.1f s, nine in ten ready within %.1f; fell %d times)\n", part_of(took, 0.5), part_of(ready, 0.9), falls);
        if (cases[c].how == How::Falling) check::that(midway * 10 >= near * 3 && near > n / 3, "now and then catching it in the air, when it comes within half a metre of his hand", "%.0f of %.0f", midway, near);
    }
    sketch::Sheet sheet(16, 3, 130, 190, 80);
    take_up(How::Standing, Sword::Long, 3, false, &sheet, 0);
    take_up(How::Passing, Sword::Long, 4, false, &sheet, 1, 2.9);  // From where he comes near it.
    int caught = 0;
    while (caught < n - 1 && !r[(kinds - 1) * n + caught].falling) ++caught;
    take_up(How::Falling, static_cast<Sword>(caught % 4), caught, false, &sheet, 2, max2(0, r[(kinds - 1) * n + caught].took - 0.7));
    sketch::write_png(sheet.im, "build/visual/taking-up-the-sword.png");
    // Then it is in his hands so that he can use it.
    for (int k : {static_cast<int>(Sword::Long), static_cast<int>(Sword::Great)}) {
        constexpr int m = 35;
        std::vector<int> good(m), had(m);
        side_by_side(m, [&](int i) {
            const Taking o = take_up(How::Standing, static_cast<Sword>(k), 100 + i, true);
            had[i] = o.ready >= 0;
            good[i] = o.good;
        });
        int well = 0, all = 0;
        for (int i = 0; i < m; ++i) { well += good[i]; all += had[i]; }
        const std::string what = std::string("strikes well with the ") + sword_def(static_cast<Sword>(k)).name + " just taken up";
        (k == static_cast<int>(Sword::Great) ? check::todo : check::that)(well * 10 >= all * 8, what.c_str(), "%.0f of %.0f", well, all);
    }
}

// The pull that helps a sword to his hand (Help) is the one thing here that no
// muscle does. It must stay what it is said to be: a limited force between him
// and the sword, and nothing where he did not ask for it.
static void the_help() {
    // Hand, trunk and sword adrift: nothing gained between them.
    auto adrift = [](World& w) {
        w.params.gravity = {};
        Body hand, trunk;
        hand.x = {0, 1, 0};
        hand.inv_mass = 1 / 0.45;
        hand.inv_inertia = {900, 900, 900};
        trunk.x = {0.3, 1.2, 0.2};
        trunk.inv_mass = 1 / 16.0;
        trunk.inv_inertia = {4, 5, 4};
        w.add_body(hand);
        w.add_body(trunk);
        const int s = w.add_body(make_sword(Sword::Long));
        w.bodies[s].x = {0.25, 0.7, -0.3};
        w.bodies[s].q = axis_angle(normalize({1, 0.4, 0.2}), 1.9);
        w.bodies[s].w = {1, -2, 0.5};
        Help e;
        e.hand = 0;
        e.root = 1;
        e.thing = s;
        e.at_thing = V3{0, sword_def(Sword::Long).lead, 0} - sword_def(Sword::Long).com;
        e.force = 90;
        e.torque = 20;
        return e;
    };
    auto momentum = [](const World& w, V3& p, V3& l) {
        p = l = {};
        for (const auto& b : w.bodies) {
            const V3 m = b.v * (1 / b.inv_mass), a = unrotate(b.q, b.w);
            p += m;
            l += cross(b.x, m) + rotate(b.q, V3{a.x / b.inv_inertia.x, a.y / b.inv_inertia.y, a.z / b.inv_inertia.z});
        }
    };
    World w;
    const Help e = adrift(w);
    V3 p0, l0, p1, l1;
    momentum(w, p0, l0);
    const double far = len(w.bodies[0].x - w.bodies[2].point(e.at_thing));
    double most = 0, near = 9;
    for (int t = 0; t < 120; ++t) {
        const V3 was = w.bodies[2].v;
        w.helps.push_back(e);
        w.step();
        most = max2(most, len(w.bodies[2].v - was) * 240 / w.bodies[2].inv_mass);
        near = min2(near, len(w.bodies[0].x - w.bodies[2].point(e.at_thing)));
    }
    momentum(w, p1, l1);
    check::that(near < 0.05 && far > 0.3, "the help brings a sword to the hand", "from %.2f m to %.3f", far, near);
    check::that(len(p1 - p0) < 1e-6 && len(l1 - l0) < 0.02, "but only against him: together they gain nothing", "%.1e kg m/s, %.1e kg m2/s", len(p1 - p0), len(l1 - l0));
    // Asked for more than it may give, it gives that and no more.
    World weak;
    Help little = adrift(weak);
    little.force = 20;
    little.torque = 1;
    double pull = 0, twist = 0;
    for (int t = 0; t < 24; ++t) {
        const V3 v = weak.bodies[2].v, u = weak.bodies[1].w;
        weak.helps.push_back(little);
        weak.step();
        pull = max2(pull, len(weak.bodies[2].v - v) * 240 / weak.bodies[2].inv_mass);
        twist = max2(twist, len(weak.bodies[1].w - u) * 240 / 5);  // What the trunk bears of it.
    }
    check::that(most > 21 && pull > 19 && pull < 20.5 && twist < 20 * 0.6 + 1.1, "with no more than its strength", "%.1f N of 20, and %.1f N m", pull, twist);
    const V3 v = w.bodies[2].v;
    w.step();
    check::that(len(w.bodies[2].v - v) < 1e-9, "and only for as long as it is asked for");
    // Stood upon by eighty kilos it stays where it is.
    World g;
    const int s = g.add_body(make_sword(Sword::Long));
    g.bodies[s].x = {0, 0.03, 0};
    g.bodies[s].q = from_axes({0, 1, 0}, {0, 0, -1}, {-1, 0, 0});
    Body fixed;
    fixed.x = {0.2, 0.35, 0.1};
    const int hand = g.add_body(fixed);
    for (int t = 0; t < 120; ++t) g.step();
    const V3 at = g.bodies[s].x;
    for (int t = 0; t < 240; ++t) {
        g.bodies[s].force = {0, -800, 0};
        Help h = e;
        h.hand = h.root = hand;
        h.thing = s;
        h.turn = g.bodies[s].q;
        g.helps.push_back(h);
        g.step();
    }
    check::that(len(g.bodies[s].x - at) < 0.02, "a sword stood upon is not pulled out from under the foot", "moved %.3f m", len(g.bodies[s].x - at));
}

// Who gets the help, and when: only he who reaches for it, near by, and never
// out of another man's hand.
static void not_otherwise() {
    int asked = 0, far_off = 0, held = 0;
    for (int how = 0; how < 3; ++how) {
        World w;
        Fighter a, b;
        a.enter(w, 0, {}, 0, 0, guard_pose(Guard::Middle));
        b.enter(w, 1, {0, 0, -1.1}, pi, 0, guard_pose(Guard::Middle));
        const int wants = how == 2 ? b.m.weapon : a.m.weapon;
        if (how < 2) {
            Rng rng(5);
            lay(w, a, rng, 0.4, how == 0 ? -0.4 : -1.6);
        }
        if (how == 2) {
            // His own thrown away, his hands put to the other man's, who holds it.
            for (auto& g : w.grips)
                if (g.weapon == a.m.weapon) g.on = false;
            for (int k = 0, m = static_cast<int>(w.grips.size()); k < m; ++k)
                if (w.grips[k].weapon == wants) {
                    Grip g = w.grips[k];
                    g.hand += a.h.first_body - b.h.first_body;
                    g.on = false;
                    w.grips.push_back(g);
                }
            a.m.weapon = wants;
        }
        int helped = 0;
        for (int t = 0; t < 240; ++t) {
            if (how == 0) a.m.aim(w, a.h, a.c, a.want, a.in);
            else a.m.fetch(w, a.h, a.c, a.want, a.in);
            b.m.aim(w, b.h, b.c, b.want, b.in);
            for (const auto& e : w.helps) helped += how != 1 || len(w.bodies[e.hand].point(e.at_hand) - w.bodies[e.thing].point(e.at_thing)) > 0.51;
            a.c.update(a.h, a.in, w.params.dt);
            b.c.update(b.h, b.in, w.params.dt);
            w.step();
            a.after(w); b.after(w);
        }
        (how == 0 ? asked : how == 1 ? far_off : held) = helped;
    }
    check::that(asked == 0 && far_off == 0 && held == 0, "no help unasked, nor from more than half a metre, nor out of another man's hand", "%.0f ticks unasked, %.0f of a held sword", asked + far_off, held);
}

// What might leave it hanging in the air: dropped from above onto him, caught
// against his own body, or two men reaching for the same one.
static void never_left_hanging() {
    constexpr int n = 40;
    std::vector<int> has(2 * n), stands(n);
    side_by_side(3 * n, [&](int i) {
        Rng rng(5100 + i % n);
        World w;
        Fighter a, b;
        const Sword s = static_cast<Sword>(i % 4);
        const SwordPose mid = guard_pose(Guard::Middle, s);
        const bool two = i / n == 1, stops = i / n == 2;
        const double way = rng.range(-pi, pi), far = two ? rng.range(0.6, 1.2) : 0.5;
        a.enter(w, 0, {}, 0, i % 4, mid);
        lay(w, a, rng, dsin(way) * far, -dcos(way) * far);
        if (two) {
            b.enter(w, 1, V3{dsin(way), 0, -dcos(way)} * (2 * far), way + pi, -1, mid);
            b.m.kind = s;
            b.m.weapon = a.m.weapon;
            for (int k = 0, m = static_cast<int>(w.grips.size()); k < m; ++k) {
                Grip g = w.grips[k];
                g.hand += b.h.first_body - a.h.first_body;
                w.grips.push_back(g);
            }
        } else if (!stops) {
            Body& W = w.bodies[a.m.weapon];
            W.x.y = rng.range(1.2, 2);
            W.q = axis_angle(normalize({rng.range(-1, 1), rng.range(-1, 1), rng.range(-1, 1)}), rng.range(0, pi));
        }
        // (Stopped half way, he goes back to standing as if he had not begun.)
        const int till = stops ? 200 + static_cast<int>(rng.range(0, 240)) : 1 << 30;
        for (int t = 0; t < 240 * (stops ? 7 : 30); ++t) {
            if (t < till) a.m.fetch(w, a.h, a.c, mid, a.in);
            else a.m.aim(w, a.h, a.c, mid, a.in);
            if (two) b.m.fetch(w, b.h, b.c, mid, b.in);
            a.c.update(a.h, a.in, w.params.dt);
            if (two) b.c.update(b.h, b.in, w.params.dt);
            w.step();
            a.after(w);
            if (two) b.after(w);
            if (!stops && (in_hand(a) || (two && in_hand(b)))) { has[i] = 1; break; }
        }
        if (stops) stands[i - 2 * n] = !a.fell && a.h.b(Pelvis).x.y > 0.88 && a.c.bow_now < 0.05;
    });
    int air = 0, either = 0, up_again = 0;
    for (int i = 0; i < n; ++i) { air += has[i]; either += has[n + i]; up_again += stands[i]; }
    check::that(air >= n - 1, "takes a sword that drops beside him", "%.0f of %.0f", air, n);
    check::that(either >= n - 2, "two reaching for one sword, one of them gets it", "%.0f of %.0f", either, n);
    check::that(up_again >= n - 1, "told no more to, he stands up again without it", "%.0f of %.0f", up_again, n);
}

int main() {
    the_help();
    not_otherwise();
    never_left_hanging();
    picking_up();
    return check::done();
}
