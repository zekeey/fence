#include "physics.hpp"

#include <cstring>

namespace misura {
namespace {

const V3 unit[3] = {axis_x, axis_y, axis_z};

// Positional correction p (world) applied at offset r (world) from the
// centre of mass, with the given sign.
void apply_position(Body& b, const V3& r, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    b.x += p * (b.inv_mass * s);
    V3 dw = b.inv_inertia_world(cross(r, p)) * s;
    Q dq = Q{0, dw.x, dw.y, dw.z} * b.q;
    b.q = qnormalize({b.q.w + 0.5 * dq.w, b.q.x + 0.5 * dq.x, b.q.y + 0.5 * dq.y, b.q.z + 0.5 * dq.z});
}
void apply_rotation(Body& b, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    V3 dw = b.inv_inertia_world(p) * s;
    Q dq = Q{0, dw.x, dw.y, dw.z} * b.q;
    b.q = qnormalize({b.q.w + 0.5 * dq.w, b.q.x + 0.5 * dq.x, b.q.y + 0.5 * dq.y, b.q.z + 0.5 * dq.z});
}
void apply_impulse(Body& b, const V3& r, const V3& p, double s) {
    if (b.inv_mass <= 0) return;
    b.v += p * (b.inv_mass * s);
    b.w += b.inv_inertia_world(cross(r, p)) * s;
}
double point_weight(const Body& b, const V3& r, const V3& n) {
    if (b.inv_mass <= 0) return 0;
    V3 rn = cross(r, n);
    return b.inv_mass + dot(rn, b.inv_inertia_world(rn));
}
double angular_weight(const Body& b, const V3& a) {
    if (b.inv_mass <= 0) return 0;
    return dot(a, b.inv_inertia_world(a));
}

// Fraction of the isometric torque a muscle has while its joint moves at
// speed u (positive: in the direction the muscle pulls, so shortening).
double force_velocity(double u, double vmax) {
    if (vmax <= 0) return 1;
    if (u <= 0) return 1.3;  // Lengthening: a muscle resists more than it can lift.
    // Hill's hyperbola at the level of a joint, where tendon and the mix of
    // fibres flatten it (curvature 0.5 rather than a fibre's 0.25).
    double r = u / vmax;
    if (r >= 1) return 0;
    return (1 - r) / (1 + 2 * r);
}

}  // namespace

Q World::joint_relative(int j) const {
    const Joint& J = joints[j];
    return conj(bodies[J.a].q) * bodies[J.b].q;
}
V3 World::joint_angles(int j) const { return joint_angles_of(joint_relative(j), joints[j].def.twist); }

void World::integrate(double h) {
    for (auto& b : bodies) {
        b.x_prev = b.x;
        b.q_prev = b.q;
        if (b.inv_mass <= 0) continue;
        b.v += (params.gravity + b.force * b.inv_mass) * h;
        b.x += b.v * h;
        // Angular, with the gyroscopic term, in the body frame.
        V3 wl = unrotate(b.q, b.w);
        V3 I{b.inv_inertia.x > 0 ? 1 / b.inv_inertia.x : 0, b.inv_inertia.y > 0 ? 1 / b.inv_inertia.y : 0,
             b.inv_inertia.z > 0 ? 1 / b.inv_inertia.z : 0};
        V3 tl = unrotate(b.q, b.torque + b.muscle_torque) - cross(wl, mul(I, wl));
        wl += mul(b.inv_inertia, tl) * h;
        b.w = rotate(b.q, wl);
        Q dq = Q{0, b.w.x, b.w.y, b.w.z} * b.q;
        b.q = qnormalize({b.q.w + 0.5 * h * dq.w, b.q.x + 0.5 * h * dq.x, b.q.y + 0.5 * h * dq.y, b.q.z + 0.5 * h * dq.z});
    }
}

void World::solve_joints(double /*h*/) {
    for (auto& J : joints) {
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        V3 ra = rotate(A.q, J.ra), rb = rotate(B.q, J.rb);
        V3 d = (B.x + rb) - (A.x + ra);
        double c = len(d);
        if (c < 1e-12) continue;
        V3 n = d / c;
        double w = point_weight(A, ra, n) + point_weight(B, rb, n);
        if (w <= 0) continue;
        double dl = -c / w;
        V3 p = n * dl;
        apply_position(A, ra, p, -1);
        apply_position(B, rb, p, +1);
    }
}

void World::solve_limits(double h) {
    for (auto& J : joints) {
        if (!J.limits) continue;
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        Q r = conj(A.q) * B.q;
        V3 ang = joint_angles_of(r, J.def.twist);
        V3 cl{clamp(ang.x, J.def.lo.x, J.def.hi.x), clamp(ang.y, J.def.lo.y, J.def.hi.y),
              clamp(ang.z, J.def.lo.z, J.def.hi.z)};
        // The swing is a rotation vector; keep it short of a half turn.
        int t = J.def.twist, s1 = (t + 1) % 3, s2 = (t + 2) % 3;
        double sw = dsqrt(cl[s1] * cl[s1] + cl[s2] * cl[s2]), maxsw = 175 * deg;
        if (sw > maxsw) { cl[s1] *= maxsw / sw; cl[s2] *= maxsw / sw; }
        if (cl.x == ang.x && cl.y == ang.y && cl.z == ang.z) continue;
        V3 e = rotate(A.q, qlog(joint_rotation(cl, t) * conj(r)));
        double theta = len(e);
        if (theta < 1e-9) continue;
        V3 n = e / theta;
        double w = angular_weight(A, n) + angular_weight(B, n);
        double at = J.def.limit_compliance / (h * h);
        if (w + at <= 0) continue;
        double dl = -theta / (w + at);
        V3 p = n * dl;
        apply_rotation(A, p, +1);
        apply_rotation(B, p, -1);
    }
}

void World::solve_drives(double h) {
    double h2 = h * h;
    for (auto& J : joints) {
        J.pos_torque = {};
        if (!J.drive.on) continue;
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        Q r = conj(A.q) * B.q;
        V3 e = qlog(J.drive.target * conj(r));
        for (int k = 0; k < 3; ++k) {
            double kp = J.drive.kp[k];
            if (kp <= 0) continue;
            V3 a = rotate(A.q, unit[k]);
            double w = angular_weight(A, a) + angular_weight(B, a);
            double at = 1 / (kp * h2);
            double dl = -e[k] / (w + at);
            // dl < 0 turns the child the positive way about the axis.
            double dir = dl < 0 ? 1 : -1;
            double cap = (dir > 0 ? J.def.torque_pos[k] : J.def.torque_neg[k]) * J.drive.strength[k];
            cap *= force_velocity(J.rel_w[k] * dir, J.def.speed[k]);
            cap = max2(0, cap - J.ff_axes[k] * dir);  // What the feed-forward already uses this way.
            double lim = cap * h2;
            if (dl > lim) dl = lim;
            if (dl < -lim) dl = -lim;
            if (dl == 0) continue;
            V3 p = a * dl;
            apply_rotation(A, p, +1);
            apply_rotation(B, p, -1);
            J.pos_torque[k] = -dl / h2;
        }
    }
}

void World::find_contacts() {
    // Floor contacts persist while a shape end stays down: each keeps its
    // anchor on the floor, where static friction holds it, and the normal
    // impulse it carried last substep, which bounds that friction.
    previous_.swap(contacts_);
    contacts_.clear();
    size_t k = 0;
    for (int i = 0; i < static_cast<int>(bodies.size()); ++i) {
        const Body& b = bodies[i];
        if (b.inv_mass <= 0) continue;
        int end_index = 0;
        for (const auto& c : b.shapes) {
            for (const V3* end : {&c.a, &c.b}) {
                int key = end_index++;
                V3 p = b.point(*end);
                double depth = c.r - p.y;
                if (depth <= -0.002) continue;
                V3 at = p - up * c.r;
                Contact ct{i, key, unrotate(b.q, at - b.x), up, depth, 0, 0, flat(at), 0};
                ct.anchor = flat(at);
                while (k < previous_.size() && (previous_[k].body < i || (previous_[k].body == i && previous_[k].key < key))) ++k;
                if (k < previous_.size() && previous_[k].body == i && previous_[k].key == key) {
                    ct.anchor = previous_[k].anchor;
                    ct.load = previous_[k].lam_n;
                }
                contacts_.push_back(ct);
            }
        }
    }
}

void World::solve_contacts(double h, bool friction) {
    (void)h;
    for (auto& c : contacts_) {
        Body& b = bodies[c.body];
        V3 r = rotate(b.q, c.local);
        V3 p1 = b.x + r;
        double depth = -dot(p1, c.normal);  // Floor plane through the origin.
        double w = point_weight(b, r, c.normal);
        if (w <= 0) continue;
        if (depth > 0) {
            double dl = depth / w;
            c.lam_n += dl;
            apply_position(b, r, c.normal * dl, +1);
        }
        if (!friction) continue;
        double bound = params.static_friction * b.friction / 0.8 * max2(c.lam_n, c.load);
        if (bound <= 0) { c.anchor = flat(p1); continue; }
        // Static friction: hold the point on its anchor. If that needs more
        // than the bound, it slides, and the anchor comes along.
        r = rotate(b.q, c.local);
        p1 = b.x + r;
        V3 dt = flat(p1 - c.anchor);
        double slide = len(dt);
        if (slide < 1e-12) continue;
        V3 t = dt / slide;
        double wt = point_weight(b, r, t);
        double need = slide / wt;
        if (need > bound) {
            // Sliding: dynamic friction takes over in the velocity pass.
            c.anchor = flat(p1);
            continue;
        }
        apply_position(b, r, t * (-need), +1);
        c.lam_t = need;
    }
}

void World::update_velocities(double h) {
    for (auto& b : bodies) {
        if (b.inv_mass <= 0) continue;
        b.v = (b.x - b.x_prev) / h;
        Q dq = b.q * conj(b.q_prev);
        V3 w = dq.v() * (2 / h);
        b.w = dq.w >= 0 ? w : -w;
    }
}

void World::solve_velocities(double h) {
    // Floor: no bounce, dynamic friction.
    for (auto& c : contacts_) {
        if (c.lam_n <= 0) continue;
        Body& b = bodies[c.body];
        V3 r = rotate(b.q, c.local);
        double fn = c.lam_n / (h * h);
        b.floor_force += fn;
        b.floor_point += (b.x + r) * fn;
        V3 vel = b.velocity_at(b.x + r);
        double vn = dot(vel, c.normal);
        if (vn < 0) {
            double w = point_weight(b, r, c.normal);
            if (w > 0) apply_impulse(b, r, c.normal * (-vn / w), +1);
            vel = b.velocity_at(b.x + r);
        }
        V3 vt = vel - c.normal * dot(vel, c.normal);
        double st = len(vt);
        if (st < 1e-9) continue;
        V3 t = vt / st;
        double w = point_weight(b, r, t);
        if (w <= 0) continue;
        double j = min2(h * params.dynamic_friction * b.friction / 0.8 * fn, st / w);
        apply_impulse(b, r, t * (-j), +1);
    }
    // Joints: passive damping, and the muscles' damping within what is left
    // of their torque after holding position this substep.
    for (auto& J : joints) {
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        for (int k = 0; k < 3; ++k) {
            V3 a = rotate(A.q, unit[k]);
            double w = angular_weight(A, a) + angular_weight(B, a);
            if (w <= 0) continue;
            double u = dot(B.w - A.w, a);
            double kd = J.def.damping;
            double jp = -u * kd * h / (1 + kd * h * w);
            double jm = 0;
            if (J.drive.on && J.drive.kd[k] > 0) {
                // The muscles damp motion relative to the movement they are
                // making (the target's own speed), not relative to rest.
                double kdm = J.drive.kd[k];
                double want = -(u - J.drive.target_w[k]) * kdm * h / (1 + kdm * h * w);
                double dir = want > 0 ? 1 : -1;
                double cap = (dir > 0 ? J.def.torque_pos[k] : J.def.torque_neg[k]) * J.drive.strength[k];
                double used = J.pos_torque[k] * dir;  // Torque already spent the same way.
                double room = max2(0, cap - max2(0, used)) * h;
                jm = clamp(want, -room, room);
            }
            double jt = jp + jm;
            if (B.inv_mass > 0) B.w += B.inv_inertia_world(a) * jt;
            if (A.inv_mass > 0) A.w -= A.inv_inertia_world(a) * jt;
            double tau = J.pos_torque[k] + jm / h + J.ff_axes[k];
            J.torque_acc[k] += tau;
            double cap = (tau > 0 ? J.def.torque_pos[k] : J.def.torque_neg[k]) * J.drive.strength[k];
            J.effort_acc[k] += cap > 0 ? min2(1, absd(tau) / cap) : 0;
            J.rel_w[k] = dot(B.w - A.w, a);
        }
    }
}

void World::step() {
    int n = params.substeps;
    double h = params.dt / n;
    for (auto& b : bodies) { b.floor_force = 0; b.floor_point = {}; }
    for (auto& J : joints) { J.torque_acc = {}; J.effort_acc = {}; }
    for (auto& b : bodies) b.muscle_torque = {};
    for (auto& J : joints) {
        J.ff_axes = {};
        if (!J.drive.on || len2(J.drive.torque_ff) == 0) continue;
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        V3 t{};
        for (int k = 0; k < 3; ++k) {
            V3 a = rotate(A.q, unit[k]);
            double tk = dot(J.drive.torque_ff, a);
            double cap = (tk > 0 ? J.def.torque_pos[k] : J.def.torque_neg[k]) * J.drive.strength[k];
            tk = clamp(tk, -cap, cap);
            J.ff_axes[k] = tk;
            t += a * tk;
        }
        B.muscle_torque += t;
        A.muscle_torque -= t;
    }
    for (int s = 0; s < n; ++s) {
        integrate(h);
        find_contacts();
        solve_contacts(h, false);
        solve_drives(h);
        for (int it = 0; it < params.iterations; ++it) {
            solve_limits(h);
            solve_joints(h);
            solve_contacts(h, true);  // The floor's grip, in every pass, so the light foot keeps it against the heavy leg.
        }
        update_velocities(h);
        solve_velocities(h);
    }
    for (auto& b : bodies) {
        if (b.floor_force > 0) b.floor_point = b.floor_point / b.floor_force;
        b.floor_force /= n;
    }
    for (auto& J : joints) {
        J.drive.torque = J.torque_acc / n;
        J.drive.effort = J.effort_acc / n;
    }
    ++tick;
}

double World::kinetic_energy() const {
    double e = 0;
    for (const auto& b : bodies) {
        if (b.inv_mass <= 0) continue;
        e += 0.5 * b.mass() * len2(b.v);
        V3 wl = unrotate(b.q, b.w);
        V3 I{b.inv_inertia.x > 0 ? 1 / b.inv_inertia.x : 0, b.inv_inertia.y > 0 ? 1 / b.inv_inertia.y : 0,
             b.inv_inertia.z > 0 ? 1 / b.inv_inertia.z : 0};
        e += 0.5 * dot(wl, mul(I, wl));
    }
    return e;
}

uint64_t World::hash() const {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&](double d) {
        uint64_t u;
        std::memcpy(&u, &d, 8);
        for (int i = 0; i < 8; ++i) { h ^= (u >> (8 * i)) & 0xff; h *= 1099511628211ull; }
    };
    for (const auto& b : bodies) {
        mix(b.x.x); mix(b.x.y); mix(b.x.z);
        mix(b.q.w); mix(b.q.x); mix(b.q.y); mix(b.q.z);
        mix(b.v.x); mix(b.v.y); mix(b.v.z);
        mix(b.w.x); mix(b.w.y); mix(b.w.z);
    }
    return h;
}

}  // namespace misura
