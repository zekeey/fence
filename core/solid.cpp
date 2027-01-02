// Steel is solid. Each man's arm goes as what he does has drawn it, and knows nothing of what is in its way. Here it is looked
// at before it goes: where a blade would pass through the other blade, through either man or through the floor, the arm gives, just so
// far that it does not, and the two swords push each other as hard as the arms behind them are firm. Nothing is taken out of a hand for
// it: what gives are the joints (the contact is solved in their angles), so the sword is always where the hand has it.
//
// A tick is gone through in so many steps that nothing thin is ever jumped over. What holds from one tick to the next is only where
// the swords are: on the side on which they were they stay, until one has gone round the other's point.
//
// A stroke is the one exception, and only for the other man's body: it has the right of way, from when it is let go till it is out of
// him again (in_him). It goes in and comes out on its own line, and he goes off it (meet, caught.cpp).
#include "duel.hpp"

namespace misura {
double weight(Sword s);      // duel.cpp
namespace {
constexpr int joints_ = 4, numbers = 12, looks_most = 10, passes = 12;
constexpr double step_most = 0.018;          // No part of a sword goes farther than this from one look to the next, m.
constexpr double skin = 0.0006;              // So near they come, and no nearer.
constexpr double eases_out = 1.0;            // What is in something already comes out of it at no more than this, m/s.
// Nobody leans for long on what bars his way: he draws his sword back along itself, so fast and so far, till its point is free,
// goes round, and lets it out again.
constexpr double draws = 2.4, lets_out = 1.3, farthest = 0.34, draws_off = 2;      // m/s, m/s, m, m/s.
constexpr double most_drawn = 0.45;      // By then it is out of him, one way or another, s.
constexpr double most_turn = 42, most_change = 11;      // rad/s, and so much from one tick to the next.
constexpr double comes_back = 30, raises = 55, strikes_on = 165;      // (and it is there not at once but by and by, 1/s.)
constexpr double follows = 26, starts = 1400;      // Free again, a joint goes back to what he is at, rad/s and rad/s^2 at the most.
constexpr double heaves = 5;           // And so much faster or slower the point goes from one tick to the next, m/s.
// How readily a joint gives: the girdle little, the wrist most.
constexpr double yields[joints_] = {0.20, 0.75, 1.0, 1.25};
constexpr int chain[joints_] = {ClavR, UpperArmR, ForearmR, HandR};

double whole(double x) { return static_cast<double>(static_cast<long long>(x * 1e6 + (x < 0 ? -0.5 : 0.5))) * 1e-6; }
V3 whole(const V3& v) { return {whole(v.x), whole(v.y), whole(v.z)}; }

// The nearest of two lines: how far along each, 0..1.
void nearest(const V3& p, const V3& q, const V3& a, const V3& b, double& s, double& t) {
    const V3 d1 = q - p, d2 = b - a, r = p - a;
    const double A = max2(len2(d1), 1e-12), E = max2(len2(d2), 1e-12), B = dot(d1, d2), C = dot(d1, r), F = dot(d2, r), N = A * E - B * B;
    s = N > 1e-9 * A * E ? clamp((B * F - C * E) / N, 0, 1) : 0.5;
    t = (B * s + F) / E;
    if (t < 0) { t = 0; s = clamp(-C / A, 0, 1); }
    else if (t > 1) { t = 1; s = clamp((B - C) / A, 0, 1); }
}

struct Lies { V3 x; Q q; V3 at(const V3& p) const { return x + rotate(q, p); } };

// One man in this tick: where his body goes, and his sword arm in the angles of its joints.
struct Fighter {
    Combatant* m = nullptr;
    const Body* sword = nullptr;
    V3 fist, held;                 // The place in the hand, and on the sword, that are together.
    Q in_hand, lay_in_hand, lies_in_hand;      // (How it lies in his hand: now, and at both ends of the tick.)
    V3 before[joints_];            // How fast its joints went in the last tick, rad/s.
    V3 goes_on[joints_];           // Where they would be by now if they went on so,
    double bears = 0;              // and how far from there an arm can be flung in a tick, rad. (0: no matter.)
    V3 a[joints_], wants[joints_], goes[joints_];      // Now; where he would have it; and how far it goes in this tick.
    V3 asks[joints_];              // Where he would have it if nothing were in the way.
    Lies seg[joints_], lies;       // The parts of that arm, and the sword.
    Lies lay, seg_lay[joints_];    // The same at the last look.
    V3 by[numbers], about[numbers];      // How the sword goes and turns with each number of the arm.
    V3 arm_by[2][numbers], arm_about[2][numbers];      // (And the girdle and the upper arm.)
    double firm = 1;
    bool pulls = false;            // He draws back the sword as it lies, to get it free.
    bool known = false, pushed = false, on_him = false;
    bool leads = false;            // It is the line of the thrust that says where it goes (keeps_line).
    bool drawn = false;            // (The new movement: what he does is a stroke under way, drawn as it goes.)
};

Lies part(const Body& b, double u, double dt) { return {b.x + b.v * (u * dt), qnormalize(qexp(b.w * (u * dt)) * b.q)}; }

void stands(const Fighter& f, const V3 (&a)[joints_], const Lies& chest, Lies (&seg)[joints_], Lies& sword) {
    const BodyPlan& plan = f.m->h.plan;
    Lies on = chest;
    for (int k = 0; k < joints_; ++k) {
        const V3 anchor = on.at(plan.anchor_parent(chain[k]));
        on.q = on.q * joint_rotation(a[k], plan.seg[chain[k]].j.twist);
        on.x = anchor - rotate(on.q, plan.anchor_child(chain[k]));
        seg[k] = on;
    }
    sword.q = on.q * f.in_hand;
    sword.x = on.at(f.fist) - rotate(sword.q, f.held);
}

// The bell, or the rings and the shell, round the hand: of its bars alone another's blade would come between them, and so into the
// hand. (A ball does for it, in the sword's frame.)
Capsule shell_of(const SwordDef& d, Sword s) {
    const V3 at = s == Sword::Epee ? V3{0, -0.044, 0} : s == Sword::Sabre ? V3{0, -0.038, -0.028} : V3{0, -0.006, -0.008};
    return {at - d.com, at - d.com, s == Sword::Epee ? 0.058 : 0.044};
}

// What each joint does to the sword.
void learns(Fighter& f, const Lies& chest) {
    constexpr double e = 1e-4;
    for (int k = 0; k < numbers; ++k) {
        V3 a[joints_] = {f.a[0], f.a[1], f.a[2], f.a[3]};
        V3& v = a[k / 3];
        (k % 3 == 0 ? v.x : k % 3 == 1 ? v.y : v.z) += e;
        Lies seg[joints_], sword;
        stands(f, a, chest, seg, sword);
        f.by[k] = (sword.x - f.lies.x) / e;
        f.about[k] = qlog(sword.q * conj(f.lies.q)) / e;
        for (int i = 0; i < 2; ++i) {
            f.arm_by[i][k] = (seg[i].x - f.seg[i].x) / e;
            f.arm_about[i][k] = qlog(seg[i].q * conj(f.seg[i].q)) / e;
        }
    }
    f.known = true;
}

double reach(const Capsule& c, const Q& q, double t, const V3& n) { return c.r + absd(dot(rotate(q, c.wide), n)) * lerp(c.half_a, c.half_b, t); }

struct Meets { double gap = 9; V3 n, at; };      // n: from the one toward the other.

// How far two pieces are apart, as they lie now; less than nothing if they are in each other, and also if the one has come through
// the other since the last look.
Meets between(const Capsule& c, const Lies& p, const Lies& p_lay, const Capsule& d, const Lies& q, const Lies& q_lay) {
    const V3 a0 = p.at(c.a), a1 = p.at(c.b), b0 = q.at(d.a), b1 = q.at(d.b);
    double s, t;
    nearest(a0, a1, b0, b1, s, t);
    const V3 pa = vlerp(a0, a1, s), pb = vlerp(b0, b1, t), off = pb - pa;
    double l = len(off);
    // (Far off, it does not matter.)
    const double broad = c.r + max2(c.half_a, c.half_b) + d.r + max2(d.half_a, d.half_b);
    if (l > broad + 2.2 * step_most) return {l - broad, l > 0 ? off / l : up, pa};
    V3 n = l > 1e-9 ? off / l : V3{};
    const V3 a0_ = p_lay.at(c.a), a1_ = p_lay.at(c.b), b0_ = q_lay.at(d.a), b1_ = q_lay.at(d.b);
    double s_, t_;
    nearest(a0_, a1_, b0_, b1_, s_, t_);
    const V3 was = vlerp(b0_, b1_, t_) - vlerp(a0_, a1_, s_);
    const double l_ = len(was);
    if (l <= 1e-9) n = l_ > 1e-9 ? was / l_ : up;
    else if (l_ > 1e-9) {
        // Through: they were on the other side of each other, and in between they cut each other.
        const double v1 = dot(cross(a1 - a0, b1 - b0), b0 - a0), v0 = dot(cross(a1_ - a0_, b1_ - b0_), b0_ - a0_);
        if (v0 * v1 < 0) {
            const double u = v0 / (v0 - v1);
            const V3 x0 = vlerp(a0_, a0, u), x1 = vlerp(a1_, a1, u), y0 = vlerp(b0_, b0, u), y1 = vlerp(b1_, b1, u);
            double su, tu;
            nearest(x0, x1, y0, y1, su, tu);
            if (len(vlerp(y0, y1, tu) - vlerp(x0, x1, su)) < 0.004 && dot(n, was) < 0) { n = -n; l = -l; }
        }
    }
    return {l - reach(c, p.q, s, n) - reach(d, q.q, t, n), n, (pa + pb) * 0.5};
}

// (However hard it is pushed, an arm is not flung round. Where it can give no more the other has to, or the blades would be through each other.)
void bears(Fighter& f) {
    if (f.bears > 0) for (int k = 0; k < joints_; ++k) f.a[k] = f.goes_on[k] + clamp_len(f.a[k] - f.goes_on[k], f.bears);
}

// What is pushed aside is not the joints alone but the blade with them, and its far end is the slowest to move: of all the ways an arm
// can give it takes the one that does not whip the point round. (As if the point weighed that much against the joints.)
constexpr double point_weighs = 0.5;
void eases(const Fighter& f, const double (&J)[numbers], double (&by)[numbers]) {
    for (int k = 0; k < numbers; ++k) by[k] = J[k] * yields[k / 3];
    if (f.bears <= 0) return;
    const SwordDef& d = sword_def(f.m->sword);
    const V3 r = rotate(f.lies.q, V3{0, d.blade, d.curve} - d.com);
    V3 T[numbers], sum{};
    double A[3][4] = {{1 / point_weighs, 0, 0, 0}, {0, 1 / point_weighs, 0, 0}, {0, 0, 1 / point_weighs, 0}};
    for (int k = 0; k < numbers; ++k) {
        T[k] = f.by[k] + cross(f.about[k], r);
        const double t[3] = {T[k].x, T[k].y, T[k].z}, y = yields[k / 3];
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) A[i][j] += t[i] * t[j] * y;
        sum += T[k] * by[k];
    }
    A[0][3] = sum.x; A[1][3] = sum.y; A[2][3] = sum.z;
    for (int i = 0; i < 3; ++i)
        for (int j = i + 1; j < 3; ++j) { const double m = A[j][i] / A[i][i]; for (int k = i; k < 4; ++k) A[j][k] -= m * A[i][k]; }
    double u[3];
    for (int i = 2; i >= 0; --i) { u[i] = A[i][3]; for (int j = i + 1; j < 3; ++j) u[i] -= A[i][j] * u[j]; u[i] /= A[i][i]; }
    for (int k = 0; k < numbers; ++k) by[k] -= dot(T[k], V3{u[0], u[1], u[2]}) * yields[k / 3];
}

// An arm gives so much.
void gives(Fighter& f, const double (&J)[numbers], double much, double most = 0.12) {
    double by[numbers];
    eases(f, J, by);
    for (int k = 0; k < joints_; ++k) {
        const auto& j = f.m->h.plan.seg[chain[k]].j;
        V3& a = f.a[k];
        const V3& w = f.wants[k];
        a += clamp_len(V3{by[k * 3], by[k * 3 + 1], by[k * 3 + 2]} * (much * f.firm), most);
        a = {clamp(a.x, min2(j.lo.x, w.x), max2(j.hi.x, w.x)), clamp(a.y, min2(j.lo.y, w.y), max2(j.hi.y, w.y)), clamp(a.z, min2(j.lo.z, w.z), max2(j.hi.z, w.z))};
    }
    bears(f);
    f.pushed = true;
}
double weighs(const Fighter& f, const double (&J)[numbers]) {
    double w = 0, by[numbers];
    eases(f, J, by);
    for (int k = 0; k < numbers; ++k) w += J[k] * by[k] * f.firm;
    return w;
}

// Two swords that press on each other: who strikes, or answers, sweeps the other's along; who has been thrown back, or stands there
// with his sword out, hardly holds against it.
double gives_way(const Combatant& m) {
    switch (m.doing) {
        case Doing::Striking: case Doing::Lunging: return m.spent ? 1.5 : 0.22;
        case Doing::Raising: case Doing::Raised: return m.answering ? 0.35 : 0.8;
        case Doing::Parrying: return 0.5;
        case Doing::Beaten: case Doing::Hurt: return 3.0;
        case Doing::Recovering: return 1.5;
        default: return 1.0;
    }
}
// A thrust goes straight. What the arm does is drawn from a few places, and between them, and with the body that carries it, the
// point would weave about; so here, where it is known how his body goes, the joints are set that it does not: on its way out the point
// goes to the place it is meant for and nowhere else, and in the other man the whole blade keeps to the line on which it went in.
bool keeps_line(Fighter& F, const ArmPose& was, const Lies& chest, double dt, bool mover) {
    Combatant& M = *F.m;
    const bool in = M.caught.on && M.caught.point, goes = !in && M.act != Act::Cut && M.through() >= 0 && !M.spent;
    if (!in && !goes) return false;
    const SwordDef& d = sword_def(M.sword);
    const V3 point = V3{0, d.blade, d.curve} - d.com, hand = V3{0, d.lead, 0} - d.com;
    const V3 from = F.sword->point(point);
    // (What speed across it he had, or was given, dies away.)
    const V3 went = M.tip_goes;
    V3 line = M.caught.line;
    double keeps = 1;
    if (goes) {
        const V3 to = M.mark - from;
        // (Once it is nearly there it goes on as it goes.)
        if (!M.led) M.thrusts_along = whole(normalize(to));
        else if (len(to) > 0.25 && dot(to, M.thrusts_along) > 0.1) M.thrusts_along = whole(normalize(M.thrusts_along + (normalize(to) - M.thrusts_along) * min2(1, 30 * dt)));
        // (Not if something has held it off so far that the blade is not pointed there: first the arm brings it round.)
        keeps = smoothstep((dot(rotate(F.sword->q, axis_y), M.thrusts_along) - 0.62) / 0.25);
        if (keeps <= 0) return false;
        line = M.thrusts_along;
    }
    const V3 a = normalize(cross(line, absd(line.y) < 0.9 ? axis_y : V3{1, 0, 0})), b = cross(line, a);
    // (Was he held off from where he set out, he comes to the stroke by and by.)
    // (With the new movement that is the mover's: what he is off the stroke is in what it has of him, and dies away there.)
    for (int k = 0; k < joints_ && !mover; ++k) {
        V3 &at = M.off_line[k], &v = M.off_goes[k];
        if (!M.led) { at = was.a[k] - F.wants[k]; v = M.held_off ? M.held_v[k] : V3{}; }
        constexpr double quick = 38;
        v = whole(v - (at * (quick * quick) + v * (2 * quick)) * dt);
        at = whole(at + v * dt);
        F.wants[k] += at;
    }
    Fighter G = F;
    for (int k = 0; k < joints_; ++k) G.a[k] = F.wants[k];
    G.firm = 1;
    const int rows = in ? 4 : 2;
    const double draws = in && M.caught.back ? smoothstep((M.caught.t - M.caught.turned_at) / 0.08) : 0;
    // (Always as many times: to stop when it is near enough would be a matter of the last digit, and the same duel from the other end
    // of the court another.)
    // (A joint that is at its end gives no more, and the others have to do it: else the blade would swing off its line there.)
    double eases[numbers];
    for (int k = 0; k < numbers; ++k) eases[k] = yields[k / 3];
    for (int again = 0; again < 7; ++again) {
        stands(G, G.a, chest, G.seg, G.lies);
        double e[4] = {}, J[4][numbers], A[4][5], u[4];
        // (Drawn out it turns in the wound, as the arm has it: there it stays on the line, and the hand may leave it.)
        const V3 at = in ? vlerp(hand, V3{0, d.lead + clamp(dot(M.caught.hole - G.lies.at(hand), rotate(G.lies.q, axis_y)), 0.1, d.blade - d.lead), 0} - d.com, draws) : point;
        const V3 off = (in ? vlerp(M.caught.x, M.caught.hole, draws) : from + (went - line * dot(went, line)) * 0.78) - G.lies.at(at);
        e[0] = dot(off, a);
        e[1] = dot(off, b);
        // (A turn of the blade counts as what it does half way along it.)
        const V3 turn = in ? cross(rotate(G.lies.q, axis_y), rotate(M.caught.q, axis_y)) * 0.5 : V3{};
        e[2] = dot(turn, a);
        e[3] = dot(turn, b);
        learns(G, chest);
        for (int k = 0; k < numbers; ++k) {
            const V3 x = G.by[k] + cross(G.about[k], G.lies.at(at) - G.lies.x), t = G.about[k] * 0.5;
            J[0][k] = dot(x, a); J[1][k] = dot(x, b); J[2][k] = dot(t, a); J[3][k] = dot(t, b);
        }
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < rows; ++j) { A[i][j] = i != j ? 0 : i < 2 ? 0.0015 : 0.0015 + 0.10 * draws; for (int k = 0; k < numbers; ++k) A[i][j] += J[i][k] * J[j][k] * eases[k]; }
            A[i][rows] = e[i];
        }
        for (int i = 0; i < rows; ++i)
            for (int j = i + 1; j < rows; ++j) { const double m = A[j][i] / A[i][i]; for (int k = i; k <= rows; ++k) A[j][k] -= m * A[i][k]; }
        double by[numbers] = {};
        for (int i = rows - 1; i >= 0; --i) { u[i] = A[i][rows]; for (int j = i + 1; j < rows; ++j) u[i] -= A[i][j] * u[j]; u[i] /= A[i][i]; }
        for (int i = 0; i < rows; ++i) for (int k = 0; k < numbers; ++k) by[k] += J[i][k] * u[i];
        for (int k = 0; k < joints_; ++k) {
            const auto& j = M.h.plan.seg[chain[k]].j;
            const V3& w = F.wants[k];
            const V3 goes = G.a[k] + clamp_len(V3{by[k * 3] * eases[k * 3], by[k * 3 + 1] * eases[k * 3 + 1], by[k * 3 + 2] * eases[k * 3 + 2]}, 0.5);
            G.a[k] = {clamp(goes.x, min2(j.lo.x, w.x), max2(j.hi.x, w.x)), clamp(goes.y, min2(j.lo.y, w.y), max2(j.hi.y, w.y)), clamp(goes.z, min2(j.lo.z, w.z), max2(j.hi.z, w.z))};
            if (G.a[k].x != goes.x) eases[k * 3] = 0;
            if (G.a[k].y != goes.y) eases[k * 3 + 1] = 0;
            if (G.a[k].z != goes.z) eases[k * 3 + 2] = 0;
        }
    }
    // (But so far only: where it cannot be had, too close to him, say, the arm is not wrung for it.)
    for (int k = 0; k < joints_; ++k) F.wants[k] = whole(F.wants[k] + clamp_len(G.a[k] - F.wants[k], in ? 0.60 : 0.40) * keeps);
    return true;
}
}  // namespace

// Between what both mean to do and what comes of it. `was`: how each held his arm at the end of the last tick.
void Duel::solid(const ArmPose (&was)[2]) {
    const double dt = w.params.dt;
    // The new movement (mover.hpp). What each man does has only asked where his arm is to be; the mover says where it goes for that
    // with nothing in its way (Performer::free), here it is seen what is in its way, and the mover is told what came of it
    // (Performer::bends). So the mover alone knows how fast each joint goes, and what was kept of that here (held_v, the way back of an
    // arm that was held off, the spring onto a thrust's line) is not used.
    const bool mover = w.params.mover;
    V3 meant_[2][joints_];
    Fighter f[2];
    double fastest = 0;
    for (Combatant& M : man) {
        // A stroke has the right of way: from when it is let go (a thrust, from when it is drawn back) till the blade is out of him again, nothing of the other man is in its way.
        const bool strikes_now = M.armed() && !M.flesh.out && (M.caught.on || M.caught.eases > 0 || ((M.doing == Doing::Raising || M.doing == Doing::Raised) && M.with_point()) || (M.through() >= 0 && (!M.spent || M.in_him)));
        if (strikes_now) { M.in_him = true; M.in_him_for = 0; }
        else if (M.in_him) M.in_him_for += dt;
        if (!M.armed() || M.flesh.out || M.floored()) M.in_him = false;
        const V3 tip = w.bodies[M.weapon].point(V3{0, sword_def(M.sword).blade, sword_def(M.sword).curve} - sword_def(M.sword).com);
        M.tip_goes = len(tip - M.tip_was) < 0.15 ? whole(tip - M.tip_was) : V3{};
        M.tip_was = tip;
    }
    for (int i = 0; i < 2; ++i) {
        Combatant& M = man[i];
        // (Down on the floor he moves his sword as he can, and nothing here moves it; but it is steel, and the other's does not go through it.)
        if (M.armed() && !M.flesh.out) f[i].sword = &w.bodies[M.weapon];
        const bool upright = M.p.on && !M.floored() && !M.flesh.out;
        if (!M.armed() || !M.p.on || M.floored() || M.flesh.out || !M.p.carries_sword()) { M.lets_be(); if (mover) M.p.moves(w, M.h, M.weapon, M.sword, upright); continue; }
        const Body& T = M.h.b(Thorax);
        if (len(T.v) * dt > 0.25) { M.lets_be(); if (mover) M.p.moves(w, M.h, M.weapon, M.sword, upright); continue; }       // (Put somewhere else.)
        Fighter& F = f[i];
        F.m = &M;
        for (const auto& g : w.grips) if (g.weapon == M.weapon && g.hand == M.h.first_body + HandR) { F.fist = g.at_hand; F.held = g.nominal_at; }
        // (Warding he needs his sword out there: he holds nothing back, and only draws the point off the other's body, below.)
        const bool wards = M.wards_now();
        // (With the new movement: what is asked of him; that, with his sword held so much farther back if it is; and where his arm goes for it.)
        ArmPose asks = mover ? M.p.asked() : M.p.now();
        V3 meant[joints_];
        for (int k = 0; k < joints_; ++k) F.asks[k] = meant[k] = asks.a[k];
        if (mover) {
            F.in_hand = asks.in_hand(M.sword);
            F.firm = gives_way(M) / weight(M.sword);
            for (int k = 0; k < joints_; ++k) { F.a[k] = was[i].a[k]; F.wants[k] = asks.a[k]; }
        }
        if (mover && M.barred > 0.03 && !M.caught.on && M.through() < 0 && !wards) {
            // (Under the other's blade, say, and he would have it over his head: as below. But here it is asked of the mover as everything
            // is, from where the sword lies and no faster than he draws: so it gets under way as an arm does.)
            Fighter G = F;
            const Lies chest{T.x, T.q};
            stands(G, G.wants, chest, G.seg, G.lies);
            const V3 to = rotate(G.lies.q, axis_y);
            stands(G, G.a, chest, G.seg, G.lies);
            const V3 along = rotate(G.lies.q, axis_y);
            if (dot(to, along) < 0.8 && M.drawn_back < farthest - 1e-6) {
                F.pulls = true;
                learns(G, chest);
                double J[numbers];
                for (int k = 0; k < numbers; ++k) J[k] = -dot(G.by[k], along);
                for (int k = 0; k < joints_; ++k) G.wants[k] = G.a[k];
                gives(G, J, draws * dt / (weighs(G, J) + 1e-3), 0.5);
                for (int k = 0; k < joints_; ++k) meant[k] = whole(G.a[k]);
                M.p.from_here();
            }
        }
        if (mover && !F.pulls && M.drawn_back > 0 && !M.caught.on && (!wards || M.in_him)) {
            // (Where he would have it, but so much farther back.)
            Fighter G = F;
            for (int k = 0; k < joints_; ++k) G.a[k] = G.wants[k] = asks.a[k];
            const Lies chest = part(T, 1, dt);
            V3 from;
            for (int again = 0; again < 4; ++again) {
                stands(G, G.a, chest, G.seg, G.lies);
                if (again == 0) from = G.lies.x;
                const V3 along = rotate(G.lies.q, axis_y);
                const double still = M.drawn_back + dot(G.lies.x - from, along);
                // (To the last of it: with the new movement it does not end at a step.)
                if (still < (again ? 0.004 : 1e-6)) break;
                learns(G, chest);
                double J[numbers];
                for (int k = 0; k < numbers; ++k) J[k] = -dot(G.by[k], along);
                gives(G, J, min2(still, 0.12) / (weighs(G, J) + 1e-3), 0.5);
            }
            for (int k = 0; k < joints_; ++k) meant[k] = whole(G.a[k]);
        }
        ArmPose wants = asks;
        if (mover) {
            for (int k = 0; k < joints_; ++k) asks.a[k] = meant_[i][k] = meant[k];
            // (A stroke from when it is raised till it has met something: that is drawn, and how fast it goes is its own. A parry is a
            // place for the sword, found anew in every tick; it goes there as an arm does.)
            F.drawn = !F.pulls && M.drawn_back <= 0 && (M.doing == Doing::Raising || M.doing == Doing::Raised || (M.through() >= 0 && !M.spent));
            // (A parry has to be there in time. All else that is not drawn, a sword that comes back from a stroke, or is held,
            // or drawn out of a man, has no such hurry, and is the gentler for it.)
            wants = M.p.free(M.h, asks, M.sword, dt, F.drawn, wards ? 1 : 0.35);
        }
        F.in_hand = F.lies_in_hand = wants.in_hand(M.sword);
        F.lay_in_hand = was[i].in_hand(M.sword);
        F.firm = gives_way(M) / weight(M.sword);
        for (int k = 0; k < joints_; ++k) { F.a[k] = was[i].a[k]; F.wants[k] = wants.a[k]; F.before[k] = mover ? M.p.went(k) : M.flow_goes(k); }
        // (Under the other's blade, say, and he would have it over his head: along that line it would never come free.)
        if (!mover && M.barred > 0.03 && !F.leads && !M.caught.on && M.through() < 0 && !wards) {
            Fighter G = F;
            const Lies chest{T.x, T.q};
            stands(G, G.wants, chest, G.seg, G.lies);
            const V3 to = rotate(G.lies.q, axis_y);
            stands(G, G.a, chest, G.seg, G.lies);
            const V3 along = rotate(G.lies.q, axis_y);
            if (dot(to, along) < 0.8 && M.drawn_back < farthest - 1e-6) {
                // His sword lies elsewhere than where he would have it: it is this one that has to come back, along itself.
                F.pulls = true;
                learns(G, chest);
                double J[numbers];
                for (int k = 0; k < numbers; ++k) J[k] = -dot(G.by[k], along);
                for (int k = 0; k < joints_; ++k) G.wants[k] = G.a[k];
                gives(G, J, 0.10 / (weighs(G, J) + 1e-3), 0.5);
                for (int k = 0; k < joints_; ++k) F.wants[k] = G.a[k];
            }
        }
        if (!mover && !F.pulls && M.drawn_back > 0.002 && !M.caught.on && (!wards || M.in_him)) {
            // (Where he would have it, but so much farther back.)
            Fighter G = F;
            for (int k = 0; k < joints_; ++k) G.a[k] = wants.a[k];
            const Lies chest = part(T, 1, dt);
            V3 from;
            for (int again = 0; again < 4; ++again) {
                stands(G, G.a, chest, G.seg, G.lies);
                if (again == 0) from = G.lies.x;
                const V3 along = rotate(G.lies.q, axis_y);
                const double still = M.drawn_back + dot(G.lies.x - from, along);
                if (still < 0.004) break;
                learns(G, chest);
                double J[numbers];
                for (int k = 0; k < numbers; ++k) J[k] = -dot(G.by[k], along);
                gives(G, J, min2(still, 0.12) / (weighs(G, J) + 1e-3), 0.5);
            }
            for (int k = 0; k < joints_; ++k) F.wants[k] = G.a[k];
        }
        F.leads = keeps_line(F, was[i], part(T, 1, dt), dt, mover);
        if (!F.leads) M.thrusts_along = {};
        for (int k = 0; k < joints_; ++k) {
            // (With the new movement where he would have it is where he goes, if nothing is in the way: it is continuous already.)
            if (mover) F.goes[k] = F.wants[k] - was[i].a[k];
            // (Just off its line it goes on as it went: where he would have it now he is only about to say.)
            // (But not if it has been stopped: then it is stopped, all of it at once.)
            else if (M.led && !F.leads) F.goes[k] = M.doing == Doing::Beaten || M.doing == Doing::Hurt ? F.wants[k] - was[i].a[k] : M.held_v[k] * dt;
            else if (M.held_off && !F.leads) {
                // (What was in his way has held him off from what he is at: he comes back to it as an arm does, not at a jump; and if
                // what he is at moves, he moves with it.)
                V3 with = (F.asks[k] - M.asked[k]) / dt;
                if (!M.asks || len(with) > 30) with = {};
                const V3 off = F.wants[k] - was[i].a[k] - with * dt;
                V3 v = with + clamp_len(off * (wards ? 1 / dt : M.through() >= 0 ? strikes_on : M.doing == Doing::Raising ? raises : comes_back), min2(follows, dsqrt(1.1 * starts * len(off))));
                v = M.held_v[k] + clamp_len(v - M.held_v[k], starts * dt);
                F.goes[k] = v * dt;
            } else F.goes[k] = F.wants[k] - was[i].a[k];
        }
        // (From where it is: turned in the hand, too, it goes round and does not jump, or it would be through the other's blade unseen.)
        F.in_hand = F.lay_in_hand;
        stands(F, F.a, {T.x, T.q}, F.seg, F.lies);
        F.in_hand = F.lies_in_hand;
        F.lay = F.lies;
        for (int k = 0; k < joints_; ++k) F.seg_lay[k] = F.seg[k];
        // How far its two ends go in this tick.
        V3 then[joints_];
        for (int k = 0; k < joints_; ++k) then[k] = F.a[k] + F.goes[k];
        Lies seg[joints_], to;
        stands(F, then, part(T, 1, dt), seg, to);
        const SwordDef& d = sword_def(M.sword);
        // (Each joint is quick, and all four together would whip the point round.)
        if (!mover && M.held_off && M.through() < 0 && !F.leads && !M.led) {
            const V3 e = V3{0, d.blade, d.curve} - d.com;
            const double goes = len(to.at(e) - F.lies.at(e)) / dt, most = wards ? 30 : M.doing == Doing::Raising ? 24 : 16;      // m/s.
            if (goes > most) {
                for (int k = 0; k < joints_; ++k) { F.goes[k] = F.goes[k] * (most / goes); then[k] = F.a[k] + F.goes[k]; }
                stands(F, then, part(T, 1, dt), seg, to);
            }
        }
        // (Nor does all four together bring the point to speed, or stop it, harder than an arm does with a sword in it.)
        if (!mover && M.held_off && !F.leads && !M.led) {
            const V3 e = V3{0, d.blade, d.curve} - d.com;
            const V3 more = (to.at(e) - F.lies.at(e) - M.tip_goes) / dt;
            if (len(more) > heaves) {
                // (As much of it as he can; but the sword turns in his hand too, and if it is that, as much as makes the least of it.)
                V3 on[joints_];
                for (int k = 0; k < joints_; ++k) { on[k] = M.held_v[k] * dt; then[k] = F.a[k] + on[k]; }
                stands(F, then, part(T, 1, dt), seg, to);
                const V3 less = (to.at(e) - F.lies.at(e) - M.tip_goes) / dt, by = more - less;
                const double a = max2(len2(by), 1e-9), b = dot(less, by), c = len2(less) - sqr(heaves), in = b * b - a * c;
                const double much = clamp(in > 0 ? (dsqrt(in) - b) / a : -b / a, 0, 1);
                for (int k = 0; k < joints_; ++k) { F.goes[k] = on[k] + (F.goes[k] - on[k]) * much; then[k] = F.a[k] + F.goes[k]; }
                stands(F, then, part(T, 1, dt), seg, to);
            }
        }
        for (const V3& e : {V3{0, d.blade, d.curve} - d.com, V3{0, -d.grip_len, 0} - d.com}) fastest = max2(fastest, len(to.at(e) - F.lies.at(e)));
    }
    if (!f[0].m && !f[1].m) return;
    const int looks = static_cast<int>(clamp(fastest / step_most + 1, 1, looks_most));
    const double out = eases_out * dt / looks;
    // (When it is over nobody leaves his sword lying on the other.)
    const double off_him = fights() ? skin : 0.05;
    for (int look = 1; look <= looks; ++look) {
        const double u = static_cast<double>(look) / looks, u_ = static_cast<double>(look - 1) / looks;
        Lies chest[2];
        for (int i = 0; i < 2; ++i) {
            Fighter& F = f[i];
            if (!F.m && F.sword) { F.lay = part(*F.sword, u_, dt); F.lies = part(*F.sword, u, dt); }
            if (!F.m) continue;
            F.lay = F.lies;
            for (int k = 0; k < joints_; ++k) { F.seg_lay[k] = F.seg[k]; F.a[k] += F.goes[k] * (1.0 / looks); }
            chest[i] = part(F.m->h.b(Thorax), u, dt);
            F.bears = (F.m->led && !F.leads ? 3 : 1) * most_change * dt;
            for (int k = 0; k < joints_; ++k) F.goes_on[k] = was[i].a[k] + (F.m->held_off && !mover ? F.m->held_v[k] : F.before[k]) * (u * dt);
            F.in_hand = look == looks ? F.lies_in_hand : qslerp(F.lay_in_hand, F.lies_in_hand, u);
            if (F.pushed) bears(F);
            stands(F, F.a, chest[i], F.seg, F.lies);
            F.known = false;
            // (His point is on the other man's body, and he needs it elsewhere, at once: he draws it off him.)
            if (F.m->leans > 0 && F.m->wards_now()) {
                learns(F, chest[i]);
                const V3 along = rotate(F.lies.q, axis_y);
                double J[numbers];
                for (int k = 0; k < numbers; ++k) J[k] = -dot(F.by[k], along);
                gives(F, J, draws_off * smoothstep(F.m->leans / 0.02) * dt / looks / (weighs(F, J) + 1e-3));
                stands(F, F.a, chest[i], F.seg, F.lies);
                F.known = false;
            }
        }
        // What of both bodies is near enough to a blade to be looked at.
        struct Near { int seg; bool own; Lies now, lay; };
        std::vector<Near> near[2];
        for (int i = 0; i < 2; ++i) {
            Fighter& F = f[i];
            if (!F.m) continue;
            const SwordDef& d = sword_def(F.m->sword);
            const V3 mid = F.lies.at(V3{0, 0.5 * d.blade, 0} - d.com);
            const double half = 0.5 * d.blade + 0.05;
            auto look_at = [&](const Combatant& B, bool own) {
                const bool goes_in = !own && F.m->in_him;
                for (int s = 0; s < seg_count; ++s) {
                    if ((s >= FingersR && s <= ThumbtipR) || (s >= FingersL && s <= ThumbtipL)) continue;       // (Too slight to stop anything.)
                    if (own && (s == ForearmR || s == HandR || s == ClavR)) continue;
                    if (goes_in) continue;
                    const Body& b = B.h.b(s);
                    Near q{s, own, part(b, u, dt), part(b, u_, dt)};
                    // (Of an arm that is looked at here too, as it is now.)
                    const Fighter& O = own ? F : f[1 - i];
                    if (O.m)
                        for (int k = 0; k < joints_; ++k)
                            if (chain[k] == s) { q.now = O.seg[k]; q.lay = O.seg_lay[k]; }
                    if (len2(q.now.x - mid) > sqr(half + 0.45)) continue;
                    near[i].push_back(q);
                }
            };
            look_at(*F.m, true);
            look_at(man[1 - i], false);
        }
        for (int pass = 0; pass < passes; ++pass) {
            bool any = false;
            // Blade and blade, or whatever else of the two swords.
            if (f[0].sword && f[1].sword) {
                Meets worst;
                for (const auto& c : f[0].sword->shapes)
                    for (const auto& d : f[1].sword->shapes) {
                        Meets q = between(c, f[0].lies, f[0].lay, d, f[1].lies, f[1].lay);
                        if (q.gap < worst.gap) worst = q;
                    }
                // (Not while one of them wards: then it is the blade that has to find the blade.)
                for (int i = 0; i < (man[0].wards_now() || man[1].wards_now() ? 0 : 2); ++i) {
                    const Capsule shell = shell_of(sword_def(man[1 - i].sword), man[1 - i].sword);
                    for (const auto& c : f[i].sword->shapes) {
                        if (c.half_a <= 0) continue;
                        Meets q = i ? between(shell, f[0].lies, f[0].lay, c, f[1].lies, f[1].lay) : between(c, f[0].lies, f[0].lay, shell, f[1].lies, f[1].lay);
                        if (q.gap < worst.gap) worst = q;
                    }
                }
                if (worst.gap < skin) {
                    double J[2][numbers], all = 1e-6;
                    for (int i = 0; i < 2; ++i) {
                        if (!f[i].m) continue;
                        if (!f[i].known) learns(f[i], chest[i]);
                        const double way = i ? 1 : -1;
                        for (int k = 0; k < numbers; ++k) J[i][k] = way * dot(f[i].by[k] + cross(f[i].about[k], worst.at - f[i].lies.x), worst.n);
                        all += weighs(f[i], J[i]);
                    }
                    const double much = min2(skin - worst.gap + 2e-4, 0.03) / all;
                    for (int i = 0; i < 2; ++i) if (f[i].m) { gives(f[i], J[i], much); stands(f[i], f[i].a, chest[i], f[i].seg, f[i].lies); }
                    any = true;
                }
            }
            // And each with what is flesh, and the floor.
            for (int i = 0; i < 2; ++i) {
                Fighter& F = f[i];
                if (!F.m) continue;
                for (const auto& q : near[i]) {
                    const Combatant& B = q.own ? *F.m : man[1 - i];
                    Lies now = q.now;
                    const int of_arm = q.own && q.seg == UpperArmR ? 1 : -1;
                    if (of_arm >= 0) now = F.seg[of_arm];
                    for (const auto& c : F.sword->shapes) {
                        if (q.own && c.half_a <= 0) continue;       // (The hilt is where his hand is.)
                        for (Capsule d : B.h.b(q.seg).shapes) {
                            // (Warding he is as quick as his sword has to be: his own sleeves hardly stop him, and the other's give a little.)
                            d.r += dressed(q.seg) * (F.m->wards_now() ? q.own ? 0.3 : 0.5 : 1);
                            const Meets g = between(c, F.lies, F.lay, d, now, q.lay);
                            if (g.gap >= (q.own ? skin : off_him)) continue;
                            // (In it already, it comes out by and by.)
                            const Meets before = between(c, F.lay, F.lay, d, q.lay, q.lay);
                            const double to = min2(q.own ? skin : off_him, before.gap + out * max2(1, -before.gap * 30));
                            if (g.gap >= to - 1e-5) continue;
                            if (!F.known) learns(F, chest[i]);
                            double J[numbers];
                            for (int k = 0; k < numbers; ++k) {
                                V3 goes = F.by[k] + cross(F.about[k], g.at - F.lies.x);
                                if (of_arm >= 0) goes -= F.arm_by[of_arm][k] + cross(F.arm_about[of_arm][k], g.at - F.seg[of_arm].x);
                                J[k] = -dot(goes, g.n);
                            }
                            if (!q.own) F.on_him = true;
                            gives(F, J, min2(to - g.gap + 1e-4, 0.03) / (weighs(F, J) + 1e-6));
                            stands(F, F.a, chest[i], F.seg, F.lies);
                            if (of_arm >= 0) now = F.seg[of_arm];
                            any = true;
                        }
                    }
                }
                const SwordDef& d = sword_def(F.m->sword);
                for (const V3& e : {V3{0, d.blade, d.curve} - d.com, V3{0, -d.grip_len, 0} - d.com}) {
                    const V3 at = F.lies.at(e);
                    const double to = min2(0.008, F.lay.at(e).y + out);
                    if (at.y >= to - 1e-5) continue;
                    if (!F.known) learns(F, chest[i]);
                    double J[numbers];
                    for (int k = 0; k < numbers; ++k) J[k] = (F.by[k] + cross(F.about[k], at - F.lies.x)).y;
                    gives(F, J, min2(to - at.y, 0.03) / (weighs(F, J) + 1e-6));
                    stands(F, F.a, chest[i], F.seg, F.lies);
                    any = true;
                }
            }
            if (!any) break;
        }
    }
    for (int i = 0; i < 2; ++i) {
        Fighter& F = f[i];
        if (!F.m) continue;
        Combatant& M = *F.m;
        if (M.in_him && M.in_him_for > 0) {
            // The stroke is over. Is it out of him, he is solid again; else he draws it out, along itself.
            const Combatant& B = man[1 - i];
            const Lies chest = part(M.h.b(Thorax), 1, dt);
            stands(F, F.a, chest, F.seg, F.lies);
            double gap = 9;
            for (int s = 0; s < seg_count; ++s) {
                if ((s >= FingersR && s <= ThumbtipR) || (s >= FingersL && s <= ThumbtipL)) continue;
                const Lies at = part(B.h.b(s), 1, dt);
                if (len2(at.x - F.lies.x) > sqr(2)) continue;
                for (const auto& c : F.sword->shapes)
                    for (Capsule e : B.h.b(s).shapes) { e.r += dressed(s); gap = min2(gap, between(c, F.lies, F.lies, e, at, at).gap); }
            }
            if (gap > skin || M.in_him_for > most_drawn) M.in_him = false;
        }
        const bool draws_out = M.in_him && M.in_him_for > 0.03;
        M.leans = F.on_him ? min2(M.leans + dt, 0.04) : max2(0, M.leans - 2 * dt);
        if (mover) {
            // What came of it, which the mover is told. Where nothing was in its way that is where it was going, to the last bit.
            ArmPose r = M.p.now();
            const bool touched = F.pushed || F.leads;
            V3 v[joints_];
            double fast = most_turn, more = (M.led && !F.leads ? 3 : 1) * most_change;
            const double lets = more;
            for (int k = 0; k < joints_; ++k) { v[k] = (F.a[k] - was[i].a[k]) / dt; fast = max2(fast, len(v[k])); }
            for (int k = 0; k < joints_; ++k) { v[k] = v[k] * (most_turn / fast) - F.before[k]; more = max2(more, len(v[k])); }
            double off = 0;
            for (int k = 0; k < joints_; ++k) {
                // (However hard it is pushed, an arm is not flung round: as below.)
                r.a[k] = touched ? whole(was[i].a[k] + (F.before[k] + v[k] * (lets / more)) * dt) : F.wants[k];
                off = max2(off, M.barred > 0.03 ? len(r.a[k] - F.asks[k]) : min2(len(r.a[k] - meant_[i][k]), len(r.a[k] - F.asks[k])));
            }
            M.barred = F.leads || off <= 0.20 ? 0 : F.pushed ? min2(M.barred + dt, 0.06) : F.pulls ? M.barred - dt : 0;
            M.drawn_back = clamp(M.drawn_back + (draws_out ? draws : M.wards_now() ? -draws : M.barred > 0.03 ? draws : -lets_out) * dt, 0, farthest);
            M.p.bends(w, M.h, M.weapon, r, M.sword);
            // (Held off: something was in his way, and he is not yet back at what he is at. What the mover still has of a leap in what
            // he was asked is not that.)
            M.held_off = F.pushed || F.pulls || F.leads || M.drawn_back > 0 || (M.held_off && M.p.astray() > 0.002);
            for (int k = 0; k < joints_; ++k) { M.held_v[k] = M.held_off ? (r.a[k] - was[i].a[k]) / dt : V3{}; M.asked[k] = F.asks[k]; }
            if (!M.held_off) M.barred = M.leans = 0;
            M.asks = true;
            M.led = F.leads;
            continue;
        }
        if (!M.held_off && !F.pushed && !draws_out && !F.leads) { M.lets_be(); continue; }
        ArmPose r = M.p.now();
        double off = 0;
        // (However hard it is pushed, an arm is not flung round. What is too much is taken from all its joints alike: from one alone, the
        // point would go elsewhere.)
        V3 v[joints_], from[joints_];
        double fast = most_turn, more = (M.led && !F.leads ? 3 : 1) * most_change;
        for (int k = 0; k < joints_; ++k) { v[k] = (F.a[k] - was[i].a[k]) / dt; from[k] = M.held_off ? M.held_v[k] : F.before[k]; fast = max2(fast, len(v[k])); }
        const double lets = more;
        for (int k = 0; k < joints_; ++k) { v[k] = v[k] * (most_turn / fast) - from[k]; more = max2(more, len(v[k])); }
        for (int k = 0; k < joints_; ++k) {
            r.a[k] = whole(was[i].a[k] + (from[k] + v[k] * (lets / more)) * dt);
            off = max2(off, M.barred > 0.03 ? len(r.a[k] - F.asks[k]) : min2(len(r.a[k] - F.wants[k]), len(r.a[k] - F.asks[k])));
            M.held_v[k] = (r.a[k] - was[i].a[k]) / dt;
        }
        // (Out of what barred it he draws it back a moment more, and then goes round: not as far as his arm will go.)
        M.barred = F.leads || off <= 0.20 ? 0 : F.pushed ? min2(M.barred + dt, 0.06) : F.pulls ? M.barred - dt : 0;
        M.drawn_back = clamp(M.drawn_back + (draws_out ? draws : M.wards_now() ? -draws : M.barred > 0.03 ? draws : -lets_out) * dt, 0, farthest);
        M.held_off = F.pushed || F.leads || off > 0.002 || M.drawn_back > 0;
        M.p.bends(w, M.h, M.weapon, r, M.sword);
        M.asks = true;
        M.led = F.leads;
        for (int k = 0; k < joints_; ++k) M.asked[k] = F.asks[k];
    }
}

// The same arm, and no more of the world than it: for a pose that is only thought of.
static Fighter thinks(const Combatant& m, const ArmPose& a) {
    Fighter f;
    f.m = const_cast<Combatant*>(&m);
    f.fist = {-0.030, -0.028, 0};
    const SwordDef& d = sword_def(m.sword);
    f.held = V3{0, d.lead, 0} - d.com;
    f.in_hand = a.in_hand(m.sword);
    for (int k = 0; k < joints_; ++k) f.a[k] = f.wants[k] = a.a[k];
    return f;
}

double Combatant::reaches_into(const ArmPose& a, const Combatant& him) const {
    Fighter f = thinks(*this, a);
    const Body& T = h.b(Thorax);
    if (len2(flat(him.h.b(Thorax).x - T.x)) > sqr(2.3)) return 0;
    stands(f, f.a, {T.x, T.q}, f.seg, f.lies);
    const SwordDef& d = sword_def(sword);
    const V3 from = f.lies.at(V3{} - d.com), point = f.lies.at(V3{0, d.blade, d.curve} - d.com);
    // How far its point would be past his front; and it counts the more, the nearer to him it would pass.
    const V3 to = normalize(flat(him.h.b(Thorax).x - T.x));
    const double past = dot(point - him.h.b(Thorax).x, to) + 0.24;
    if (past <= 0) return 0;
    double gap = 9;
    for (int s : {Pelvis, Abdomen, Thorax, Neck, Head, UpperArmR, UpperArmL, ThighR, ThighL}) {
        const Body& b = him.h.b(s);
        for (const auto& c : b.shapes) {
            double u, v;
            const V3 p = b.point(c.a), q = b.point(c.b);
            nearest(from, point, p, q, u, v);
            gap = min2(gap, len(vlerp(from, point, u) - vlerp(p, q, v)) - c.r);
        }
    }
    const double far = past * (1 - smoothstep((gap - 0.02) / 0.16));
    return static_cast<double>(static_cast<long long>(far * 1e6 + 0.5)) * 1e-6;
}

ArmPose Combatant::back_from(const ArmPose& a, double much) const {
    Fighter f = thinks(*this, a);
    const Lies chest{};      // (Wherever he stands.)
    stands(f, f.a, chest, f.seg, f.lies);
    const V3 from = f.lies.x, along = rotate(f.lies.q, axis_y);
    const Q lay = f.lies.q;
    f.firm = 1;
    for (int again = 0; again < 5; ++again) {
        // Its hilt so far back on the line, and the blade lying as it lay.
        const V3 off = from - along * much - f.lies.x, turn = qlog(lay * conj(f.lies.q)) * 0.25;
        if (len(off) < 0.003) break;
        learns(f, chest);
        double J[6][numbers], A[6][7], u[6];
        for (int k = 0; k < numbers; ++k) {
            const V3 x = f.by[k], w = f.about[k] * 0.25;
            J[0][k] = x.x; J[1][k] = x.y; J[2][k] = x.z; J[3][k] = w.x; J[4][k] = w.y; J[5][k] = w.z;
        }
        const double e[6] = {off.x, off.y, off.z, turn.x, turn.y, turn.z};
        for (int i = 0; i < 6; ++i) {
            for (int j = 0; j < 6; ++j) { A[i][j] = i == j ? 0.002 : 0; for (int k = 0; k < numbers; ++k) A[i][j] += J[i][k] * J[j][k]; }
            A[i][6] = e[i];
        }
        for (int i = 0; i < 6; ++i)
            for (int j = i + 1; j < 6; ++j) { const double m = A[j][i] / A[i][i]; for (int k = i; k < 7; ++k) A[j][k] -= m * A[i][k]; }
        for (int i = 5; i >= 0; --i) { u[i] = A[i][6]; for (int j = i + 1; j < 6; ++j) u[i] -= A[i][j] * u[j]; u[i] /= A[i][i]; }
        for (int k = 0; k < joints_; ++k) {
            const auto& j = h.plan.seg[chain[k]].j;
            V3 by{};
            for (int i = 0; i < 6; ++i) by += V3{J[i][k * 3], J[i][k * 3 + 1], J[i][k * 3 + 2]} * u[i];
            V3& x = f.a[k];
            const V3& w = a.a[k];
            x += clamp_len(by, 0.5);
            x = {clamp(x.x, min2(j.lo.x, w.x), max2(j.hi.x, w.x)), clamp(x.y, min2(j.lo.y, w.y), max2(j.hi.y, w.y)), clamp(x.z, min2(j.lo.z, w.z), max2(j.hi.z, w.z))};
        }
        stands(f, f.a, chest, f.seg, f.lies);
    }
    ArmPose r = a;
    for (int k = 0; k < joints_; ++k) r.a[k] = whole(f.a[k]);
    return r;
}

bool bars_arm(const World& w, const Combatant& his, const Combatant& other) {
    const Body& W = w.bodies[his.weapon];
    const Lies p{W.x, W.q};
    for (const auto& c : W.shapes) {
        if (c.half_a <= 0) continue;
        for (int s : {UpperArmR, ForearmR, HandR}) {
            const Body& b = other.h.b(s);
            const Lies q{b.x, b.q};
            for (Capsule d : b.shapes) {
                d.r += dressed(s);
                if (between(c, p, p, d, q, q).gap < 0.006) return true;
            }
        }
    }
    return false;
}

}  // namespace misura
