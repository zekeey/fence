// A blade in a man. Till it meets him the sword goes as the stroke is drawn. From then on, for as long as it is in him, it is a
// body of its own between two things that pull at it: the arm that holds it, no stronger than an arm is, and the wound, that
// keeps it where it went in, lets it no deeper than it has cut, and grips it, bone more than flesh. He staggers, and it goes
// with him; it is pulled, and comes out when the pull is more than the grip. Nobody has to be told to draw it out: that is
// what an arm does. What it does to the sword the sword does to him.
#include "duel.hpp"

namespace misura {
namespace {
constexpr double arm_most = 300, arm_stiff = 1700, wrist_most = 20, wrist_stiff = 34;       // N, N/m; N m, N m/rad.
constexpr double heavy_ = 1.9, turns_ = 0.055;                                              // The sword and the hand on it: kg, kg m^2.
constexpr double wound_stiff = 16000, wound_turns = 60;
constexpr double follows_cut = 0.05, follows_point = 0.11;      // So long he still strikes on into him, s; then he draws it back,
constexpr double draws = 1.9;          // m/s, as far as his arm goes.
// A point goes in and comes out on one line, whatever he does on whom it is.
constexpr double goes_in = 0.070, goes_in_far = 0.035;     // So long it stands in him, s, and after a lunge so much longer;
constexpr double runs_on = 0.045;                           // (in which the stroke dies away, s;)
constexpr double drawn_out = 0.24;                          // then the arm takes it back to where it set out from, s,
constexpr double clears = 0.035;                            // till it is so far out of him, m.
constexpr double most_held = 0.50;     // By now he has it out, whatever held it.
double whole(double x) { return static_cast<double>(static_cast<long long>(x * 1e6 + (x < 0 ? -0.5 : 0.5))) * 1e-6; }
double capped(double x, double m) { return x > m ? m : x < -m ? -m : x; }
}  // namespace

void Combatant::catches(const World& w, const Combatant& him, int seg, const V3& at, const V3& in, double deep, bool bone, bool with_the_point) {
    const Body &W = w.bodies[weapon], &F = him.h.b(seg);
    const SwordDef& d = sword_def(sword);
    Caught& c = caught;
    c = Caught{};
    c.on = true;
    c.seg = seg;
    c.point = with_the_point;
    c.entry = unrotate(F.q, at - F.x);
    c.was = at;
    const V3 blade = rotate(W.q, axis_y);
    c.in = unrotate(F.q, with_the_point ? blade : normalize(in));
    c.deep = max2(deep, 0.008);
    // (What is in the way is broad or narrow: a skull holds a blade as a log holds an axe.)
    const bool hard = bone || seg == Head || (seg <= Thorax && seg >= Pelvis && deep > 0.035 && !with_the_point);
    c.wedged = seg == Head && !with_the_point;
    c.grip = with_the_point ? 50 + 420 * deep : 55 + 1100 * deep + (hard ? 190 : 0);
    c.x = W.point(V3{0, d.lead, 0} - d.com);
    c.q = W.q;
    c.v = W.velocity_at(c.x);
    c.w = W.w;
    // (Bone stops it dead, not by and by.)
    if (c.wedged && c.deep < 0.02) { c.v *= 0.10; c.w *= 0.10; }
    c.held = unrotate(F.q, c.x - F.x);
    c.lies = conj(F.q) * W.q;
    if (!with_the_point) return;
    c.lies = W.q;
    c.line = blade;
    c.from = c.x;
    c.across = clamp_len(c.v - blade * dot(c.v, blade), 9);
    c.turns = clamp_len(c.w, 20);
    c.on_u = progress;      // (Both may have struck at once, and he is hurt already.)
    c.rate = 1 / runs();
}

// The point in him. The sword has the right of way: it runs on along its own line, stands, and is drawn back along the same line, and
// he goes with it or slides off it. Only if the wound goes to the side does the blade turn after it a little.
ArmPose Combatant::runs_through(const World& w, const Combatant& him, const ArmPose& wants) {
    Caught& c = caught;
    const SwordDef& d = sword_def(sword);
    const Body& F = him.h.b(c.seg);
    const double dt = w.params.dt;
    c.t += dt;
    const double stands_for = goes_in + (act == Act::Lunge ? goes_in_far : 0);
    constexpr double dies = 0.018;
    const double left = dies * (1 - dexp(-c.t / dies));
    // (He goes back himself, and it with him.)
    const V3 entry = F.point(c.entry);
    V3 aside{};
    if (!him.floored() && !him.flesh.out) { const V3 v = entry - c.was; aside = clamp_len(v - c.line * dot(v, c.line), 0.14); }
    constexpr double k = 30;
    c.beside_v += ((aside - c.beside) * (k * k) - c.beside_v * (2 * k)) * dt;
    c.beside += c.beside_v * dt;
    c.beside = {whole(c.beside.x), whole(c.beside.y), whole(c.beside.z)};
    c.beside_v = {whole(c.beside_v.x), whole(c.beside_v.y), whole(c.beside_v.z)};
    c.x = c.from + c.across * left;
    c.q = qnormalize(from_to(c.line, normalize(c.line * 0.85 + c.beside)) * qexp(c.turns * left) * c.lies);
    c.hole = c.was + c.beside;
    const Body& W = w.bodies[weapon];
    c.depth = dot(W.point(V3{0, d.blade, 0} - d.com) - entry, c.line);
    c.pull = c.line * (c.back ? -45.0 : 110.0);
    // The arm goes on as it was drawn, and dies away; then back to where it set out from. (The line is seen to in solid.)
    ArmPose r = swing.at(min2(1, c.on_u + c.rate * runs_on * (1 - dexp(-c.t / runs_on))));
    if (c.t >= stands_for) {
        if (!c.back) {
            c.back = true;
            c.turned_at = c.t;
            c.out = r;
            if (doing == Doing::Striking || doing == Doing::Lunging)
                go(Doing::Recovering, (takes - t) + (doing == Doing::Lunging ? timing::recover_lunge * (running ? 1.6 : 1) : timing::recover) * pace());
        }
        r = mix(c.out, swing.ready(), smoothstep((c.t - stands_for) / drawn_out));
    }
    if (c.back && (c.depth < -clears || c.t > stands_for + drawn_out)) {
        // (From where the arm really is, and as it goes.)
        comes_out();
        if (flow_.on()) r = flow_.step(rest_, dt);
    }
    return r;
}

// Out of him: from there back on guard, and as fast as the arm goes already.
void Combatant::comes_out() {
    caught.on = false;
    caught.pull = {};
    if (flesh.out || !has_) return;
    flow_.goes_on(p.told(), max2(takes - t + 0.01, 0.18));      // (Not sooner than he is done with it.)
}

// One tick of it: where the arm now has to be. `wants`: where the stroke would have it.
ArmPose Combatant::drags(const World& w, const Combatant& him, const ArmPose& wants) {
    Caught& c = caught;
    if (c.point) return runs_through(w, him, wants);
    const SwordDef& d = sword_def(sword);
    const Body& F = him.h.b(c.seg);
    const double dt = w.params.dt, h_ = dt / 8;
    c.t += dt;
    c.pull = {};
    V3 hand;
    Q hold;
    p.holds(h, wants, sword, hand, hold);
    const V3 entry = F.point(c.entry), in = rotate(F.q, c.in), moves = (entry - c.was) / dt;     // (As he went in the last tick: what he is told for this one depends on who is asked first.)
    c.was = entry;
    const V3 stood = F.x + rotate(F.q, c.held);       // Where his hand was on him as it went in, as he is now.
    // First he strikes on; then his arm comes back, the way it went in.
    const double follows = c.point ? follows_point : c.wedged ? 0.16 : follows_cut;
    const double back = c.t < follows ? 0 : draws * (c.t - follows);
    const V3 to = stood + in * ((c.point ? c.deep + 0.01 : 0.05) * min2(1, c.t / (0.7 * follows))) - in * min2(back, c.point ? c.deep + 0.30 : 0.40) + clamp_len(hand - stood, 0.25) * (0.30 * smoothstep((c.t - follows) / 0.2));
    const Q as = qslerp(F.q * c.lies, hold, 0.25 * smoothstep((c.t - follows) / 0.25));
    // (Flesh lets go by and by, and bone: nobody stands there wrenching at it. In a man who falls it stays longer.)
    const double grip = c.grip * (him.flesh.out ? 1.3 * dexp(-c.t / 1.1) : dexp(-c.t / 0.45));
    for (int k = 0; k < 8; ++k) {
        const V3 blade = rotate(c.q, axis_y);
        V3 force = clamp_len((to - c.x) * arm_stiff - (c.v - moves * 0.5) * (2 * dsqrt(arm_stiff * heavy_) * 0.8), arm_most);
        V3 turn = clamp_len(qlog(as * conj(c.q)) * wrist_stiff - c.w * (2 * dsqrt(wrist_stiff * turns_) * 0.9), wrist_most);
        // The place on the blade that is at the wound.
        const double along = clamp(dot(entry - c.x, blade), 0.05, d.blade - d.lead);
        const V3 there = c.point ? c.x + blade * along : c.x + blade * along, off = there - entry;
        const V3 goes = c.v + cross(c.w, there - c.x) - moves;
        // (As much rubbing as the sword there, so light on its far end, can take within one step without trembling.)
        const double most_rubs = 0.45 / ((1 / heavy_ + len2(there - c.x) / turns_) * h_);
        const double depth = c.point ? dot(c.x + blade * (d.blade - d.lead) - entry, in) : dot(off, in);
        c.depth = depth;
        if (depth < -0.003 && c.t > (c.wedged ? 0.18 : 0.02)) { c.on = false; break; }
        V3 holds{};
        // Kept in the line of it: across the way in, and for an edge not along the blade, which may be drawn.
        V3 across = off - in * dot(off, in);
        V3 drift = goes - in * dot(goes, in);
        if (!c.point) { across -= blade * dot(across, blade); drift -= blade * (0.8 * dot(drift, blade)); }
        holds -= clamp_len(across * wound_stiff + drift * min2(190, most_rubs), 900);
        const double speed = dot(goes, in);
        // No deeper than it has gone; and on the way out, the grip.
        if (depth > c.deep) holds -= in * clamp((depth - c.deep) * wound_stiff + speed * min2(260, most_rubs), 0, 2600);
        else holds -= in * capped(speed * min2(1400, most_rubs), speed < 0 ? grip * clamp(depth / c.deep + 0.35, 0, 1) : 60);
        force += holds;
        turn += cross(there - c.x, holds);
        // And the blade lies as the wound lies.
        const V3 line = rotate(F.q * c.lies, axis_y);
        turn += clamp_len(qlog(from_to(blade, line)) * wound_turns * clamp(depth / 0.02, 0, 1), 14);
        c.pull -= holds * (1.0 / 8);
        c.v += force * (h_ / heavy_);
        c.w += turn * (h_ / turns_);
        c.v = clamp_len(c.v, 9);
        c.w = clamp_len(c.w, 24);
        c.x += c.v * h_;
        c.q = qnormalize(qexp(c.w * h_) * c.q);
    }
    if (c.t > (him.flesh.out ? 2.6 : most_held)) c.on = false;
    if (!c.on) {
        c.eases = 1;
        c.pull = {};
        // (Out of him again it goes on as it goes, and from there back to where he holds it.)
        if (doing == Doing::Recovering || doing == Doing::Guarding || doing == Doing::Hurt || doing == Doing::Beaten) {
            comes_out();
            if (flow_.on()) return flow_.step(rest_, dt);
        }
    }
    ArmPose r = p.reaches(h, wants, sword, c.x, c.q);
    // (An arm has weight: each joint comes up to speed and stops in its own time, but for the blow itself, which stops it short.)
    const ArmPose was = p.told();
    const bool first = c.t < 1.5 * dt;
    const double gives = c.t < 0.03 ? 4.0 : 1.2;
    for (int k = 0; k < 4; ++k) {
        if (first) c.joint[k] = clamp_len((wants.a[k] - was.a[k]) / dt, 16) * (c.wedged && c.deep < 0.02 ? 0.4 : 1);
        c.joint[k] += clamp_len((r.a[k] - was.a[k]) * (0.5 / dt) - c.joint[k], gives);
        // (Taken to the millionth: reaching for a place that moves makes more of a small error with every tick, till the same
        // duel, seen from the other end of the court, would be another.)
        r.a[k] = {whole(was.a[k].x + c.joint[k].x * dt), whole(was.a[k].y + c.joint[k].y * dt), whole(was.a[k].z + c.joint[k].z * dt)};
        c.joint[k] = (r.a[k] - was.a[k]) / dt;
    }
    return r;
}

// What it does to him: he is pulled and pushed where it is in him.
void Combatant::dragged(World& w, const Combatant& by) {
    const Caught& c = by.caught;
    if (!c.on) return;
    Body& F = h.b(c.seg);
    const double dt = w.params.dt;
    if (flesh.out) {
        const V3 r = F.point(c.entry) - F.x, j = clamp_len(c.pull, 420) * dt;
        F.v += j * F.inv_mass;
        F.w += F.inv_inertia_world(cross(r, j));
        return;
    }
    p.jolt(c.pull * (dt * 0.010));
    if (c.seg == Head || c.seg == Neck) p.snaps(cross(F.point(c.entry) - h.b(Neck).x, c.pull) * (dt * 1.6));
}

}  // namespace misura
