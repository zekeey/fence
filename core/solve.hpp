#pragma once
// Corrections and impulses on single bodies, shared by the solver's parts.
#include "physics.hpp"

namespace misura {

inline const V3 unit[3] = {axis_x, axis_y, axis_z};

// Positional correction p (world) applied at offset r (world) from the
// centre of mass, with the given sign.
inline void apply_position(Body& b, const V3& r, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    b.x += p * (b.inv_mass * s);
    V3 dw = b.inv_inertia_world(cross(r, p)) * s;
    Q dq = Q{0, dw.x, dw.y, dw.z} * b.q;
    b.q = qnormalize({b.q.w + 0.5 * dq.w, b.q.x + 0.5 * dq.x, b.q.y + 0.5 * dq.y, b.q.z + 0.5 * dq.z});
}
inline void apply_rotation(Body& b, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    V3 dw = b.inv_inertia_world(p) * s;
    Q dq = Q{0, dw.x, dw.y, dw.z} * b.q;
    b.q = qnormalize({b.q.w + 0.5 * dq.w, b.q.x + 0.5 * dq.x, b.q.y + 0.5 * dq.y, b.q.z + 0.5 * dq.z});
}
inline void apply_impulse(Body& b, const V3& r, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    b.v += p * (b.inv_mass * s);
    b.w += b.inv_inertia_world(cross(r, p)) * s;
}
inline double point_weight(const Body& b, const V3& r, const V3& n) {
    if (b.inv_mass <= 0) return 0;
    V3 rn = cross(r, n);
    return b.inv_mass + dot(rn, b.inv_inertia_world(rn));
}
inline double angular_weight(const Body& b, const V3& a) {
    if (b.inv_mass <= 0) return 0;
    return dot(a, b.inv_inertia_world(a));
}

}  // namespace misura
