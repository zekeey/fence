// Steel meets steel, or there is no parry. He who wards does not only hold his sword on the right side: he sees the other's
// blade come, and takes his own to where it will be. Here is reckoned where that is, a little way before it comes to him, and how
// his arm has to lie so that his blade is across it there. Whether they then meet is not decided here, nor by any rule: the two
// swords are looked at, where they are (Duel::meet).
#include "duel.hpp"
#include "solve.hpp"

namespace misura {
namespace {
constexpr double edge_before = 0.18, point_before = 0.08;       // So far before it is at him it is to be met, m.
constexpr double strong_part = 0.18, weak_part = 0.66;      // And with this part of the blade, from the cross on, of all its length.
constexpr double quick_hand = 24, starts = 800;        // How fast a joint follows it, rad/s, and how soon it is at that, rad/s^2.

// The nearest of two lines: how far, and how far along each, 0..1.
double nearest(const V3& p, const V3& q, const V3& a, const V3& b, double& s, double& t) {
    const V3 d1 = q - p, d2 = b - a, r = p - a;
    const double A = max2(len2(d1), 1e-12), E = max2(len2(d2), 1e-12), B = dot(d1, d2), C = dot(d1, r), F = dot(d2, r), N = A * E - B * B;
    s = N > 1e-12 ? clamp((B * F - C * E) / N, 0, 1) : 0;
    t = (B * s + F) / E;
    if (t < 0) { t = 0; s = clamp(-C / A, 0, 1); }
    else if (t > 1) { t = 1; s = clamp((B - C) / A, 0, 1); }
    return len(p + d1 * s - a - d2 * t);
}
double whole(double x) { return static_cast<double>(static_cast<long long>(x * 1e5 + (x < 0 ? -0.5 : 0.5))) * 1e-5; }
V3 whole(const V3& v) { return {whole(v.x), whole(v.y), whole(v.z)}; }
}  // namespace

Comes Combatant::comes(const Combatant& him) const {
    Comes c;
    const bool ready = doing == Doing::Raising || doing == Doing::Raised, goes = doing == Doing::Striking || doing == Doing::Lunging;
    if (!(ready || goes) || !armed() || spent || flesh.out || swing.n < 2) return c;
    const SwordDef& d = sword_def(sword);
    const double runs_ = goes ? run_ : runs(), from = goes ? progress : 0, first = doing == Doing::Raising ? takes - t : 0;
    const Body& T = h.b(Thorax);
    const double turned = p.told().turn;
    static constexpr int parts[9] = {Head, Thorax, Abdomen, Pelvis, UpperArmR, UpperArmL, ThighR, ThighL, ForearmL};
    // His arm as it will be, and his chest: turned with it, and gone on as he goes now.
    auto will_be = [&](double u, double in, V3& a, V3& b) {
        const ArmPose arm = swing.at(u);
        V3 hand;
        Q blade;
        p.holds(h, arm, sword, hand, blade);
        const Q turn = yaw_q(0.85 * (arm.turn - turned));
        hand = T.x + rotate(turn, hand - T.x) + flat(p.vel) * min2(in, 0.25);
        a = hand - rotate(turn * blade, axis_y) * d.lead;
        b = a + rotate(turn * blade, axis_y) * d.blade;
    };
    // How far he goes after it with his whole body is not to be seen yet; but he means to strike where he looks, and comes so
    // far that he does.
    V3 comes_on{};
    if (from < swing.meets) {
        V3 a, b;
        will_be(swing.meets, first + (swing.meets - from) * runs_, a, b);
        const double along = with_point() ? 1 : clamp(dot(mark - a, b - a) / len2(b - a), 0.35, 1);
        comes_on = clamp_len(mark - vlerp(a, b, along), 0.75);
    }
    V3 pa, pb;
    const double before = with_point() ? point_before : edge_before;
    double was = 9, least = 9;
    constexpr int looks = 14;
    for (int k = 0; k <= looks; ++k) {
        const double u = lerp(from, max2(from, swing.meets * 1.06), static_cast<double>(k) / looks), in = first + (u - from) * runs_;
        V3 a, b;
        will_be(u, in, a, b);
        if (from < swing.meets) { const V3 on = comes_on * clamp((u - from) / (swing.meets - from), 0, 1); a += on; b += on; }
        double gap = 9, at = 1;
        for (int q : parts) {
            const Body& F = him.h.b(q);
            for (const auto& f : F.shapes) {
                double s, o;
                const double x = nearest(a, b, F.point(f.a), F.point(f.b), s, o) - f.r;
                if (x < gap) { gap = x; at = s; }
            }
        }
        if (k == 0) { pa = a; pb = b; }
        if (gap < least) {
            least = gap;
            // (Between two looks it is where it came so near.)
            const double back = gap < before && was > before && k > 0 ? clamp((before - gap) / (was - gap), 0, 1) : 0;
            c.on = true;
            c.a = vlerp(a, pa, back);
            c.b = vlerp(b, pb, back);
            c.in = max2(0, in - back * runs_ * max2(0, swing.meets * 1.06 - from) / looks);
            c.at = clamp(with_point() ? 1 - 0.14 / d.blade : at, 0.25, 0.92);
            c.way = k > 0 ? vlerp(b, a, 1 - at) - vlerp(pb, pa, 1 - at) : b - a;
            if (gap < before) break;
        }
        was = gap;
        pa = a;
        pb = b;
    }
    for (int k = 0; k < 2; ++k) { const Body& b = h.b(k ? Neck : Pelvis); c.body[k] = b.x + flat(p.vel) * min2(c.in, 0.25) + comes_on * 1.0; }
    // (It never comes near him: there is nothing to meet.)
    if (least > 0.45) c.on = false;
    return c;
}

// His arm, so that his blade lies across the other's there: as near as it can to the parry as it is drawn (`like`), and from where
// it was found last (`near`). How the blade lies is left to the arm; only where it has to go through, and that it is well across.
ArmPose Combatant::crosses(const Comes& c, const ArmPose& like, const ArmPose& near) const {
    static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
    const SwordDef& d = sword_def(sword);
    const Body& T = h.b(Thorax);
    // (Where it would come to him behind his back, or over his head, he does not wait for it there: he meets another part of the
    // same blade, before him, where an arm can be.)
    const V3 before_him = T.x + rotate(T.q, V3{0.06, 0.10, -0.46}), lies_so = c.b - c.a;
    const double far = len(vlerp(c.a, c.b, c.at) - before_him), nearer = clamp(dot(before_him - c.a, lies_so) / max2(len2(lies_so), 1e-9), 0.06, 0.92);
    const double at = lerp(c.at, nearer, smoothstep((far - 0.45) / 0.20));
    const V3 to = whole(unrotate(T.q, vlerp(c.a, c.b, at) - T.x)), his = whole(unrotate(T.q, normalize(c.b - c.a)));
    const V3 trunk[2] = {whole(unrotate(T.q, c.body[0] - T.x)), whole(unrotate(T.q, c.body[1] - T.x))};
    ArmPose r = near;
    r.turn = like.turn; r.tip = like.tip; r.roll = like.roll;
    const Q lies = like.in_hand(sword);
    auto stands = [&](const V3 (&a)[4], V3& cross_at, V3& along) {
        Q q{};
        V3 x{};
        for (int i = 0; i < 4; ++i) {
            const V3 anchor = x + rotate(q, h.plan.anchor_parent(seg[i]));
            q = q * joint_rotation(a[i], h.plan.seg[seg[i]].j.twist);
            x = anchor - rotate(q, h.plan.anchor_child(seg[i]));
        }
        along = rotate(q * lies, axis_y);
        cross_at = x + rotate(q, V3{-0.030, -0.028, 0}) - along * d.lead;
    };
    double s = 0;
    // What is still amiss: how far the blade is from there, and how much the two lie alike.
    auto amiss = [&](const V3 (&a)[4], double (&e)[6]) {
        V3 x, y;
        stands(a, x, y);
        const V3 off = to - x - y * s;
        const double alike = dot(y, his);
        e[0] = off.x; e[1] = off.y; e[2] = off.z;
        e[3] = absd(alike) > 0.72 ? -0.25 * (alike > 0 ? alike - 0.72 : alike + 0.72) : 0;
        // (And it points before him, not back over his shoulder. Forward is -z.)
        e[4] = y.z > -0.15 ? -0.25 * (y.z + 0.15) : 0;
        // (Nor is it in the other man himself.)
        double s_, t_;
        const double gap = nearest(x, x + y * d.blade, trunk[0], trunk[1], s_, t_) - 0.24;
        e[5] = gap < 0.05 ? 0.3 * (0.05 - gap) : 0;
    };
    for (int again = 0; again < 7; ++again) {
        V3 x, y;
        stands(r.a, x, y);
        s = clamp(dot(to - x, y), strong_part * d.blade, weak_part * d.blade);
        double e[6], J[6][12];
        amiss(r.a, e);
        constexpr double step = 1e-4;
        for (int k = 0; k < 12; ++k) {
            V3 a[4] = {r.a[0], r.a[1], r.a[2], r.a[3]};
            V3& v = a[k / 3];
            (k % 3 == 0 ? v.x : k % 3 == 1 ? v.y : v.z) += step;
            double f[6];
            amiss(a, f);
            for (int i = 0; i < 6; ++i) J[i][k] = (e[i] - f[i]) / step;
        }
        // The least his joints have to do for it.
        double A[6][7];
        for (int i = 0; i < 6; ++i) {
            for (int j = 0; j < 6; ++j) { A[i][j] = i == j ? 0.0025 : 0; for (int k = 0; k < 12; ++k) A[i][j] += J[i][k] * J[j][k]; }
            A[i][6] = e[i];
        }
        for (int i = 0; i < 6; ++i)
            for (int j = i + 1; j < 6; ++j) {
                const double m = A[j][i] / A[i][i];
                for (int k = i; k < 7; ++k) A[j][k] -= m * A[i][k];
            }
        double u[6];
        for (int i = 5; i >= 0; --i) { u[i] = A[i][6]; for (int j = i + 1; j < 6; ++j) u[i] -= A[i][j] * u[j]; u[i] /= A[i][i]; }
        for (int i = 0; i < 4; ++i) {
            const auto& j = h.plan.seg[seg[i]].j;
            V3 by{};
            for (int k = 0; k < 6; ++k) by += V3{J[k][i * 3], J[k][i * 3 + 1], J[k][i * 3 + 2]} * u[k];
            // (And a little of the way back to how it is drawn.)
            V3& a = r.a[i];
            a += clamp_len(by, 0.5) + (like.a[i] - a) * 0.04;
            a = {clamp(a.x, min2(j.lo.x, like.a[i].x), max2(j.hi.x, like.a[i].x)), clamp(a.y, min2(j.lo.y, like.a[i].y), max2(j.hi.y, like.a[i].y)), clamp(a.z, min2(j.lo.z, like.a[i].z), max2(j.hi.z, like.a[i].z))};
        }
    }
    for (V3& a : r.a) a = whole(a);
    return r;
}

// Where his arm is to be in the parry this tick.
ArmPose Combatant::wards(const Comes& c, const Combatant& him, bool right, double dt) {
    ArmPose drawn_ = doing == Doing::Parrying ? warding() : rest_;
    if (doing == Doing::Parrying)
        if (const double in = min2(0.55, reaches_into(drawn_, him)); in > 0.003) drawn_ = back_from(drawn_, in);
    // (Far off yet, it is enough to hold it there. The nearer it comes, the more he goes to meet it.)
    const double most = right && c.on ? smoothstep((0.42 - c.in) / 0.20) : 0;
    // (The blades have met: there he stays, till he does something else. His arm does not go back to where it was drawn first.)
    if (!(doing == Doing::Parrying && open_for > 0)) finds_ += clamp(most - finds_, -dt / 0.16, dt / 0.06);
    ArmPose to = flow_.on() ? flow_.step(drawn_, dt) : drawn_;
    if (c.on && finds_ > 1e-4) {
        const ArmPose now = crosses(c, drawn_, founds_ ? found_ : drawn_);
        // (As long as the other only draws back it is a guess where he will come, and no guess moves his arm in a hurry.)
        found_ = founds_ ? mix(found_, now, 1 - dexp(-dt * lerp(90, 22, clamp((c.in - 0.06) / 0.20, 0, 1)))) : now;
        for (V3& a : found_.a) a = whole(a);
        founds_ = true;
    }
    if (finds_ <= 1e-4) founds_ = false;
    if (founds_) to = mix(to, found_, finds_);
    if (doing == Doing::Parrying) {
        to = mix(to, rest_, 0.75 * parry_drift_);
        // (It gives as the blow comes on it, and goes with it a little.)
        if (give_ > 1e-4) {
            double far = 0;
            for (int k = 0; k < 4; ++k) far += len(to.a[k] - rest_.a[k]);
            to = mix(to, rest_, give_ * min2(1, 1.1 / max2(far, 1e-6)));
        }
    }
    // (However quick, a hand gets under way and stops as a hand does.)
    const ArmPose was = p.told();
    ArmPose r = to;
    for (int k = 0; k < 4; ++k) {
        const V3 now = flow_.goes(k);
        // (No quicker than it can stop again there: or it would be thrown to and fro about the place.)
        const V3 off = to.a[k] - was.a[k];
        V3 v = clamp_len(off * (0.50 / dt), min2(quick_hand, dsqrt(1.1 * starts * len(off))));
        v = now + clamp_len(v - now, starts * dt);
        V3 x = was.a[k] + v * dt;
        // (Nor farther than it goes, however it came here.)
        static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
        const auto& j = h.plan.seg[seg[k]].j;
        const V3& g = to.a[k];
        x = {clamp(x.x, min2(j.lo.x, g.x), max2(j.hi.x, g.x)), clamp(x.y, min2(j.lo.y, g.y), max2(j.hi.y, g.y)), clamp(x.z, min2(j.lo.z, g.z), max2(j.hi.z, g.z))};
        r.a[k] = whole(x);
    }
    // (Nor does his chest turn at a jerk, with the arm on it: it gets under way and stops as a joint does, and as quick as he is.)
    {
        constexpr double soon = 2 * starts;
        const double off = to.turn - was.turn, now = flow_.goes(4).x, most = min2(16, dsqrt(1.1 * soon * absd(off)));
        r.turn = was.turn + (now + clamp(clamp(off * (0.50 / dt), -most, most) - now, -soon * dt, soon * dt)) * dt;
    }
    r.tip = was.tip + clamp(to.tip - was.tip, -10 * dt, 10 * dt);
    r.roll = was.roll + clamp(to.roll - was.roll, -10 * dt, 10 * dt);
    return r;
}

// How far apart the two blades are, from the cross to the point.
double blades_apart(const World& w, const Combatant& A, const Combatant& B, double* on) {
    V3 p[2][2];
    const Combatant* m[2] = {&A, &B};
    for (int k = 0; k < 2; ++k) {
        const SwordDef& d = sword_def(m[k]->sword);
        const Body& W = w.bodies[m[k]->weapon];
        p[k][0] = W.point(V3{0, -0.03, 0} - d.com);
        p[k][1] = W.point(V3{0, d.blade, d.curve} - d.com);
    }
    double s, t;
    const double far = nearest(p[0][0], p[0][1], p[1][0], p[1][1], s, t);
    if (on) *on = t;
    return far;
}

}  // namespace misura
