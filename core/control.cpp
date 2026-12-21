#include "control.hpp"

namespace misura {
namespace {

constexpr double gravity = 9.81;

V3 mirror_angles(V3 a, int side) { return side ? V3{a.x, -a.y, -a.z} : a; }

// Set a joint's drive: aim at a relative rotation (kept inside the joint's
// range, so the muscles never fight the end stop), with a stiffness that is
// a fraction of what reaches the muscle's peak torque at 0.1 rad of error,
// and a damping with the given time constant.
// With a dt, the target's own speed is fed forward so a muscle following a
// moving target is not braked by its damping: for trajectories (a swinging
// leg, the arms), not for balance, whose targets follow the body itself.
void drive_rel(Human& h, int seg, const Q& rel, double stiff, double tc = 0.03, double dt = 0) {
    Joint& J = h.j(seg);
    V3 a = joint_angles_of(rel, J.def.twist);
    for (int k = 0; k < 3; ++k) a[k] = clamp(a[k], J.def.lo[k], J.def.hi[k]);
    Q t = joint_rotation(a, J.def.twist);
    J.drive.target_w = dt > 0 ? qlog(t * conj(J.drive.target)) / dt : V3{};
    for (int k = 0; k < 3; ++k) J.drive.target_w[k] = clamp(J.drive.target_w[k], -20, 20);
    J.drive.target = t;
    for (int k = 0; k < 3; ++k) {
        double cap = 0.5 * (J.def.torque_pos[k] + J.def.torque_neg[k]);
        double kp = stiff * cap / 0.1;
        J.drive.kp[k] = kp;
        J.drive.kd[k] = kp * tc;
    }
}
void drive_angles(Human& h, int seg, const V3& a, double stiff, double tc = 0.03, double dt = 0) {
    drive_rel(h, seg, joint_rotation(a, h.j(seg).def.twist), stiff, tc, dt);
}

const int arm_segs[2][8] = {
    {ClavR, UpperArmR, ForearmR, HandR, FingersR, FingertipsR, ThumbR, ThumbtipR},
    {ClavL, UpperArmL, ForearmL, HandL, FingersL, FingertipsL, ThumbL, ThumbtipL},
};
// A plain guard: sword hand forward at the waist, the other arm across
// the body. Right side's convention.
const V3 guard_right[8] = {{0, 0, 0},     {0.6, 0.3, 0.15}, {1.3, 0.5, 0},  {0, 0, -0.15},
                           {0, 0, -1.3},  {0, 0, -1.4},     {0.3, 0, -0.6}, {0, 0, -0.6}};
const V3 guard_left[8] = {{0, 0, 0},     {0.45, 0.25, 0.2}, {1.45, 0.1, 0}, {0, 0, -0.1},
                          {0, 0, -0.4},  {0, 0, -0.3},      {0.1, 0, -0.2}, {0, 0, -0.2}};
const V3 brace_arm[8] = {{0, 0, 0},     {1.2, 0, 0.3}, {0.3, 0, 0},    {0, 0, 0.5},
                         {0, 0, 0.1},   {0, 0, 0},     {0.1, 0, -0.1}, {0, 0, 0}};
const V3 slack_arm[8] = {{0, 0, 0},     {0.1, 0, 0.1}, {0.3, 0, 0},    {0, 0, -0.1},
                         {0, 0, -0.4},  {0, 0, -0.3},  {0.1, 0, -0.2}, {0, 0, -0.2}};

void pose_arms(Human& h, const V3 (&right)[8], const V3 (&left)[8], double stiff) {
    for (int k = 0; k < 8; ++k) {
        double s = k >= 4 ? stiff * 0.8 : stiff;
        drive_angles(h, arm_segs[0][k], right[k], s);
        drive_angles(h, arm_segs[1][k], mirror_angles(left[k], 1), s);
    }
}

// The sole's centre in the foot's frame, on the floor plane in the
// reference pose.
V3 sole_local(const BodyPlan& p, int side) {
    const SegmentDef& f = p.seg[foot(side)];
    V3 s{};
    int n = 0;
    for (const auto& c : f.shapes) { s += c.a + c.b; n += 2; }
    s = s / n;
    s.y = -f.com.y;  // Down to the floor.
    return s;
}
// From the sole centre to the ankle, in the foot's heading frame.
V3 ankle_from_sole(const BodyPlan& p, int side) {
    const SegmentDef& f = p.seg[foot(side)];
    return f.joint - (f.com + sole_local(p, side));
}

struct Leg {
    Q thigh, shin;
    double reach;  // Fraction of full length used.
};

// Two-bone inverse kinematics for a leg: hip and ankle positions, knee
// bending toward where the foot points.
Leg leg_ik(const Human& h, V3 hip, V3 ankle, const Q& foot_q) {
    double L1 = h.plan.thigh_len, L2 = h.plan.shin_len;
    V3 d = ankle - hip;
    double dist = clamp(len(d), 0.35 * (L1 + L2), 0.995 * (L1 + L2));
    V3 u = normalize(d, {0, -1, 0});
    V3 f = rotate(foot_q, {0, 0, -1});
    V3 pole = normalize(f - u * dot(f, u), rotate(foot_q, {0, 0, -1}));
    double ca = clamp((L1 * L1 + dist * dist - L2 * L2) / (2 * L1 * dist), -1, 1);
    double a = dacos(ca);
    V3 K = hip + (u * dcos(a) + pole * dsin(a)) * L1;
    V3 A = hip + u * dist;
    auto frame = [&](V3 top, V3 bottom) {
        V3 Y = normalize(top - bottom);
        V3 Z = normalize(-(f - Y * dot(f, Y)), {0, 0, 1});
        V3 X = cross(Y, Z);
        return from_axes(X, Y, Z);
    };
    return {frame(hip, K), frame(K, A), dist / (L1 + L2)};
}

V3 clamp_len(V3 v, double m) {
    double l = len(v);
    return l > m ? v * (m / l) : v;
}

}  // namespace

const char* mode_name(Mode m) {
    switch (m) {
        case Mode::Stand: return "stand";
        case Mode::Step: return "step";
        case Mode::Fall: return "fall";
        case Mode::Down: return "down";
        case Mode::Rise: return "rise";
        case Mode::Kneel: return "kneel";
    }
    return "?";
}

V3 Controller::sole(const Human& h, int side) const {
    return flat(h.b(foot(side)).point(sole_local(h.plan, side)));
}
double Controller::foot_yaw(const Human& h, int side) const { return heading(h.b(foot(side)).q); }

std::array<V3, seg_count> standing_guard() {
    std::array<V3, seg_count> a{};
    for (int k = 0; k < 8; ++k) {
        a[arm_segs[0][k]] = guard_right[k];
        a[arm_segs[1][k]] = mirror_angles(guard_left[k], 1);
    }
    for (int s = 0; s < 2; ++s) {
        a[thigh(s)] = {0.18, 0, 0};
        a[shin(s)] = {-0.34, 0, 0};
        a[foot(s)] = {0.16, 0, 0};
    }
    a[Abdomen] = {-0.03, 0, 0};
    a[Thorax] = {-0.03, 0, 0};
    return a;
}

void Controller::reset(const Human& h) {
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 8; ++k) {
            const Joint& J = h.j(arm_segs[s][k]);
            arm_cmd[s][k] = mirror_angles(joint_angles_of(J.drive.target, J.def.twist), s);
        }
    mode = Mode::Stand;
    time_in_mode = 0;
    yaw = heading(h.b(Pelvis).q);
    swing = -1;
    stage = 0;
    kneel_depth = 0;
}

void Controller::update(Human& h, const Intent& in, double dt) {
    time_in_mode += dt;
    const double weight = h.mass() * gravity;
    com = h.com();
    com_vel = h.com_velocity();
    omega0 = dsqrt(gravity / max2(com.y, 0.4));
    xi = flat(com) + flat(com_vel) / omega0;

    // The support polygon: the outline of each foot that bears weight (heel
    // to toes, flat, at the foot's heading), and any other part on the floor
    // (a knee, a hand). Using whole soles rather than the momentary contact
    // points keeps it steady while a heel or toe lifts a little.
    SupportPoint sp[96];
    int ns = h.support_points(sp, 96, 0.01);
    bool bearing[2] = {h.foot_load(0) > 0.05 * weight, h.foot_load(1) > 0.05 * weight};
    for (int i = 0; i < ns; ++i)
        for (int s = 0; s < 2; ++s)
            if (sp[i].seg == foot(s) || sp[i].seg == toes(s)) bearing[s] = true;
    V3 pts[128], hull[128];
    int n = 0;
    for (int s = 0; s < 2; ++s) {
        if (!bearing[s]) continue;
        Q fq = yaw_q(foot_yaw(h, s));
        V3 c = sole(h, s);
        const double sx = s ? -1 : 1;
        const V3 corners[4] = {{-0.03 * sx, 0, 0.10}, {0.03 * sx, 0, 0.10}, {-0.04 * sx, 0, -0.13}, {0.04 * sx, 0, -0.13}};
        for (const V3& k : corners) pts[n++] = c + rotate(fq, k);
    }
    {
        for (int i = 0; i < ns && n < 128; ++i)
            if (sp[i].seg != foot(0) && sp[i].seg != foot(1) && sp[i].seg != toes(0) && sp[i].seg != toes(1)) pts[n++] = sp[i].p;
    }
    int m = hull_2d(pts, n, hull);
    if (m) margin = polygon_distance(hull, m, xi);  // In the air for a moment: keep the last.
    V3 hull_centre{};
    for (int i = 0; i < m; ++i) hull_centre += hull[i];
    if (m) hull_centre = hull_centre / m;

    // The heading turns toward the wanted one as fast as a body turns.
    yaw += clamp(wrap_angle(in.face - yaw), -4 * dt, 4 * dt);
    yaw = wrap_angle(yaw);
    const Q Qy = yaw_q(yaw);
    const V3 fwd = rotate(Qy, {0, 0, -1}), right = rotate(Qy, {1, 0, 0});

    const Body& pel = h.b(Pelvis);
    const Body& tho = h.b(Thorax);
    double tilt = dacos(clamp(rotate(tho.q, up).y, -1, 1));
    bool loaded[2] = {h.foot_load(0) > 0.08 * weight, h.foot_load(1) > 0.08 * weight};

    auto set_mode = [&](Mode nm) {
        if (nm != mode) { mode = nm; time_in_mode = 0; stage = 0; }
    };

    if (h.limp) { set_mode(Mode::Down); return; }

    // ---- Falling is noticed in every upright mode. ------------------------
    bool upright = mode == Mode::Stand || mode == Mode::Step || mode == Mode::Kneel;
    if (upright) {
        double low = mode == Mode::Kneel ? 0.30 : 0.58;
        lost = margin > 0.6 ? lost + dt : 0;
        if (tilt > 55 * deg || pel.x.y < low || lost > 0.15) set_mode(Mode::Fall);
    }

    const double stand_h = h.plan.seg[Pelvis].com.y - 0.015 - 0.22 * clamp(in.crouch, 0, 1);

    // ---- Pieces used by several modes. --------------------------------------
    auto trunk = [&](double pitch, double stiff) {
        double lean = clamp(in.lean, -1, 1);
        Q Qa = Qy * axis_angle(axis_z, -lean * 0.14) * axis_angle(axis_x, -pitch * 0.5);
        Q Qt = Qy * axis_angle(axis_z, -lean * 0.32) * axis_angle(axis_x, -pitch);
        drive_rel(h, Abdomen, conj(pel.q) * Qa, stiff, 0.06);
        drive_rel(h, Thorax, conj(h.b(Abdomen).q) * Qt, stiff, 0.06);
        Q Qh = Qy;
        Q Qn = qslerp(tho.q, Qh, 0.5);
        drive_rel(h, Neck, conj(tho.q) * Qn, 0.8, 0.05);
        drive_rel(h, Head, conj(h.b(Neck).q) * Qh, 0.8, 0.05);
    };
    auto arms = [&](double stiff) {
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 8; ++k) {
                V3 want = in.arms_set ? in.arm[s][k] : (s ? guard_left[k] : guard_right[k]);
                V3& c = arm_cmd[s][k];
                for (int a = 0; a < 3; ++a) c[a] = move_to(c[a], want[a], arm_speed * dt);
                drive_angles(h, arm_segs[s][k], mirror_angles(c, s), k >= 4 ? stiff * 0.8 : stiff, 0.03, dt);
            }
    };
    // Legs from a wanted pelvis pose: stance legs keep their feet where they
    // are, flat; a swinging leg reaches for its ankle target.
    auto leg_to = [&](int side, V3 pelvis_at, const Q& pelvis_q, V3 ankle, const Q& foot_q, double stiff,
                      double ff = 0) {
        V3 hip = pelvis_at + rotate(pelvis_q, h.plan.anchor_parent(thigh(side)));
        Leg L = leg_ik(h, hip, ankle, foot_q);
        drive_rel(h, thigh(side), conj(pelvis_q) * L.thigh, stiff, 0.04, ff);
        drive_rel(h, shin(side), conj(L.thigh) * L.shin, stiff, 0.04, ff);
        drive_rel(h, foot(side), conj(L.shin) * foot_q, stiff, 0.03, ff);
        drive_angles(h, toes(side), {0, 0, 0}, 0.5);
    };
    auto stance_leg = [&](int side, V3 pelvis_at, const Q& pelvis_q, double stiff) {
        Q fq = yaw_q(foot_yaw(h, side));
        leg_to(side, pelvis_at, pelvis_q, h.joint_world(foot(side)), fq, stiff);
    };
    // Stance legs push on the pelvis with a wanted force and torque (a
    // "virtual" wrench), turned into hip, knee and ankle torques through the
    // leg's geometry (Jacobian transpose): each joint gives the moment of
    // that wrench about itself. A light posture servo keeps the leg's shape.
    auto clear_ff = [&]() {
        for (int i = 1; i < seg_count; ++i) h.j(i).drive.torque_ff = {};
    };
    auto stance_push = [&](int side, V3 F, V3 T) {
        V3 P = pel.x;
        for (int seg : {thigh(side), shin(side), foot(side)}) {
            V3 pj = h.joint_world(seg);
            h.j(seg).drive.torque_ff = (cross(P - pj, F) + T) * -1.0;
        }
    };
    auto legs_mass = [&](int side) {
        return h.b(thigh(side)).mass() + h.b(shin(side)).mass() + h.b(foot(side)).mass() + h.b(toes(side)).mass();
    };
    // The wrench the stance must put on the pelvis: hold its height and
    // uprightness, and move the centre of mass horizontally toward aim.
    // The horizontal part follows the linear inverted pendulum: the floor
    // pushes the centre of mass away from the centre of pressure, F = M g
    // (c - p) / z. Choosing p (inside the support, where the feet can put
    // it) rather than a free force keeps the push along the legs, inside
    // what ankles and friction allow.
    auto foot_outline = [&](int side, V3* out) {
        Q fq = yaw_q(foot_yaw(h, side));
        V3 c = sole(h, side);
        const double sx = side ? -1 : 1;
        const V3 corners[4] = {{-0.03 * sx, 0, 0.10}, {0.03 * sx, 0, 0.10}, {-0.04 * sx, 0, -0.13}, {0.04 * sx, 0, -0.13}};
        for (int i = 0; i < 4; ++i) out[i] = c + rotate(fq, corners[i]);
    };
    auto pelvis_wrench = [&](V3 aim, double k, const V3* poly, int np, double height, double carried, V3& F, V3& T) {
        V3 p = flat(xi) + flat(xi - aim) * k;
        V3 near;
        if (np > 0 && polygon_distance(poly, np, p, &near) > -0.01) p = flat(near) + flat(aim - near) * (0.01 / max2(len(flat(aim - near)), 0.01));
        double ay = (height - pel.x.y) * 80 - pel.v.y * 14;
        double fv = carried * (gravity + ay);
        V3 fh = flat(com - p) * (h.mass() * gravity / max2(com.y, 0.4));
        double lim = 0.6 * max2(fv, 0.0);
        if (len(fh) > lim) fh = fh * (lim / len(fh));
        F = fh + up * fv;
        V3 e = qlog(Qy * conj(pel.q));
        T = e * 500 - pel.w * 40;
    };
    auto pelvis_goal = [&](V3 aim_xi, double gain, double height, bool lateral_only = false) {
        V3 e = flat(aim_xi - xi);
        if (lateral_only) e = right * dot(e, right);
        V3 p = pel.x + clamp_len(e * gain, 0.06);
        p.y = pel.x.y + clamp(height - pel.x.y, -0.04, 0.04);
        return p;
    };
    auto begin_step = [&](int side, bool rec, double T) {
        swing = side;
        recovery = rec;
        phase_t = 0;
        step_T = T;
        swing_start = sole(h, side);
        swing_target = swing_start;
        swing_yaw_start = foot_yaw(h, side);
        swing_yaw = yaw;
        set_mode(Mode::Step);
    };

    // ---- Modes. ---------------------------------------------------------------
    clear_ff();
    switch (mode) {
    case Mode::Stand: {
        if (in.kneel && time_in_mode > 0.1) {
            set_mode(Mode::Kneel);
            stage = 0;
            begin_step(1, false, 0.5);
            mode = Mode::Kneel;
            swing_target = sole(h, 0) - fwd * 0.42 - right * 0.16;
            break;
        }
        V3 mv = flat(in.move);
        double speed = len(mv);
        double align = max2(absd(wrap_angle(foot_yaw(h, 0) - yaw)), absd(wrap_angle(foot_yaw(h, 1) - yaw)));
        bool settle = time_in_mode > 0.08 || margin > 0.08;
        if (margin > 0.015 && (loaded[0] || loaded[1]) && settle) {
            // Recovery: the foot farther from the capture point steps; the
            // nearer one stays to push against.
            // Out past a foot's side: that foot steps out under it (the other
            // would have to cross). Otherwise the foot farther from the
            // capture point steps; the nearer one stays to push against.
            double lx = dot(flat(xi), right), l0 = dot(sole(h, 0), right), l1 = dot(sole(h, 1), right);
            int side = len(xi - sole(h, 0)) > len(xi - sole(h, 1)) ? 0 : 1;
            if (lx > l0 + 0.02) side = 0;
            else if (lx < l1 - 0.02) side = 1;
            else if (!loaded[1 - side]) side = 1 - side;
            begin_step(side, true, 0.3);
            break;
        }
        if (speed > 0.1 && time_in_mode > 0.05) {
            int side = 1 - last_swing;
            // Start with the foot on the side we are going, if sideways.
            if (steps == 0 || time_in_mode > 0.5) {
                double lat = dot(mv, right);
                if (absd(lat) > 0.5 * speed) side = lat > 0 ? 0 : 1;
            }
            begin_step(side, false, 0.4);
            break;
        }
        // Tidying: a foot left behind without weight (after a recovery step)
        // is brought back under the body; feet turned away from the heading
        // are turned. Always the foot with less weight on it.
        double share0 = h.foot_load(0) / max2(h.foot_load(0) + h.foot_load(1), 1.0);
        for (int s = 0; s < 2; ++s) {
            double sh = s ? 1 - share0 : share0;
            idle[s] = sh < 0.12 ? idle[s] + dt : 0;
        }
        int light = share0 < 0.5 ? 0 : 1;
        bool slow = len(flat(com_vel)) < 0.3;
        if (slow && time_in_mode > 0.15 && (idle[light] > 0.25 || (align > 0.6 && time_in_mode > 0.3))) {
            idle[0] = idle[1] = 0;
            begin_step(light, false, 0.4);
            break;
        }
        // Aim the capture point at the middle of the stance, but only part
        // way: after a long step the body settles where it is instead of
        // being hauled back between the feet.
        V3 mid = loaded[0] && loaded[1] ? (sole(h, 0) + sole(h, 1)) * 0.5 : (loaded[0] ? sole(h, 0) : sole(h, 1));
        if (!loaded[0] && !loaded[1]) mid = hull_centre;
        V3 aim = mid;
        // Integral action: a steady load (a guard held forward, a lean)
        // needs a steady ankle torque, which a pure proportional law would
        // pay for with a steady error.
        lean_bias = clamp_len(lean_bias + flat(aim - xi) * (0.8 * dt), 0.08);
        target_point = aim;
        {
            // Each leg pushes along the line from its own centre of pressure
            // to the centre of mass, so no foot is asked to slide; how the
            // weight is shared between them places the overall centre of
            // pressure where balance wants it.
            V3 pd = flat(xi) + flat(xi - (aim + lean_bias)) * 1.5;
            V3 near;
            if (m && polygon_distance(hull, m, pd, &near) > -0.005) pd = flat(near);
            V3 p_i[2];
            for (int s = 0; s < 2; ++s) {
                V3 o[4], hs[4];
                foot_outline(s, o);
                int nh = hull_2d(o, 4, hs);
                p_i[s] = pd;
                if (polygon_distance(hs, nh, pd, &near) > -0.005) p_i[s] = flat(near);
            }
            V3 d = p_i[1] - p_i[0];
            double w1 = clamp(dot(pd - p_i[0], d) / max2(dot(d, d), 1e-6), 0, 1);
            double carried = h.mass() - legs_mass(0) - legs_mass(1);
            double ay = (stand_h - pel.x.y) * 80 - pel.v.y * 14;
            double fv = carried * (gravity + ay);
            V3 e = qlog(Qy * conj(pel.q));
            V3 T = e * 500 - pel.w * 40;
            for (int s = 0; s < 2; ++s) {
                double w = s ? w1 : 1 - w1;
                V3 dir = flat(com - p_i[s]) / max2(com.y, 0.4) + up;
                stance_leg(s, pel.x, Qy, 0.12);
                stance_push(s, dir * (fv * w), T * w);
            }
        }
        trunk(0.06, 0.9);
        arms(in.arm_stiffness);
        break;
    }
    case Mode::Step:
    case Mode::Kneel: {
        if (mode == Mode::Kneel && swing < 0) {
            // ---- Down on one knee, or up from it. -------------------------
            double goal = in.kneel ? 1 : 0;
            kneel_depth = move_to(kneel_depth, goal, dt / 0.9);
            double k = smoothstep(kneel_depth);
            double H = lerp(stand_h, 0.54, k);
            V3 aim = m ? hull_centre : sole(h, 0);
            target_point = aim;
            V3 P = pelvis_goal(aim, 1.0, H);
            Q Qp = Qy;
            stance_leg(0, P, Qp, 1.0);
            // The back leg folds toward a kneel: knee on the floor, toes
            // turned under.
            V3 hip = P + rotate(Qp, h.plan.anchor_parent(thigh(1)));
            Leg L = leg_ik(h, hip, h.joint_world(foot(1)), yaw_q(foot_yaw(h, 1)));
            V3 ik_hip = joint_angles_of(conj(Qp) * L.thigh, h.j(thigh(1)).def.twist);
            V3 ik_knee = joint_angles_of(conj(L.thigh) * L.shin, h.j(shin(1)).def.twist);
            drive_angles(h, thigh(1), vlerp(ik_hip, {0.05, 0, -0.05}, k), 1.0);
            drive_angles(h, shin(1), vlerp(ik_knee, {-1.75, 0, 0}, k), 1.0);
            drive_angles(h, foot(1), vlerp({0, 0, 0}, {-0.45, 0, 0}, k), 0.8);
            drive_angles(h, toes(1), vlerp({0, 0, 0}, {0.9, 0, 0}, k), 0.6);
            trunk(0.05, 0.9);
            arms(in.arm_stiffness);
            if (!in.kneel && kneel_depth <= 0 && time_in_mode > 0.2) {
                // Bring the back foot up beside the front one.
                begin_step(1, false, 0.45);
                swing_target = sole(h, 0) - right * 0.2 + fwd * 0.02;
                stage = 9;  // Ends in Stand.
                mode = Mode::Kneel;
            }
            break;
        }
        // ---- A step. -------------------------------------------------------
        phase_t += dt;
        double ph = phase_t / step_T;
        int st = 1 - swing;
        double side_sign = swing == 0 ? 1 : -1;
        V3 s_c = sole(h, st);
        bool fixed = mode == Mode::Kneel;
        if (!fixed && ph < 0.85) {
            // Where the capture point will be when the foot is down (a
            // little after the nominal end: the foot settles), and past it,
            // so the new stance can push it back.
            double Trem = max2(step_T - phase_t, 0.06) + 0.05;
            V3 xi_land = s_c + (xi - s_c) * dexp(omega0 * Trem);
            V3 tgt = xi_land;
            if (recovery) {
                tgt += normalize(flat(xi_land - s_c), fwd) * 0.08;
            } else {
                tgt -= flat(in.move) * (step_T / (dexp(omega0 * step_T) - 1));
                tgt += right * (side_sign * 0.04);
            }
            V3 rel = flat(tgt - s_c);
            double lat = clamp(dot(rel, right) * side_sign, 0.15, 0.5);
            double fw = clamp(dot(rel, fwd), -0.55, 0.65);
            swing_target = s_c + right * (side_sign * lat) + fwd * fw;
            swing_yaw = yaw;
        }
        double sm = smoothstep(min2(1, ph * 1.15));
        V3 at = swing_start + (swing_target - swing_start) * sm;
        double fy = swing_yaw_start + wrap_angle(swing_yaw - swing_yaw_start) * sm;
        // Up quickly, along, and down softly: the foot is set down, not
        // driven into the floor.
        double lift = ph < 0.9 ? 0.09 * dsin(pi * dsqrt(min2(ph / 0.9, 1))) : -0.025 * min2(1, (ph - 0.9) / 0.2);
        Q fq = yaw_q(fy);
        V3 ankle = at + rotate(fq, ankle_from_sole(h.plan, swing)) + up * lift;
        target_point = swing_target;
        {
            V3 F, T;
            V3 outline[4], hs[4];
            foot_outline(st, outline);
            int nh = hull_2d(outline, 4, hs);
            pelvis_wrench(recovery ? s_c : flat(xi), recovery ? 1.0 : 0.0, hs, nh, stand_h, h.mass() - legs_mass(st), F, T);
            stance_leg(st, pel.x, Qy, 0.12);
            stance_push(st, F, T);
        }
        // The swinging leg aims from where the pelvis really is, so the foot
        // goes to its place on the floor however the trunk is tipped.
        leg_to(swing, pel.x, pel.q, ankle, fq, ph < 0.8 ? 0.85 : 0.45, dt);
        trunk(0.06, 0.9);
        arms(in.arm_stiffness);
        bool near = len(sole(h, swing) - swing_target) < 0.08;
        bool landed = (ph > 0.75 || (ph > 0.4 && near)) && h.foot_load(swing) > 0.12 * weight;
        if (landed || ph > 1.6) {
            last_swing = swing;
            swing = -1;
            ++steps;
            lean_bias = {};
            if (mode == Mode::Kneel && stage != 9) {
                time_in_mode = 0;  // Now lower onto the knee.
            } else {
                set_mode(Mode::Stand);
            }
        }
        break;
    }
    case Mode::Fall: {
        // Soften, bend the knees, put the hands out toward the floor and keep
        // the head off it.
        for (int s = 0; s < 2; ++s) {
            drive_angles(h, thigh(s), {0.7, 0, 0}, 0.35);
            drive_angles(h, shin(s), {-1.1, 0, 0}, 0.35);
            drive_angles(h, foot(s), {0, 0, 0}, 0.3);
            drive_angles(h, toes(s), {0, 0, 0}, 0.2);
        }
        drive_angles(h, Abdomen, {-0.25, 0, 0}, 0.4);
        drive_angles(h, Thorax, {-0.2, 0, 0}, 0.4);
        drive_angles(h, Neck, {-0.35, 0, 0}, 0.6);
        drive_angles(h, Head, {-0.2, 0, 0}, 0.6);
        pose_arms(h, brace_arm, brace_arm, 0.4);
        bool caught = loaded[0] && loaded[1] && tilt < 20 * deg && pel.x.y > 0.78 && margin < 0;
        if (caught && time_in_mode > 0.2) { set_mode(Mode::Stand); break; }
        if (time_in_mode > 0.5 && len(com_vel) < 0.35 && com.y < 0.6) set_mode(Mode::Down);
        break;
    }
    case Mode::Down: {
        for (int s = 0; s < 2; ++s) {
            drive_angles(h, thigh(s), {0.3, 0, 0.05}, 0.15);
            drive_angles(h, shin(s), {-0.4, 0, 0}, 0.15);
            drive_angles(h, foot(s), {-0.2, 0, 0}, 0.1);
            drive_angles(h, toes(s), {0, 0, 0}, 0.1);
        }
        drive_angles(h, Abdomen, {0, 0, 0}, 0.2);
        drive_angles(h, Thorax, {0, 0, 0}, 0.2);
        drive_angles(h, Neck, {-0.1, 0, 0}, 0.3);
        drive_angles(h, Head, {0, 0, 0}, 0.3);
        pose_arms(h, slack_arm, slack_arm, 0.15);
        if (in.rise && time_in_mode > 1.0) set_mode(Mode::Rise);
        break;
    }
    case Mode::Rise: {
        // Getting up: roll onto the front, come up to hands and knees, bring
        // one foot forward, push up onto it and rise from the kneel.
        V3 belly = rotate(tho.q, {0, 0, -1});  // Where the chest faces.
        const double st = 0.7;
        if (stage == 0) {
            // Roll over if lying on the back: twist and swing a leg across.
            if (belly.y < -0.3 && time_in_mode > 0.3) { stage = 1; time_in_mode = 0; break; }
            V3 across = rotate(tho.q, {1, 0, 0});
            int side = across.y > 0 ? 0 : 1;  // Roll toward the lower side.
            double sg = side == 0 ? 1 : -1;
            drive_angles(h, Abdomen, {-0.3, 0.25 * sg, 0}, st);
            drive_angles(h, Thorax, {-0.2, 0.5 * sg, 0}, st);
            drive_angles(h, thigh(1 - side), mirror_angles({1.2, 0.3, -0.4}, 1 - side), st);
            drive_angles(h, shin(1 - side), {-1.2, 0, 0}, st);
            drive_angles(h, thigh(side), mirror_angles({0.4, 0, 0}, side), st);
            drive_angles(h, shin(side), {-0.6, 0, 0}, st);
            V3 reach[8] = {{0, 0, 0}, {1.6, 0, -0.5}, {0.2, 0, 0}, {0, 0, 0}, {0, 0, -0.2}, {0, 0, -0.2}, {0, 0, 0}, {0, 0, 0}};
            for (int k = 0; k < 8; ++k) {
                drive_angles(h, arm_segs[1 - side][k], mirror_angles(reach[k], 1 - side), st);
                drive_angles(h, arm_segs[side][k], mirror_angles(slack_arm[k], side), 0.3);
            }
            drive_angles(h, Neck, {-0.4, 0.3 * sg, 0}, 0.6);
            drive_angles(h, Head, {-0.2, 0, 0}, 0.6);
            if (time_in_mode > 3.0) time_in_mode = 0;  // Try again.
            if (belly.y < 0.3 && time_in_mode > 0.2) { stage = 1; time_in_mode = 0; }
            break;
        }
        if (stage == 1) {
            // Hands and knees.
            for (int s = 0; s < 2; ++s) {
                drive_angles(h, thigh(s), mirror_angles({1.6, 0, 0.08}, s), st);
                drive_angles(h, shin(s), {-2.1, 0, 0}, st);
                drive_angles(h, foot(s), {-0.6, 0, 0}, 0.5);
                drive_angles(h, toes(s), {0.6, 0, 0}, 0.4);
                V3 push[8] = {{0, 0, 0}, {1.35, 0, 0.1}, {0.15, 0, 0}, {0, 0, 0.9}, {0, 0, 0.2}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
                for (int k = 0; k < 8; ++k) drive_angles(h, arm_segs[s][k], mirror_angles(push[k], s), st);
            }
            drive_angles(h, Abdomen, {0, 0, 0}, st);
            drive_angles(h, Thorax, {0, 0, 0}, st);
            drive_angles(h, Neck, {0.4, 0, 0}, 0.6);
            drive_angles(h, Head, {0.3, 0, 0}, 0.6);
            bool on_all_fours = h.floor_force(HandR) + h.floor_force(HandL) > 0.15 * weight &&
                                h.floor_force(ShinR) + h.floor_force(ShinL) > 0.2 * weight;
            if (on_all_fours && time_in_mode > 0.8) { stage = 2; time_in_mode = 0; }
            if (time_in_mode > 4.0) { stage = 0; time_in_mode = 0; }
            break;
        }
        if (stage == 2) {
            // Right foot forward under the body, left knee stays down.
            drive_angles(h, thigh(0), {2.0, 0, 0.1}, 0.9);
            drive_angles(h, shin(0), {-2.0, 0, 0}, 0.9);
            drive_angles(h, foot(0), {0.2, 0, 0}, 0.6);
            drive_angles(h, thigh(1), mirror_angles({1.5, 0, 0.08}, 1), st);
            drive_angles(h, shin(1), {-2.1, 0, 0}, st);
            drive_angles(h, foot(1), {-0.6, 0, 0}, 0.5);
            drive_angles(h, toes(1), {0.8, 0, 0}, 0.4);
            if (time_in_mode > 0.7) { stage = 3; time_in_mode = 0; }
            break;
        }
        // Stage 3: push the trunk up over the front foot, then hand over to
        // the kneel, rising.
        double k = smoothstep(time_in_mode / 1.0);
        drive_angles(h, thigh(0), vlerp({2.0, 0, 0.1}, {1.4, 0, 0.1}, k), 1.0);
        drive_angles(h, shin(0), vlerp({-2.0, 0, 0}, {-1.6, 0, 0}, k), 1.0);
        drive_angles(h, thigh(1), vlerp({1.5, 0, -0.08}, {0.05, 0, -0.05}, k), 1.0);
        drive_angles(h, shin(1), vlerp({-2.1, 0, 0}, {-1.75, 0, 0}, k), 1.0);
        Q Qt = Qy;
        drive_rel(h, Abdomen, conj(pel.q) * qslerp(pel.q, Qt, 0.5), 0.9);
        drive_rel(h, Thorax, conj(h.b(Abdomen).q) * Qt, 0.9);
        pose_arms(h, brace_arm, brace_arm, 0.5);
        if (time_in_mode > 1.2) {
            set_mode(Mode::Kneel);
            swing = -1;
            kneel_depth = 1;
            stage = 0;
        }
        break;
    }
    }
}

}  // namespace misura
