#include "control.hpp"

namespace misura {
namespace {

constexpr double gravity = 9.81;
// The part of the sole that can carry the centre of pressure, from the sole
// centre: the rails under the foot run from the heel to the ball; the toes
// beyond, on a weak joint, add only a little.
constexpr double foot_heel = 0.09, foot_toe = -0.11;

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
    pending = -1;
    settle_step = false;
    crossover = false;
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
    // Standing, a foot that is down counts though it carries nothing for a
    // moment or rocks a little off the floor: it is there to be pushed on.
    if (mode == Mode::Stand)
        for (int s = 0; s < 2; ++s) {
            double low = 1e9;
            for (int sg : {foot(s), toes(s)})
                for (const auto& c : h.b(sg).shapes)
                    for (const V3* e : {&c.a, &c.b}) low = min2(low, h.b(sg).point(*e).y - c.r);
            if (low < 0.03) bearing[s] = true;
        }
    V3 pts[128], hull[128];
    int n = 0;
    for (int s = 0; s < 2; ++s) {
        if (!bearing[s]) continue;
        Q fq = yaw_q(foot_yaw(h, s));
        V3 c = sole(h, s);
        const double sx = s ? -1 : 1;
        const V3 corners[4] = {{-0.03 * sx, 0, foot_heel}, {0.03 * sx, 0, foot_heel}, {-0.04 * sx, 0, foot_toe}, {0.04 * sx, 0, foot_toe}};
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
    // Where a foot's ankle is when that foot is flat on the floor where it
    // stands.
    auto floor_ankle = [&](int side) {
        Q fq = yaw_q(foot_yaw(h, side));
        return sole(h, side) + rotate(fq, ankle_from_sole(h.plan, side));
    };
    auto stance_leg = [&](int side, V3 pelvis_at, const Q& pelvis_q, double stiff) {
        Q fq = yaw_q(foot_yaw(h, side));
        leg_to(side, pelvis_at, pelvis_q, floor_ankle(side), fq, stiff);
    };
    // Stance legs push on the pelvis with a wanted force and torque (a
    // "virtual" wrench), turned into hip, knee and ankle torques through the
    // leg's geometry (Jacobian transpose): each joint gives the moment of
    // that wrench about itself. A light posture servo keeps the leg's shape.
    auto clear_ff = [&]() {
        for (int i = 1; i < seg_count; ++i) h.j(i).drive.torque_ff = {};
    };
    // The floor's push on a stance foot, F acting at its centre of pressure
    // p, is passed up the leg: each joint holds the moment of that push and
    // of the weight of the leg below it (a static Jacobian transpose from
    // the floor). A turning moment about the vertical is held by the sole's
    // grip and passes up as it is.
    auto stance_push = [&](int side, V3 p, V3 F, double yaw_moment) {
        const int chain[4] = {thigh(side), shin(side), foot(side), toes(side)};
        for (int k = 0; k < 3; ++k) {
            V3 pj = h.joint_world(chain[k]);
            V3 mo = cross(p - pj, F) + up * yaw_moment;
            for (int d = k; d < 4; ++d) {
                const Body& bd = h.b(chain[d]);
                mo += cross(bd.x - pj, V3{0, -gravity * bd.mass(), 0});
            }
            h.j(chain[k]).drive.torque_ff = mo * -1.0;
        }
    };
    // The whole push of the floor wanted under a centre of pressure p: up,
    // to hold the pelvis's height; out from p through the centre of mass
    // (the linear inverted pendulum); and a little sideways to turn the body
    // upright about its centre of mass (the hip strategy), since a moment
    // asked of a foot directly would only roll it onto an edge.
    auto floor_push = [&](V3 p, double height, double& yaw_moment) {
        double ay = (height - pel.x.y) * 80 - pel.v.y * 14;
        double fv = h.mass() * max2(gravity + ay, 0.0);
        double z = max2(com.y - p.y, 0.4);
        V3 fh = flat(com - p) * (fv / z);
        V3 e = qlog(Qy * conj(pel.q));
        V3 T = e * 500 - pel.w * 40;
        fh += V3{T.z / z, 0, -T.x / z};
        double lim = 0.7 * fv;
        if (len(fh) > lim) fh = fh * (lim / len(fh));
        yaw_moment = T.y;
        return fh + up * fv;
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
        const V3 corners[4] = {{-0.03 * sx, 0, foot_heel}, {0.03 * sx, 0, foot_heel}, {-0.04 * sx, 0, foot_toe}, {0.04 * sx, 0, foot_toe}};
        for (int i = 0; i < 4; ++i) out[i] = c + rotate(fq, corners[i]);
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
        step_T0 = T;
        swing_start = sole(h, side);
        swing_target = swing_start;
        swing_pos = swing_start;
        swing_vel = {};
        swing_yaw_start = foot_yaw(h, side);
        swing_yaw = yaw;
        set_mode(Mode::Step);
    };
    // A foot's outline drawn in by a margin: where its centre of pressure
    // can be put without the foot rolling onto an edge.
    auto foot_core = [&](int side, double side_in, double ends_in, V3* out) {
        Q fq = yaw_q(foot_yaw(h, side));
        V3 c = sole(h, side);
        const double sx = side ? -1 : 1;
        double hx = max2(0.03 - side_in, 0.004), tx = max2(0.04 - side_in, 0.004);
        double hz = foot_heel - ends_in, tz = foot_toe + ends_in;
        const V3 k[4] = {{-hx * sx, 0, hz}, {hx * sx, 0, hz}, {-tx * sx, 0, tz}, {tx * sx, 0, tz}};
        V3 o[4];
        for (int i = 0; i < 4; ++i) o[i] = c + rotate(fq, k[i]);
        return hull_2d(o, 4, out);
    };
    auto inside = [&](const V3* poly, int np, V3 p) {
        V3 near;
        if (np > 0 && polygon_distance(poly, np, p, &near) > 0) return flat(near);
        return flat(p);
    };
    // How high the pelvis can be with a foot's ankle at a point: the leg
    // straight but not locked.
    auto reach_height = [&](int side, V3 ankle) {
        V3 hip = h.joint_world(thigh(side));
        double L = 0.97 * (h.plan.thigh_len + h.plan.shin_len);
        double d = len(flat(hip - ankle));
        double up_ = d < L ? dsqrt(L * L - d * d) : 0;
        return ankle.y + up_ + (pel.x.y - hip.y);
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
        double share0 = h.foot_load(0) / max2(h.foot_load(0) + h.foot_load(1), 1.0);
        // Step when the capture point reaches the edge of the support: the
        // centre of pressure can no longer get past it to bring it back.
        if (margin > -0.01 && (loaded[0] || loaded[1]) && time_in_mode > 0.02) {
            // Which foot: the one whose stepping leaves the capture point
            // least far outside the other foot (that is how fast it will run
            // away while the step is made), not across the stance foot unless
            // that is much the better step (then it is a crossover), and the
            // lighter foot when it makes little difference.
            double best = 1e9;
            int side = 0;
            bool crossing = false;
            for (int s = 0; s < 2; ++s) {
                V3 core[8];
                int nc = foot_core(1 - s, 0.012, 0.03, core);
                V3 p = inside(core, nc, xi);
                double d = len(flat(xi) - p);
                V3 xT = p + flat(xi - p) * dexp(omega0 * 0.3);
                double sgs = s == 0 ? 1 : -1;
                double lat = dot(xT - sole(h, 1 - s), right) * sgs;
                double share = s ? 1 - share0 : share0;
                double c = d + 0.05 * share + 0.6 * max2(0, 0.1 - lat);
                double cc = d + 0.05 * share + 0.06;  // As a crossover.
                bool cr = lat < 0.0 && cc < c;
                if (cr) c = cc;
                if (c < best) { best = c; side = s; crossing = cr; }
            }
            pending = -1;
            begin_step(side, true, 0.34);
            settle_step = false;
            crossover = crossing;
            break;
        }
        // Steps that are not urgent (to start walking, to tidy the stance)
        // wait for the weight to come off the foot: the capture point is
        // brought over the other foot first, and only then is it lifted.
        if (pending < 0 && speed > 0.1 && time_in_mode > 0.04) {
            int side = 1 - last_swing;
            // Start with the foot on the side we are going, if sideways.
            if (steps == 0 || time_in_mode > 0.5) {
                double lat = dot(mv, right);
                if (absd(lat) > 0.5 * speed) side = lat > 0 ? 0 : 1;
                else side = share0 < 0.5 ? 0 : 1;
            }
            pending = side;
            pend_t = 0;
            pend_walk = true;
        }
        // Tidying: after recovery steps a stance that is too wide, too long
        // or turned away from the heading is put right, one foot at a time,
        // the lighter first.
        {
            V3 d = sole(h, 0) - sole(h, 1);
            double wide = dot(d, right), longi = absd(dot(d, fwd));
            bool odd = wide > 0.34 || wide < 0.1 || longi > 0.28 || align > 0.5;
            idle[0] = odd ? idle[0] + dt : 0;
            bool slow = len(flat(com_vel)) < 0.2;
            if (pending < 0 && speed <= 0.1 && slow && idle[0] > 0.4) {
                idle[0] = 0;
                pending = share0 < 0.5 ? 0 : 1;
                pend_t = 0;
                pend_walk = false;
            }
        }
        if (pending >= 0) {
            pend_t += dt;
            int ps = 1 - pending;
            V3 core[8];
            int nc = foot_core(ps, 0.01, 0.03, core);
            double off = polygon_distance(core, nc, xi);
            double share = pending ? 1 - share0 : share0;
            bool ready = share < 0.1 && (pend_walk || off < 0.02);
            if (ready) {
                int side = pending;
                bool walk_step = pend_walk;
                pending = -1;
                begin_step(side, false, 0.4);
                settle_step = !walk_step;
                crossover = false;
                break;
            }
            if (pend_t > (pend_walk ? 0.5 : 0.8) || (pend_walk && speed <= 0.1)) pending = -1;
        }
        // Aim the capture point at the middle of the stance.
        // Both feet count while they are on the floor, loaded or not: aiming
        // at the loaded one alone flips the aim each time the light foot
        // drops below a threshold, and the weight rocks from foot to foot.
        V3 mid = bearing[0] && bearing[1] ? (sole(h, 0) + sole(h, 1)) * 0.5 : (bearing[0] ? sole(h, 0) : sole(h, 1));
        if (!bearing[0] && !bearing[1]) mid = hull_centre;
        V3 aim = pending >= 0 ? sole(h, 1 - pending) : mid;
        // Integral action: a steady load (a guard held forward, a lean)
        // needs a steady ankle torque, which a pure proportional law would
        // pay for with a steady error.
        if (pending < 0) lean_bias = clamp_len(lean_bias + flat(aim - xi) * (0.8 * dt), 0.08);
        target_point = aim;
        {
            // Each leg pushes along the line from its own centre of pressure
            // to the centre of mass, so no foot is asked to slide; how the
            // weight is shared between them places the overall centre of
            // pressure where balance wants it.
            V3 pd = flat(xi) + flat(xi - (aim + lean_bias)) * 1.5;
            V3 near;
            if (m && polygon_distance(hull, m, pd, &near) > -0.005) pd = flat(near);
            cop_des = pd;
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
            double H = stand_h;
            for (int s = 0; s < 2; ++s) H = min2(H, reach_height(s, floor_ankle(s)));
            for (int s = 0; s < 2; ++s) {
                double w = s ? w1 : 1 - w1;
                double ym;
                V3 F = floor_push(p_i[s], H, ym);
                stance_leg(s, pel.x, pel.q, 0.12);
                stance_push(s, p_i[s], F * w, ym * w);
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
        // The divergent component of motion (the capture point) runs away
        // from the stance foot's centre of pressure, xi' = omega (xi - p), so
        // where it will be when the swinging foot lands is known in closed
        // form. Each tick the landing spot and the time left are chosen from
        // that (Englsberger et al.; Khadiv et al., step timing adaptation):
        // the foot goes where the capture point will be, a little past it so
        // the new stance can bring it back, or, when walking, short of it by
        // the offset that keeps a steady gait. If that spot is out of reach,
        // the step is made sooner, when the capture point has gone less far.
        phase_t += dt;
        int st = 1 - swing;
        double sg = swing == 0 ? 1 : -1;
        V3 s_c = sole(h, st);
        bool fixed = mode == Mode::Kneel;
        V3 core[8];
        int nc = foot_core(st, 0.012, 0.03, core);
        V3 p_st = inside(core, nc, xi);
        cop_des = p_st;
        V3 mv = flat(in.move);
        bool walking = len(mv) > 0.1 && !recovery;
        const Q Qs = yaw_q(foot_yaw(h, st));
        const V3 s_right = rotate(Qs, {1, 0, 0}), s_fwd = rotate(Qs, {0, 0, -1});
        auto plan_at = [&](double Tr, double& cost) {
            V3 xT = p_st + flat(xi - p_st) * dexp(omega0 * Tr);
            V3 u;
            if (settle_step && len(flat(xT - p_st)) < 0.1) {
                // Tidying, while the capture point stays over the stance:
                // beside the other foot, square to the heading.
                u = s_c + right * (sg * 0.19);
            } else if (walking) {
                double Tn = 0.4, E = dexp(omega0 * Tn);
                u = xT - mv * (Tn / (E - 1)) + right * (sg * 0.18 / (1 + E));
            } else {
                V3 out = flat(xT - p_st);
                u = xT + normalize(out, right * sg) * min2(0.06, 0.25 * len(out));
            }
            V3 rel = u - s_c;
            double lat = dot(rel, s_right) * sg, fw = dot(rel, s_fwd);
            double latc = clamp(lat, 0.14, 0.55), fwc = clamp(fw, -0.42, 0.62);
            if (crossover) {
                // Past the stance foot, in front of it or behind it, clear of it.
                latc = clamp(lat, -0.3, -0.02);
                fwc = fw >= -0.05 ? clamp(fw, 0.17, 0.55) : clamp(fw, -0.4, -0.2);
            }
            double r = dsqrt(latc * latc + fwc * fwc);
            if (r > 0.68) { latc *= 0.68 / r; fwc *= 0.68 / r; }
            V3 uc = s_c + s_right * (sg * latc) + s_fwd * fwc;
            double travel = len(uc - swing_pos) - (3.2 * Tr + 0.04);
            cost = len(u - uc) + max2(0, travel);
            return uc;
        };
        if (!fixed && phase_t < step_T - 0.04) {
            double Tmin = max2(0.22 - phase_t, 0.04);
            double Tr0 = max2(step_T - phase_t, Tmin);
            double best_c;
            V3 best_u = plan_at(Tr0, best_c);
            double best_T = Tr0;
            if (best_c > 0.01 && Tr0 > Tmin) {
                for (int i = 1; i <= 10; ++i) {
                    double Tr = Tr0 + (Tmin - Tr0) * i / 10.0, c;
                    V3 u = plan_at(Tr, c);
                    if (c < best_c - 0.005) { best_c = c; best_u = u; best_T = Tr; }
                }
            }
            step_T = phase_t + best_T;
            swing_target = best_u;
            swing_yaw = yaw;
        }
        double ph = phase_t / step_T;
        // The sole's path over the floor: lift first, then travel so as to
        // arrive with the time left (a time-to-go law that is re-aimed each
        // tick as the target moves).
        {
            double tau = step_T - phase_t;
            V3 acc{};
            if (ph > 0.08) {
                if (tau > 0.03) acc = (swing_target - swing_pos) * (6 / (tau * tau)) - swing_vel * (4 / tau);
                else acc = (swing_target - swing_pos) * 900 - swing_vel * 60;
            } else {
                acc = swing_vel * -30;
            }
            acc = clamp_len(flat(acc), 70);
            swing_vel += acc * dt;
            swing_pos += swing_vel * dt;
            swing_pos.y = 0;
        }
        double fy = swing_yaw_start + wrap_angle(swing_yaw - swing_yaw_start) * smoothstep(min2(1, ph * 1.2));
        // Up quickly, along, and down softly: the foot is set down, not
        // driven into the floor.
        double lift = ph < 0.88 ? 0.075 * dsin(pi * dsqrt(min2(ph / 0.88, 1))) : -0.05 * min2(1, (ph - 0.88) / 0.15);
        // Kept clear of the floor until it is nearly over its spot: a foot
        // set down short of it is a step wasted.
        double to_go = len(swing_target - sole(h, swing));
        if (ph > 0.1 && ph < 1.0) lift = max2(lift, min2(0.07, 0.5 * (to_go - 0.02)));
        Q fq = yaw_q(fy);
        V3 ankle = swing_pos + rotate(fq, ankle_from_sole(h.plan, swing)) + up * lift;
        target_point = swing_target;
        {
            V3 a_t = swing_target + rotate(fq, ankle_from_sole(h.plan, swing));
            double H = min2(stand_h, min2(reach_height(swing, a_t), reach_height(st, floor_ankle(st))));
            H = max2(H, stand_h - 0.16);
            double ym;
            V3 F = floor_push(p_st, H, ym);
            stance_leg(st, pel.x, pel.q, 0.12);
            stance_push(st, p_st, F, ym);
        }
        // The swinging leg aims from where the pelvis really is, so the foot
        // goes to its place on the floor however the trunk is tipped.
        leg_to(swing, pel.x, pel.q, ankle, fq, ph < 0.8 ? 0.85 : 0.45, dt);
        trunk(0.06, 0.9);
        arms(in.arm_stiffness);
        double fl = h.foot_load(swing);
        bool near = to_go < 0.06;
        bool landed = (ph > 0.5 && near && fl > 0.12 * weight) || (ph > 0.9 && fl > 0.15 * weight);
        if (landed || phase_t > step_T + 0.25) {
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
