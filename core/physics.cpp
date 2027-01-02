// See physics.hpp.
#include "physics.hpp"
#include "solve.hpp"

namespace misura {
namespace {
constexpr double turns_back_at = 8;     // A joint that was posed beyond where it can go turns back no faster than this, rad/s.
constexpr double comes_out_at = 2;      // What is beyond the wall comes back out of it no faster than this, m/s.

// Fraction of the isometric torque a muscle has while its joint moves at
// speed u (positive: in the direction the muscle pulls, so shortening).
double force_velocity(double u, double vmax) {
    if (vmax <= 0) return 1;
    // Lengthening, a muscle resists more than it can lift.
    if (u <= 0) return 1 + 0.3 * min2(1, -u / (0.1 * vmax));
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
        if (b.led) continue;
        b.x_prev = b.x;
        b.q_prev = b.q;
        if (b.inv_mass <= 0) continue;
        b.v += (params.gravity + b.force * b.inv_mass) * h;
        b.x += b.v * h;
        // Angular, with the gyroscopic term, in the body frame.
        V3 wl = unrotate(b.q, b.w);
        V3 I{b.inv_inertia.x > 0 ? 1 / b.inv_inertia.x : 0, b.inv_inertia.y > 0 ? 1 / b.inv_inertia.y : 0,
             b.inv_inertia.z > 0 ? 1 / b.inv_inertia.z : 0};
        // Taken at the middle of the step (the implicit midpoint rule), it
        // neither makes nor loses energy however fast a sword spins.
        wl += mul(b.inv_inertia, unrotate(b.q, b.torque + b.muscle_torque)) * h;
        if (len2(wl) > 0) {
            const V3 w0 = wl;
            for (int k = 0; k < 6; ++k) {
                V3 mid = (w0 + wl) * 0.5;
                V3 next = w0 - mul(b.inv_inertia, cross(mid, mul(I, mid))) * h;
                double change = len2(next - wl);
                wl = next;
                if (change < 1e-18 * len2(w0)) break;
            }
        }
        b.w = rotate(b.q, wl);
        Q dq = Q{0, b.w.x, b.w.y, b.w.z} * b.q;
        b.q = qnormalize({b.q.w + 0.5 * h * dq.w, b.q.x + 0.5 * h * dq.x, b.q.y + 0.5 * h * dq.y, b.q.z + 0.5 * h * dq.z});
    }
}

void World::solve_joints(double /*h*/) {
    for (auto& J : joints) {
        if (bodies[J.b].led) continue;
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
        if (bodies[J.b].led) continue;
        if (!J.limits) continue;
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        int t = J.def.twist, s1 = (t + 1) % 3, s2 = (t + 2) % 3;
        double at = J.def.limit_compliance / (h * h);
        // Turn the child by a rotation vector (world), as far as the stop's
        // softness lets it.
        auto push = [&](Joint::Stop& S, const V3& e) {
            double theta = len(e);
            if (theta < 1e-9) return;
            V3 n = e / theta;
            // (As far as he was posed beyond it, it comes back by and by.)
            S.beyond = min2(S.beyond, theta);
            theta -= S.beyond;
            if (theta < 1e-9) return;
            double w = angular_weight(A, n) + angular_weight(B, n);
            if (w + at <= 0) return;
            // Where the joint was already turning before the stop, for the
            // velocity pass: a stop may halt a joint but not fling it back.
            S.axis = n;
            if (S.push == 0) S.speed = dot(B.w - A.w, n);
            double dl = theta / (w + at);
            S.push += dl;
            apply_rotation(A, n * dl, -1);
            apply_rotation(B, n * dl, +1);
        };
        Q r = conj(A.q) * B.q;
        V3 ang = joint_angles_of(r, t);
        // The swing: which way the child's own axis points. Its range is a
        // box in the swing's rotation vector, kept well short of a half
        // turn, where the twist about that axis would lose its meaning.
        V3 sw{}, cl{};
        sw[s1] = ang[s1]; sw[s2] = ang[s2];
        cl[s1] = clamp(ang[s1], J.def.lo[s1], J.def.hi[s1]);
        cl[s2] = clamp(ang[s2], J.def.lo[s2], J.def.hi[s2]);
        double size = dsqrt(cl[s1] * cl[s1] + cl[s2] * cl[s2]);
        constexpr double widest = 150 * deg;
        if (size > widest) { cl[s1] *= widest / size; cl[s2] *= widest / size; }
        if (cl[s1] != sw[s1] || cl[s2] != sw[s2]) {
            // Only the axis is brought back, by the shortest way.
            V3 from = rotate(qexp(sw), unit[t]), to = rotate(qexp(cl), unit[t]);
            push(J.stop[0], rotate(A.q, qlog(from_to(from, to))));
        } else J.stop[0].beyond = 0;
        // The twist, about the child's own axis; near the edge of what it
        // means it is let go.
        double tw = clamp(ang[t], J.def.lo[t], J.def.hi[t]) - ang[t];
        if (tw != 0) {
            double swing = dsqrt(sw[s1] * sw[s1] + sw[s2] * sw[s2]);
            double sure = 1 - smoothstep((swing - 140 * deg) / (25 * deg));
            push(J.stop[1], rotate(B.q, unit[t]) * (tw * sure));
        } else J.stop[1].beyond = 0;
    }
}

// What each muscle can give at the speed its joint is moving, and the
// feed-forward torque within that.
void World::muscles(double h) {
    for (auto& b : bodies) b.muscle_torque = {};
    for (auto& J : joints) {
        for (auto& S : J.stop) S.beyond = bodies[J.b].led ? pi : max2(0, S.beyond - turns_back_at * h);
        if (bodies[J.b].led) continue;
        J.ff_axes = J.most = J.least = {};
        J.stop[0].push = J.stop[1].push = 0;
        if (!J.drive.on) continue;
        Body& A = bodies[J.a];
        Body& B = bodies[J.b];
        V3 t{};
        for (int k = 0; k < 3; ++k) {
            V3 a = rotate(A.q, unit[k]);
            double u = dot(B.w - A.w, a), s = J.drive.strength[k];
            J.most[k] = J.def.torque_pos[k] * s * force_velocity(u, J.def.speed[k]);
            J.least[k] = -J.def.torque_neg[k] * s * force_velocity(-u, J.def.speed[k]);
            J.ff_axes[k] = clamp(dot(J.drive.torque_ff, a), J.least[k], J.most[k]);
            t += a * J.ff_axes[k];
        }
        B.muscle_torque += t;
        A.muscle_torque -= t;
    }
}

void World::solve_drives(double h) {
    double h2 = h * h;
    for (auto& J : joints) {
        if (bodies[J.b].led) continue;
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
            // The torque asked for, within what the feed-forward leaves.
            double tau = clamp(-dl / h2, min2(0, J.least[k] - J.ff_axes[k]), max2(0, J.most[k] - J.ff_axes[k]));
            dl = -tau * h2;
            if (dl == 0) continue;
            V3 p = a * dl;
            apply_rotation(A, p, +1);
            apply_rotation(B, p, -1);
            J.pos_torque[k] = -dl / h2;
        }
    }
}

void World::find_contacts() {
    // Floor contacts persist while a shape end stays down. The point held is
    // the material point now lowest: where it was at the start of the
    // substep is where the floor holds it, so a round part can roll. What
    // slip the last substep left over is carried along and made good, or a
    // standing foot would creep.
    previous_.swap(contacts_);
    contacts_.clear();
    size_t k = 0;
    for (int i = 0; i < static_cast<int>(bodies.size()); ++i) {
        const Body& b = bodies[i];
        if (b.inv_mass <= 0 || b.led) continue;
        int end_index = 0;
        for (const auto& c : b.shapes) {
            // A blade meets the floor with either edge at either end.
            bool blade = c.half_a > 0;
            const V3 ends[4] = {blade ? c.a + c.wide * c.half_a : c.a, blade ? c.b + c.wide * c.half_b : c.b,
                                c.a - c.wide * c.half_a, c.b - c.wide * c.half_b};
            for (int e = 0; e < (blade ? 4 : 2); ++e) {
                int key = end_index++;
                V3 p = b.point(ends[e]);
                if (p.y - c.r >= 0.002) continue;
                V3 at = p - up * c.r;
                Contact ct;
                ct.body = i;
                ct.key = key;
                ct.local = unrotate(b.q, at - b.x);
                ct.normal = up;
                ct.vn = dot(b.velocity_at(at), up);
                ct.anchor = flat(b.x_prev + rotate(b.q_prev, ct.local));
                while (k < previous_.size() && (previous_[k].body < i || (previous_[k].body == i && previous_[k].key < key))) ++k;
                if (k < previous_.size() && previous_[k].body == i && previous_[k].key == key && !previous_[k].sliding) {
                    const Contact& o = previous_[k];
                    V3 left = o.anchor - flat(b.x_prev + rotate(b.q_prev, o.local));
                    double l = len(left);
                    ct.anchor += l > 0.001 ? left * (0.001 / l) : left;
                }
                contacts_.push_back(ct);
            }
        }
        // The walls of the yard, if it has any: met like the floor, by whatever comes to them.
        if (params.yard <= 0 || max2(absd(b.x.x), absd(b.x.z)) < params.yard - 2) continue;
        const V3 walls[4] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}};
        for (const V3& n : walls) {
            for (const auto& c : b.shapes) {
                const bool blade = c.half_a > 0;
                const V3 ends[4] = {blade ? c.a + c.wide * c.half_a : c.a, blade ? c.b + c.wide * c.half_b : c.b,
                                    c.a - c.wide * c.half_a, c.b - c.wide * c.half_b};
                for (int e = 0; e < (blade ? 4 : 2); ++e) {
                    const int key = end_index++;
                    const V3 p = b.point(ends[e]);
                    if (dot(p, n) + params.yard - c.r >= 0.002) continue;
                    const V3 at = p - n * c.r;
                    Contact ct;
                    ct.body = i;
                    ct.key = key;
                    ct.local = unrotate(b.q, at - b.x);
                    ct.normal = n;
                    ct.off = -params.yard;
                    ct.vn = dot(b.velocity_at(at), n);
                    ct.anchor = b.x_prev + rotate(b.q_prev, ct.local);
                    // (Beyond it already, as the feet of a man who knelt with his back to it, it is not shot out of it, but comes out by and by.)
                    ct.off = min2(ct.off, dot(ct.anchor, n) + comes_out_at * params.dt / params.substeps);
                    contacts_.push_back(ct);
                }
            }
        }
    }
}

void World::forget_contacts(int first, int count) {
    size_t n = 0;
    for (const auto& c : contacts_)
        if (c.body < first || c.body >= first + count) contacts_[n++] = c;
    contacts_.resize(n);
    auto moved = [&](const Near& q) {
        return (q.a >= first && q.a < first + count) || (q.b >= first && q.b < first + count);
    };
    for (auto* list : {&near_, &near_was_, &crossed_}) {
        size_t k = 0;
        for (const auto& q : *list)
            if (!moved(q)) (*list)[k++] = q;
        list->resize(k);
    }
}

void World::solve_contacts(double h, bool last) {
    (void)h;
    for (auto& c : contacts_) {
        Body& b = bodies[c.body];
        V3 r = rotate(b.q, c.local);
        double depth = c.off - dot(b.x + r, c.normal);
        double w = point_weight(b, r, c.normal);
        if (w <= 0) continue;
        if (depth > 0) {
            double dl = depth / w;
            c.lam_n += dl;
            apply_position(b, r, c.normal * dl, +1);
        }
        // Friction: hold the point on its anchor, as far as mu times the
        // push of this very substep allows, all passes together. Once it
        // gives, it slides with the lesser, dynamic friction.
        double grip = b.friction / 0.8;
        r = rotate(b.q, c.local);
        V3 slip = b.x + r - c.anchor;
        slip -= c.normal * dot(slip, c.normal);
        double d = len(slip);
        V3 want = c.lam_t;
        if (d > 1e-12) {
            V3 t = slip / d;
            want -= t * (d / point_weight(b, r, t));
        }
        double most = params.static_friction * grip * c.lam_n, l = len(want);
        if (l > most) {
            if (last) {
                c.sliding = true;
                most = params.dynamic_friction * grip * c.lam_n;
            }
            want = l > 0 ? want * (most / l) : V3{};
        }
        V3 more = want - c.lam_t;
        if (len2(more) > 0) apply_position(b, r, more, +1);
        c.lam_t = want;
    }
}

void World::update_velocities(double h) {
    for (auto& b : bodies) {
        if (b.inv_mass <= 0 || b.led) continue;
        b.v = (b.x - b.x_prev) / h;
        Q dq = b.q * conj(b.q_prev);
        // The step turned q by (1, w h / 2), normalised: this undoes it exactly.
        b.w = dq.v() * (2 / (h * (absd(dq.w) > 1e-3 ? dq.w : (dq.w < 0 ? -1e-3 : 1e-3))));
    }
}

void World::solve_velocities(double h) {
    // Floor: no bounce either way, and the rest of the friction.
    for (auto& c : contacts_) {
        Body& b = bodies[c.body];
        V3 r = rotate(b.q, c.local);
        double push = c.lam_n / h;  // Impulse so far.
        double w = point_weight(b, r, c.normal);
        double depth = c.off - dot(b.x + r, c.normal);
        if (w <= 0) continue;
        double vn = dot(b.velocity_at(b.x + r), c.normal);
        double j = 0;
        if (vn < 0 && (c.lam_n > 0 || depth > -1e-6)) {
            j = -vn / w;  // Still coming down: stopped, and counted.
        } else if (c.lam_n > 0) {
            // Lifted out of an overlap: that must not become a launch.
            double extra = vn - max2(c.vn, 0);
            // (But not below the push its friction has already leaned on.)
            double leaned = len(c.lam_t) / (h * params.static_friction * b.friction / 0.8);
            if (extra > 0) j = -min2(extra / w, max2(0, push - leaned));
        }
        if (j != 0) {
            apply_impulse(b, r, c.normal * j, +1);
            push += j;
        }
        if (push <= 0) continue;
        double fn = push / h;
        if (c.normal.y > 0.5) {
            b.floor_force += fn;
            b.floor_point += (b.x + r) * fn;
        }
        V3 vel = b.velocity_at(b.x + r);
        V3 vt = vel - c.normal * dot(vel, c.normal);
        double st = len(vt);
        if (st < 1e-9) continue;
        // What the position passes spent already counts.
        double room = params.dynamic_friction * b.friction / 0.8 * push - len(c.lam_t) / h;
        if (room <= 0) continue;
        V3 t = vt / st;
        double wt = point_weight(b, r, t);
        if (wt > 0) apply_impulse(b, r, t * -min2(room, st / wt), +1);
    }
    // End stops: they halt a joint, and give nothing back.
    for (auto& J : joints) {
        if (bodies[J.b].led) continue;
        for (const auto& S : J.stop) {
            if (S.push <= 0) continue;
            Body& A = bodies[J.a];
            Body& B = bodies[J.b];
            double extra = dot(B.w - A.w, S.axis) - max2(S.speed, 0);
            double w = angular_weight(A, S.axis) + angular_weight(B, S.axis);
            if (extra <= 0 || w <= 0) continue;
            double j = min2(extra / w, S.push / h);
            if (B.inv_mass > 0) B.w -= B.inv_inertia_world(S.axis) * j;
            if (A.inv_mass > 0) A.w += A.inv_inertia_world(S.axis) * j;
        }
    }
    // Joints: passive damping, and the muscles' damping within what is left
    // of their torque after holding position this substep.
    for (auto& J : joints) {
        if (bodies[J.b].led) continue;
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
                double used = J.pos_torque[k] + J.ff_axes[k];
                jm = clamp(want, min2(0, J.least[k] - used) * h, max2(0, J.most[k] - used) * h);
            }
            double jt = jp + jm;
            if (B.inv_mass > 0) B.w += B.inv_inertia_world(a) * jt;
            if (A.inv_mass > 0) A.w -= A.inv_inertia_world(a) * jt;
            double tau = J.pos_torque[k] + jm / h + J.ff_axes[k];
            J.torque_acc[k] += tau;
            double cap = (tau > 0 ? J.def.torque_pos[k] : J.def.torque_neg[k]) * J.drive.strength[k];
            J.effort_acc[k] += cap > 0 ? absd(tau) / cap : 0;
            J.rel_w[k] = dot(B.w - A.w, a);
        }
    }
}

void World::help(double h) {
    constexpr double soon = 0.03;  // How soon the wanted speed is sought, s.
    for (const auto& e : helps) {
        Body &H = bodies[e.hand], &T = bodies[e.thing], &R = bodies[e.root];
        const V3 to = H.point(e.at_hand), at = T.point(e.at_thing), r = at - T.x;
        // Drawn toward the hand, slower as it comes near, and its weight borne.
        const V3 way = clamp_len((to - at) * e.haste, 0.25 * e.haste), short_of = way - (T.velocity_at(at) - H.velocity_at(to));
        const double by = len(short_of);
        V3 f = up * (T.mass() * -params.gravity.y);
        if (by > 1e-9) f += short_of / (point_weight(T, r, short_of / by) * soon);
        f = clamp_len(f, e.force);
        // Turned the way it is held.
        const V3 turn = clamp_len(qlog(e.turn * conj(T.q)) * e.haste, 0.9 * e.haste) - T.w;
        const double tw = len(turn);
        V3 m = -cross(r, f);  // (Held at one end, it would hang.)
        if (tw > 1e-9) m += turn / (angular_weight(T, turn / tw) * soon);
        m = clamp_len(m, e.torque);
        // Every newton of it he bears himself, and every newton metre: nothing
        // is moved but against him.
        T.v += f * (T.inv_mass * h);
        T.w += T.inv_inertia_world(cross(r, f) + m) * h;
        H.v -= f * (H.inv_mass * h);
        H.w -= H.inv_inertia_world(cross(to - H.x, f)) * h;
        R.w -= R.inv_inertia_world(m + cross(at - to, f)) * h;
    }
}

bool World::loose() const {
    for (const auto& b : bodies)
        if (!b.led && b.inv_mass > 0) return true;
    return false;
}

void World::step() {
    touches.clear();
    carry();
    if (loose()) solve();
    else {
        contacts_.clear();
        near_.clear();
    }
    sweeps.clear();
    helps.clear();
    ++tick;
}

void World::solve() {
    int n = params.substeps;
    double h = params.dt / n;
    for (auto& b : bodies) { b.floor_force = 0; b.floor_point = {}; }
    for (auto& J : joints) { J.torque_acc = {}; J.effort_acc = {}; }
    for (auto& g : grips) {
        g.strain = 0;
        if (!g.on) g.free_for += params.dt;
    }
    find_near();
    for (int s = 0; s < n; ++s) {
        muscles(h);
        help(h);
        hold_lodged(h);
        integrate(h);
        find_contacts();
        find_touches(h);
        for (auto& g : grips) g.lam = g.ang = {};
        solve_contacts(h, false);
        solve_touches(h);
        solve_drives(h);
        for (int it = 0; it < params.iterations; ++it) {
            solve_limits(h);
            solve_grips(h);
            solve_joints(h);
            solve_touches(h);
            solve_contacts(h, it == params.iterations - 1);
        }
        settle_grips(h);
        update_velocities(h);
        solve_velocities(h);
        touch_velocities(h);
    }
    for (auto& b : bodies) {
        if (b.floor_force > 0) b.floor_point = b.floor_point / b.floor_force;
        b.floor_force /= n;
    }
    for (auto& J : joints) {
        J.drive.torque = J.torque_acc / n;
        J.drive.effort = J.effort_acc / n;
    }
    pierce();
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
    Digest mix;
    for (const auto& b : bodies) {
        mix(b.x.x); mix(b.x.y); mix(b.x.z);
        mix(b.q.w); mix(b.q.x); mix(b.q.y); mix(b.q.z);
        mix(b.v.x); mix(b.v.y); mix(b.v.z);
        mix(b.w.x); mix(b.w.y); mix(b.w.z);
    }
    for (const auto& g : grips) {
        mix(g.on); mix(g.in_fingers); mix(g.seating); mix(g.on_blade); mix(g.rolling); mix(g.roll); mix(g.close); mix(g.free_for);
        mix(g.pull); mix(g.across); mix(g.twist); mix(g.lever);
        mix(g.nominal.w); mix(g.nominal.x); mix(g.nominal.y); mix(g.nominal.z);
        mix(g.nominal_at.x); mix(g.nominal_at.y); mix(g.nominal_at.z); mix(g.at_weapon.x); mix(g.at_weapon.y); mix(g.at_weapon.z);
        mix(g.rest.w); mix(g.rest.x); mix(g.rest.y); mix(g.rest.z);
    }
    for (const auto& l : lodged) { mix(l.weapon * 1024.0 + l.body); mix(l.depth); mix(l.torn); mix(l.line.x); mix(l.line.y); mix(l.line.z); }
    for (const auto* list : {&near_, &crossed_})
        for (const auto& n : *list) { mix(n.gap); mix(n.side.x); mix(n.side.y); mix(n.side.z); }
    for (const auto& c : contacts_) {
        mix(c.body * 1024.0 + c.key); mix(c.anchor.x); mix(c.anchor.z);
        mix(c.local.x); mix(c.local.y); mix(c.local.z); mix(c.sliding);
    }
    return mix.h;
}

}  // namespace misura
