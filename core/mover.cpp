// The new movement: see mover.hpp.
#include "mover.hpp"

namespace misura {
namespace {
// What is asked may change its speed by so much from one tick to the next and be followed as it is, rad/s: an arm that sets out
// for a parry does 3.3, a chest 6.7 (crossed.cpp), and nearly all of every stroke is under 6. What is more than that no arm does: it
// is a leap, and of a leap so much is followed and the rest kept as what he is off it. (So what is only a little more than an arm
// does parts from what is asked only a little: there is no line on the one side of which all is followed and on the other nothing.)
// (Mover::leap, no_speed.)
// (So hard a joint brakes before its end, rad/s2: from 20 rad/s that is a seventh of a radian.)
constexpr double brakes = 1400;
// (Taken to the millionth, as everything is that one tick hands to the next: the same duel from the other end of the court is to be the same.)
double whole(double x, double unit) { return static_cast<double>(static_cast<long long>(x / unit + (x < 0 ? -0.5 : 0.5))) * unit; }
V3 whole(const V3& v, double unit = 1e-6) { return {whole(v.x, unit), whole(v.y, unit), whole(v.z, unit)}; }
}  // namespace

void Mover::begins(int i, const V3& at) {
    One& j = one_[i];
    j = One{};
    j.at = j.was = j.asked = whole(at);
    j.known = true;
}

void Mover::takes(int i, const V3& at, const V3& goes) {
    One& j = one_[i];
    j = One{};
    j.at = j.was = j.asked = whole(at);
    j.goes = j.went = j.asked_goes = whole(goes, 1e-4);
    j.known = true;
}

V3 Mover::more(int i, const V3& asked, double dt) const {
    const One& j = one_[i];
    return j.known ? (whole(asked) - j.asked) / dt - j.asked_goes : V3{};
}

V3 Mover::follows(int i, const V3& asked_, double dt, const V3* lo, const V3* hi, double part, double rate) {
    One& j = one_[i];
    const V3 asked = whole(asked_);
    if (!j.known) { begins(i, asked); return asked; }
    j.was = j.at;
    j.went = j.goes;
    // How fast what is asked goes, as far as an arm can be asked to: `asked_goes`. Where it leaps, that goes on nearly as it went,
    // and what is asked is by so much elsewhere than he is.
    const V3 now = (asked - j.asked) / dt, more = now - j.asked_goes;
    const double much = len(more);
    if (much <= leap(i) && part >= 1) j.asked_goes = now;
    else {
        const V3 with = much > no_speed ? V3{} : more * min2(part, leap(i) / much);
        j.asked_goes += with;
        j.off -= (more - with) * dt;
    }
    // What he is off it dies away, and does not go beyond.
    const double left = dexp(-rate * dt);
    const V3 y = j.off_goes + j.off * rate;
    j.off = whole((j.off + y * dt) * left, 1e-7);
    j.off_goes = whole((j.off_goes - y * (rate * dt)) * left, 1e-5);
    if (len2(j.off) < sqr(2e-6) && len2(j.off_goes) < sqr(2e-4)) j.off = j.off_goes = {};
    j.asked = asked;
    V3 at = asked + j.off;
    if (lo && hi) {
        // It comes to the end of its range as a joint does that knows where its end is: the nearer, the slower, and not stopped dead
        // there from whatever speed it had. (But as fast as what is asked goes there in this tick it may always go; and as far beyond
        // the end as that is.)
        auto within = [&](double x, double l, double h, double asked, double was, double asked_goes) {
            const double top = max2(h, asked), bottom = min2(l, asked);
            if (x > was) return min2(x, max2(was, min2(top, was + dt * max2(asked_goes, dsqrt(2 * brakes * max2(top - was, 0))))));
            return max2(x, min2(was, max2(bottom, was - dt * max2(-asked_goes, dsqrt(2 * brakes * max2(was - bottom, 0))))));
        };
        const V3 in{within(at.x, lo->x, hi->x, asked.x, j.was.x, now.x), within(at.y, lo->y, hi->y, asked.y, j.was.y, now.y), within(at.z, lo->z, hi->z, asked.z, j.was.z, now.z)};
        if (in.x != at.x || in.y != at.y || in.z != at.z) { met(i, in, dt); return j.at; }
    }
    j.at = at;
    j.goes = (j.at - j.was) / dt;
    return j.at;
}

void Mover::met(int i, const V3& is, double dt) {
    One& j = one_[i];
    if (!j.known) { begins(i, is); return; }
    j.at = whole(is);
    j.goes = (j.at - j.was) / dt;
    j.off = j.at - j.asked;
    j.off_goes = whole(j.goes - j.asked_goes, 1e-5);
}

void Mover::shifts(int i, const V3& by) {
    One& j = one_[i];
    if (!j.known) return;
    j.at += by; j.was += by; j.asked += by;
}

void Mover::digest(Digest& mix) const {
    for (const One& j : one_) {
        mix(j.known);
        if (!j.known) continue;
        mix(j.at); mix(j.goes); mix(j.asked); mix(j.asked_goes); mix(j.off); mix(j.off_goes);
    }
}

}  // namespace misura
