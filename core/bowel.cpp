#include "bowel.hpp"

namespace misura {

void Bowel::open(const Human& h, int s, const V3& a, const V3& i, const V3& l) {
    if (on && !closed) return;     // (One such loop is enough. But one that was on its way back in begins anew, from here.)
    closed = false;
    on = true;
    seg = s;
    at = a; in = i; along = l;
    out = 0.05;
    const V3 there = h.b(seg).point(at);
    for (int k = 0; k < links; ++k) x[k] = was_[k] = there + up * (0.0004 * k);
}

void Bowel::step(const World& w, const Human& h, bool hand) {
    if (!on) return;
    const double dt = w.params.dt;
    out = clamp(out + (hand || closed ? -back : slips * (1 - 0.6 * out / most)) * dt, 0, most);
    if (closed && out <= 0) { on = false; return; }
    const Body& B = h.b(seg);
    const V3 inward = rotate(B.q, in), cut = rotate(B.q, along);
    // (The ends lie a little inside the lips of the wound, and apart; and by its own skin it is tied there once more,
    // so that it hangs in two folds, one longer than the other.)
    const V3 here = B.point(at) + inward * 0.012;
    const struct { int k; V3 at; } fast[3] = {{0, here + cut * 0.040}, {third, here + cut * 0.004}, {links - 1, here - cut * 0.036}};
    auto held = [&](int k) { return k == 0 || k == third || k == links - 1; };
    const double rest = out / (links - 1);
    // Heavy and wet, it does not swing for long.
    for (int k = 1; k < links - 1; ++k) {
        if (held(k)) continue;
        const V3 v = clamp_len((x[k] - was_[k]) * 0.990, 0.03);
        was_[k] = x[k];
        x[k] += v + V3{0, -9.81 * dt * dt, 0};
    }
    struct Round { V3 a, b; double r; } part[8];
    int parts = 0;
    for (int s : {Pelvis, Abdomen, ThighR, ThighL, ShinR, ShinL}) {
        const Body& F = h.b(s);
        const Capsule& c = F.shapes[0];
        // (He is drawn, and dressed, a little stouter than he is reckoned.)
        part[parts++] = {F.point(c.a), F.point(c.b), c.r + radius + 0.010};
    }
    for (int pass = 0; pass < 6; ++pass) {
        for (const auto& f : fast) x[f.k] = f.at;
        for (int k = 0; k + 1 < links; ++k) {
            const V3 d = x[k + 1] - x[k];
            const double l = len(d);
            if (l <= rest || l < 1e-9) continue;       // (It pulls, but does not push.)
            const bool first = held(k), last = held(k + 1);
            const V3 by = d * ((l - rest) / l);
            if (first && last) continue;
            if (first) x[k + 1] -= by;
            else if (last) x[k] += by;
            else { x[k] += by * 0.5; x[k + 1] -= by * 0.5; }
        }
        for (int k = 1; k < links - 1; ++k) {
            if (held(k)) continue;
            for (int j = 0; j < parts; ++j) {
                const V3 l = part[j].b - part[j].a;
                const V3 on_it = part[j].a + l * clamp(dot(x[k] - part[j].a, l) / max2(len2(l), 1e-9), 0, 1);
                const V3 d = x[k] - on_it;
                const double far = len(d);
                if (far < part[j].r) x[k] = on_it + (far > 1e-6 ? d / far : -inward) * part[j].r;
            }
            if (x[k].y < radius) {
                x[k].y = radius;
                // It sticks to the stone.
                x[k].x = lerp(x[k].x, was_[k].x, 0.35);
                x[k].z = lerp(x[k].z, was_[k].z, 0.35);
            }
        }
    }
    // (Nothing about it can fly off, whatever he does.)
    for (int k = 1; k < links - 1; ++k) was_[k] = x[k] - clamp_len(x[k] - was_[k], 0.03);
    for (const auto& f : fast) x[f.k] = f.at;
}

}  // namespace misura
