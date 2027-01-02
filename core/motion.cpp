// Every standing posture, drawn anew each tick: see motion.hpp. Performer::step is most of it.
#include "motion.hpp"

#include <thread>

namespace misura {
// A limb of two bones from `a` to `b`, bending toward `bend`: where the joint between them comes.
V3 bent(const V3& a, const V3& b, double l1, double l2, const V3& bend) {
    const V3 to = b - a;
    const double D = clamp(len(to), absd(l1 - l2) + 1e-4, l1 + l2 - 1e-4);
    const V3 d = normalize(to, -up), side = normalize(bend - d * dot(bend, d), {0, 0, -1});
    const double x = (l1 * l1 + D * D - l2 * l2) / (2 * D);
    return a + d * x + side * dsqrt(max2(0, l1 * l1 - x * x));
}
// A bone hanging from `top` to `bottom`, its front toward `front`.
Q hangs(const V3& top, const V3& bottom, const V3& front) {
    const V3 y = normalize(top - bottom), x = normalize(cross(front, y), {1, 0, 0});
    return from_axes(x, y, cross(x, y));
}
// A leg from hip to ankle. Knee and hip fold about one axis, and both bones hang from it: so however low he kneels, or high he draws
// his knee up, neither is ever turned about itself (as one is that looks for its front along its own length).
Leg folded(const V3& hip, const V3& ankle, double l1, double l2, const V3& across) {
    const V3 to = ankle - hip;
    const double D = clamp(len(to), absd(l1 - l2) + 1e-4, l1 + l2 - 1e-4);
    const V3 d = normalize(to, -up), hinge = normalize(across - d * dot(across, d), {1, 0, 0});
    const double x = (l1 * l1 + D * D - l2 * l2) / (2 * D);
    Leg g;
    g.knee = hip + d * x + cross(hinge, d) * dsqrt(max2(0, l1 * l1 - x * x));
    const V3 a = normalize(hip - g.knee), b = normalize(g.knee - (hip + d * D));
    g.thigh = from_axes(hinge, a, cross(hinge, a));
    g.shin = from_axes(hinge, b, cross(hinge, b));
    return g;
}

namespace {

// How much it matters, in going round himself, that his sword hand stays where it is.
constexpr double sword_holds = 6;
// How far an ankle folds with the sole on the floor, rad.
constexpr double ankle_folds = 0.52;
// How far the fingers can roll a handle and still have it, rad.
constexpr double fist_rolls = 0.42;
const V3 closed_hand[4] = {{0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}};
// Both arms of a man without a sword, ready before him.
const V3 bare_arm[8] = {{0, 0, 0}, {0.75, 0.25, 0.25}, {1.25, 0.3, 0}, {0, 0, -0.1}, {0, 0, -0.5}, {0, 0, -0.4}, {0.1, 0, -0.2}, {0, 0, -0.2}};

// The free arm held out along the line of a thrust that is coming (shoulder girdle to hand).
const V3 sighting[4] = {{0, 0.15, 0.05}, {1.62, 0, -0.05}, {0.15, 0.3, 0}, {0.15, 0, 0.35}};

V3 mirror(const V3& v) { return {-v.x, v.y, v.z}; }
V3 mirror_bend(const V3& a) { return {a.x, -a.y, -a.z}; }
Q mirror(const Q& q) { return {q.w, q.x, -q.y, -q.z}; }
double ease(double from, double to, double per_second, double dt) { return from + (to - from) * (1 - dexp(-per_second * dt)); }

// Toward `to` without overshooting, and without a jerk at the start: a spring damped just enough.
void spring(double& x, double& v, double to, double stiff, double dt) {
    v += ((to - x) * stiff - 2 * v) * stiff * dt;
    x += v * dt;
}

// The arm, and in two hands both, as they can best take a drawn place, near a posture they come from. `edged`: how much it
// matters which way the edge faces. To the point it is nothing: there the hand lies as it lies easiest. `lets`: how unwillingly the fingers let the point
// down past what a closed fist allows.
ArmPose take(const BodyPlan& plan, Sword kind, const SwordPose& p, const ArmPose* near, double* off, int most = 60, double stay = 0.05, double edged = 1, double lets = 1.2) {
    const SwordDef& d = sword_def(kind);
    const V3 fist{-0.030, -0.028, 0};
    // (The chest is turned; the place is told as if it were not.)
    const Q chest = conj(yaw_q(p.turn));
    const V3 want = rotate(chest, p.at);
    const bool two_edged = d.curve == 0;
    if (kind == Sword::Epee) lets = min2(lets, 0.3);      // (Its handle is held so, in the ends of the fingers.)
    // How a handle can lie in a fist that holds it: from the heel of the palm to the root of the forefinger, so far off the
    // way the fingers go and no nearer, or it would lie along them and not in them. (Let forward by
    // them it may for a moment come nearer, where the point has to go down and the arm can do no more.)
    const double tip_least = half_pi - 1.13 - d.slant, tip_most = half_pi - 0.26 - d.slant, tip_last = tip_most + 0.40;
    ArmPose best;
    double least = 1e9;
    Rng rng(20 + static_cast<int>(kind));
    for (int tries = 0; tries < most; ++tries) {
        ArmPose now;
        now.tip = lerp(tip_least, tip_last, (tries % 8) / 7.0);
        const Q nominal = now.in_hand(kind);
        const V3 axis = rotate(nominal, axis_y);
        now.turn = p.turn;
        if (tries < 16 && near) for (int k = 0; k < 4; ++k) now.a[k] = near->a[k];
        else {
            now.a[0] = {0, rng.range(-0.1, 0.2), rng.range(-0.1, 0.2)};
            now.a[1] = {rng.range(-0.4, 2.2), rng.range(-1, 1), rng.range(-0.2, 1.3)};
            now.a[2] = {rng.range(0.2, 2.2), rng.range(-1.2, 1.2), 0};
            now.a[3] = {rng.range(-0.6, 0.6), 0, rng.range(-0.3, 0.3)};
        }
        const Q turn = chest * p.rotation() * conj(nominal);
        V3 at;
        Q hand_q;
        arm_reach(plan, fist, want, turn, axis, 0.03, now.a, 26, &at, &hand_q);
        // The rest of the way to the edge the fingers roll it; either edge will do, if there are two.
        const Q asked = chest * p.rotation();
        const Q left_over = conj(hand_q * nominal) * asked;
        double by = wrap_angle(2 * datan2(left_over.y, left_over.w));
        if (two_edged && absd(by) > half_pi) by = wrap_angle(by + pi);
        now.roll = clamp(by, -fist_rolls, fist_rolls);
        const Q sword = hand_q * now.in_hand(kind);
        const double miss = len(at - want), aim = dacos(clamp(dot(rotate(sword, axis_y), rotate(asked, axis_y)), -1, 1));
        const double rolled = absd(by - now.roll);
        double cost = 6 * miss + aim + 0.30 * edged * max2(0, rolled - 0.20) + 0.04 * (1 - edged) * rolled + 0.10 * max2(0, now.tip - (tip_most - 0.35)) + lets * max2(0, now.tip - tip_most) + 0.05 * absd(now.roll);
        // Nobody fences with his wrist bent double, or his forearm wrung to its stop.
        cost += 0.45 * max2(0, absd(now.a[3].z) - 0.35) + 0.30 * max2(0, absd(now.a[2].y) - 0.90);
        if (near) for (int k = 0; k < 4; ++k) cost += stay * len(now.a[k] - near->a[k]);
        // (Nor does the handle turn over in his fist between two places near each other.)
        if (near) cost += 0.6 * stay * (absd(now.roll - near->roll) + absd(now.tip - near->tip));
        cost += 0.10 * max2(0, now.a[1].z - 0.7) + 0.05 * absd(now.a[1].y);   // Elbows in.
        if (d.off != 0) {
            // The other hand should be able to come along.
            V3 a[4] = {{0, 0, 0.05}, {0.6, 0.1, 0.2}, {1.0, 0.1, 0}, {-0.1, 0, 0}};
            const V3 there = at + rotate(sword, V3{0, d.off - d.lead, 0});
            cost += 2.0 * min2(0.2, arm_reach(plan, fist, mirror(there), mirror(sword * conj(ArmPose{}.in_hand(kind))), mirror(rotate(ArmPose{}.in_hand(kind), axis_y)), 0, a, 14));
        }
        if (cost < least) { least = cost; best = now; if (off) *off = miss + 0.3 * aim; }
    }
    return best;
}

// Fifteen numbers are the whole of an arm; a curve through several of them is one through each.
constexpr int arm_numbers = 15;
void spread(const ArmPose& p, double v[arm_numbers]) {
    for (int k = 0; k < 4; ++k) { v[3 * k] = p.a[k].x; v[3 * k + 1] = p.a[k].y; v[3 * k + 2] = p.a[k].z; }
    v[12] = p.turn; v[13] = p.tip; v[14] = p.roll;
}
ArmPose gather(const double v[arm_numbers]) {
    ArmPose p;
    for (int k = 0; k < 4; ++k) p.a[k] = {v[3 * k], v[3 * k + 1], v[3 * k + 2]};
    p.turn = v[12]; p.tip = v[13]; p.roll = v[14];
    return p;
}
// Through all of them in turn, at rest at both ends and at speed between.
void through(int n, const double* when, int numbers, const double* v, double u, double* out) {
    u = clamp(u, when[0], when[n - 1]);
    int i = 0;
    while (i < n - 2 && u > when[i + 1]) ++i;
    const double h = when[i + 1] - when[i], t = (u - when[i]) / h, t2 = t * t, t3 = t2 * t;
    for (int k = 0; k < numbers; ++k) {
        auto at = [&](int j) { return v[j * numbers + k]; };
        auto slope = [&](int j) {
            if (j == 0 || j == n - 1) return 0.0;
            const double before = when[j] - when[j - 1], after = when[j + 1] - when[j];
            return ((at(j) - at(j - 1)) / before * after + (at(j + 1) - at(j)) / after * before) / (before + after);
        };
        out[k] = at(i) * (2 * t3 - 3 * t2 + 1) + slope(i) * h * (t3 - 2 * t2 + t) + at(i + 1) * (3 * t2 - 2 * t3) + slope(i + 1) * h * (t3 - t2);
    }
}

// How far one posture of the arm is from another, all its angles together, rad.
double apart(const ArmPose& a, const ArmPose& b) {
    double sum = 0.5 * absd(a.turn - b.turn) + 0.5 * absd(a.tip - b.tip) + 0.5 * absd(a.roll - b.roll);
    for (int k = 0; k < 4; ++k) sum += len(a.a[k] - b.a[k]);
    return sum;
}

// The way from the shoulder to a place before him, as the two angles of a thrust.
void angles_to(const V3& to, double& a, double& b) {
    const double far = max2(len(to), 0.05);
    b = dasin(clamp(to.y / far, -1, 1));
    a = datan2(to.x, max2(-to.z, 0.02));
}

// Where the sword is at the k-th of n moments of an attack, `meets` being that at which it meets him; when that is, and how
// his body goes with it.
SwordPose on_its_way(const Technique& t, int k, int meets, int n, double& u, Carriage& with) {
    double when[most_keys], hands[most_keys * 4], body[most_keys * 4], v[4];
    for (int i = 0; i < t.keys; ++i) {
        const Key& key = t.key[i];
        when[i] = key.u;
        body[4 * i] = key.reach; body[4 * i + 1] = key.bow; body[4 * i + 2] = key.roll; body[4 * i + 3] = key.sink;
        hands[4 * i] = key.sword.at.x; hands[4 * i + 1] = key.sword.at.y; hands[4 * i + 2] = key.sword.at.z; hands[4 * i + 3] = key.sword.turn;
    }
    const double at = t.key[t.meets].u;
    u = k <= meets ? at * k / meets : lerp(at, 1, static_cast<double>(k - meets) / (n - 1 - meets));
    int i = 0;
    while (i < t.keys - 2 && u > when[i + 1]) ++i;
    SwordPose p = between(t.key[i].sword, t.key[i + 1].sword, clamp((u - when[i]) / (when[i + 1] - when[i]), 0, 1));
    through(t.keys, when, 4, hands, u, v);
    p.at = {v[0], v[1], v[2]};
    p.turn = v[3];
    through(t.keys, when, 4, body, u, v);
    with = {v[0], v[1], v[2], v[3]};
    return p;
}

Drawn work_out(Sword kind) {
    const BodyPlan plan = make_body_plan(1.0, true);
    const School& sc = school(kind);
    const Style& st = sc.style;
    const SwordDef& def = sword_def(kind);
    const double L = def.blade - def.lead;
    Drawn d;
    auto on = [&](const SwordPose& p, const ArmPose* near, const char* what, int most = 60, double stay = 0.05, double edged = 1, double lets = 1.2) {
        double off = 0;
        const ArmPose a = take(plan, kind, p, near, &off, most, stay, edged, lets);
        if (off > d.worst) { d.worst = off; d.worst_name = what; }
        return a;
    };
    // The grids, from the middle outward, each place near the last, so that the arm never leaps between two.
    auto grid = [&](int w, int h, auto pose, auto at, const ArmPose& start, double edged = 1, double lets = 1.2) {
        const int cw = w / 2, ch = h / 2;
        for (int ring = 0; ring <= max2(cw, ch); ++ring)
            for (int i = 0; i < w; ++i)
                for (int j = 0; j < h; ++j) {
                    const int di = i > cw ? i - cw : cw - i, dj = j > ch ? j - ch : ch - j;
                    if ((di > dj ? di : dj) != ring) continue;
                    const ArmPose* near = &start;
                    if (ring) near = &at(i > cw && di == ring ? i - 1 : i < cw && di == ring ? i + 1 : i, j > ch && dj == ring ? j - 1 : j < ch && dj == ring ? j + 1 : j);
                    double off;
                    at(i, j) = take(plan, kind, pose(i, j), near, &off, ring ? 8 : 24, edged > 0 ? 0.04 : 0.07, edged, lets);
                }
        // An arm can come to the same place in two ways, the elbow out or across him. If one place was taken the other way
        // than those round it, he would throw his elbow over and back again as he points past it: it is taken as they are.
        // (A place is looked at again only if it or one beside it has been taken otherwise since.)
        int moved[Drawn::wide][Drawn::high] = {}, looked[Drawn::wide][Drawn::high] = {}, now = 0;
        for (int sweep = 0; sweep < 8; ++sweep) {
            bool changed = false;
            for (int i = 0; i < w; ++i)
                for (int j = 0; j < h; ++j) {
                    const ArmPose* by[4];
                    int n = 0;
                    const int last = max2(moved[i][j], max2(max2(i > 0 ? moved[i - 1][j] : 0, i < w - 1 ? moved[i + 1][j] : 0), max2(j > 0 ? moved[i][j - 1] : 0, j < h - 1 ? moved[i][j + 1] : 0)));
                    if (sweep && last <= looked[i][j]) continue;
                    looked[i][j] = ++now;
                    if (i > 0) by[n++] = &at(i - 1, j);
                    if (i < w - 1) by[n++] = &at(i + 1, j);
                    if (j > 0) by[n++] = &at(i, j - 1);
                    if (j < h - 1) by[n++] = &at(i, j + 1);
                    auto strain = [&](const ArmPose& p) { double sum = 0; for (int k = 0; k < n; ++k) sum += sqr(apart(p, *by[k])); return sum / n; };
                    double least = strain(at(i, j));
                    if (least < sqr(0.8)) continue;
                    // (Where he can hardly reach at all it need be no nearer than it was.)
                    double was;
                    ArmPose best = take(plan, kind, pose(i, j), &at(i, j), &was, 8, 0.30, edged, lets);
                    const double before = least;
                    if (const double same = strain(best); same < least) least = same; else best = at(i, j);
                    for (int k = 0; k < n; ++k) {
                        double off;
                        const ArmPose p = take(plan, kind, pose(i, j), by[k], &off, 8, 0.30, edged, lets);
                        if (off < max2(0.05, was + 0.05) && strain(p) < 0.8 * least) { least = strain(p); best = p; }
                    }
                    at(i, j) = best;
                    if (least < before) { changed = true; moved[i][j] = ++now; }
                }
            if (!changed) break;
        }
    };
    auto on_guard = [&](double x, double y) {
        SwordPose p;
        p.at = {clamp(st.hand.x + st.along_x * x, st.left, st.right), clamp(st.hand.y + st.along_y * y, st.low, st.high), st.hand.z + 0.05 * (x * x + y * y)};
        double dx = (x - p.at.x) / L, dy = (y - p.at.y) / L;
        const double far = dsqrt(dx * dx + dy * dy);
        if (far > 0.97) { dx *= 0.97 / far; dy *= 0.97 / far; }
        p.point = {dx, dy, -dsqrt(max2(0.03, 1 - dx * dx - dy * dy))};
        p.edge = st.edge + V3{0.4 * x, 0, 0};
        p.turn = st.turn - 0.28 * x;
        return p;
    };
    // (On guard the edge has nothing to do yet, and the épée has none at all.)
    const double idle_edge = kind == Sword::Epee ? 0 : 0.25;
    const ArmPose guard = on(on_guard(0, 0), nullptr, "guard", 60, 0.05, idle_edge);
    d.lowered = on({{0.32, -0.36, -0.18}, {0.55, -0.62, -0.56}, {0, -1, 0}, 0.10}, &guard, "at rest");
    d.low = on(on_guard(0.1, -0.9), &guard, "beaten down", 60, 0.05, idle_edge, 0.3);
    d.hilt = on({{0.04, 0.20, -0.62}, {0.10, 0.93, 0.34}, {0, 0.34, -0.93}, 0.75}, &guard, "hilt foremost");
    grid(Drawn::wide, Drawn::high, [&](int i, int j) { return on_guard(lerp(-tip_wide, tip_wide, i / (Drawn::wide - 1.0)), lerp(tip_low, tip_high, j / (Drawn::high - 1.0))); },
         [&](int i, int j) -> ArmPose& { return d.tip[i][j]; }, guard, idle_edge, 0.3);
    for (int c = 0; c < cut_count; ++c) d.parry[c] = on(sc.parry[c], &guard, sc.parry_name[c], 60, 0.14);   // (Near to the guard: he is there in an instant.)
    // And near to each other: of all the ways an arm can take one of them, that from which it has the least way to the rest.
    for (int c = 0; c < cut_count; ++c) {
        auto way = [&](const ArmPose& p) {
            double sum = 2 * apart(p, guard);
            for (int k = 0; k < cut_count; ++k) if (k != c) sum += apart(p, d.parry[k]);
            return sum;
        };
        double off = 0;
        ArmPose best = take(plan, kind, sc.parry[c], &d.parry[c], &off, 8, 0.04);
        double least = 300 * off + way(best);
        for (int k = 0; k < cut_count; ++k) {
            if (k == c) continue;
            const ArmPose p = take(plan, kind, sc.parry[c], &d.parry[k], &off, 16, 0.04);
            if (const double cost = 300 * off + way(p); cost < least) { least = cost; best = p; }
        }
        d.parry[c] = best;
    }
    // A thrust: the hand beside the hip and the point already on its line; half way; at full stretch.
    for (int part = 2; part >= 0; --part)
        grid(Drawn::ways, Drawn::ways, [&](int i, int j) {
            const double a = lerp(-thrust_wide, thrust_wide, i / (Drawn::ways - 1.0)), b = lerp(thrust_low, thrust_high, j / (Drawn::ways - 1.0));
            const V3 way{dsin(a) * dcos(b), dsin(b), -dcos(a) * dcos(b)};
            SwordPose p;
            p.at = part == 2 ? thrust_from + way * 0.74 : part == 1 ? thrust_from + way * 0.62 + V3{0.03, -0.04, -0.01} : thrust_from + way * 0.16 + V3{0.07, -0.20, 0.02} + st.drawn_back;
            // (The hand comes up to the line; the point is on it all the way.)
            const double reach = part == 2 ? 1.65 : part == 1 ? 1.42 : 1.14;
            p.point = normalize(thrust_from + way * reach - p.at);
            p.edge = st.thrust_edge;
            // (A curved blade has its point behind the line of its handle.)
            if (def.curve > 0) p.point = normalize(p.point + normalize(st.thrust_edge - p.point * dot(st.thrust_edge, p.point)) * (def.curve / L));
            p.turn = (part == 2 ? 0.75 : part == 1 ? 0.60 : 0.40) - 0.25 * a;
            return p;
        }, [&](int i, int j) -> ArmPose& { return d.push[part][i][j]; }, part == 2 ? guard : d.push[part + 1][Drawn::ways / 2][Drawn::ways / 2], 0);

    // The parries between: out of the two beside, each near the last.
    for (int i = 0; i < ways_round; ++i) {
        Cut a, b;
        double t;
        among(2 * pi * i / ways_round, a, b, t);
        const int one = static_cast<int>(a), two = static_cast<int>(b);
        if (t < 1e-6) { d.wards[i] = d.parry[one]; continue; }
        const ArmPose start = mix(d.parry[one], d.parry[two], t);
        d.wards[i] = on(between(sc.parry[one], sc.parry[two], t), &start, "parry between", 24, 0.14, 0.5);
    }

    // The attacks, all round. Each is taken at the same thirteen moments of it, from drawing back over the moment it meets to the
    // end; between two of the six it is made out of both. The arm is found for each, and again for a mark beside.
    auto way_made = [&](int i, const ArmPose* beside) {
        Cut ca, cb;
        double t;
        among(2 * pi * i / ways_round, ca, cb, t);
        const Technique &A = sc.line[static_cast<int>(ca)], &B = sc.line[static_cast<int>(cb)];
        Drawn::Line& out = d.line[i];
        const bool aslant = ca == Cut::Rising && t > 1e-6 && kind != Sword::Epee;
        out.n = Swing::most;
        const int meets = 8;
        SwordPose pose[Swing::most];
        for (int k = 0; k < out.n; ++k) {
            double ua, ub;
            Carriage ba, bb;
            const SwordPose pa = on_its_way(A, k, meets, out.n, ua, ba), pb = on_its_way(B, k, meets, out.n, ub, bb);
            pose[k] = between(pa, pb, t);
            if (aslant) {
                // (Up out of his left is the cut from the left, slanted, about the shoulder: half way between that and the one
                // from below there is nothing a hand can do, for the one is struck with the knuckles up and the other down.)
                const Q turn = axis_angle(axis_z, (1.5 * pi - 2 * pi * i / ways_round) * (k <= meets ? 1 : lerp(1, 0.7, (k - meets) / (out.n - 1.0 - meets))));
                pose[k] = pb;
                pose[k].at = thrust_from + rotate(turn, pb.at - thrust_from);
                pose[k].point = rotate(turn, pb.point);
                pose[k].edge = rotate(turn, pb.edge);
            }
            out.when[k] = lerp(ua, ub, t);
            out.body[k] = mix(ba, bb, t);
        }
        out.meets = out.when[meets];
        {
            const SwordPose& p = pose[meets];
            angles_to(p.at + normalize(p.point) * (A.point ? L : blade_strikes * def.blade - def.lead) - thrust_from, out.a, out.b);
        }
        const double edged = A.point ? 0 : aslant && kind == Sword::Rapier ? 0.05 : 1;
        ArmPose mid[Swing::most];
        for (int k = meets; k < out.n; ++k) mid[k] = on(pose[k], k > meets ? &mid[k - 1] : beside ? beside : &guard, A.name, k == meets && !beside ? 60 : 24, 0.05, edged);
        for (int k = meets - 1; k >= 0; --k) mid[k] = on(pose[k], &mid[k + 1], A.name, 24, 0.05, edged);
        for (int k = 0; k < out.n; ++k)
            grid(Drawn::aims, Drawn::aims, [&](int x, int y) {
                // The whole way of it swings round the shoulder, most of all where it meets him.
                const double share = k <= meets ? lerp(0.35, 1, out.when[k] / max2(out.meets, 1e-6)) : lerp(1, 0.6, (out.when[k] - out.meets) / max2(1 - out.meets, 1e-6));
                const double a = (x - 1) * aim_wide * share, b = (y - 1) * aim_high * share;
                const Q turn = axis_angle(axis_y, -(out.a + a)) * axis_angle(axis_x, b) * axis_angle(axis_y, out.a);
                SwordPose p = pose[k];
                p.at = thrust_from + rotate(turn, p.at - thrust_from);
                p.point = rotate(turn, p.point);
                p.edge = rotate(turn, p.edge);
                p.turn -= 0.4 * a;
                return p;
            }, [&](int x, int y) -> ArmPose& { return out.arm[k][x][y]; }, mid[k], edged);
    };
    for (int c = 0; c < cut_count - 1; ++c) way_made(Drawn::at_way(static_cast<Cut>(c)), nullptr);
    // (From each of the six on to the next, half way from either side.)
    for (int c = 0; c < cut_count - 1; ++c) {
        static constexpr Cut round[6] = {Cut::Down, Cut::RightDown, Cut::RightLevel, Cut::Rising, Cut::LeftLevel, Cut::LeftDown};
        const int from = Drawn::at_way(round[c]), gap = (Drawn::at_way(round[(c + 1) % 6]) - from + ways_round) % ways_round;
        for (int k = 1; k < gap; ++k) {
            const bool back = round[c] == Cut::Rising && kind != Sword::Epee;
            const int step = back ? gap - k : k % 2 ? (k + 1) / 2 : gap - k / 2;
            const int i = (from + step) % ways_round, by = !back && k % 2 ? (i + ways_round - 1) % ways_round : (i + 1) % ways_round;
            way_made(i, &d.line[by].arm[8][1][1]);
        }
    }
    return d;
}

}  // namespace

const School& school(Sword s) {
    return s == Sword::Epee ? epee_school() : s == Sword::Rapier ? rapier_school() : sabre_school();
}

const Drawn& drawn(Sword s) {
    // (Worked out when it is first wanted; all three at once, side by side.)
    static const std::array<Drawn, carried_count> all = [] {
        std::array<Drawn, carried_count> a;
        std::array<std::thread, carried_count> hands;
        for (int i = 0; i < carried_count; ++i) sword_def(carried[i]);
        for (int i = 0; i < carried_count; ++i) hands[i] = std::thread([&a, i] { a[i] = work_out(carried[i]); });
        for (auto& h : hands) h.join();
        return a;
    }();
    return all[s == Sword::Epee ? 1 : s == Sword::Rapier ? 2 : 0];
}

Q ArmPose::in_hand(Sword s) const { return axis_angle(axis_x, -(half_pi + sword_def(s).slant + tip)) * axis_angle(axis_y, roll); }

ArmPose mix(const ArmPose& a, const ArmPose& b, double t) {
    ArmPose r;
    for (int k = 0; k < 4; ++k) r.a[k] = vlerp(a.a[k], b.a[k], t);
    r.turn = lerp(a.turn, b.turn, t);
    r.tip = lerp(a.tip, b.tip, t);
    r.roll = lerp(a.roll, b.roll, t);
    return r;
}
Carriage mix(const Carriage& a, const Carriage& b, double t) {
    return {lerp(a.reach, b.reach, t), lerp(a.bow, b.bow, t), lerp(a.roll, b.roll, t), lerp(a.sink, b.sink, t)};
}

namespace {
template <int W, int H>
ArmPose between_four(const ArmPose (&g)[W][H], double u, double v) {
    u = clamp(u, 0, 1) * (W - 1);
    v = clamp(v, 0, 1) * (H - 1);
    const int i = u >= W - 1 ? W - 2 : static_cast<int>(u), j = v >= H - 1 ? H - 2 : static_cast<int>(v);
    return mix(mix(g[i][j], g[i + 1][j], u - i), mix(g[i][j + 1], g[i + 1][j + 1], u - i), v - j);
}
}  // namespace

ArmPose Drawn::point_at(double x, double y) const {
    return between_four(tip, (x + tip_wide) / (2 * tip_wide), (y - tip_low) / (tip_high - tip_low));
}
Swing Drawn::thrust(double a, double b, bool lunge) const {
    const double s = (a + thrust_wide) / (2 * thrust_wide), t = (b - thrust_low) / (thrust_high - thrust_low);
    Swing w;
    w.n = 4;
    // The arm goes out first and is straight when it arrives; in a lunge the foot goes after it.
    w.meets = lunge ? 0.62 : 0.55;
    const double when[4] = {0, lunge ? 0.24 : 0.28, lunge ? 0.52 : 0.56, 1};
    for (int k = 0; k < 4; ++k) {
        w.when[k] = when[k];
        w.arm[k] = between_four(push[k < 2 ? k : 2], s, t);
        // (Drawn back for it he crouches behind his point.)
        w.body[k] = {k == 0 ? 0 : lunge ? (k == 1 ? 0.25 : 1) : k == 1 ? 0.15 : 0.55, k == 0 ? 0.10 : 0.03, 0, k == 0 ? 0.09 : k == 1 ? 0.05 : 0};
    }
    return w;
}
Swing Drawn::attack(double way, double a, double b) const {
    const double at = turn_whole(way) / (2 * pi) * ways_round;
    const int i = static_cast<int>(at) % ways_round;
    const double on = at - static_cast<int>(at);
    const Line &p = line[i], &q = line[(i + 1) % ways_round];
    auto aimed = [&](const Line& l, int k) {
        return between_four(l.arm[k], 0.5 + 0.5 * clamp((a - l.a) / aim_wide, -1, 1), 0.5 + 0.5 * clamp((b - l.b) / aim_high, -1, 1));
    };
    Swing w;
    w.n = p.n;
    w.meets = lerp(p.meets, q.meets, on);
    for (int k = 0; k < w.n; ++k) {
        w.when[k] = lerp(p.when[k], q.when[k], on);
        w.arm[k] = on < 1e-9 ? aimed(p, k) : mix(aimed(p, k), aimed(q, k), on);
        w.body[k] = mix(p.body[k], q.body[k], on);
    }
    return w;
}
ArmPose Drawn::ward(double way) const {
    const double at = turn_whole(way) / (2 * pi) * ways_round;
    const int i = static_cast<int>(at) % ways_round;
    return mix(wards[i], wards[(i + 1) % ways_round], at - static_cast<int>(at));
}

double turn_whole(double way) { way = wrap_angle(way); return way < 0 ? min2(way + 2 * pi, 2 * pi - 1e-12) : way; }
double ways_apart(double a, double b) { return absd(wrap_angle(a - b)); }
double way_of(Cut c) {
    // (By Cut: from above, right and left aslant, level from the right and the left, from below.)
    switch (c) {
        case Cut::RightDown: return 0.25 * pi;
        case Cut::LeftDown: return 1.75 * pi;
        case Cut::RightLevel: return 0.5 * pi;
        case Cut::LeftLevel: return 1.5 * pi;
        case Cut::Rising: return pi;
        default: return 0;
    }
}
void among(double way, Cut& a, Cut& b, double& t) {
    static constexpr Cut round[7] = {Cut::Down, Cut::RightDown, Cut::RightLevel, Cut::Rising, Cut::LeftLevel, Cut::LeftDown, Cut::Down};
    way = turn_whole(way);
    int i = 5;
    while (i > 0 && way_of(round[i]) > way + 1e-9) --i;
    a = round[i];
    b = round[i + 1];
    const double from = way_of(a), to = i == 5 ? 2 * pi : way_of(b);
    t = clamp((way - from) / (to - from), 0, 1);
}
Cut cut_of(double way) {
    Cut a, b;
    double t;
    among(way, a, b, t);
    return t < 0.5 ? a : b;
}
const Technique& stroke_from(Sword s, double way) {
    static const auto all = [] {
        std::array<std::array<Technique, ways_round>, carried_count> r;
        for (int k = 0; k < carried_count; ++k)
            for (int i = 0; i < ways_round; ++i) {
                Cut a, b;
                double t;
                among(2 * pi * i / ways_round, a, b, t);
                const Technique &A = school(carried[k]).line[static_cast<int>(a)], &B = school(carried[k]).line[static_cast<int>(b)];
                Technique q = t < 0.5 ? A : B;
                q.raise = lerp(A.raise, B.raise, t); q.strike = lerp(A.strike, B.strike, t); q.recover = lerp(A.recover, B.recover, t);
                q.far = lerp(A.far, B.far, t); q.carries = lerp(A.carries, B.carries, t); q.force = lerp(A.force, B.force, t);
                r[k][i] = q;
            }
        return r;
    }();
    return all[s == Sword::Epee ? 1 : s == Sword::Rapier ? 2 : 0][static_cast<int>(turn_whole(way) / (2 * pi) * ways_round + 0.5) % ways_round];
}

ArmPose Swing::at(double u) const {
    double v[most * arm_numbers], out[arm_numbers];
    for (int k = 0; k < n; ++k) spread(arm[k], v + k * arm_numbers);
    through(n, when, arm_numbers, v, u, out);
    return gather(out);
}
Carriage Swing::carriage(double u) const {
    double v[most * 4], out[4];
    for (int k = 0; k < n; ++k) { v[4 * k] = body[k].reach; v[4 * k + 1] = body[k].bow; v[4 * k + 2] = body[k].roll; v[4 * k + 3] = body[k].sink; }
    through(n, when, 4, v, u, out);
    return {out[0], out[1], out[2], out[3]};
}

// Where hand, blade and point are in a posture, as he faces, from the middle of his chest.
static void lies_at(const BodyPlan& plan, Sword kind, const ArmPose& p, V3& hand, V3& point, Q& blade) {
    static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
    const SwordDef& d = sword_def(kind);
    Q q = yaw_q(p.turn);
    V3 x{};
    for (int i = 0; i < 4; ++i) {
        const V3 anchor = x + rotate(q, plan.anchor_parent(seg[i]));
        q = q * joint_rotation(p.a[i], plan.seg[seg[i]].j.twist);
        x = anchor - rotate(q, plan.anchor_child(seg[i]));
    }
    hand = x + rotate(q, V3{-0.030, -0.028, 0});
    blade = q * p.in_hand(kind);
    point = hand + rotate(blade, V3{0, d.blade - d.lead, 0});
}

Swing Drawn::over(Sword s, const ArmPose& from, const ArmPose& to) const {
    static const BodyPlan plan = make_body_plan(1.0, true);
    // His head and his trunk, from the middle of his chest.
    const V3 head = plan.seg[Head].com - plan.seg[Thorax].com, hips = plan.seg[Pelvis].com - plan.seg[Thorax].com;
    auto way = [&](const ArmPose* past) {
        Swing w;
        w.n = past ? 3 : 2;
        w.when[0] = 0;
        w.arm[0] = from;
        if (past) { w.when[1] = 0.5; w.arm[1] = mix(mix(from, to, 0.5), *past, 0.65); }
        w.when[w.n - 1] = 1;
        w.arm[w.n - 1] = to;
        return w;
    };
    // What it asks of the arm, and how near he comes to cutting himself.
    auto costs = [&](const Swing& w) {
        double sum = 0, near = 0;
        V3 h0, p0;
        Q q0;
        ArmPose a0 = from;
        lies_at(plan, s, from, h0, p0, q0);
        for (int k = 1; k <= 12; ++k) {
            const ArmPose a = w.at(k / 12.0);
            V3 h, p;
            Q q;
            lies_at(plan, s, a, h, p, q);
            sum += 1.5 * len(h - h0) + 0.5 * len(p - p0) + 0.6 * apart(a, a0);
            if (k < 12)
                for (int j = 1; j <= 8; ++j) {
                    const V3 x = vlerp(h, p, j / 8.0);
                    near = max2(near, 0.24 - len(x - head));
                    const double down = clamp(dot(x, hips) / len2(hips), 0, 1);
                    near = max2(near, 0.20 - len(x - hips * down));
                }
            h0 = h; p0 = p; q0 = q; a0 = a;
        }
        return sum + 40 * max2(near, 0);
    };
    Swing best = way(nullptr);
    double least = costs(best);
    auto by = [&](const ArmPose& past) {
        const Swing w = way(&past);
        if (const double c = costs(w); c < 0.92 * least) { least = c; best = w; }
    };
    for (int c = 0; c < cut_count - 1; ++c) by(line[at_way(static_cast<Cut>(c))].arm[0][1][1]);
    for (double y : {tip_low, -0.4, 0.0, 0.45, tip_high}) by(point_at(0, y));
    return best;
}

void ArmFlow::begin(Sword s, const ArmPose& now, const ArmPose& to, double least, double due) {
    static const BodyPlan plan = make_body_plan(1.0, true);
    // (Still on its way it keeps its speed.)
    // (And so does an arm that was going somewhere else.)
    if (left_ <= 0) for (int k = 0; k < 15; ++k) v_[k] = known_ && k < 12 ? clamp(goes_[k], -14, 14) : 0;
    at_ = now;
    // How long the way is: it goes through the angles.
    double far = 0, reach = 0, round = 0;
    V3 h0, p0;
    Q q0;
    lies_at(plan, s, now, h0, p0, q0);
    for (int k = 1; k <= 8; ++k) {
        V3 h, p;
        Q q;
        lies_at(plan, s, mix(now, to, k / 8.0), h, p, q);
        far += len(p - p0);
        reach += len(h - h0);
        round += len(qlog(q * conj(q0)));
        h0 = h; p0 = p; q0 = q;
    }
    // (Its speed on the way is half as much again as the mean of it.)
    const double wants = 1.5 * max2(far / tip, max2(reach / hand, round / turns));
    left_ = max2(least, max2(wants / hurried, min2(wants, due)));
}

void ArmFlow::watch(const ArmPose& now, double dt) {
    double x[15];
    spread(now, x);
    for (int k = 0; k < 15; ++k) { goes_[k] = known_ ? (x[k] - was_[k]) / dt : 0; was_[k] = x[k]; }
    known_ = true;
}

void ArmFlow::thrown(const ArmPose& now, double back, double seconds) {
    at_ = now;
    for (int k = 0; k < 15; ++k) v_[k] = clamp(-back * goes_[k], -9, 9);
    left_ = seconds;
}

void ArmFlow::goes_on(const ArmPose& now, double seconds) {
    at_ = now;
    for (int k = 0; k < 15; ++k) v_[k] = k < 12 ? clamp(goes_[k], -25, 25) : clamp(goes_[k], -6, 6);
    left_ = seconds;
}

ArmPose ArmFlow::step(const ArmPose& to, double dt) {
    double x[15], goal[15];
    spread(at_, x);
    spread(to, goal);
    if (left_ <= dt) {
        left_ = 0;
        return at_ = to;
    }
    // The curve that is there at rest when the time is up, from where it is and as fast as it goes now.
    for (int k = 0; k < 15; ++k) {
        const double a = 6 * (goal[k] - x[k]) / (left_ * left_) - 4 * v_[k] / left_;
        const double j = 6 * v_[k] / (left_ * left_) - 12 * (goal[k] - x[k]) / (left_ * left_ * left_);
        x[k] += v_[k] * dt + a * dt * dt / 2 + j * dt * dt * dt / 6;
        v_[k] += a * dt + j * dt * dt / 2;
    }
    left_ -= dt;
    return at_ = gather(x);
}

void Performer::holds(const Human& h, const ArmPose& arm, Sword kind, V3& hand, Q& blade) const {
    static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
    Q q = h.b(Thorax).q;
    V3 x = h.b(Thorax).x;
    for (int i = 0; i < 4; ++i) {
        const V3 anchor = x + rotate(q, h.plan.anchor_parent(seg[i]));
        q = q * joint_rotation(arm.a[i], h.plan.seg[seg[i]].j.twist);
        x = anchor - rotate(q, h.plan.anchor_child(seg[i]));
    }
    hand = x + rotate(q, V3{-0.030, -0.028, 0});
    blade = qnormalize(q * arm.in_hand(kind));
}
ArmPose Performer::reaches(const Human& h, const ArmPose& like, Sword kind, const V3& hand, const Q& blade) const {
    // (With the new movement: from what was asked of him last, as everything that asks goes on from that. Where he is the mover knows.)
    ArmPose r = moved_ ? asked() : now();
    r.turn = like.turn;
    const Q chest = conj(h.b(Thorax).q), lies = r.in_hand(kind);
    // (To the hundredth of a millimetre, for the search makes much of little: the same man at the other end of the court, where the
    // last digits are others, is to come to the same place.)
    auto whole = [](double x) { return static_cast<double>(static_cast<long long>(x * 1e5 + (x < 0 ? -0.5 : 0.5))) * 1e-5; };
    const V3 to = rotate(chest, hand - h.b(Thorax).x);
    Q q = chest * blade * conj(lies);
    if (q.w < 0) q = {-q.w, -q.x, -q.y, -q.z};
    q = qnormalize(Q{whole(q.w), whole(q.x), whole(q.y), whole(q.z)});
    arm_reach(h.plan, {-0.030, -0.028, 0}, {whole(to.x), whole(to.y), whole(to.z)}, q, rotate(lies, axis_y), 0.04, r.a, 10);
    // (No joint of his flies round for it.)
    const ArmPose was = moved_ ? asked() : now();
    for (int k = 0; k < 4; ++k) r.a[k] = was.a[k] + clamp_len(r.a[k] - was.a[k], 11.0 / 240);
    return r;
}

V3 Performer::tip(const World& w, int weapon, Sword kind) const {
    const SwordDef& d = sword_def(kind);
    const V3 at = w.bodies[weapon].point(V3{0, d.blade, d.curve} - d.com);
    return unrotate(yaw_q(yaw), at - root - up * chest_height);
}
void Performer::way_to(const Human& h, const V3& mark, double& a, double& b) const {
    // (As the arm is told: the chest's own turn taken out, its lean left in.)
    const Body& T = h.b(Thorax);
    angles_to(rotate(yaw_q(moved_ ? mover_.at(Mover::Turn).x : turn_), unrotate(T.q, mark - T.x)) - thrust_from, a, b);
}

void Performer::place(World& w, Human& h, V3 at, double facing, Sword kind) {
    const Style& style = school(kind).style;
    *this = Performer{};
    on = true;
    moved_ = w.params.mover;
    root = flat(at);
    yaw = facing;
    for (int s = 0; s < 2; ++s) {
        foot_[s].at = root + rotate(yaw_q(yaw), style.foot[s]);
        foot_[s].turned = yaw + style.turned[s];
    }
    for (int i = 0; i < seg_count; ++i) { h.b(i).led = true; h.b(i).own = false; }
    (void)w;
}

// A scoring stroke can already be inside him. The authored poses ignore
// contact, so check the entire blade as the arm comes back. Turn at the
// shoulder, keeping the hilt in the fist and every joint connected.
bool Performer::clear_blade(Human& h, Body& sword, const Human& other, const Body* their_sword, int most) {
    const V3 pivot = h.b(UpperArmR).point(h.plan.anchor_child(UpperArmR));
    auto turned = [&](V3 x, Q q) { return pivot + rotate(q, x - pivot); };
    // Test the other blade in the inverse frame so an arm that is
    // already clear cannot sweep back onto the other point.
    auto arm_clear = [&](Q q) {
        if (!their_sword) return true;
        const V3 at = turned(their_sword->x, conj(q));
        const Q rotation = conj(q) * their_sword->q;
        for (int i = UpperArmR; i <= ThumbtipR; ++i)
            if (blade_near(*their_sword, at, rotation, h.b(i), 0.012)) return false;
        return true;
    };
    auto clear = [&](Q q) {
        const V3 at = turned(sword.x, q);
        const Q rotation = q * sword.q;
        for (int i = 0; i < seg_count; ++i)
            if (blade_near(sword, at, rotation, other.b(i), 0.045)) return false;
        return true;
    };
    if (clear(Q{})) return false;
    const bool keep_clear = arm_clear(Q{});
    // Prefer the shortest way out, to the outside in a tie.
    const V3 right = rotate(yaw_q(yaw), axis_x);
    for (int k = 1; k <= 90; ++k) {
        const Q out = yaw_q(-k * deg), lift = axis_angle(right, k * deg);
        const Q rising = axis_angle(normalize(right - up), k * deg);
        const Q falling = axis_angle(normalize(-right - up), k * deg);
        for (Q turn : {out, conj(out), lift, conj(lift), rising, falling, conj(rising), conj(falling)}) {
            if (!clear(turn) || (keep_clear && !arm_clear(turn))) continue;
            if (k > most) turn = qexp(qlog(turn) * (static_cast<double>(most) / k));
            auto carry = [&](Body& b) {
                b.x = turned(b.x, turn);
                b.q = qnormalize(turn * b.q);
            };
            const V3 before = joint_angles_of(conj(h.b(ClavR).q) * h.b(UpperArmR).q, h.plan.seg[UpperArmR].j.twist);
            for (int i = UpperArmR; i <= ThumbtipR; ++i) carry(h.b(i));
            carry(sword);
            if (moved_) {
                // (What is asked of him, and where the mover has him, are both turned with it.)
                const V3 by = joint_angles_of(conj(h.b(ClavR).q) * h.b(UpperArmR).q, h.plan.seg[UpperArmR].j.twist) - before;
                arm_[0][1] += by;
                mover_.shifts(UpperArmR, by);
                return true;
            }
            arm_[0][1] = joint_angles_of(conj(h.b(ClavR).q) * h.b(UpperArmR).q, h.plan.seg[UpperArmR].j.twist);
            return true;
        }
    }
    return false;
}

// (With the new movement he is put out of his own body by half as much in a tick: what is asked of the arm is outside him already,
// and it comes to that by itself.)
constexpr double self_cap = 0.02;
void Performer::bends(World& w, Human& h, int weapon, const ArmPose& arm, Sword kind, bool sword) {
    const double dt = w.params.dt;
    const Body& T = h.b(Thorax);
    std::array<Q, seg_count> q;
    std::array<V3, seg_count> x;
    x[Thorax] = T.x + T.v * dt;
    q[Thorax] = qnormalize(qexp(T.w * dt) * T.q);
    // (With the new movement `arm_` stays what was asked of him; where the arm is, and how fast it came there, the mover is told below.)
    const V3 asked_[4] = {arm_[0][0], arm_[0][1], arm_[0][2], arm_[0][3]};
    for (int k = 0; k < 4; ++k) arm_[0][k] = arm.a[k];
    {
        // (And not pushed into himself.)
        Obstacle what[16];
        int n = 0;
        const Q in_chest = conj(q[Thorax]);
        for (int i : {Pelvis, Abdomen, Thorax, Neck, Head}) {
            const Body& b = h.b(i);
            const V3 at = b.x + b.v * dt;
            const Q lies = qnormalize(qexp(b.w * dt) * b.q);
            const double spare = i <= Thorax ? 0.004 : 0;
            for (const auto& c : h.plan.seg[i].shapes)
                if (n < 16) what[n++] = {rotate(in_chest, at + rotate(lies, c.a) - x[Thorax]), rotate(in_chest, at + rotate(lies, c.b) - x[Thorax]), c.r, V3{0, 0, -1}, spare, spare};
        }
        keeps_off(h.plan, arm_[0], what, n, 4, 0.3);
        double most = 0;
        for (int k = 0; k < 4; ++k) most = max2(most, len(arm_[0][k] - arm.a[k]));
        const double cap = moved_ ? self_cap : 0.04;
        if (most > cap) for (int k = 0; k < 4; ++k) arm_[0][k] = arm.a[k] + (arm_[0][k] - arm.a[k]) * (cap / most);
    }
    auto carry = [&](Body& b, const V3& to, const Q& as) {
        b.v = (to - b.x) / dt;
        b.w = qlog(as * conj(b.q)) / dt;
    };
    const int seg[8] = {ClavR, UpperArmR, ForearmR, HandR, FingersR, FingertipsR, ThumbR, ThumbtipR};
    for (int k = 0; k < 8; ++k) {
        const int i = seg[k], on = h.plan.seg[i].parent;
        q[i] = q[on] * joint_rotation(k < 4 ? arm_[0][k] : sword ? closed_hand[k - 4] : bare_arm[k], h.plan.seg[i].j.twist);
        x[i] = x[on] + rotate(q[on], h.plan.anchor_parent(i)) - rotate(q[i], h.plan.anchor_child(i));
        carry(h.b(i), x[i], qnormalize(q[i]));
    }
    if (moved_) {
        for (int k = 0; k < 4; ++k) { mover_.met(ClavR + k, arm_[0][k], dt); arm_[0][k] = asked_[k]; }
        arm_led_ = true;
    }
    for (const auto& g : w.grips) {
        if (!sword) break;
        if (g.weapon != weapon || g.hand != h.first_body + HandR) continue;
        const Q lies = qnormalize(q[HandR] * arm.in_hand(kind));
        carry(w.bodies[weapon], x[HandR] + rotate(q[HandR], g.at_hand) - rotate(lies, g.nominal_at), lies);
    }
}

void Performer::seize(const World& w, int weapon) {
    loose_x_ = w.bodies[weapon].x;
    loose_q_ = w.bodies[weapon].q;
    seized_ = 0;
    blade_low_ = true;
    lay_known_ = false;
}

// ---- The new movement: the sword arm. (The chest's turn and the free arm are asked for and answered within `step`.) ----

// A stroke as it is drawn, and a parry, are followed as they are asked: how fast they go is what they are. All else that is asked
// of the sword arm is a place for it, and how it gets there is the arm's: its hand and the point of its sword change their speed by
// no more than this in one tick, m/s. (Each joint may be well within what a joint does, and the four of them together, and the
// sword turned in the hand, whip the point round all the same.)
constexpr double hand_leaps = 3, point_leaps = 4;
// And what it is off comes back no harder than this, m/s2 at the point: so what is far off, or still going away fast, takes longer.
constexpr double comes_back = 700;

ArmPose Performer::free(const Human& h, const ArmPose& asked, Sword kind, double dt, bool drawn, double quick) {
    ArmPose r = asked;
    // How much of what is asked anew is followed: the same of every joint, or the point would go elsewhere than it is asked at all.
    double part = 1, rate = Mover::dies;
    if (mover_.knows(ClavR) && mover_.knows(Mover::Tip) && mover_.knows(Mover::Roll)) {
        static const int chan[6] = {ClavR, UpperArmR, ForearmR, HandR, Mover::Tip, Mover::Roll};
        ArmPose going = asked, off = asked, parts = asked;
        going.turn = off.turn = parts.turn = r.turn = 0;
        for (int k = 0; k < 4; ++k) {
            going.a[k] = mover_.going(chan[k], dt);
            off.a[k] += mover_.off(chan[k]);
            parts.a[k] += mover_.off(chan[k]) + mover_.off_goes(chan[k]) * dt;
        }
        going.tip = mover_.going(Mover::Tip, dt).x;
        going.roll = mover_.going(Mover::Roll, dt).x;
        off.tip += mover_.off(Mover::Tip).x; parts.tip += mover_.off(Mover::Tip).x + mover_.off_goes(Mover::Tip).x * dt;
        off.roll += mover_.off(Mover::Roll).x; parts.roll += mover_.off(Mover::Roll).x + mover_.off_goes(Mover::Roll).x * dt;
        V3 hand[4], point[4];
        Q blade;
        misura::lies_at(h.plan, kind, going, hand[0], point[0], blade);
        misura::lies_at(h.plan, kind, r, hand[1], point[1], blade);
        misura::lies_at(h.plan, kind, off, hand[2], point[2], blade);
        misura::lies_at(h.plan, kind, parts, hand[3], point[3], blade);
        if (!armed_) for (int k = 0; k < 4; ++k) point[k] = hand[k];
        const double of_hand = len(hand[1] - hand[0]) / dt, of_point = len(point[1] - point[0]) / dt;
        if (!drawn) part = min2(1, quick * min2(hand_leaps / max2(of_hand, 1e-9), point_leaps / max2(of_point, 1e-9)));
        for (int k = 0; k < 6; ++k) {
            const double much = len(mover_.more(chan[k], k < 4 ? asked.a[k] : V3{k == 4 ? asked.tip : asked.roll, 0, 0}, dt));
            if (much > Mover::leap(chan[k]) && much <= Mover::no_speed) part = min2(part, Mover::leap(chan[k]) / much);
        }
        // (How far off the point is, m, and how fast it parts from what is asked, m/s: to come back it is braked by 2 rate v, and
        // drawn by rate2 m.)
        const double m = max2(len(point[2] - point[1]), len(hand[2] - hand[1])), v = max2(len(point[3] - point[2]), len(hand[3] - hand[2])) / dt;
        if (sqr(Mover::dies) * m + 2 * Mover::dies * v > comes_back) rate = m > 1e-4 ? (dsqrt(v * v + comes_back * m) - v) / m : comes_back / (2 * v);
        rate = static_cast<double>(static_cast<long long>(min2(rate, Mover::dies) * 1e3 + 0.5)) * 1e-3;
        r.turn = asked.turn;
    }
    for (int k = 0; k < 4; ++k) {
        const auto& j = h.plan.seg[ClavR + k].j;
        r.a[k] = mover_.follows(ClavR + k, asked.a[k], dt, &j.lo, &j.hi, part, rate);
    }
    r.tip = mover_.follows(Mover::Tip, {asked.tip, 0, 0}, dt, nullptr, nullptr, part, rate).x;
    r.roll = mover_.follows(Mover::Roll, {asked.roll, 0, 0}, dt, nullptr, nullptr, part, rate).x;
    return r;
}

void Performer::moves(World& w, Human& h, int weapon, Sword kind, bool stands) {
    // (His sword still coming up into his hand, or himself only just off his hands: something else draws the arm for so long, and
    // from that it is taken over. On the floor the mover has nothing of him yet.)
    const bool carried = armed_ ? carries_sword() : melds_ >= 1 && !bridled_;
    if (!moved_ || !on || !stands || !carried) { arm_led_ = false; return; }
    bends(w, h, weapon, free(h, asked(), kind, w.params.dt), kind, armed_);
}

// Where the bodies of an arm are (0 his sword arm, 1 the other, which is told as the right is, mirrored), and how fast they went in
// the tick that is over: from there the mover goes on.
void Performer::takes_over(const Human& h, double dt, int s) {
    for (int k = 0; k < 4; ++k) {
        const int i = (s ? ClavL : ClavR) + k;
        const Body &b = h.b(i), &on = h.b(h.plan.seg[i].parent);
        const int twist = h.plan.seg[i].j.twist;
        const V3 at = joint_angles_of(conj(on.q) * b.q, twist);
        const V3 before = joint_angles_of(conj(qnormalize(qexp(on.w * -dt) * on.q)) * qnormalize(qexp(b.w * -dt) * b.q), twist);
        // (The twist comes round at a half turn: it is the same angle all the same.)
        const V3 by = at - before, went{wrap_angle(by.x), wrap_angle(by.y), wrap_angle(by.z)};
        mover_.takes(i, s ? mirror_bend(at) : at, (s ? mirror_bend(went) : went) / dt);
    }
    if (s) return;
    mover_.takes(Mover::Tip, {tip_, 0, 0}, {});
    mover_.takes(Mover::Roll, {roll_, 0, 0}, {});
}

// A man on the floor, on his elbow or on hands and knees (rise.cpp), is drawn whole from a figure; what that makes of his arms is what
// is asked of them, and here they go as the mover says: so where a hand is set down anew, or one figure gives way to the next, they
// do not leap. His sword goes with his hand.
void Performer::arms_asked(const Human& h, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, Q& sword_q, V3& sword_x, double dt) {
    const BodyPlan& plan = h.plan;
    if (!crawl_led_) for (int s = 0; s < 2; ++s) takes_over(h, dt, s);
    crawl_led_ = true;
    for (int s = 0; s < 2; ++s) {
        const int seg[8] = {clav(s), upper_arm(s), forearm(s), hand(s), fingers(s), fingertips(s), thumb(s), thumbtip(s)};
        Q bent[8];
        for (int k = 0; k < 8; ++k) bent[k] = conj(q[plan.seg[seg[k]].parent]) * q[seg[k]];
        const Q hand_q = q[hand(s)];
        const V3 hand_x = x[hand(s)];
        for (int k = 0; k < 8; ++k) {
            const int i = seg[k], on = plan.seg[i].parent;
            if (k < 4) {
                const auto& j = plan.seg[ClavR + k].j;
                V3 asked = joint_angles_of(bent[k], plan.seg[i].j.twist);
                if (s) asked = mirror_bend(asked);
                const V3 by = asked - mover_.asked(i);
                asked = mover_.asked(i) + V3{wrap_angle(by.x), wrap_angle(by.y), wrap_angle(by.z)};
                const V3 a = mover_.follows(i, asked, dt, &j.lo, &j.hi);
                bent[k] = joint_rotation(s ? mirror_bend(a) : a, plan.seg[i].j.twist);
            }
            q[i] = qnormalize(q[on] * bent[k]);
            x[i] = x[on] + rotate(q[on], plan.anchor_parent(i)) - rotate(q[i], plan.anchor_child(i));
        }
        if (s == 0) {
            const Q turned = qnormalize(q[HandR] * conj(hand_q));
            sword_q = qnormalize(turned * sword_q);
            sword_x = x[HandR] + rotate(turned, sword_x - hand_x);
        }
    }
}

void Performer::let_go(World& w, Human& h, int weapon) {
    on = false;
    mover_.forgets();
    arm_led_ = crawl_led_ = false;
    w.forget_contacts(h.first_body, seg_count);
    for (int i = 0; i < seg_count; ++i) h.b(i).led = false;
    for (int i : {ForearmR, HandR, ForearmL, HandL}) h.b(i).own = true;
    // The muscles take up from where he is.
    for (int i = 1; i < seg_count; ++i) h.j(i).drive.target = conj(h.b(h.plan.seg[i].parent).q) * h.b(i).q;
    if (weapon >= 0) {
        w.bodies[weapon].led = false;
        w.forget_contacts(weapon, 1);
    }
}

void Performer::step(World& w, Human& h, int weapon, const Wish& in) {
    const double dt = w.params.dt;
    const BodyPlan& plan = h.plan;
    const Style& style = school(in.kind).style;
    const V3 (&stance)[2] = style.foot;
    const double (&turned_out)[2] = style.turned;
    // (The new movement: a sword arm that something else drew in the last tick is taken over as it is and as it goes.)
    moved_ = w.params.mover;
    if (moved_ && !arm_led_ && !fresh_) takes_over(h, dt);
    crawl_led_ = false;

    // ---- Where he goes. -----------------------------------------------------
    yaw = wrap_angle(yaw + clamp(wrap_angle(in.face - yaw), -7 * dt, 7 * dt));
    const Q Qy = yaw_q(yaw);
    const V3 fwd = rotate(Qy, {0, 0, -1}), right = rotate(Qy, {1, 0, 0});
    {
        const V3 change = flat(in.move) - vel;
        const double brisk = in.skip >= 0 ? 90 : in.brisk > 0 ? in.brisk : len(in.move) > len(vel) ? 16 : 20;  // m/s^2: off at once, and stopped at once.
        vel += clamp_len(change, brisk * dt);
        root += vel * dt;
        pace_ = pace_ + (vel - pace_) * (1 - dexp(-9 * dt));
        // How his weight takes it. (In the air, or put somewhere else, he has no footing to lose.)
        const bool air[2] = {foot_[0].air, foot_[1].air};
        if (fresh_) footing.stands();
        else footing.step(vel - went_, right, air, in.limbs, dt);
        went_ = vel;
    }
    crouch_ = ease(crouch_, clamp(in.crouch, 0, 1), 11, dt);
    lean_ = ease(lean_, clamp(in.lean, -1, 1), 11, dt);
    kneel_ = move_to(kneel_, in.kneel ? 1 : 0, dt / 0.32);
    spring(press_, press_v_, clamp(in.press, -1, 1), 28, dt);
    spring(reach_, reach_v_, clamp(in.reach, 0, 1), in.reach > reach_ ? 38 : 12, dt);
    spring(stoop_, stoop_v_, clamp(in.stoop, 0, 1), 19, dt);
    spring(bow_, bow_v_, in.bow, 30, dt);
    spring(side_, side_v_, in.roll, 30, dt);
    spring(low_, low_v_, in.sink, 30, dt);
    spring(twist_, twist_v_, clamp(in.twist, -1.2, 0.5), 26, dt);
    spring(nod_, nod_v_, clamp(in.nod, -0.7, 0.7), 24, dt);
    turn_ = in.armed && !fresh_ ? turn_ + clamp(in.arm.turn - turn_, -16 * dt, 16 * dt) : ease(turn_, in.armed ? clamp(in.arm.turn, -0.8, 1.2) : 0, 26, dt);
    // The trunk gives to a blow and comes back, once.
    sway_v += (sway_ * -190 - sway_v * 21) * dt;
    sway_ += sway_v * dt;
    sway_ = clamp_len(sway_, 0.30);
    snap_v_ = clamp_len(snap_v_, 14) + (snap_ * -210 - snap_v_ * 17) * dt;
    snap_ = clamp_len(snap_ + snap_v_ * dt, 0.75);
    dip_v_ += (dip_ * -130 - dip_v_ * 20) * dt;
    dip_ = clamp(dip_ + dip_v_ * dt, 0, 0.22);
    const double knelt = smoothstep(kneel_);
    // (With the new movement that turn is what is asked of his chest; how it comes round the mover says.)
    const double chest_turn = moved_ ? mover_.follows(Mover::Turn, {turn_, 0, 0}, dt).x : turn_;

    // ---- The feet. ------------------------------------------------------------
    // Each has its place in the stance; one that has fallen behind it, or
    // been left turned, is set down anew where that place will be.
    const double speed = len(vel);
    const V3 centre = root + fwd * (0.30 * reach_);
    V3 home[2];
    for (int s = 0; s < 2; ++s) {
        V3 at = stance[s];
        if (s == 0) at.z -= 0.42 * reach_ + 0.12 * knelt;
        if (s == 1) at.z += 0.16 * knelt;
        home[s] = root + rotate(Qy, at);
    }
    const double takes = clamp(0.23 - 0.045 * speed, 0.13, 0.23);
    if (in.skip >= 0 && !skips_) {
        // Off both feet, the one on the side he goes to a little first.
        for (int s = 0; s < 2; ++s) {
            Foot& f = foot_[s];
            const bool leads = dot(rotate(Qy, stance[s]), in.move) > 0;
            f.from = f.at;
            f.turned_from = f.turned;
            f.air = true;
            f.t = 0;
            f.takes = leads ? 0.21 : 0.25;
            f.to = home[s] + in.move * (0.5 * f.takes);
            f.turned_to = yaw + turned_out[s];
        }
    }
    skips_ = in.skip >= 0;
    for (int s = 0; s < 2; ++s) {
        Foot& f = foot_[s];
        if (!f.air || (s == 1 && in.kick >= 0)) continue;
        f.t += dt;
        // (With the other left far behind it has to come down at once, hurt or not.)
        if (in.skip < 0 && !foot_[1 - s].air && in.limbs.legs() < 1 && len(flat(foot_[1 - s].at - home[1 - s])) > 0.34) f.t += dt;
        // It is steered on the way, so that it comes down in place.
        const double left = max2(0, f.takes - f.t);
        // (Not in the last moment: then it is coming down where it is.)
        const V3 goal = home[s] + vel * (left + (in.skip >= 0 ? 0 : 0.5 * takes * min2(1, speed)));
        f.to += clamp_len(goal - f.to, (in.skip >= 0 ? 30 : 9) * min2(1, left / 0.06) * dt);
        f.turned_to += clamp(wrap_angle(yaw + turned_out[s] - f.turned_to), -14 * min2(1, left / 0.06) * dt, 14 * min2(1, left / 0.06) * dt);
        const double u = smoothstep(f.t / f.takes);
        f.at = vlerp(f.from, f.to, u);
        f.at.y = f.from.y * (1 - u) + (0.035 + 0.03 * min2(1, speed)) * dsin(pi * clamp(f.t / f.takes, 0, 1));
        f.turned = f.turned_from + wrap_angle(f.turned_to - f.turned_from) * u;
        if (f.t >= f.takes) {
            f.air = false;
            f.at.y = 0;
            ++steps;
        }
    }
    // A kick, with the leg that is behind: his weight goes over the front foot, the knee comes through bent and
    // high, the shin is thrown out from it, and it is drawn back the same way and set down behind him.
    if (in.kick >= 0) {
        Foot& f = foot_[1];
        if (!kicks_) {
            kick_from_ = f.at;
            // (He stands on the other: if that was in the air it comes down first.)
            if (Foot& g = foot_[0]; g.air) {
                const V3 under = home[0] + vel * 0.06;
                g.from = g.at;
                g.turned_from = g.turned;
                g.to = flat(g.at) + clamp_len(flat(under - g.at), 0.22);
                g.t = 0;
                g.takes = 0.09;
            }
        }
        f.air = true;
        f.t = 0;
        f.takes = 1;
        const double u = clamp(in.kick, 0, 1);
        const double high = clamp(in.kick_high, 0, 1);
        const V3 knee_up = root + rotate(Qy, V3{stance[1].x, lerp(0.44, 0.60, high), lerp(-0.20, -0.24, high)});
        auto curve = [](const V3& a, const V3& b, const V3& c, const V3& d, double t) {
            const double r = 1 - t;
            return a * (r * r * r) + b * (3 * r * r * t) + c * (3 * r * t * t) + d * (t * t * t);
        };
        if (u < 0.5) {
            // (Slow to leave the floor, quickest as it meets him.)
            // (Into his body it is a stamp: the knee comes up and is seen there, and then all of it goes out at once.)
            const double t = u * 2, low = t * (0.45 + 0.55 * t);
            const double stamp = t < 0.60 ? 0.52 * smoothstep(t / 0.60) : 0.52 + 0.48 * lerp(smoothstep((t - 0.60) / 0.40), sqr((t - 0.60) / 0.40), 0.45);
            const double e = lerp(low, stamp, high);
            f.at = curve(kick_from_, kick_from_ + (knee_up - kick_from_) * 0.35 + up * 0.14, knee_up, in.kick_to, e);
            const double soles = lerp(-0.30, -1.10, high), points = lerp(0.75, 0.45, high);
            kick_toes_ = t < 0.55 ? points * smoothstep(t / 0.55) : lerp(points, soles, smoothstep((t - 0.55) / 0.40));
        } else {
            // (It stays on him a moment, and pushes.)
            const double t = smoothstep(clamp((u * 2 - 1 - 0.14 * high) / (1 - 0.14 * high), 0, 1));
            f.at = curve(in.kick_to, knee_up, home[1] + (knee_up - home[1]) * 0.45, home[1], t);
            kick_toes_ = t < 0.4 ? lerp(lerp(-0.30, -1.10, high), 0.55, t / 0.4) : lerp(0.55, 0.12, (t - 0.4) / 0.6);
        }
        f.from = f.to = f.at;
        const double ahead = u < 0.5 ? smoothstep(u * 2) : 1 - smoothstep(u * 2 - 1);
        f.turned_from = f.turned_to = f.turned = yaw + lerp(turned_out[1], 0.12, ahead);
    } else if (kicks_) {
        // (Cut short, it comes down as a step does.)
        Foot& f = foot_[1];
        if (f.at.y > 0.02) {
            f.from = f.at;
            f.to = home[1];
            f.t = 0;
            f.takes = 0.18;
        } else {
            f.at.y = 0;
            f.air = false;
            ++steps;
        }
    }
    kicks_ = in.kick >= 0;
    const bool lunging = in.reach > 0.1;
    double off[2];
    for (int s = 0; s < 2; ++s) off[s] = foot_[s].air ? -1 : len(flat(foot_[s].at - home[s])) + 0.10 * absd(wrap_angle(foot_[s].turned - yaw - turned_out[s]));
    // Carried far, the back foot leaves the floor before it would be dragged, though the front one is still in the air.
    // (The faster he goes the sooner.)
    const double dragged = 0.30 - 0.07 * clamp(speed - 1.5, 0, 2);
    // (Flung back he saves himself the same way, on whichever foot still stands.)
    const int stays = foot_[0].air ? 1 : 0;
    const bool flung = !lunging && in.skip < 0 && in.kick < 0 && in.brisk >= 70 && speed > 1.2 && foot_[0].air != foot_[1].air && off[stays] > dragged;
    const bool springs = (lunging && foot_[0].air && !foot_[1].air && off[1] > dragged) || flung;
    if (springs || (!foot_[0].air && !foot_[1].air)) {
        const double bears = speed > 0.3 ? 0.055 + 0.03 * speed : 0.045;
        int s = off[0] > off[1] ? 0 : 1;
        // Walking, they take turns.
        if (speed > 0.3 && min2(off[0], off[1]) > 0.03 && max2(off[0], off[1]) < 0.34) s = 1 - last_;
        // Out in a lunge only the front foot goes; the other stays and pushes.
        // (Till it would be dragged: then it is drawn up after him.)
        if (lunging) s = springs || off[1] > dragged ? 1 : 0;
        if (flung) s = stays;
        if (off[s] > bears) {
            Foot& f = foot_[s];
            f.air = true;
            f.t = 0;
            f.takes = lunging || off[s] > 0.34 ? 0.15 : takes;
            // (A hurt leg is slow to come through; and while it has to bear him alone, the other hurries.)
            if (!lunging && off[s] <= 0.34) f.takes *= (1 + 0.30 * (1 - in.limbs.s[LegR + s])) * (1 - 0.25 * (1 - in.limbs.s[LegR + 1 - s]));
            f.from = f.at;
            f.turned_from = f.turned;
            f.to = home[s] + vel * (f.takes + 0.5 * takes * min2(1, speed));
            f.turned_to = yaw + turned_out[s];
            last_ = s;
        }
    }

    // ---- The hips, as high as both legs reach. ------------------------------------
    const double lean_ahead = clamp(dot(pace_, fwd) * 0.035 + dot(vel - pace_, fwd) * 0.03, -0.12, 0.14);
    // (Bent down for something, or on his knee, he has his hands to steady himself.)
    const double upright = (1 - 0.9 * clamp(stoop_, 0, 1)) * (1 - 0.5 * knelt);
    const V3 tilts = footing.tilts() * upright;
    const double bow = style.bow + bow_ + lean_ahead + 0.16 * reach_ + 0.10 * press_ + 0.14 * crouch_ + 0.10 * knelt + 1.25 * stoop_ + dot(sway_, fwd) + dot(tilts, fwd);
    // Going, he is quickly off the leg that is hurt, and drops as he stands on it; still, he spares it.
    limp_ = ease(limp_, in.limp * (foot_[1 - in.lame].air && !foot_[in.lame].air ? 1 : 0.25), 16, dt);
    const double lame_side = in.lame ? -1 : 1;
    const double roll = side_ + 0.26 * lean_ + dot(sway_, right) + clamp(dot(pace_, right) * 0.03, -0.06, 0.06) + 0.12 * limp_ * lame_side + dot(tilts, right);
    const double stand = plan.seg[Pelvis].com.y - style.knees - low_ - min2(dip_, 0.14 * (1 - crouch_) * (1 - kneel_));
    // (Off the ground, and the knees take it as he comes down.)
    hop_ = in.skip >= 0 ? 0.055 * dsin(pi * clamp(in.skip, 0, 1)) - 0.03 * in.skip : ease(hop_, 0, 14, dt);
    double height = stand + hop_ - 0.20 * crouch_ - 0.17 * reach_ - 0.40 * knelt - 0.42 * stoop_ - 0.012 * min2(1, speed) - 0.055 * limp_;
    // (However he kneels and stoops for it at once, he does not sit down.)
    height = max2(height, 0.38);
    const V3 pel_at = centre + right * (0.07 * lean_) + fwd * (0.05 * press_) + flat(sway_) * 0.25 + footing.shifts() * upright - fwd * (0.10 * stoop_);
    std::array<Q, seg_count> q;
    std::array<V3, seg_count> x;
    // (Bent at the hips and up the back, not at one place; and toward the other man, however he is turned.)
    auto trunk = [&](double share_turn, double share_bow) {
        return Qy * axis_angle(axis_x, -bow * share_bow) * axis_angle(axis_z, -roll * share_bow) * axis_angle(axis_y, (chest_turn + twist_) * share_turn);
    };
    q[Pelvis] = trunk(0.45, 0.35);
    q[Abdomen] = trunk(0.72, 0.72);
    q[Thorax] = trunk(1.0, 1.0);
    // He keeps his eyes ahead.
    q[Neck] = qslerp(q[Thorax], Qy, 0.55);
    q[Head] = qexp(snap_) * Qy * axis_angle(axis_x, -0.10 - 0.35 * stoop_ - nod_) * axis_angle(axis_z, -0.4 * roll);

    const double l1 = plan.thigh_len, l2 = plan.shin_len;
    V3 ankle[2];
    Q sole_q[2];
    auto hip_at = [&](int s, double y) { return V3{pel_at.x, y, pel_at.z} + rotate(q[Pelvis], plan.anchor_parent(thigh(s))); };
    for (int s = 0; s < 2; ++s) {
        Foot& f = foot_[s];
        // The heel comes up when the leg would not reach, about the ball of the foot.
        const Q turned = yaw_q(f.turned);
        const V3 to_ankle = V3{0, plan.seg[foot(s)].joint.y, 0}, ball = V3{0, plan.seg[toes(s)].joint.y, plan.seg[toes(s)].joint.z - plan.seg[foot(s)].joint.z};
        const double flat_on = s == 1 && in.kick >= 0 ? kick_toes_ : f.air ? 0.35 * dsin(pi * clamp(f.t / f.takes, 0, 1)) * (s == 1 ? 1 : 0.4) : s == 1 ? 0.12 + 0.75 * knelt : 0;
        auto lifted = [&](double pitch) {
            sole_q[s] = turned * axis_angle(axis_x, -pitch);
            ankle[s] = f.at + rotate(turned, ball) + rotate(sole_q[s], to_ankle - ball);
        };
        const double leg = l1 + l2 - 0.012;
        const V3 hip = hip_at(s, height);
        const V3 across = rotate(yaw_q(yaw + 0.6 * wrap_angle(f.turned - yaw)), axis_x);
        double heel = flat_on;
        lifted(flat_on);
        if (len(ankle[s] - hip) > leg) {
            double lo = flat_on, hi = max2(flat_on, 0.95);
            lifted(hi);
            if (len(ankle[s] - hip) < leg)
                for (int k = 0; k < 16; ++k) {
                    const double mid = 0.5 * (lo + hi);
                    lifted(mid);
                    (len(ankle[s] - hip) > leg ? lo : hi) = mid;
                }
            heel = hi;
        }
        // Nor does an ankle fold farther than it can: with his knee out over his toes his heel leaves the floor.
        const V3 sunk = hip_at(s, sink_ == 0 ? height : min2(height, sink_));
        auto folds = [&](double pitch) {
            lifted(pitch);
            return joint_angles_of(conj(folded(sunk, ankle[s], l1, l2, across).shin) * sole_q[s]).x;
        };
        // (On his knee he sits on that heel, and it gives as far as it must.)
        const double most = ankle_folds + (s == 1 ? 0.8 * knelt : 0);
        if (!(s == 1 && in.kick >= 0) && folds(heel) > most) {
            double lo = heel, hi = 1.05;
            for (int k = 0; k < 14; ++k) {
                const double mid = 0.5 * (lo + hi);
                (folds(mid) > most ? lo : hi) = mid;
            }
            heel = hi;
        }
        // (It comes up and goes down quickly, but not from one moment to the next; what is still wanting he sinks.)
        f.pitch = fresh_ ? heel : f.pitch + clamp(heel - f.pitch, -16 * dt, 16 * dt);
        lifted(f.pitch);
        // And if that is not enough he sinks, till it does.
        const double across2 = len2(flat(ankle[s] - hip));
        height = min2(height, max2(stand - 0.36 - 0.42 * stoop_ - 0.30 * knelt, ankle[s].y + dsqrt(max2(leg * leg - across2, 0)) - (hip.y - height)));
    }
    const double was_sunk = sink_ == 0 ? height : sink_;
    sink_ = sink_ == 0 ? height : ease(sink_, height, 30, dt);
    // (Down at once if his legs ask for it, up again by and by.)
    height = max2(min2(sink_, height), was_sunk - 3.5 * dt);
    // (And no lower than that his knees lie on the floor.)
    for (int k = 0; k < 2; ++k) {
        double wants = 0;
        for (int s = 0; s < 2; ++s) wants = max2(wants, 0.052 - folded(hip_at(s, height), ankle[s], l1, l2, rotate(yaw_q(yaw + 0.6 * wrap_angle(foot_[s].turned - yaw)), axis_x)).knee.y);
        height += wants;
    }
    sink_ = height;
    x[Pelvis] = {pel_at.x, height, pel_at.z};

    auto hang = [&](int i) { x[i] = x[plan.seg[i].parent] + rotate(q[plan.seg[i].parent], plan.anchor_parent(i)) - rotate(q[i], plan.anchor_child(i)); };
    for (int i : {Abdomen, Thorax, Neck, Head}) hang(i);
    for (int s = 0; s < 2; ++s) {
        const V3 hip = x[Pelvis] + rotate(q[Pelvis], plan.anchor_parent(thigh(s)));
        const Leg leg = folded(hip, ankle[s], l1, l2, rotate(yaw_q(yaw + 0.6 * wrap_angle(foot_[s].turned - yaw)), axis_x));
        q[thigh(s)] = leg.thigh;
        hang(thigh(s));
        q[shin(s)] = leg.shin;
        hang(shin(s));
        q[foot(s)] = sole_q[s];
        hang(foot(s));
        // The toes stay flat when the heel is up.
        q[toes(s)] = foot_[s].air ? sole_q[s] : yaw_q(foot_[s].turned);
        hang(toes(s));
    }

    // ---- The arms, and the sword in them. ----------------------------------------
    Grip* hold[2] = {nullptr, nullptr};
    if (weapon >= 0)
        for (auto& g : w.grips)
            for (int s = 0; s < 2; ++s)
                if (g.weapon == weapon && g.hand == h.first_body + hand(s)) hold[s] = &g;
    const Q in_chest = conj(q[Thorax]);
    if (!arms_known_) {
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm_[s][k] = bare_arm[k];
    }
    // Brings a hand to a place with its hold turned so (world); told in the right hand's terms.
    auto bring = [&](int s, const V3& to, const Q& sword_q, double about) {
        const Grip& g = *hold[s];
        V3 want = rotate(in_chest, to - x[Thorax]);
        Q turn = in_chest * sword_q * conj(g.nominal);
        V3 axis = rotate(g.nominal, axis_y), fist = g.at_hand;
        if (s) { want = mirror(want); turn = mirror(turn); axis = mirror(axis); fist = mirror(fist); }
        return arm_reach(plan, fist, want, turn, axis, about, arm_[s], arms_known_ ? 9 : 60);
    };
    auto pose_arm = [&](int s, const V3* hand_too) {
        const int seg[8] = {clav(s), upper_arm(s), forearm(s), hand(s), fingers(s), fingertips(s), thumb(s), thumbtip(s)};
        // (The new movement: what has been made of the free arm is what is asked of it; the mover says where it goes. The sword
        // arm is drawn as it is asked, and moved when the blades have been looked at: `free`, `bends`.)
        V3 goes[4];
        if (moved_ && s == 1)
            for (int k = 0; k < 4; ++k) { const auto& j = plan.seg[ClavR + k].j; goes[k] = mover_.follows(ClavL + k, arm_[1][k], dt, &j.lo, &j.hi); }
        for (int k = 0; k < 8; ++k) {
            const V3 a = k < 4 ? moved_ && s == 1 ? goes[k] : arm_[s][k] : hand_too[k - 4];
            q[seg[k]] = q[plan.seg[seg[k]].parent] * joint_rotation(s ? mirror_bend(a) : a, plan.seg[seg[k]].j.twist);
            hang(seg[k]);
        }
    };
    auto ease_arm = [&](int s, const V3* to, double quick = 14) {
        for (int k = 0; k < 4; ++k) arm_[s][k] = arm_[s][k] + clamp_len((to[k] - arm_[s][k]) * (1 - dexp(-quick * dt)), 9 * dt);
    };
    // Its fingers open and close, quickly but not at once.
    auto fingers = [&](const V3* to) {
        for (int k = 0; k < 4; ++k) fingers_[k] = arms_known_ ? fingers_[k] + clamp_len(to[k] - fingers_[k], 14 * dt) : to[k];
        return fingers_;
    };
    // The free hand sent to a place: quickly, but never at a jump.
    constexpr double press_approach = 0.08;
    auto send_left = [&] {
        V3 there = in.left_to;
        if (in.left == Wish::Press) {
            // It goes round his body and not through it: from before him, and then on to the place.
            const V3 off = h.b(HandL).point({-0.030, -0.028, 0}) - in.left_to;
            there += normalize(fwd * 0.8 - in.left_in) * clamp(0.9 * (len(off) - press_approach), 0, 0.22);
        }
        const V3 want = mirror(rotate(in_chest, there - x[Thorax]));
        V3 now[4];
        for (int k = 0; k < 4; ++k) now[k] = arm_[1][k];
        const V3 way = normalize(want - V3{0.18, 0.12, 0});
        Q turn;
        if (in.left == Wish::Palm) {
            // The palm foremost, the fingers up.
            const V3 px = -way, py = normalize(-axis_y + way * dot(axis_y, way));
            turn = from_axes(px, py, cross(px, py));
        } else if (in.left == Wish::Press) {
            // The palm laid flat on himself, the fingers going on as the arm comes.
            const V3 in_to = mirror(rotate(in_chest, in.left_in));
            V3 on = way;
            if (len2(in.left_along) > 0) on = mirror(rotate(in_chest, in.left_along));
            const V3 px = -in_to, py = normalize(-(on - in_to * dot(on, in_to)), -axis_x);
            turn = from_axes(px, py, cross(px, py));
        } else turn = from_to(-axis_y, way);
        const double about = in.left == Wish::Palm ? 0.6 : in.left == Wish::Press && len2(in.left_along) == 0 ? 0.3 : 0;
        Q lay;
        V3 reached;
        // (Where the hand cannot both be there and lie so, it is there, and lies as nearly so as it can.)
        for (int again = 0; again < 3 && arm_reach(plan, {-0.030, -0.028, 0}, want, turn, axis_y, about, now, again ? 8 : 12, &reached, &lay) > 0.015 && in.left == Wish::Press; ++again)
            turn = qslerp(turn, lay, 0.7);
        // Keep the shoulder and elbow together as the palm comes down on a wound.
        const double step = in.left_quick * dt;
        if (in.left == Wish::Press) {
            double most = 0;
            for (int k = 0; k < 4; ++k) most = max2(most, len(now[k] - arm_[1][k]));
            const double part = most > step ? step / most : 1;
            for (int k = 0; k < 4; ++k) arm_[1][k] += (now[k] - arm_[1][k]) * part;
        } else {
            for (int k = 0; k < 4; ++k) arm_[1][k] += clamp_len(now[k] - arm_[1][k], step);
        }
    };
    // Neither arm goes through himself, nor the free one through the other.
    auto keeps = [&](int s, double holds, double turns, const V3* blade = nullptr, const V3* as_it_was = nullptr) {
        Obstacle what[16];
        int n = 0;
        auto is = [&](int i, double arm, double hand, const V3& out) {
            for (const auto& c : plan.seg[i].shapes) {
                if (n >= 16) return;
                auto there = [&](const V3& p) { const V3 v = rotate(in_chest, x[i] + rotate(q[i], p) - x[Thorax]); return s ? mirror(v) : v; };
                what[n++] = {there(c.a), there(c.b), c.r, out, arm, hand};
            }
        };
        const V3 before{0, 0, -1};
        const bool held_to = s && in.left == Wish::Press;
        const double palm = held_to ? 0.016 : 0.004;
        for (int i : {Pelvis, Abdomen, Thorax}) is(i, held_to ? 0.012 : 0.004, palm, before);
        for (int i : {Neck, Head}) is(i, 0, palm, before);
        // (Low strokes go close by his knee as he steps out, and are not to be turned aside for it.)
        if (s || !in.armed) for (int i : {ThighR, ThighL}) is(i, 0, palm, V3{0, 1, -1} * 0.7);
        if (s) for (int i : {UpperArmR, ForearmR, HandR}) is(i, 0, 0, before);
        // (Nor through his own blade.)
        if (s && blade && n < 16) {
            auto there = [&](const V3& p) { return mirror(rotate(in_chest, p - x[Thorax])); };
            what[n++] = {there(blade[0]), there(blade[1]), 0.010, before, 0, 0};
        }
        const V3 began[4] = {arm_[s][0], arm_[s][1], arm_[s][2], arm_[s][3]};
        keeps_off(plan, arm_[s], what, n, holds, turns, as_it_was);
        if (held_to && arms_known_) {
            // (What his body has kept him off he comes at round it.)
            const V3 goal = mirror(rotate(in_chest, in.left_to - x[Thorax])), palm_at{-0.030, -0.028, 0}, none[4] = {};
            const HandAt now = hand_at(plan, arm_[s]);
            const V3 off = goal - now.x - rotate(now.q, palm_at);
            const double near_ = 1 - smoothstep((len(off) - 0.12) / 0.10);
            // As the palm settles, leave the last of the reach to send_left.
            const double assist = smoothstep((len(off) - palm) / (press_approach - palm));
            if (near_ > 0 && assist > 0) {
                const HandAt there{now.x + clamp_len(off * near_, 0.02 * assist), now.q};
                keeps_off(plan, arm_[s], what, n, 0.4, 0.002, none, &there);
            }
        }
        // (However far in the way he is, it comes out of it as an arm goes.)
        if (!as_it_was && arms_known_) {
            double most = 0;
            for (int k = 0; k < 4; ++k) most = max2(most, len(arm_[s][k] - began[k]));
            if (most > 12 * dt)
                for (int k = 0; k < 4; ++k) arm_[s][k] = vlerp(began[k], arm_[s][k], 12 * dt / most);
        }
    };
    const bool armed = in.armed && hold[0];
    armed_ = armed;
    Q sword_q;
    V3 sword_x;
    if (armed) {
        {
            // (What he is told may already be how he got out of the way: then there is nothing to go on from.)
            double told = 0, off = 0;
            V3 was[4];
            for (int k = 0; k < 4; ++k) {
                told += len2(arm_[0][k] - in.arm.a[k]);
                off += len2(arm_[0][k] - in.arm.a[k] - aside_[k]);
            }
            for (int k = 0; k < 4; ++k) { was[k] = arms_known_ && off < told ? aside_[k] : V3{}; arm_[0][k] = in.arm.a[k]; }
            keeps(0, sword_holds, 0.08 * sword_holds, nullptr, was);
            // (No quicker than an arm goes, and as quickly as what he is told does.)
            double most = 0, may = 12 * dt;
            for (int k = 0; k < 4; ++k) { aside_[k] = arm_[0][k] - in.arm.a[k]; most = max2(most, len(aside_[k] - was[k])); may = max2(may, 12 * dt + len(in.arm.a[k] - told_[k])); told_[k] = in.arm.a[k]; }
            const double goes = arms_known_ && most > may ? may / most : 1;
            // (His hand, too, goes only so much farther from its place, or back to it.)
            const HandAt told_at = hand_at(plan, in.arm.a), kept = hand_at(plan, arm_[0]);
            const V3 off_to = kept.x - told_at.x, round_to = qlog(kept.q * conj(told_at.q));
            if (!arms_known_) { hand_off_ = off_to; hand_round_ = round_to; }
            const double part = min2(goes, 1.0 / max2(1, max2(len(off_to - hand_off_) / (0.6 * dt), len(round_to - hand_round_) / (4 * dt))));
            hand_off_ += (off_to - hand_off_) * part;
            hand_round_ += (round_to - hand_round_) * part;
            if (part < 1) {
                for (int k = 0; k < 4; ++k) { aside_[k] = was[k] + (aside_[k] - was[k]) * goes; arm_[0][k] = in.arm.a[k]; }
                const HandAt there{told_at.x + hand_off_, qexp(hand_round_) * told_at.q};
                keeps_off(plan, arm_[0], nullptr, 0, sword_holds, 0.08 * sword_holds, aside_, &there);
                for (int k = 0; k < 4; ++k) aside_[k] = arm_[0][k] - in.arm.a[k];
            }
        }
        tip_ = in.arm.tip;
        roll_ = in.arm.roll;
        const Q lies = in.arm.in_hand(in.kind);
        pose_arm(0, closed_hand);
        // The sword lies in the hand as it is; so the two never part.
        sword_q = qnormalize(q[HandR] * lies);
        sword_x = x[HandR] + rotate(q[HandR], hold[0]->at_hand) - rotate(sword_q, hold[0]->nominal_at);
        if (seized_ < 1) {
            seized_ = min2(1, seized_ + dt / (kneel_ > 0.2 ? 0.36 : 0.20));     // (Low as he is, his hand has to be up first, or the point would be in the floor.)
            const double k = smoothstep(seized_);
            sword_x = vlerp(loose_x_, sword_x, k);
            // (How it lay in the hand is settled once: it comes round one way only.)
            if (!lay_known_) { lay_ = conj(sword_q) * loose_q_; lay_known_ = true; }
            sword_q = qnormalize(sword_q * qslerp(lay_, Q{}, k));
            // (Off the floor it comes, and not through it.)
            const SwordDef& def = sword_def(in.kind);
            const double low = min2((sword_x + rotate(sword_q, V3{0, def.blade, def.curve} - def.com)).y, (sword_x + rotate(sword_q, V3{0, -def.grip_len, 0} - def.com)).y);
            if (low < 0.008) sword_x.y += 0.008 - low;
        }
        bool both = hold[1] != nullptr;
        if (both) {
            // The second hand goes along as far as it can; stretched out past
            // that it lets go and trails, and closes again when it is back.
            V3 was[4];
            for (int k = 0; k < 4; ++k) was[k] = arm_[1][k];
            const double short_of = bring(1, sword_x + rotate(sword_q, hold[1]->nominal_at), sword_q, 0);
            if (both_hands_ ? short_of > 0.08 : short_of > 0.05) {
                both = false;
                for (int k = 0; k < 4; ++k) arm_[1][k] = was[k];
            } else {
                // (Closing again it comes up to the handle, not at a jump.)
                double far = 0;
                for (int k = 0; k < 4; ++k) {
                    const V3 way = arm_[1][k] - was[k];
                    far = max2(far, len(way));
                    if (!both_hands_ && arms_known_) arm_[1][k] = was[k] + clamp_len(way, 14 * dt);
                }
                if (!both_hands_ && arms_known_ && far > 14 * dt) both = false;
            }
            both_hands_ = both;
            if (both) pose_arm(1, closed_hand);
        }
        if (!both) {
            // (Thrown open behind him as he goes out, it balances the arm before him.)
            V3 to[4];
            const double out = style.opens ? smoothstep((reach_ - 0.25) / 0.5) : 0;
            // (Hurt, it is held close and then hangs.)
            static const V3 hanging[4] = {{0, 0, -0.10}, {-0.5, 0, 0.10}, {0.30, 0, 0}, {0, 0, 0}};
            for (int k = 0; k < 4; ++k) to[k] = vlerp(vlerp(vlerp(style.idle[k], sighting[k], clamp(in.sights, 0, 1)), style.open[k], out), hanging[k], clamp(1.25 * in.hangs, 0, 1));
            if (in.left != Wish::Idle) send_left();
            else ease_arm(1, to, 14 + 14 * out);
            const SwordDef& def = sword_def(in.kind);
            const V3 blade[2] = {sword_x + rotate(sword_q, V3{} - def.com), sword_x + rotate(sword_q, V3{0, def.blade, def.curve} - def.com)};
            keeps(1, in.left != Wish::Idle ? 0.3 : 0, 0, blade);
            pose_arm(1, fingers(in.left == Wish::Fist ? closed_hand : in.left != Wish::Idle ? bare_arm + 4 : style.idle + 4));
        }
    } else {
        // (Without his sword the arm is where it is, and told nothing else.)
        for (int k = 0; k < 4; ++k) { aside_[k] = V3{}; told_[k] = arm_[0][k]; }
        hand_off_ = hand_round_ = V3{};
        for (int s = 0; s < 2; ++s) {
            if (s == 0 && stoop_ > 0.02 && in.stoop > 0) {
                V3 want = rotate(in_chest, in.grab - x[Thorax]);
                want = vlerp(rotate(in_chest, x[UpperArmR] - x[Thorax]) * 0 + V3{0.2, -0.35, -0.3}, want, smoothstep(stoop_ * 1.05));
                // (To the tenth of a millimetre: a hand that searches makes much of little, see `reaches`.)
                auto whole = [](double x) { return static_cast<double>(static_cast<long long>(x * 1e4 + (x < 0 ? -0.5 : 0.5))) * 1e-4; };
                want = {whole(want.x), whole(want.y), whole(want.z)};
                // (The fingers hang from the hand: they are what points at it.)
                const Q down = from_to(-axis_y, normalize(want));
                V3 was[4];
                for (int k = 0; k < 4; ++k) was[k] = arm_[0][k];
                arm_reach(plan, {-0.030, -0.028, 0}, want, down, axis_y, 0, arm_[0], 12);
                for (int k = 0; k < 4; ++k) { const V3 x = was[k] + clamp_len((arm_[0][k] - was[k]) * 0.22, 11 * dt); arm_[0][k] = {whole(x.x * 100) * 0.01, whole(x.y * 100) * 0.01, whole(x.z * 100) * 0.01}; }   // (Not all of it at once: near the floor it would shake.)
            } else if (s == 1 && in.left != Wish::Idle) send_left();
            else ease_arm(s, bare_arm);
            keeps(s, (s == 0 && in.stoop > 0) || (s == 1 && in.left != Wish::Idle) ? 0.3 : 0, 0);
            pose_arm(s, s == 0 ? bare_arm + 4 : fingers(in.left == Wish::Fist ? closed_hand : bare_arm + 4));
        }
    }
    arms_known_ = true;

    // ---- And there he is carried. ----------------------------------------------
    // (A sword that is only just coming up into his hand goes its own way there.)
    if (melds_ < 1) melds(plan, q, x, armed && seized_ >= 1, sword_q, sword_x, dt);
    if (bridled_) bridled_ = bridles(h, q, x, armed && seized_ >= 1, sword_q, sword_x, dt, &sword_def(in.kind)) || melds_ < 1 || seized_ < 1;
    else if (blade_low_) blade_low_ = seized_ < 1 || (armed && over_floor(sword_def(in.kind), x[HandR] + rotate(q[HandR], hold[0]->at_hand), sword_q, sword_x));
    auto carry = [&](Body& b, const V3& to, const Q& as) {
        b.led = true;
        if (fresh_) { b.x = to; b.q = as; }  // Placed there, not flung.
        b.v = (to - b.x) / dt;
        b.w = qlog(as * conj(b.q)) / dt;
    };
    for (int i = 0; i < seg_count; ++i) carry(h.b(i), x[i], qnormalize(q[i]));
    if (armed) {
        carry(w.bodies[weapon], sword_x, sword_q);
        for (Grip* g : hold)
            if (g) {
                g->on = g == hold[0] || both_hands_;
                g->rest = g == hold[0] ? in.arm.in_hand(in.kind) : g->nominal;
                g->at_weapon = g->nominal_at;
                g->in_fingers = g->seating = false;
                g->strain = 0;
            }
    }
    fresh_ = false;
}

}  // namespace misura
