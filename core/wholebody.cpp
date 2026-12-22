#include "wholebody.hpp"

namespace misura {
namespace {
constexpr double gravity = 9.81;

V3 limit(V3 v, double m) {
    double l = len(v);
    return l > m ? v * (m / l) : v;
}
// How much of the pelvis's acceleration a segment of a planted leg shares:
// all at the hip, none at the ankle.
double planted_share(int seg) {
    if (seg == ThighR || seg == ThighL) return 0.79;
    if (seg == ShinR || seg == ShinL) return 0.27;
    return 0;
}
}  // namespace

// Aim at a relative rotation (kept inside the joint's range, so the muscles
// never fight the end stop), with a stiffness that is a fraction of what
// reaches the muscle's peak torque at 0.1 rad of error, and a damping with
// the given time constant. With a dt, the target's own speed is fed forward
// so a muscle following a moving target is not braked by its damping.
void drive_rel(Human& h, int seg, const Q& rel, double stiff, double tc, double dt) {
    Joint& J = h.j(seg);
    V3 a = joint_angles_of(rel, J.def.twist);
    for (int k = 0; k < 3; ++k) a[k] = clamp(a[k], J.def.lo[k], J.def.hi[k]);
    Q t = joint_rotation(a, J.def.twist);
    J.drive.target_w = dt > 0 ? qlog(t * conj(J.drive.target)) / dt : V3{};
    for (int k = 0; k < 3; ++k) J.drive.target_w[k] = clamp(J.drive.target_w[k], -20, 20);
    J.drive.target = t;
    for (int k = 0; k < 3; ++k) {
        double cap = 0.5 * (J.def.torque_pos[k] + J.def.torque_neg[k]);
        J.drive.kp[k] = stiff * cap / 0.1;
        J.drive.kd[k] = J.drive.kp[k] * tc;
    }
}
void drive_angles(Human& h, int seg, const V3& a, double stiff, double tc, double dt) {
    drive_rel(h, seg, joint_rotation(a, h.j(seg).def.twist), stiff, tc, dt);
}

void WholeBody::solve(Human& h, const Support* s, int n) {
    V3 alpha[seg_count], acc[seg_count];
    double share[seg_count];  // Of the unknown horizontal acceleration.
    V3 f[seg_count], mo[seg_count];
    V3 P{};
    for (int i = 0; i < n; ++i) P += s[i].p * s[i].share;

    // Turning the sole's grip cannot hold is taken up by the whole upper
    // body swinging round together, as the shoulders swing against the legs
    // in walking. Everything is linear in that swing, so one trial tells how
    // much of it is needed.
    V3 F{}, ah{};
    double twist = 0, round = 0, first = 0;
    for (int pass = 0; pass < 3; ++pass) {
        if (pass == 1) round = 10;
        // Accelerations outward from the pelvis.
        for (int i = 0; i < seg_count; ++i) {
            const Body& b = h.b(i);
            const SegTrack& T = t[i];
            int pi = h.plan.seg[i].parent;
            if (T.kind == Track::World) {
                alpha[i] = limit(qlog(T.q * conj(b.q)) * (T.wn * T.wn) + (T.w - b.w) * (2 * T.wn), 900);
                if (T.wn_yaw > 0)
                    alpha[i].y = qlog(T.q * conj(b.q)).y * (T.wn_yaw * T.wn_yaw) + (T.w.y - b.w.y) * (2 * T.wn_yaw);
                if (i <= Head) alpha[i] += up * round;
            } else if (T.kind == Track::Relative && pi >= 0) {
                const Body& p = h.b(pi);
                Q r = conj(p.q) * b.q;
                V3 wr = b.w - p.w;
                V3 rel = rotate(p.q, qlog(T.q * conj(r))) * (T.wn * T.wn) + (rotate(p.q, T.w) - wr) * (2 * T.wn);
                alpha[i] = alpha[pi] + cross(p.w, wr) + limit(rel, 900);
            }
            if (i == Pelvis) {
                acc[i] = up * lift;
                share[i] = 1;
            } else if (T.kind == Track::Stance) {
                share[i] = planted_share(i);
                acc[i] = up * (lift * share[i]);
                alpha[i] = {};
            } else {
                const Body& p = h.b(pi);
                V3 r = rotate(p.q, h.plan.anchor_parent(i)), c = rotate(b.q, h.plan.anchor_child(i));
                acc[i] = acc[pi] + cross(alpha[pi], r) + cross(p.w, cross(p.w, r)) - cross(alpha[i], c) -
                         cross(b.w, cross(b.w, c));
                share[i] = share[pi];
            }
        }
        // The horizontal acceleration that leaves no tipping moment about the
        // centre of pressure.
        V3 M{};
        double S = 0;
        for (int i = 0; i < seg_count; ++i) {
            const Body& b = h.b(i);
            double m = b.mass();
            V3 il{1 / b.inv_inertia.x, 1 / b.inv_inertia.y, 1 / b.inv_inertia.z};
            auto I = [&](const V3& v) { return rotate(b.q, mul(il, unrotate(b.q, v))); };
            f[i] = (acc[i] + up * gravity) * m;
            mo[i] = I(alpha[i]) + cross(b.w, I(b.w));
            M += cross(b.x - P, f[i]) + mo[i];
            S += m * share[i] * (b.x.y - P.y);
        }
        S = max2(S, 5.0);
        ah = V3{M.z / S, 0, -M.x / S};
        // No steeper than the soles can hold.
        F = {};
        double ms = 0;
        for (int i = 0; i < seg_count; ++i) {
            F += f[i];
            ms += h.b(i).mass() * share[i];
        }
        F.y = max2(F.y, 0.0);
        V3 fh = flat(F) + ah * ms;
        V3 held = limit(fh, 0.72 * F.y);
        ah += (held - fh) / max2(ms, 1.0);
        F = held + up * F.y;
        twist = 0;
        for (int i = 0; i < seg_count; ++i) {
            f[i] += ah * (h.b(i).mass() * share[i]);
            twist += (cross(h.b(i).x - P, f[i]) + mo[i]).y;
        }
        double grip = twist_arm * F.y;  // A sole grips against turning only by its small size.
        if (pass == 0) {
            first = twist;
            if (absd(twist) <= grip) break;
        } else if (pass == 1) {
            double slope = (twist - first) / round, want = clamp(first, -grip, grip) - first;
            round = slope > 0.05 ? clamp(want / slope, -60, 60) : 0;
        }
    }
    twist = clamp(twist, -twist_arm * F.y, twist_arm * F.y);
    floor_push = F;
    for (int i = 0; i < seg_count; ++i) { alpha_out[i] = alpha[i]; acc_out[i] = acc[i] + ah * share[i]; }
    accel = ah;
    for (int i = 0; i < seg_count; ++i) mo[i] += cross(h.b(i).x, f[i]);  // About the world's origin from here on.
    // The floor's part.
    for (int i = 0; i < n; ++i) {
        V3 Fi = F * s[i].share;
        f[s[i].seg] -= Fi;
        mo[s[i].seg] -= cross(s[i].p, Fi) + up * (twist * s[i].share);
    }
    // Inward: each joint gives what its outer side needs.
    for (int i = seg_count - 1; i > 0; --i) {
        int pi = h.plan.seg[i].parent;
        V3 pj = h.joint_world(i);
        // And what the joint's own tissue takes in moving.
        V3 drag = (h.b(i).w - h.b(pi).w) * h.j(i).def.damping;
        h.j(i).drive.torque_ff = t[i].torque ? mo[i] - cross(pj, f[i]) + drag : V3{};
        mo[pi] += mo[i];
        f[pi] += f[i];
    }
    // The light servos beneath.
    for (int i = 1; i < seg_count; ++i) {
        const SegTrack& T = t[i];
        if (T.kind == Track::Stance) continue;  // Set by the caller.
        const Body& p = h.b(h.plan.seg[i].parent);
        drive_rel(h, i, T.kind == Track::World ? conj(p.q) * T.q : T.q, T.servo);
        h.j(i).drive.target_w = T.kind == Track::World ? unrotate(p.q, T.w - p.w) : T.w;
    }
}

}  // namespace misura
