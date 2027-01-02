// See wholebody.hpp. (Not used by the game, only by tests.)
#include "wholebody.hpp"

namespace misura {
namespace {
constexpr double gravity = 9.81;
constexpr double hold_used = 0.6;  // Of what a hold can carry, how much he plans to ask of it.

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
    // What he holds is planned for as part of the hand that holds it (the
    // right, if both do): two more parts after the segments.
    constexpr int parts = seg_count + 2;
    V3 alpha[parts], acc[parts];
    double share[parts]{};  // Of the unknown horizontal acceleration.
    V3 f[parts], mo[parts];
    const Body* part[parts];
    int by[2] = {0, 0}, np = seg_count;
    bool both = false;
    V3 at[2];
    for (int i = 0; i < seg_count; ++i) part[i] = &h.b(i);
    {
        // (What is only in the fingertips still lies where it lay.)
        int a = h.holds(0), b = h.holds(1);
        for (const auto& g : h.world->grips)
            if (g.on && g.in_fingers) {
                if (g.hand == h.first_body + HandR) a = -1;
                if (g.hand == h.first_body + HandL) b = -1;
            }
        both = a >= 0 && a == b;
        if (a >= 0) { by[np - seg_count] = HandR; part[np++] = &h.world->bodies[a]; }
        if (b >= 0 && b != a) { by[np - seg_count] = HandL; part[np++] = &h.world->bodies[b]; }
        for (const auto& g : h.world->grips)
            if (g.on)
                for (int k = 0; k < 2; ++k)
                    if (g.hand == h.first_body + hand(k)) at[k] = h.b(hand(k)).point(g.at_hand);
    }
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
        for (int i = seg_count; i < np; ++i) {
            int o = by[i - seg_count];
            V3 d = part[i]->x - h.b(o).x;
            alpha[i] = alpha[o];
            acc[i] = acc[o] + cross(alpha[o], d) + cross(h.b(o).w, cross(h.b(o).w, d));
            share[i] = share[o];
        }
        // The horizontal acceleration that leaves no tipping moment about the
        // centre of pressure.
        V3 M{};
        double S = 0;
        for (int i = 0; i < np; ++i) {
            const Body& b = *part[i];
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
        for (int i = 0; i < np; ++i) {
            F += f[i];
            ms += part[i]->mass() * share[i];
        }
        F.y = max2(F.y, 0.0);
        V3 fh = flat(F) + ah * ms;
        V3 held = limit(fh, floor_grip * F.y);
        ah += (held - fh) / max2(ms, 1.0);
        F = held + up * F.y;
        twist = 0;
        for (int i = 0; i < np; ++i) {
            f[i] += ah * (part[i]->mass() * share[i]);
            twist += (cross(part[i]->x - P, f[i]) + mo[i]).y;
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
    for (int i = 0; i < np; ++i) mo[i] += cross(part[i]->x, f[i]);  // About the world's origin from here on.
    // The floor's part.
    for (int i = 0; i < n; ++i) {
        V3 Fi = F * s[i].share;
        f[s[i].seg] -= Fi;
        mo[s[i].seg] -= cross(s[i].p, Fi) + up * (twist * s[i].share);
    }
    // He asks no more of a hold than it can carry.
    auto within_hold = [&](int k, V3& F1, V3& M1) {
        for (const auto& g : h.world->grips) {
            if (!g.on || g.hand != h.first_body + hand(k)) continue;
            F1 = limit(F1, hold_used * g.across);
            M1 = limit(M1, hold_used * g.lever);
        }
    };
    // The hands' part of the weapon. One hand bears it all. Two bear half
    // each, and turn it by pushing one against the other along the handle's
    // length, which takes far less from the wrists.
    for (int i = seg_count; i < np; ++i) {
        if (!both) {
            int o = by[i - seg_count], k = o == HandL;
            V3 F1 = f[i], M1 = mo[i] - cross(at[k], F1);
            within_hold(k, F1, M1);
            f[o] += F1;
            mo[o] += M1 + cross(at[k], F1);
            continue;
        }
        V3 d = at[0] - at[1], mid = (at[0] + at[1]) * 0.5;
        V3 M = mo[i] - cross(mid, f[i]);
        V3 pair = cross(M, d) / max2(len2(d), 1e-4);
        V3 rest = M - cross(d, pair);
        for (int k = 0; k < 2; ++k) {
            V3 Fk = f[i] * 0.5 + pair * (k ? -1.0 : 1.0);
            V3 Mk = rest * 0.5;
            within_hold(k, Fk, Mk);
            f[hand(k)] += Fk;
            mo[hand(k)] += cross(at[k], Fk) + Mk;
        }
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
