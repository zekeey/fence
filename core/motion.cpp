#include "motion.hpp"

namespace misura {
namespace {

// The stance: the sword foot ahead and straight, the other behind and turned
// out. In his own frame: right, back; and the turn, + to the left.
constexpr V3 stance[2] = {{0.10, 0, -0.17}, {-0.11, 0, 0.21}};
constexpr double turned_out[2] = {-0.05, 0.62};
constexpr double soft_knees = 0.055;    // How much lower than upright he stands on guard, m.

const V3 closed_hand[4] = {{0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}};
// The hand with no sword: drawn back out of the way, open; and both arms of a man without one, ready before him.
const V3 idle_arm[8] = {{0, 0, 0}, {-0.15, 0.4, 0.45}, {1.25, 0.4, 0}, {0, 0, -0.1}, {0, 0, -0.45}, {0, 0, -0.35}, {0.1, 0, -0.2}, {0, 0, -0.2}};
const V3 bare_arm[8] = {{0, 0, 0}, {0.75, 0.25, 0.25}, {1.25, 0.3, 0}, {0, 0, -0.1}, {0, 0, -0.5}, {0, 0, -0.4}, {0.1, 0, -0.2}, {0, 0, -0.2}};

V3 mirror(const V3& v) { return {-v.x, v.y, v.z}; }
V3 mirror_bend(const V3& a) { return {a.x, -a.y, -a.z}; }
Q mirror(const Q& q) { return {q.w, q.x, -q.y, -q.z}; }
double ease(double from, double to, double per_second, double dt) { return from + (to - from) * (1 - dexp(-per_second * dt)); }

// Toward `to` without overshooting, and without a jerk at the start: a spring damped just enough.
void spring(double& x, double& v, double to, double stiff, double dt) {
    v += ((to - x) * stiff - 2 * v) * stiff * dt;
    x += v * dt;
}

// A limb of two bones from `a` to `b`, bending toward `bend`: where the joint between them comes.
V3 bent(const V3& a, const V3& b, double l1, double l2, const V3& bend) {
    const V3 to = b - a;
    const double D = clamp(len(to), absd(l1 - l2) + 1e-4, l1 + l2 - 1e-4);
    const V3 d = normalize(to, -up), side = normalize(bend - d * dot(bend, d), {0, 0, -1});
    const double x = (l1 * l1 + D * D - l2 * l2) / (2 * D);
    return a + d * x + side * dsqrt(max2(0, l1 * l1 - x * x));
}
// A bone hanging from `top` to `bottom`, its front toward `front`.
Q hangs(const V3& top, const V3& bottom, const V3& front) {
    const V3 y = normalize(top - bottom), x = normalize(cross(front, y), {1, 0, 0});
    return from_axes(x, y, cross(x, y));
}

// The arm, and in two hands both, as they can best take a drawn place, near a posture they come from.
ArmPose take(const BodyPlan& plan, Sword kind, const SwordPose& p, const ArmPose* near, double* off, int most = 60, double stay = 0.05) {
    const SwordDef& d = sword_def(kind);
    const V3 fist{-0.030, -0.028, 0};
    // (The chest is turned; the place is told as if it were not.)
    const Q chest = conj(yaw_q(p.turn));
    const V3 want = rotate(chest, p.at);
    const bool two_edged = d.curve == 0;
    ArmPose best;
    double least = 1e9;
    Rng rng(20 + static_cast<int>(kind));
    for (int tries = 0; tries < most; ++tries) {
        ArmPose now;
        now.tip = 0.24 * (tries % 6) - 0.1;
        const Q nominal = now.in_hand(kind);
        const V3 axis = rotate(nominal, axis_y);
        now.turn = p.turn;
        if (tries < 12 && near) for (int k = 0; k < 4; ++k) now.a[k] = near->a[k];
        else {
            now.a[0] = {0, rng.range(-0.1, 0.2), rng.range(-0.1, 0.2)};
            now.a[1] = {rng.range(-0.4, 2.2), rng.range(-1, 1), rng.range(-0.2, 1.3)};
            now.a[2] = {rng.range(0.2, 2.2), rng.range(-1.2, 1.2), 0};
            now.a[3] = {rng.range(-0.6, 0.6), 0, rng.range(-0.3, 0.3)};
        }
        const Q turn = chest * p.rotation() * conj(nominal);
        V3 at;
        Q hand_q;
        arm_reach(plan, fist, want, turn, axis, 0.03, now.a, 26, &at, &hand_q);
        // The rest of the way to the edge the fingers roll it; either edge will do, if there are two.
        const Q asked = chest * p.rotation();
        const Q left_over = conj(hand_q * nominal) * asked;
        double by = wrap_angle(2 * datan2(left_over.y, left_over.w));
        if (two_edged && absd(by) > half_pi) by = wrap_angle(by + pi);
        now.roll = clamp(by, -0.8, 0.8);
        const Q sword = hand_q * now.in_hand(kind);
        const double miss = len(at - want), aim = dacos(clamp(dot(rotate(sword, axis_y), rotate(asked, axis_y)), -1, 1));
        const double rolled = absd(by - now.roll);
        double cost = 6 * miss + aim + 0.30 * rolled + 0.10 * absd(now.tip) + 0.05 * absd(now.roll);
        if (near) for (int k = 0; k < 4; ++k) cost += stay * len(now.a[k] - near->a[k]);
        cost += 0.10 * max2(0, now.a[1].z - 0.7) + 0.05 * absd(now.a[1].y);   // Elbows in.
        if (d.off != 0) {
            // The other hand should be able to come along.
            V3 a[4] = {{0, 0, 0.05}, {0.6, 0.1, 0.2}, {1.0, 0.1, 0}, {-0.1, 0, 0}};
            const V3 there = at + rotate(sword, V3{0, d.off - d.lead, 0});
            cost += 2.0 * min2(0.2, arm_reach(plan, fist, mirror(there), mirror(sword * conj(ArmPose{}.in_hand(kind))), mirror(rotate(ArmPose{}.in_hand(kind), axis_y)), 0, a, 14));
        }
        if (cost < least) { least = cost; best = now; if (off) *off = miss + 0.3 * aim; }
    }
    return best;
}

Drawn work_out(Sword kind) {
    const BodyPlan plan = make_body_plan();
    Drawn d;
    auto on = [&](const SwordPose& p, const ArmPose* near) {
        double off = 0;
        const ArmPose a = take(plan, kind, p, near, &off);
        d.worst = max2(d.worst, off);
        return a;
    };
    const Sword same = kind == Sword::Great ? Sword::Great : Sword::Long;
    d.guard[0] = on(guard_pose(Guard::Middle, same), nullptr);
    for (int g = 1; g < guard_count; ++g) d.guard[g] = on(guard_pose(static_cast<Guard>(g), same), &d.guard[0]);
    auto swing = [&](const Stroke& s) {
        Swing w;
        w.through = on(s.through, &d.guard[0]);
        w.from = on(s.from, &w.through);
        w.to = on(s.to, &w.through);
        return w;
    };
    for (int c = 0; c < cut_count; ++c) d.cut[c] = swing(drawn_stroke(static_cast<Cut>(c)));
    d.lunge = swing(drawn_lunge());
    for (int c = 0; c < cut_count; ++c) d.parry[c] = on(drawn_parry(static_cast<Cut>(c)), &d.guard[0]);
    // The grids, from the middle outward, each place near the last, so that the arm never leaps between two.
    const double L = sword_def(kind).blade - sword_def(kind).lead;
    auto grid = [&](int w, int h, auto pose, auto at, const ArmPose& start) {
        const int cw = w / 2, ch = h / 2;
        for (int ring = 0; ring <= max2(cw, ch); ++ring)
            for (int i = 0; i < w; ++i)
                for (int j = 0; j < h; ++j) {
                    const int di = i > cw ? i - cw : cw - i, dj = j > ch ? j - ch : ch - j;
                    if ((di > dj ? di : dj) != ring) continue;
                    const ArmPose* near = &start;
                    if (ring) near = &at(i > cw && di == ring ? i - 1 : i < cw && di == ring ? i + 1 : i, j > ch && dj == ring ? j - 1 : j < ch && dj == ring ? j + 1 : j);
                    double off;
                    at(i, j) = take(plan, kind, pose(i, j), near, &off, 18, 0.04);
                }
    };
    grid(Drawn::wide, Drawn::high, [&](int i, int j) {
        const double x = lerp(-tip_wide, tip_wide, i / (Drawn::wide - 1.0)), y = lerp(tip_low, tip_high, j / (Drawn::high - 1.0));
        SwordPose p;
        p.at = {clamp(0.07 + 0.36 * x, -0.26, 0.34), clamp(-0.20 + 0.34 * y, -0.46, 0.12), -0.42 + 0.05 * (x * x + y * y)};
        double dx = (x - p.at.x) / L, dy = (y - p.at.y) / L;
        const double far = dsqrt(dx * dx + dy * dy);
        if (far > 0.97) { dx *= 0.97 / far; dy *= 0.97 / far; }
        p.point = {dx, dy, -dsqrt(max2(0.03, 1 - dx * dx - dy * dy))};
        p.edge = {0.4 * x, -1, 0};
        p.turn = -0.28 * x;
        return p;
    }, [&](int i, int j) -> ArmPose& { return d.tip[i][j]; }, d.guard[0]);
    for (int part = 0; part < 3; ++part)
        grid(Drawn::ways, Drawn::ways, [&](int i, int j) {
            const double a = lerp(-thrust_wide, thrust_wide, i / (Drawn::ways - 1.0)), b = lerp(thrust_low, thrust_high, j / (Drawn::ways - 1.0));
            const V3 way{dsin(a) * dcos(b), dsin(b), -dcos(a) * dcos(b)};
            SwordPose p;
            // Drawn back, the hand is beside the hip and the point already on its line.
            p.at = part == 2 ? thrust_from + way * 0.64 : part == 1 ? thrust_from + way * 0.42 + V3{0.03, -0.08, 0} : thrust_from + way * 0.16 + V3{0.07, -0.20, 0.02};
            // (The hand comes up to the line; the point is on it all the way.)
            const double reach = part == 2 ? 1.65 : part == 1 ? 1.42 : 1.14;
            p.point = normalize(thrust_from + way * reach - p.at);
            p.edge = {0, -1, 0};
            // (A curved blade has its point behind the line of its handle.)
            const double curve = sword_def(kind).curve;
            if (curve > 0) p.point = normalize(p.point - up * (curve / L));
            p.turn = (part == 2 ? 0.45 : part == 1 ? 0.05 : -0.40) - 0.25 * a;
            return p;
        }, [&](int i, int j) -> ArmPose& { return d.line[part][i][j]; }, part == 2 ? d.cut[6].to : part == 1 ? d.cut[6].through : d.cut[6].from);
    return d;
}

}  // namespace

const Drawn& drawn(Sword s) {
    static const std::array<Drawn, sword_count> all = [] {
        std::array<Drawn, sword_count> a;
        for (int i = 0; i < sword_count; ++i) a[i] = work_out(static_cast<Sword>(i));
        return a;
    }();
    return all[static_cast<int>(s)];
}

Q ArmPose::in_hand(Sword s) const { return axis_angle(axis_x, -(half_pi + sword_def(s).slant + tip)) * axis_angle(axis_y, roll); }

ArmPose mix(const ArmPose& a, const ArmPose& b, double t) {
    ArmPose r;
    for (int k = 0; k < 4; ++k) r.a[k] = vlerp(a.a[k], b.a[k], t);
    r.turn = lerp(a.turn, b.turn, t);
    r.tip = lerp(a.tip, b.tip, t);
    r.roll = lerp(a.roll, b.roll, t);
    return r;
}

namespace {
template <int W, int H>
ArmPose between_four(const ArmPose (&g)[W][H], double u, double v) {
    u = clamp(u, 0, 1) * (W - 1);
    v = clamp(v, 0, 1) * (H - 1);
    const int i = u >= W - 1 ? W - 2 : static_cast<int>(u), j = v >= H - 1 ? H - 2 : static_cast<int>(v);
    return mix(mix(g[i][j], g[i + 1][j], u - i), mix(g[i][j + 1], g[i + 1][j + 1], u - i), v - j);
}
}  // namespace

ArmPose Drawn::point_at(double x, double y) const {
    return between_four(tip, (x + tip_wide) / (2 * tip_wide), (y - tip_low) / (tip_high - tip_low));
}
Swing Drawn::thrust(double a, double b) const {
    const double s = (a + thrust_wide) / (2 * thrust_wide), t = (b - thrust_low) / (thrust_high - thrust_low);
    return {between_four(line[0], s, t), between_four(line[1], s, t), between_four(line[2], s, t)};
}

V3 Performer::tip(const World& w, int weapon, Sword kind) const {
    const SwordDef& d = sword_def(kind);
    const V3 at = w.bodies[weapon].point(V3{0, d.blade, d.curve} - d.com);
    return unrotate(yaw_q(yaw), at - root - up * chest_height);
}
void Performer::way_to(const Human& h, const V3& mark, double& a, double& b) const {
    // (As the arm is told: the chest's own turn taken out, its lean left in.)
    const Body& T = h.b(Thorax);
    const V3 to = rotate(yaw_q(turn_), unrotate(T.q, mark - T.x)) - thrust_from;
    const double far = max2(len(to), 0.05);
    b = dasin(clamp(to.y / far, -1, 1));
    a = datan2(to.x, max2(-to.z, 0.02));
}

ArmPose Swing::at(double u) const {
    // Off from rest, through the middle at full speed, and to rest again.
    u = clamp(u, 0, 1);
    const double p = u * u * u * (10 - 15 * u + 6 * u * u);
    // A curve through the three: the middle passed along the line from first to last.
    const double w0 = 2 * (p - 0.5) * (p - 1), w1 = 4 * p * (1 - p), w2 = 2 * p * (p - 0.5);
    ArmPose r;
    for (int k = 0; k < 4; ++k) r.a[k] = from.a[k] * w0 + through.a[k] * w1 + to.a[k] * w2;
    r.turn = from.turn * w0 + through.turn * w1 + to.turn * w2;
    r.tip = from.tip * w0 + through.tip * w1 + to.tip * w2;
    r.roll = from.roll * w0 + through.roll * w1 + to.roll * w2;
    return r;
}

void Performer::place(World& w, Human& h, V3 at, double facing) {
    *this = Performer{};
    on = true;
    root = flat(at);
    yaw = facing;
    for (int s = 0; s < 2; ++s) {
        foot_[s].at = root + rotate(yaw_q(yaw), stance[s]);
        foot_[s].turned = yaw + turned_out[s];
    }
    for (int i = 0; i < seg_count; ++i) h.b(i).led = true;
    (void)w;
}

void Performer::seize(const World& w, int weapon) {
    loose_x_ = w.bodies[weapon].x;
    loose_q_ = w.bodies[weapon].q;
    seized_ = 0;
    lay_known_ = false;
}

void Performer::let_go(World& w, Human& h, int weapon) {
    on = false;
    w.forget_contacts(h.first_body, seg_count);
    for (int i = 0; i < seg_count; ++i) h.b(i).led = false;
    // The muscles take up from where he is.
    for (int i = 1; i < seg_count; ++i) h.j(i).drive.target = conj(h.b(h.plan.seg[i].parent).q) * h.b(i).q;
    if (weapon >= 0) {
        w.bodies[weapon].led = false;
        w.forget_contacts(weapon, 1);
    }
}

void Performer::step(World& w, Human& h, int weapon, const Wish& in) {
    const double dt = w.params.dt;
    const BodyPlan& plan = h.plan;

    // ---- Where he goes. -----------------------------------------------------
    yaw = wrap_angle(yaw + clamp(wrap_angle(in.face - yaw), -7 * dt, 7 * dt));
    const Q Qy = yaw_q(yaw);
    const V3 fwd = rotate(Qy, {0, 0, -1}), right = rotate(Qy, {1, 0, 0});
    {
        const V3 change = flat(in.move) - vel;
        const double brisk = in.skip >= 0 ? 90 : len(in.move) > len(vel) ? 16 : 20;  // m/s^2: off at once, and stopped at once.
        vel += clamp_len(change, brisk * dt);
        root += vel * dt;
        pace_ = pace_ + (vel - pace_) * (1 - dexp(-9 * dt));
    }
    dip_ = ease(dip_, clamp(in.dip, -1, 1), 14, dt);
    crouch_ = ease(crouch_, clamp(in.crouch, 0, 1), 11, dt);
    lean_ = ease(lean_, clamp(in.lean, -1, 1), 11, dt);
    kneel_ = move_to(kneel_, in.kneel ? 1 : 0, dt / 0.32);
    spring(press_, press_v_, clamp(in.press, -1, 1), 28, dt);
    spring(reach_, reach_v_, clamp(in.reach, 0, 1), in.reach > reach_ ? 38 : 12, dt);
    spring(stoop_, stoop_v_, clamp(in.stoop, 0, 1), 19, dt);
    turn_ = in.armed && !fresh_ ? turn_ + clamp(in.arm.turn - turn_, -14 * dt, 14 * dt) : ease(turn_, in.armed ? clamp(in.arm.turn, -0.8, 0.8) : 0, 26, dt);
    // The trunk gives to a blow and comes back, once.
    sway_v += (sway_ * -190 - sway_v * 21) * dt;
    sway_ += sway_v * dt;
    sway_ = clamp_len(sway_, 0.30);
    const double knelt = smoothstep(kneel_);

    // ---- The feet. ------------------------------------------------------------
    // Each has its place in the stance; one that has fallen behind it, or
    // been left turned, is set down anew where that place will be.
    const double speed = len(vel);
    const V3 centre = root + fwd * (0.30 * reach_);
    V3 home[2];
    for (int s = 0; s < 2; ++s) {
        V3 at = stance[s];
        if (s == 0) at.z -= 0.42 * reach_ + 0.12 * knelt;
        if (s == 1) at.z += 0.16 * knelt;
        home[s] = root + rotate(Qy, at);
    }
    const double takes = clamp(0.23 - 0.045 * speed, 0.13, 0.23);
    if (in.skip >= 0 && !skips_) {
        // Off both feet, the one on the side he goes to a little first.
        for (int s = 0; s < 2; ++s) {
            Foot& f = foot_[s];
            const bool leads = dot(rotate(Qy, stance[s]), in.move) > 0;
            f.from = f.at;
            f.turned_from = f.turned;
            f.air = true;
            f.t = 0;
            f.takes = leads ? 0.21 : 0.25;
            f.to = home[s] + in.move * (0.5 * f.takes);
            f.turned_to = yaw + turned_out[s];
        }
    }
    skips_ = in.skip >= 0;
    for (int s = 0; s < 2; ++s) {
        Foot& f = foot_[s];
        if (!f.air) continue;
        f.t += dt;
        // It is steered on the way, so that it comes down in place.
        const double left = max2(0, f.takes - f.t);
        // (Not in the last moment: then it is coming down where it is.)
        const V3 goal = home[s] + vel * (left + (in.skip >= 0 ? 0 : 0.5 * takes * min2(1, speed)));
        f.to += clamp_len(goal - f.to, (in.skip >= 0 ? 30 : 9) * min2(1, left / 0.06) * dt);
        f.turned_to += clamp(wrap_angle(yaw + turned_out[s] - f.turned_to), -14 * min2(1, left / 0.06) * dt, 14 * min2(1, left / 0.06) * dt);
        const double u = smoothstep(f.t / f.takes);
        f.at = vlerp(f.from, f.to, u);
        f.at.y = (0.035 + 0.03 * min2(1, speed)) * dsin(pi * clamp(f.t / f.takes, 0, 1));
        f.turned = f.turned_from + wrap_angle(f.turned_to - f.turned_from) * u;
        if (f.t >= f.takes) {
            f.air = false;
            f.at.y = 0;
            ++steps;
        }
    }
    const bool lunging = in.reach > 0.1;
    double off[2];
    for (int s = 0; s < 2; ++s) off[s] = foot_[s].air ? -1 : len(flat(foot_[s].at - home[s])) + 0.10 * absd(wrap_angle(foot_[s].turned - yaw - turned_out[s]));
    // Carried far, the back foot leaves the floor before it would be dragged, though the front one is still in the air.
    const bool springs = lunging && foot_[0].air && !foot_[1].air && off[1] > 0.38;
    if (springs || (!foot_[0].air && !foot_[1].air)) {
        const double bears = speed > 0.3 ? 0.055 + 0.03 * speed : 0.045;
        int s = off[0] > off[1] ? 0 : 1;
        // Walking, they take turns.
        if (speed > 0.3 && min2(off[0], off[1]) > 0.03 && max2(off[0], off[1]) < 0.34) s = 1 - last_;
        // Out in a lunge only the front foot goes; the other stays and pushes.
        // (Till it would be dragged: then it is drawn up after him.)
        if (lunging) s = springs || off[1] > 0.38 ? 1 : 0;
        if (off[s] > bears) {
            Foot& f = foot_[s];
            f.air = true;
            f.t = 0;
            f.takes = lunging || off[s] > 0.34 ? 0.15 : takes;
            f.from = f.at;
            f.turned_from = f.turned;
            f.to = home[s] + vel * (f.takes + 0.5 * takes * min2(1, speed));
            f.turned_to = yaw + turned_out[s];
            last_ = s;
        }
    }

    // ---- The hips, as high as both legs reach. ------------------------------------
    const double lean_ahead = clamp(dot(pace_, fwd) * 0.035 + dot(vel - pace_, fwd) * 0.03, -0.12, 0.14);
    const double bow = 0.05 + lean_ahead + 0.16 * reach_ + 0.10 * press_ + 0.14 * crouch_ + 0.10 * knelt + 1.25 * stoop_ + dot(sway_, fwd) - 0.24 * dip_;
    const double roll = 0.26 * lean_ + dot(sway_, right) + clamp(dot(pace_, right) * 0.03, -0.06, 0.06);
    const double stand = plan.seg[Pelvis].com.y - soft_knees;
    // (Off the ground, and the knees take it as he comes down.)
    hop_ = in.skip >= 0 ? 0.055 * dsin(pi * clamp(in.skip, 0, 1)) - 0.03 * in.skip : ease(hop_, 0, 14, dt);
    double height = stand + hop_ - 0.20 * crouch_ - 0.17 * reach_ - 0.40 * knelt - 0.42 * stoop_ - 0.012 * min2(1, speed);
    const V3 pel_at = centre + right * (0.07 * lean_) + fwd * (0.05 * press_) + flat(sway_) * 0.25 - fwd * (0.10 * stoop_);
    std::array<Q, seg_count> q;
    std::array<V3, seg_count> x;
    // (Bent at the hips and up the back, not at one place.)
    auto trunk = [&](double share_turn, double share_bow) {
        return Qy * axis_angle(axis_y, turn_ * share_turn) * axis_angle(axis_x, -bow * share_bow) * axis_angle(axis_z, -roll * share_bow);
    };
    q[Pelvis] = trunk(0.25, 0.35);
    q[Abdomen] = trunk(0.6, 0.72);
    q[Thorax] = trunk(1.0, 1.0);
    // He keeps his eyes ahead.
    q[Neck] = qslerp(q[Thorax], Qy, 0.55);
    q[Head] = Qy * axis_angle(axis_x, -0.10 - 0.35 * stoop_) * axis_angle(axis_z, -0.4 * roll);

    const double l1 = plan.thigh_len, l2 = plan.shin_len;
    V3 ankle[2];
    Q sole_q[2];
    auto hip_at = [&](int s, double y) { return V3{pel_at.x, y, pel_at.z} + rotate(q[Pelvis], plan.anchor_parent(thigh(s))); };
    for (int s = 0; s < 2; ++s) {
        const Foot& f = foot_[s];
        // The heel comes up when the leg would not reach, about the ball of the foot.
        const Q turned = yaw_q(f.turned);
        const V3 to_ankle = V3{0, plan.seg[foot(s)].joint.y, 0}, ball = V3{0, plan.seg[toes(s)].joint.y, plan.seg[toes(s)].joint.z - plan.seg[foot(s)].joint.z};
        const double flat_on = f.air ? 0.35 * dsin(pi * clamp(f.t / f.takes, 0, 1)) * (s == 1 ? 1 : 0.4) : s == 1 ? 0.12 + 0.75 * knelt : 0;
        auto lifted = [&](double pitch) {
            sole_q[s] = turned * axis_angle(axis_x, -pitch);
            ankle[s] = f.at + rotate(turned, ball) + rotate(sole_q[s], to_ankle - ball);
        };
        const double leg = l1 + l2 - 0.012;
        const V3 hip = hip_at(s, height);
        lifted(flat_on);
        if (len(ankle[s] - hip) > leg) {
            double lo = flat_on, hi = max2(flat_on, 0.95);
            lifted(hi);
            if (len(ankle[s] - hip) < leg)
                for (int k = 0; k < 16; ++k) {
                    const double mid = 0.5 * (lo + hi);
                    lifted(mid);
                    (len(ankle[s] - hip) > leg ? lo : hi) = mid;
                }
            lifted(hi);
        }
        // And if that is not enough he sinks, till it does.
        const double across2 = len2(flat(ankle[s] - hip));
        height = min2(height, max2(stand - 0.36 - 0.42 * stoop_ - 0.30 * knelt, ankle[s].y + dsqrt(max2(leg * leg - across2, 0)) - (hip.y - height)));
    }
    const double was_sunk = sink_ == 0 ? height : sink_;
    sink_ = sink_ == 0 ? height : ease(sink_, height, 30, dt);
    // (Down at once if his legs ask for it, up again by and by.)
    height = sink_ = max2(min2(sink_, height), was_sunk - 2.2 * dt);
    x[Pelvis] = {pel_at.x, height, pel_at.z};

    auto hang = [&](int i) { x[i] = x[plan.seg[i].parent] + rotate(q[plan.seg[i].parent], plan.anchor_parent(i)) - rotate(q[i], plan.anchor_child(i)); };
    for (int i : {Abdomen, Thorax, Neck, Head}) hang(i);
    for (int s = 0; s < 2; ++s) {
        const V3 hip = x[Pelvis] + rotate(q[Pelvis], plan.anchor_parent(thigh(s)));
        const V3 knees = normalize(rotate(yaw_q(yaw + 0.6 * wrap_angle(foot_[s].turned - yaw)), {0, 0.0, -1}));
        const V3 knee = bent(hip, ankle[s], l1, l2, knees);
        q[thigh(s)] = hangs(hip, knee, knees);
        hang(thigh(s));
        q[shin(s)] = hangs(knee, ankle[s], knees);
        hang(shin(s));
        q[foot(s)] = sole_q[s];
        hang(foot(s));
        // The toes stay flat when the heel is up.
        q[toes(s)] = foot_[s].air ? sole_q[s] : yaw_q(foot_[s].turned);
        hang(toes(s));
    }

    // ---- The arms, and the sword in them. ----------------------------------------
    Grip* hold[2] = {nullptr, nullptr};
    if (weapon >= 0)
        for (auto& g : w.grips)
            for (int s = 0; s < 2; ++s)
                if (g.weapon == weapon && g.hand == h.first_body + hand(s)) hold[s] = &g;
    const Q in_chest = conj(q[Thorax]);
    if (!arms_known_) {
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 4; ++k) arm_[s][k] = bare_arm[k];
    }
    // Brings a hand to a place with its hold turned so (world); told in the right hand's terms.
    auto bring = [&](int s, const V3& to, const Q& sword_q, double about) {
        const Grip& g = *hold[s];
        V3 want = rotate(in_chest, to - x[Thorax]);
        Q turn = in_chest * sword_q * conj(g.nominal);
        V3 axis = rotate(g.nominal, axis_y), fist = g.at_hand;
        if (s) { want = mirror(want); turn = mirror(turn); axis = mirror(axis); fist = mirror(fist); }
        return arm_reach(plan, fist, want, turn, axis, about, arm_[s], arms_known_ ? 9 : 60);
    };
    auto pose_arm = [&](int s, const V3* hand_too) {
        const int seg[8] = {clav(s), upper_arm(s), forearm(s), hand(s), fingers(s), fingertips(s), thumb(s), thumbtip(s)};
        for (int k = 0; k < 8; ++k) {
            const V3 a = k < 4 ? arm_[s][k] : hand_too[k - 4];
            q[seg[k]] = q[plan.seg[seg[k]].parent] * joint_rotation(s ? mirror_bend(a) : a, plan.seg[seg[k]].j.twist);
            hang(seg[k]);
        }
    };
    auto ease_arm = [&](int s, const V3* to) {
        for (int k = 0; k < 4; ++k) arm_[s][k] = arm_[s][k] + (to[k] - arm_[s][k]) * (1 - dexp(-14 * dt));
    };
    const bool armed = in.armed && hold[0];
    Q sword_q;
    V3 sword_x;
    if (armed) {
        for (int k = 0; k < 4; ++k) arm_[0][k] = in.arm.a[k];
        tip_ = in.arm.tip;
        roll_ = in.arm.roll;
        const Q lies = in.arm.in_hand(in.kind);
        pose_arm(0, closed_hand);
        // The sword lies in the hand as it is; so the two never part.
        sword_q = qnormalize(q[HandR] * lies);
        sword_x = x[HandR] + rotate(q[HandR], hold[0]->at_hand) - rotate(sword_q, hold[0]->nominal_at);
        if (seized_ < 1) {
            seized_ = min2(1, seized_ + dt / 0.16);
            const double k = smoothstep(seized_);
            sword_x = vlerp(loose_x_, sword_x, k);
            // (How it lay in the hand is settled once: it comes round one way only.)
            if (!lay_known_) { lay_ = conj(sword_q) * loose_q_; lay_known_ = true; }
            sword_q = qnormalize(sword_q * qslerp(lay_, Q{}, k));
        }
        bool both = hold[1] != nullptr;
        if (both) {
            // The second hand goes along as far as it can; stretched out past
            // that it lets go and trails, and closes again when it is back.
            V3 was[4];
            for (int k = 0; k < 4; ++k) was[k] = arm_[1][k];
            const double short_of = bring(1, sword_x + rotate(sword_q, hold[1]->nominal_at), sword_q, 0);
            if (both_hands_ ? short_of > 0.08 : short_of > 0.05) {
                both = false;
                for (int k = 0; k < 4; ++k) arm_[1][k] = was[k];
            } else {
                // (Closing again it comes up to the handle, not at a jump.)
                double far = 0;
                for (int k = 0; k < 4; ++k) {
                    const V3 way = arm_[1][k] - was[k];
                    far = max2(far, len(way));
                    if (!both_hands_ && arms_known_) arm_[1][k] = was[k] + clamp_len(way, 14 * dt);
                }
                if (!both_hands_ && arms_known_ && far > 14 * dt) both = false;
            }
            both_hands_ = both;
            if (both) pose_arm(1, closed_hand);
        }
        if (!both) {
            if (!hold[1] || in.reach > 0.5) ease_arm(1, idle_arm);
            pose_arm(1, idle_arm + 4);
        }
    } else {
        for (int s = 0; s < 2; ++s) {
            if (s == 0 && stoop_ > 0.02 && in.stoop > 0) {
                V3 want = rotate(in_chest, in.grab - x[Thorax]);
                want = vlerp(rotate(in_chest, x[UpperArmR] - x[Thorax]) * 0 + V3{0.2, -0.35, -0.3}, want, smoothstep(stoop_ * 1.05));
                // (The fingers hang from the hand: they are what points at it.)
                const Q down = from_to(-axis_y, normalize(want));
                V3 was[4];
                for (int k = 0; k < 4; ++k) was[k] = arm_[0][k];
                arm_reach(plan, {-0.030, -0.028, 0}, want, down, axis_y, 0, arm_[0], 12);
                for (int k = 0; k < 4; ++k) arm_[0][k] = was[k] + clamp_len(arm_[0][k] - was[k], 12 * dt);
            } else ease_arm(s, bare_arm);
            pose_arm(s, bare_arm + 4);
        }
    }
    arms_known_ = true;

    // ---- And there he is carried. ----------------------------------------------
    auto carry = [&](Body& b, const V3& to, const Q& as) {
        b.led = true;
        if (fresh_) { b.x = to; b.q = as; }  // Placed there, not flung.
        b.v = (to - b.x) / dt;
        b.w = qlog(as * conj(b.q)) / dt;
    };
    for (int i = 0; i < seg_count; ++i) carry(h.b(i), x[i], qnormalize(q[i]));
    if (armed) {
        carry(w.bodies[weapon], sword_x, sword_q);
        for (Grip* g : hold)
            if (g) {
                g->on = g == hold[0] || both_hands_;
                g->rest = g == hold[0] ? in.arm.in_hand(in.kind) : g->nominal;
                g->at_weapon = g->nominal_at;
                g->in_fingers = g->seating = false;
                g->strain = 0;
            }
    }
    fresh_ = false;
}

}  // namespace misura
