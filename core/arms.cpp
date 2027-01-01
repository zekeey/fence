// An arm has a body beside it, and goes round it. Every posture (school.hpp) is drawn for a man who stands straight; bowed over a
// wound, turned, or with his hand on himself, the same angles would take his forearm through his own belly. So before an arm is
// carried to where it is to be, it is moved off what it would be in: the least that will do, and a hand that holds a sword
// stays where it is as nearly as it can, so that what gives is the elbow.
//
// It is worked out anew each time from nothing but the posture and the body, and little by little as the one comes near the other: so an arm
// that passes close to him slides round, and does not jump.
#include "motion.hpp"

namespace misura {
namespace {
constexpr int numbers = 12;
constexpr int chain[4] = {ClavR, UpperArmR, ForearmR, HandR};
constexpr double yields[4] = {0.35, 1.0, 1.0, 0.8};      // How readily each joint gives for it.

struct Lies { V3 x; Q q; V3 at(const V3& p) const { return x + rotate(q, p); } };

void stands(const BodyPlan& plan, const V3 (&a)[4], Lies (&seg)[4]) {
    Lies on;
    for (int k = 0; k < 4; ++k) {
        const V3 anchor = on.at(plan.anchor_parent(chain[k]));
        on.q = on.q * joint_rotation(a[k], plan.seg[chain[k]].j.twist);
        on.x = anchor - rotate(on.q, plan.anchor_child(chain[k]));
        seg[k] = on;
    }
}
void nearest(const V3& p, const V3& q, const V3& a, const V3& b, double& s, double& t) {
    const V3 d1 = q - p, d2 = b - a, r = p - a;
    const double A = max2(len2(d1), 1e-12), E = max2(len2(d2), 1e-12), B = dot(d1, d2), C = dot(d1, r), F = dot(d2, r);
    // (Nearly side by side, the middle of them: it does not run from end to end.)
    const double soft = 0.02 * A * E;
    s = clamp((B * F - C * E + 0.5 * soft) / (A * E - B * B + soft), 0, 1);
    t = clamp((B * s + F) / E, 0, 1);
    s = clamp((B * t - C) / A, 0, 1);
}
double& number(V3 (&a)[4], int k) { V3& v = a[k / 3]; return k % 3 == 0 ? v.x : k % 3 == 1 ? v.y : v.z; }
}  // namespace

HandAt hand_at(const BodyPlan& plan, const V3 (&arm)[4]) {
    Lies seg[4];
    stands(plan, arm, seg);
    return {seg[3].x, seg[3].q};
}

void keeps_off(const BodyPlan& plan, V3 (&arm)[4], const Obstacle* what, int n, double holds, double turns, const V3* as_it_was, const HandAt* only_hand) {
    V3 a[4] = {arm[0], arm[1], arm[2], arm[3]};
    Lies first[4];
    stands(plan, a, first);
    if (only_hand) first[3] = {only_hand->x, only_hand->q};
    // (It goes on from how it got out of the way a moment ago: there is often more than one way.)
    bool began = false;
    if (as_it_was)
        for (int k = 0; k < 4; ++k) { a[k] += as_it_was[k]; began = began || len2(as_it_was[k]) > 1e-10; }
    const V3 lay[4] = {a[0], a[1], a[2], a[3]};
    bool any = false;
    for (int pass = 0; pass < (only_hand ? 2 : 5); ++pass) {
        Lies seg[4], moved[numbers][4];
        stands(plan, a, seg);
        double A[numbers][numbers + 1] = {};
        bool known = false, now = false;
        constexpr double e = 1e-4;
        auto learns = [&] {
            if (known) return;
            known = true;
            for (int k = 0; k < numbers; ++k) {
                V3 b[4] = {a[0], a[1], a[2], a[3]};
                number(b, k) += e;
                stands(plan, b, moved[k]);
            }
        };
        auto asks = [&](const double (&J)[numbers], double off, double much) {
            for (int i = 0; i < numbers; ++i) {
                for (int j = 0; j < numbers; ++j) A[i][j] += J[i] * J[j] * much;
                A[i][numbers] += J[i] * off * much;
            }
        };
        for (int o = 0; o < n; ++o)
            for (int k = 2; k < 4; ++k) {
                const double spare = k == 3 ? what[o].hand : what[o].arm;
                for (const auto& c : plan.seg[chain[k]].shapes) {
                    const V3 p = seg[k].at(c.a), q = seg[k].at(c.b);
                    double s, t;
                    nearest(p, q, what[o].a, what[o].b, s, t);
                    const V3 here = vlerp(c.a, c.b, s), off = vlerp(p, q, s) - vlerp(what[o].a, what[o].b, t);
                    const double deep = c.r + what[o].r - spare - len(off);
                    if (deep <= 0) continue;
                    now = true;
                    learns();
                    // (Right in him, the way out is before him.)
                    const V3 way = normalize(off + what[o].out * 0.05, {0, 0, -1});
                    double J[numbers];
                    for (int i = 0; i < numbers; ++i) J[i] = dot(moved[i][k].at(here) - seg[k].at(here), way) / e;
                    asks(J, deep, 1);
                }
            }
        if (!now && !(began && (pass == 0 || only_hand))) break;
        learns();
        any = true;
        // The hand where it was, and lying as it lay.
        const V3 back = first[3].x - seg[3].x, round = qlog(first[3].q * conj(seg[3].q));
        for (const V3& u : {axis_x, axis_y, axis_z}) {
            double J[numbers];
            for (int i = 0; i < numbers; ++i) J[i] = dot(moved[i][3].x - seg[3].x, u) / e;
            asks(J, dot(back, u), holds);
            for (int i = 0; i < numbers; ++i) J[i] = dot(qlog(moved[i][3].q * conj(seg[3].q)), u) / e;
            asks(J, dot(round, u), turns);
        }
        for (int i = 0; i < numbers; ++i) {
            const double stiff = 0.0006 / yields[i / 3];
            A[i][i] += stiff + 1e-5;
            const V3& rest = only_hand ? lay[i / 3] : arm[i / 3];
            A[i][numbers] += stiff * ((i % 3 == 0 ? rest.x : i % 3 == 1 ? rest.y : rest.z) - number(a, i));
        }
        // (A joint that is at its stop stays there, and the others do it: or the hand would be thrown off its place.)
        double by[numbers], from[numbers], to[numbers];
        bool stuck[numbers] = {};
        for (int i = 0; i < numbers; ++i) {
            const auto& j = plan.seg[chain[i / 3]].j;
            V3 lo = j.lo, hi = j.hi;
            const double w = number(arm, i), at = number(a, i);
            const double l = i % 3 == 0 ? lo.x : i % 3 == 1 ? lo.y : lo.z, h = i % 3 == 0 ? hi.x : i % 3 == 1 ? hi.y : hi.z;
            from[i] = max2(min2(l, w) - at, -0.35);
            to[i] = min2(max2(h, w) - at, 0.35);
            by[i] = 0;
        }
        for (int again = 0; again < 4; ++again) {
            double B[numbers][numbers + 1];
            for (int i = 0; i < numbers; ++i) {
                for (int j = 0; j <= numbers; ++j) B[i][j] = A[i][j];
                if (stuck[i]) for (int j = 0; j <= numbers; ++j) B[i][j] = j == i ? 1 : j == numbers ? by[i] : 0;
                else for (int j = 0; j < numbers; ++j) if (stuck[j]) { B[i][numbers] -= B[i][j] * by[j]; B[i][j] = 0; }
            }
            for (int i = 0; i < numbers; ++i)
                for (int j = i + 1; j < numbers; ++j) {
                    const double m = B[j][i] / B[i][i];
                    for (int k = i; k <= numbers; ++k) B[j][k] -= m * B[i][k];
                }
            bool more = false;
            for (int i = numbers - 1; i >= 0; --i) {
                double v = B[i][numbers];
                for (int j = i + 1; j < numbers; ++j) v -= B[i][j] * by[j];
                by[i] = v / B[i][i];
            }
            for (int i = 0; i < numbers; ++i)
                if (!stuck[i] && (by[i] < from[i] || by[i] > to[i])) { by[i] = clamp(by[i], from[i], to[i]); stuck[i] = more = true; }
            if (!more) break;
        }
        for (int i = 0; i < numbers; ++i) number(a, i) += clamp(by[i], from[i], to[i]);
    }
    if (!any) return;
    auto whole = [](double x) { return static_cast<double>(static_cast<long long>(x * 1e6 + (x < 0 ? -0.5 : 0.5))) * 1e-6; };
    for (int k = 0; k < 4; ++k) arm[k] = {whole(a[k].x), whole(a[k].y), whole(a[k].z)};
}

}  // namespace misura
