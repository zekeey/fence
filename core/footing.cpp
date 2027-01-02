// See footing.hpp.
#include "footing.hpp"

namespace misura {
namespace {
constexpr double g_ = 9.81;
double whole_(double x) { return static_cast<double>(static_cast<long long>(x * 1e7 + (x < 0 ? -0.5 : 0.5))) * 1e-7; }
V3 whole_(const V3& v) { return {whole_(v.x), whole_(v.y), whole_(v.z)}; }
// (How fast he goes is taken to the hundredth of a millimetre a second: what it adds up to stays, and the same duel from the other end is to be the same.)
double rough_(double x) { return static_cast<double>(static_cast<long long>(x * 1e5 + (x < 0 ? -0.5 : 0.5))) * 1e-5; }
V3 rough_(const V3& v) { return {rough_(v.x), rough_(v.y), rough_(v.z)}; }
}  // namespace

// ---- On his feet. ---------------------------------------------------------------------------------------------------
//
// His weight stands on them as a rod on its end: left alone it goes over, the quicker the farther it is. What he has against that is
// where his feet press on the floor, and that reaches as far as the leg on that side can take him. Sound legs have always enough of it.

void Footing::step(const V3& change, const V3& right, const bool (&air)[2], const Limbs& limbs, double dt) {
    constexpr double falls = 3.2;              // sqrt(g / how high his weight is), 1/s.
    constexpr double throws = 0.18;            // So much of how he starts, stops and turns about comes on his balance: for the rest he leans into it.
    const double sr = limbs.s[LegR], sl = limbs.s[LegL], hurt = 1 - min2(sr, sl);
    rests_ = max2(0, rests_ - dt);
    shows_ += clamp(min2(1, 2.5 * hurt) - shows_, -2 * dt, 2 * dt);
    if (air[0] && air[1]) { v_ -= flat(change) * throws; return; }      // (Off the floor nothing bears him, and he falls with all of himself.)
    const V3 ahead = e_ + v_ / falls;          // Where his weight is going.
    const double far = len(ahead), toward = far > 1e-9 ? dot(ahead, right) / far : 0;
    const double leg = air[0] ? sl : air[1] ? sr : sr * (0.5 + 0.5 * toward) + sl * (0.5 - 0.5 * toward);
    const double holds = whole * leg;
    V3 push = e_ - clamp_len(ahead * 1.9, holds);
    V3 a = push * (falls * falls) - e_ * 2.0;      // (And he bends at the hips to get back over them.)
    // All his weight on one that cannot take it: it gives a little, and he goes over to that side.
    if (air[0] != air[1]) a += right * ((air[0] ? -1 : 1) * 2.4 * max2(0, 1 - 1.25 * leg));
    v_ += a * dt - flat(change) * throws;
    e_ += v_ * dt;
    // Beyond what the legs hold he goes after his own weight, in short quick steps, and so gets under it again.
    const double beyond = max2(0, far - max2(holds, 0.045));
    staggers_ = far > 1e-9 ? ahead * (min2(1, 2.5 * hurt) * min2(1.3, 9 * beyond) / far) : V3{};
    staggers_ = rough_(staggers_);
    e_ -= staggers_ * (0.8 * dt);
    v_ -= staggers_ * (1.6 * dt);
    const double most = lerp(0.13, 0.45, min2(1, 2.5 * hurt)), now = len(e_ + v_ / falls);
    if (now > most) { e_ = e_ * (most / now); v_ = v_ * (most / now); }
    e_ = whole_(e_);
    v_ = whole_(v_);
    unsteady_ = hurt < 0.01 ? 0 : clamp((now - 0.035) / 0.17, 0, 1);
    if (now > lerp(0.20, 0.145, min2(1, 2 * hurt)) && hurt > 0.2 && rests_ <= 0) gives_ = true;
}

bool Footing::gives(double rests) {
    if (!gives_) return false;
    // His knee catches the fall. His weight is still where it was over his feet.
    v_ = staggers_ = {};
    unsteady_ = 0;
    gives_ = false;
    ++gave;
    rests_ = rests;
    return true;
}

// ---- On hands and knees. --------------------------------------------------------------------------------------------

double paces(const Limbs& l) {
    const double all = 0.20 * (l.s[ArmR] + l.s[ArmL]) + 0.30 * (l.s[LegR] + l.s[LegL]);
    return 0.5 * all + 0.5 * min2(min2(l.s[ArmR], l.s[ArmL]), min2(l.s[LegR], l.s[LegL]));
}
double wheels(const Limbs& l, double way) {
    // To his left his right hand pushes his shoulders round, and his left knee his hips the other way; the others pull.
    const double a = way > 0 ? l.s[ArmR] : l.s[ArmL], b = way > 0 ? l.s[ArmL] : l.s[ArmR], c = way > 0 ? l.s[LegL] : l.s[LegR], d = way > 0 ? l.s[LegR] : l.s[LegL];
    const double all = 0.38 * a + 0.18 * b + 0.26 * c + 0.18 * d;
    return 0.6 * sqr(all) + 0.4 * min2(min2(a, b), min2(c, d));
}

void Fours::begin(const V3 (&home)[limb_count], double yaw) {
    for (int i = 0; i < limb_count; ++i) { prop[i] = Prop{}; prop[i].at = prop[i].from = prop[i].to = flat(home[i]); prop[i].turned = prop[i].turned_from = prop[i].turned_to = yaw; }
    roll = pitch = drop = roll_v_ = pitch_v_ = drop_v_ = spin = 0;
    on = true;
}

void Fours::step(const V3 (&home)[limb_count], const V3& middle, double yaw, V3& vel, const V3& wants, double turn, const Limbs& limbs, double quick, double dt) {
    constexpr double mass = 75, across = 4.0, along = 9.0;      // kg; and how hard he is to tip over to the side, and head down, kg m^2.
    constexpr double firm = 18000, damps = 1000;                // A sound limb: N/m, N s/m.
    const V3 right = rotate(yaw_q(yaw), {1, 0, 0}), ahead = rotate(yaw_q(yaw), {0, 0, -1});
    auto bearing = [&](int i) { return i < 2 ? limbs.s[i] : 0.30 + 0.70 * limbs.s[i]; };      // (A knee is on the floor whatever the leg is worth.)

    // He goes, and turns, as fast as what is on the floor pushes him; and not away from hands that are still where they were.
    double behind = 0;
    bool weak = false;
    for (int i = 0; i < limb_count; ++i) {
        weak = weak || limbs.s[i] < 0.55;
        if (!prop[i].air && limbs.s[i] > 0.30) behind = max2(behind, len(prop[i].at - flat(home[i])));
    }
    const double free = 1 - smoothstep((behind - 0.12) / 0.12);
    vel += clamp_len(wants * (paces(limbs) * free) - vel, 9 * dt);
    const double way = turn < 0 ? -1 : 1, push = wheels(limbs, way);
    const double to = clamp(turn * 7, -quick, quick) * push * free;
    spin += clamp(to - spin, -16 * (0.25 + 0.75 * push) * dt, 16 * (0.25 + 0.75 * push) * dt);

    // His hands and knees: each is set down anew where its place will be, a hand and the knee across from it in one.
    const double goes = len(vel) + 0.45 * absd(spin), slack = goes > 0.05 ? 0.07 : 0.035;
    int next = -1;
    double most = slack;
    for (int i = 0; i < limb_count; ++i) {
        Prop& p = prop[i];
        const double s = limbs.s[i], left = max2(0, p.takes - p.t);
        auto will_be = [&](double in) { return flat(middle) + rotate(yaw_q(spin * in), flat(home[i]) - flat(middle)) + vel * in; };
        if (!p.air) {
            // (One that is of no use is not set down; it is drawn along.)
            if (s < 0.30) { p.at += clamp_len(flat(home[i]) - p.at, 2.0 * dt); p.turned = yaw; continue; }
            const int across_ = 3 - i;      // (The knee on the other side.)
            bool may = true;
            for (int k = 0; k < limb_count; ++k) if (k != i && prop[k].air && (k != across_ || weak)) may = false;
            const double off = len(p.at - flat(home[i])) * (i < 2 ? 1.1 : 1);
            if (may && off > most) { most = off; next = i; }
            continue;
        }
        p.t += dt;
        const V3 goal = will_be(left + 0.10 * min2(1, goes * 2));
        p.to += clamp_len(goal - p.to, 6 * min2(1, left / 0.05) * dt);
        p.turned_to += clamp(wrap_angle(yaw + spin * left - p.turned_to), -10 * dt, 10 * dt);
        const double u = smoothstep(p.t / p.takes);
        p.at = vlerp(p.from, p.to, u);
        p.at.y = 0.045 * dsin(pi * clamp(p.t / p.takes, 0, 1)) * (0.4 + 0.6 * s);
        p.turned = p.turned_from + wrap_angle(p.turned_to - p.turned_from) * u;
        if (p.t >= p.takes) { p.air = false; p.at.y = 0; }
    }
    if (next >= 0) {
        Prop& p = prop[next];
        p.air = true;
        p.t = 0;
        // (A hurt one is slow to be brought round.)
        p.takes = 0.13 / (0.35 + 0.65 * limbs.s[next]);
        p.from = p.at;
        p.to = flat(home[next]) + vel * p.takes;
        p.turned_from = p.turned;
        p.turned_to = yaw + spin * p.takes;
    }

    // And how he hangs on them. Two looks for each tick: it is stiff.
    const double steadies = 0.06 + 0.94 * sqr(paces(limbs));
    for (int half = 0; half < 2; ++half) {
        const double h = dt / 2;
        double lifts = 0, rights = 0, raises = 0;
        for (int i = 0; i < limb_count; ++i) {
            const V3 r = prop[i].at - flat(middle);
            const double x = dot(r, right), z = dot(r, ahead);
            const double down = drop + roll * x + pitch * z, down_v = drop_v_ + roll_v_ * x + pitch_v_ * z;
            const double s = prop[i].air || limbs.s[i] < 0.30 ? (i < 2 ? 0 : 0.15) : bearing(i);
            double n = s > 0 ? max2(0, firm * s * sqr(s) * down + damps * s * down_v) : 0;
            n = min2(n, 620 * s);
            // (His elbow is on the floor then, or his shoulder.)
            if (i < 2 && down > 0.15) n += max2(0, firm * (down - 0.15) + damps * down_v);
            bears[i] = n;
            lifts += n;
            rights += n * x;
            raises += n * z;
        }
        drop_v_ += (g_ - lifts / mass) * h;
        // (And he rights himself, as far as all four are good for it.)
        roll_v_ -= (rights + steadies * (700 * roll + 55 * roll_v_)) / across * h;
        pitch_v_ -= (raises + steadies * (700 * pitch + 80 * pitch_v_)) / along * h;
        drop = clamp(drop + drop_v_ * h, 0, 0.25);
        roll = clamp(roll + roll_v_ * h, -0.45, 0.45);
        pitch = clamp(pitch + pitch_v_ * h, -0.10, 0.40);
        if (pitch <= -0.10 && pitch_v_ < 0) pitch_v_ = 0;
        if (drop <= 0 && drop_v_ < 0) drop_v_ = 0;
    }
    roll = whole_(roll); pitch = whole_(pitch); drop = whole_(drop); spin = whole_(spin);
    for (Prop& p : prop) p.at = whole_(p.at);
}

}  // namespace misura
