// See control.hpp. (Not used by the game, only by tests.)
#include "control.hpp"

#include "wholebody.hpp"

namespace misura {
namespace {

constexpr double gravity = 9.81;

// Gait and stance, found by searching for reliability over many varied
// trials (tests/robust.cpp), not for any one scenario.
constexpr double stride_time = 0.37;    // Swing time of a slow step, s.
constexpr double cadence_gain = 0.0256; // How much shorter per m/s above 0.4 m/s, s.
constexpr double side_quick = 0.102, back_quick = 0.0624;  // The same per m/s sideways and backward, s.
constexpr double handover = 0.00784;    // Both feet down between walking steps, s.
constexpr double track_width = 0.149;   // Between the lines of the two feet, as he plans it, m. (They land some 20 cm
                                        // apart: he sways more than the plan reckons.)
constexpr double least_width = 0.086;   // The feet never closer than this side to side, m.
constexpr double walk_accel = 0.313;    // Gathering and losing walking speed, m/s^2.
constexpr double walk_start = 1.34;     // And this much more per m/s below half a metre a second, 1/s.
constexpr double walk_bend = 1;         // Bending his way, m/s^2.
constexpr double bend_lead = 1.7, bend_lag = 0.4, bend_most = 0.3;  // Going round: how far he steps ahead of his course, as a part of
                                        // what it has changed in the lag, s, taken as at most so much, m/s.
constexpr double walk_brake = 1.75;     // Slowing or reversing, m/s^2.
constexpr double armed_ease = 0.4;      // An arm with a sword in it, not striking, seeks its place this much less briskly.
constexpr double lunge_time = 0.5, lunge_most = 0.5;  // The step of a lunge, s, and how far out it goes, m.
constexpr double lunge_carry = 0.6;     // How far along it his weight has got when the foot lands.
constexpr double hips_aslant = 0.59;    // How far the hips turn toward the way he goes, at most, rad, and
constexpr double hips_rate = 1.13;      // how fast, rad/s.
constexpr double walk_out = 0.2;        // Told to stop, he goes on stepping while faster than this, m/s.
constexpr double far_round = 0.45;      // Farther than this to turn, he steps round; less, he only tidies his feet, rad.
constexpr double neat_long = 0.2, neat_splay = 0.5;  // Feet no farther apart fore and aft, m, or turned apart, rad, than this are neat.
constexpr double top_speed = 1.25, side_speed = 0.9;  // The most he walks at when fresh, m/s, forward or back and to the side;
constexpr double tire_slow = 0.8;       // and how much less as his hips tire.
constexpr double next_leg = 0.774;      // Of what his leg will do so in the step after this, how much he reckons with.
constexpr double walk_turn = 1.17;      // Turning while walking, rad/s, and how much faster per radian he is behind, 1/s.
constexpr double turn_more = 1;
constexpr double wind_up = 1.2;         // With no farther than this to turn he starts before his feet do, rad.
constexpr double spin_turn = 2.47;      // The same stepping round on the spot, rad/s.
constexpr double speed_learn = 0.129;   // Correction per step toward the speed asked for.
constexpr double foot_carry = 0.07;     // How high a foot is carried over the floor, m.
constexpr double foot_slip = 0.05;      // Twist of a planted foot taken as its new heading beyond this, rad.
constexpr double leg_swing = 0.0383;    // How much a leg swung forward carries the capture point with it, m per m/s.
// How firmly he holds himself: walking, and otherwise (standing, catching his
// balance, kneeling).
struct Hold {
    double sole_twist;      // Turning moment a sole is trusted with, per newton, m.
    double leg_full;        // Of a leg's length, how much is used at most.
    double height_gain;     // Holding the pelvis at its height, 1/s^2,
    double height_damp;     // and 1/s.
    double foot_clear;      // How sharply a foot is lifted: the top of its curve, m. (Then it is carried
                            // at foot_carry till it is nearly there.)
    double swing_peak;      // The swinging foot is never moved harder than this, m/s^2.
    double drop_speed;      // How fast a foot is set down, m/s.
    double pelvis_wn;       // How briskly each part is held to its course, rad/s:
    double pelvis_yaw_wn;   // the pelvis about the upright,
    double trunk_wn;        // the chest,
    double limb_wn;         // limbs with nothing better to do,
    double swing_wn;        // and the swinging leg.
    double hip_servo;       // Stiffness of the stance hip beneath that, and
    double stance_damp;     // damping of the stance leg.
    double floor_grip;      // See WholeBody.
};
constexpr Hold walking_hold = {0.0174, 1, 56.8, 24.2, 0.0413, 44.2, 1.17, 15.7, 1.4, 4.53, 21.4, 35.5, 0.0862, 0.0808, 0.634};
constexpr Hold steady_hold = {0.026, 0.975, 90, 17, 0.075, 80, 1.0, 13, 16.6, 11, 19, 32, 0.12, 0.058, 0.72};
// How he kneels: on purpose, down onto the knee and up from it; and coming off
// the floor, through a low lunge that need not rest on the knee. Each set was
// found together, by a search over many trials with every sword and none.
struct KneelWay {
    double side;          // How far to the side the back foot goes, m.
    double across_gain;   // Correction across the line of the feet, and
    double reach;         // the width of a foot to do it with, m.
    double inside;        // How far toward the knee, from that line, he keeps his weight.
    double share;         // Of the back leg's load, borne by the knee when down.
    double between;       // Where the weight goes, as a fraction of the way to the back foot, and
    double shift;         // how fast it is moved there, m/s.
    double pull;          // Pull toward the usual sharing of the weight, m^2.
    double height;        // Of the pelvis, down, m.
    double lean;          // Of the trunk on the way, rad.
    double feel_rate;     // Making up the difference between the pressure he means under him and
    double feel_most;     // what he feels: how fast, 1/s, and how much at most, m.
    double seek;          // How fast he lowers to find the floor with the knee, m/s.
    double along_gain;    // Correction along the line of the feet.
    double lower;         // From standing to the knee, or back, s.
    double ball;          // Stiffness of the back foot on its ball, and
    double back;          // of its hip and knee.
    double start;         // How much lower he starts, m.
    double trust;         // How long he leans on the knee, felt or not, s.
    double straighten;    // Bringing the trunk upright, s.
    double stride;        // How far behind the front foot the back one goes, m.
    double deepest;       // How much lower he will go to find the floor, m.
};
constexpr KneelWay on_the_knee = {0.06664, 3.389, 0.03637, 0.378, 0.4529, 0.3745, 0.2249, 0.002303, 0.3652, 0.2527, 10.56, 0.03235, 0.2547, 2.454, 1.153, 0.4394, 0.1664, 0.09843, 0.8212, 0.8259, 0.6602, 0.1997};
constexpr KneelWay off_the_floor = {0.145, 3.47, 0.03565, 0.3411, 0.4787, 0.6142, 0.1413, 0.001994, 0.572, 0.3906, 7.943, 0.03877, 0.07832, 4.16, 1.031, 0.4366, 0.1797, 0.0785, 0.5655, 0.8572, 0.75, 0.0785};

constexpr double crouch_drop = 0.10;    // As low as the ankles allow while still stepping, m.
constexpr double chest_turn = 0.75;     // How far the chest can turn on the hips, rad.
// The part of the sole that can carry the centre of pressure, from the sole
// centre: the rails under the foot run from the heel to the ball; the toes
// beyond, on a weak joint, add only a little.
constexpr double foot_heel = 0.09, foot_toe = -0.11;

V3 mirror_angles(V3 a, int side) { return side ? V3{a.x, -a.y, -a.z} : a; }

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

}  // namespace

// Found by search from many real falls (each scored on how far it got him),
// not drawn by hand: only the postures were searched, and the muscles and the
// floor decide what comes of them.
const RisePose rise_pose[6] = {
    // 0: on the back, gathering: the leading knee up.
    {{{-0.617, 0.335, -0.222}, {-0.291, 0.415, -0.334}, {0.11, 0.194, -0.265}, {-0.208, -0.152, 0.0815}},
     {{{0, 0.254, -0.0745}, {2.19, 0.314, 1.13}, {1.32, 0, 0}, {0, 0, 0.859}},
      {{0, -0.0521, 0.00868}, {2.28, 0.946, -0.7}, {2.18, 0, 0}, {0, 0, 0.495}}},
     {{{0.587, -0.205, 0.748}, {-1.48, 0, 0}, {-0.112, 0, 0}, {0.433, 0, 0}},
      {{0.0296, 0.321, -0.345}, {-1.45, 0, 0}, {-0.247, 0, 0}, {-0.389, 0, 0}}},
     0.25, 10.6, 0.8},
    // 1: over: leg and arm thrown across, the trunk after them.
    {{{0.0879, 0.451, 0.265}, {-0.259, 0.411, 0.0851}, {0.00645, 0.326, -0.157}, {0.28, -0.0976, 0}},
     {{{0, 0.0179, -0.17}, {2.7, 0.754, -0.437}, {0.834, 0, 0}, {0, 0, -0.213}},
      {{0, 0.331, 0.258}, {2.26, -0.164, 0.579}, {1, 0, 0}, {0, 0, 0.222}}},
     {{{2.18, -0.178, 0.316}, {-1.48, 0, 0}, {-0.0943, 0, 0}, {0.314, 0, 0}},
      {{0.585, 0.342, -0.377}, {-0.792, 0, 0}, {0.0621, 0, 0}, {0.0628, 0, 0}}},
     0.25, 4.46, 1},
    // 2: on the front, propped on the forearms.
    {{{-0.0128, 0, 0}, {0.264, 0, 0}, {0.0272, 0, 0}, {0.417, 0, 0}},
     {{{0, 0.238, 0.193}, {1.35, -0.701, -0.54}, {2.31, 0, 0}, {0, 0, 1.03}},
      {{0, 0.238, 0.193}, {1.35, -0.701, -0.54}, {2.31, 0, 0}, {0, 0, 1.03}}},
     {{{-0.267, -0.13, 0.68}, {-0.294, 0, 0}, {0.113, 0, 0}, {0.95, 0, 0}},
      {{-0.267, -0.13, 0.68}, {-0.294, 0, 0}, {0.113, 0, 0}, {0.95, 0, 0}}},
     0.719, 6.73, 0.8},
    // 3: hands and knees.
    {{{-0.566, 0, 0}, {0.123, 0, 0}, {0.391, 0, 0}, {0.0468, 0, 0}},
     {{{0, 0.0696, -0.101}, {1.57, 0.865, -0.687}, {0.294, 0, 0}, {0, 0, 0.191}},
      {{0, 0.0696, -0.101}, {1.57, 0.865, -0.687}, {0.294, 0, 0}, {0, 0, 0.191}}},
     {{{1.17, -0.274, 0.099}, {-2.39, 0, 0}, {0.223, 0, 0}, {0.937, 0, 0}},
      {{1.17, -0.274, 0.099}, {-2.39, 0, 0}, {0.223, 0, 0}, {0.937, 0, 0}}},
     1.19, 2.71, 1},
    // 4: leaning off the leading knee, that leg tucked up.
    {{{-0.674, 0.37, 0.35}, {-0.33, 0.243, -0.0689}, {0.345, -0.282, 0.344}, {-0.0955, -0.424, -0.174}},
     {{{0, 0.238, -0.14}, {1.81, 0.199, -0.623}, {0.837, 0, 0}, {0, 0, 0.88}},
      {{0, 0.18, 0.501}, {-0.635, -0.206, 1.42}, {2.28, 0, 0}, {0, 0, 1.03}}},
     {{{1.88, 0.619, 0.499}, {-2.53, 0, 0}, {0.241, 0, 0}, {-0.304, 0, 0}},
      {{1.44, 0.379, 0.658}, {-2.25, 0, 0}, {0.149, 0, 0}, {0.0973, 0, 0}}},
     0.298, 2.29, 1},
    // 5: its foot set down ahead, the hands still on the floor.
    {{{-0.641, 0.0743, 0.263}, {-0.48, 0.0604, 0.291}, {-0.219, -0.44, 0.127}, {0.412, 0.481, -0.104}},
     {{{0, 0.229, 0.283}, {1.06, 0.682, -0.239}, {0.605, 0, 0}, {0, 0, -0.303}},
      {{0, 0.169, 0}, {2.56, -0.928, 0.911}, {0.221, 0, 0}, {0, 0, 0.348}}},
     {{{2.15, -0.102, 0.223}, {-2.04, 0, 0}, {0.351, 0, 0}, {0.227, 0, 0}},
      {{1.05, 0.0106, 0.257}, {-2.57, 0, 0}, {-0.694, 0, 0}, {-0.0575, 0, 0}}},
     0.735, 4.24, 1},
};

namespace {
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
    // Both bones lie in the plane of the bend, so the knee's hinge is square
    // to them whichever way they point.
    V3 X = normalize(cross(u, pole), axis_x);
    auto frame = [&](V3 top, V3 bottom) {
        V3 Y = normalize(top - bottom);
        return from_axes(X, Y, cross(X, Y));
    };
    return {frame(hip, K), frame(K, A), dist / (L1 + L2)};
}

// Shares of three supports, none negative, together one, the third at most
// `most`: those whose centre of pressure comes nearest to p, with a small
// pull toward the usual shares, which settles it when the three are in line.
void share_three(const V3* c, const V3& p, const double* usual, double most, double pull, double* out) {
    V3 u = flat(c[1] - c[0]), v = flat(c[2] - c[0]), q = flat(p - c[0]);
    auto cost = [&](double b, double k) {
        return len2(u * b + v * k - q) + pull * (sqr(b - usual[1]) + sqr(k - usual[2]));
    };
    double best = 1e18, B = 0, K = 0;
    auto offer = [&](double b, double k) {
        if (b < -1e-9 || k < -1e-9 || b + k > 1 + 1e-9 || k > most + 1e-9) return;
        double j = cost(b, k);
        if (j < best) { best = j; B = b; K = k; }
    };
    // Inside, then along each edge of what is allowed.
    double uu = dot(u, u) + pull, vv = dot(v, v) + pull, uv = dot(u, v);
    double ru = dot(u, q) + pull * usual[1], rv = dot(v, q) + pull * usual[2], det = uu * vv - uv * uv;
    if (det > 1e-12) offer((ru * vv - rv * uv) / det, (rv * uu - ru * uv) / det);
    double top = min2(most, 1);
    offer(clamp(ru / uu, 0, 1), 0);
    offer(0, clamp(rv / vv, 0, top));
    offer(clamp((ru - uv * top) / uu, 0, 1 - top), top);
    V3 e = v - u;  // Along b + k = 1.
    double ee = dot(e, e) + 2 * pull;
    double k = clamp((dot(e, q - u) + pull * (usual[2] + 1 - usual[1])) / ee, 0, top);
    offer(1 - k, k);
    out[0] = max2(0, 1 - B - K);
    out[1] = B;
    out[2] = K;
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
    double keep = arm_speed;
    const RisePose* table = rise_table;
    *this = Controller{};  // Nothing of the last fight carries over.
    arm_speed = keep;
    rise_table = table;
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 8; ++k) {
            const Joint& J = h.j(arm_segs[s][k]);
            arm_cmd[s][k] = mirror_angles(joint_angles_of(J.drive.target, J.def.twist), s);
        }
    yaw = faced = heading(h.b(Pelvis).q);
    for (int s = 0; s < 2; ++s) plant_yaw[s] = foot_yaw(h, s);
}

void Controller::update(Human& h, const Intent& in, double dt) {
    time_in_mode += dt;
    walk_since += dt;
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

    const Body& pel = h.b(Pelvis);
    const Body& tho = h.b(Thorax);
    double tilt = dacos(clamp(rotate(tho.q, up).y, -1, 1));
    bool loaded[2] = {h.foot_load(0) > 0.08 * weight, h.foot_load(1) > 0.08 * weight};

    auto set_mode = [&](Mode nm) {
        if (nm != mode) { mode = nm; time_in_mode = 0; stage = 0; }
    };
    for (int i = 1; i < seg_count; ++i) h.j(i).drive.torque_ff = {};
    for (auto& g : h.world->grips)
        if (g.hand == h.first_body + HandR || g.hand == h.first_body + HandL) g.close = clamp(min2(max2(in.grip, in.grip_reflex), in.grip_most), 0, 1);
    if (h.limp) {
        // Without muscles there is nothing to do; but only a body that has
        // really gone down is down. A moment's slackness is not a fall.
        if (tilt > 60 * deg || pel.x.y < 0.55) { set_mode(Mode::Down); swing = pending = -1; }
        return;
    }

    // The heading turns toward the wanted one, no farther ahead of the
    // planted feet than the hips can twist: the feet have to come round.
    {
        double y0 = foot_yaw(h, 0), y1 = foot_yaw(h, 1);
        double base = mode == Mode::Step && swing >= 0 ? (swing ? y0 : y1) : y0 + 0.5 * wrap_angle(y1 - y0);
        // On one knee he keeps the way he faces; he turns once he is up.
        double want = mode == Mode::Kneel ? 0 : wrap_angle(in.face - yaw);
        double lead = wrap_angle(yaw + hips_turned - base);
        // Told to face elsewhere, far round; not only thrown off his heading.
        if (absd(wrap_angle(in.face - yaw)) < 0.2) faced = in.face;
        told_round = absd(wrap_angle(in.face - yaw)) > far_round && absd(wrap_angle(in.face - faced)) > far_round;
        // What he holds out from himself has to be swung round too: how freely
        // he turns with it, 0..1.
        double nimble = 1;
        {
            double own = 1.2, held = 0;  // kg m^2 about the upright through him.
            int a = h.holds(0), b = h.holds(1);
            for (int k : {a, b == a ? -1 : b})
                if (k >= 0) {
                    const Body& W = h.world->bodies[k];
                    V3 l = unrotate(W.q, up);
                    held += W.mass() * len2(flat(W.x - com)) + l.x * l.x / W.inv_inertia.x + l.y * l.y / W.inv_inertia.y + l.z * l.z / W.inv_inertia.z;
                }
            nimble = dexp(-0.5 * held / own);
        }
        double rate = 3.0;
        // Slower while walking: each step can bring the feet round only so far.
        if (len(flat(in.move)) > 0.1) rate = walk_turn + turn_more * max2(0, absd(want) - 0.3);
        else if (mode == Mode::Step && walk_step) rate = spin_turn;
        // With far to turn he goes round with his steps, and does not wind
        // himself up before the first.
        // (Only thrown round, or behind a man who circles him, he turns at once.)
        else if ((mode == Mode::Stand || (mode == Mode::Step && settle_step)) && told_round && !was_out && in.lunge <= 0 && !in.kneel &&
                 absd(want) > wind_up) rate = 0;
        rate *= nimble;
        double step = clamp(want, -rate * dt, rate * dt);
        if ((step > 0 && lead > 0.6) || (step < 0 && lead < -0.6)) step = 0;
        yaw = wrap_angle(yaw + step);
        // Thrown round by something, he takes his heading from where he is
        // and turns back from there, rather than against his own spin.
        double body = wrap_angle(heading(pel.q) - hips_turned);
        yaw = wrap_angle(body + clamp(wrap_angle(yaw - body), -0.7, 0.7));
    }
    // Going aslant, he turns his hips and feet toward the way he goes (or away
    // from it, going backward), and keeps his chest and head facing front.
    {
        double v = len(walk_v), s2 = 0;
        if (v > 0.05) {
            V3 u = unrotate(yaw_q(yaw), walk_v) / v;
            s2 = 2 * u.x * u.z * min2(1, v / 0.4);  // The sine of twice the angle, + to the left.
        }
        hips_turned = move_to(hips_turned, mode == Mode::Kneel ? 0 : s2 * hips_aslant, hips_rate * dt);
    }
    const double hips = wrap_angle(yaw + hips_turned);  // The way his hips, and so his feet, are to face.
    const Q Qy = yaw_q(hips), Qf = yaw_q(yaw);
    const V3 fwd = rotate(Qy, {0, 0, -1}), right = rotate(Qy, {1, 0, 0});

    // Once he is steady, wanting to stay on the knee is kneeling on purpose.
    if (mode != Mode::Kneel || (from_floor && !steadying && in.kneel)) from_floor = false;
    const KneelWay& way = from_floor ? off_the_floor : on_the_knee;

    // ---- Falling is noticed in every upright mode. ------------------------
    bool upright = mode == Mode::Stand || mode == Mode::Step || mode == Mode::Kneel;
    if (upright) {
        double low = mode == Mode::Kneel ? 0.30 : 0.55;
        lost = margin > 0.7 ? lost + dt : 0;
        // (Coming up from hands and knees the trunk starts out level.)
        double tipped = mode == Mode::Kneel && steadying ? lerp(130, 60, smoothstep(straighten)) * deg : 60 * deg;
        tipped += bow_now;  // Bent over because he means to be.
        if (tilt > tipped || pel.x.y < low || lost > 0.2) { set_mode(Mode::Fall); swing = -1; pending = -1; }
    }

    double crouch_to = in.lunge > 0 ? 0 : clamp(in.crouch, 0, 1.6);
    crouch = move_to(crouch, crouch_to, (crouch_to > 1 || crouch > 1 ? 2.5 : 1.5) * dt);
    const bool walks = mode == Mode::Step && walk_step;
    const Hold& hold_as = walks ? walking_hold : steady_hold;
    const double stand_h = h.plan.seg[Pelvis].com.y - 0.03 - crouch_drop * (smoothstep(crouch) + max2(0, crouch - 1));

    // ---- Pieces used by the upright modes. -----------------------------------
    WholeBody wb;
    wb.twist_arm = hold_as.sole_twist;
    wb.floor_grip = hold_as.floor_grip;
    for (int i = 0; i < seg_count; ++i) {
        // Unless told otherwise a segment holds its place on its parent.
        wb.t[i].kind = Track::Relative;
        wb.t[i].wn = hold_as.limb_wn;
    }
    // Falling or lying he can still reach for something with one hand.
    auto reach_on = [&](double stiff) {
        if (in.reaching < 0 || !in.arms_set) return;
        for (int k = 0; k < 8; ++k) {
            V3& c = arm_cmd[in.reaching][k];
            for (int a = 0; a < 3; ++a) c[a] = move_to(c[a], in.arm[in.reaching][k][a], max2(in.arm_pace, arm_speed) * dt);
            drive_angles(h, arm_segs[in.reaching][k], mirror_angles(c, in.reaching), stiff);
        }
    };
    auto carriage = [&](double pitch) {
        double lean = clamp(in.lean, -1, 1);
        bow_now = move_to(bow_now, clamp(in.bow, 0, 1.5), (in.bow_pace > 0 ? in.bow_pace : 0.7) * dt);
        pitch += bow_now;
        straighten = min2(1, straighten + dt / way.straighten);
        lean_now = move_to(lean_now, lean, 4 * dt);
        lean = lean_now;
        double turn_was = turn_now;
        turn_now = move_to(turn_now, clamp(in.turn, -chest_turn, chest_turn), 8 * dt);
        const Q Qa = Qy * axis_angle(axis_y, turn_now * 0.4 - hips_turned * 0.5), Qc = Qf * axis_angle(axis_y, turn_now);
        auto hold = [&](int seg, const Q& q, double wn) {
            wb.t[seg].kind = Track::World;
            // Just up from the floor, he straightens from where he is.
            wb.t[seg].q = straighten < 1 ? qslerp(lean_from[seg], q, smoothstep(straighten)) : q;
            wb.t[seg].wn = wn;
        };
        hold(Pelvis, Qy * axis_angle(axis_x, -bow_now * 0.55), hold_as.pelvis_wn);
        wb.t[Pelvis].wn_yaw = hold_as.pelvis_yaw_wn;
        hold(Abdomen, Qa * axis_angle(axis_z, -lean * 0.16) * axis_angle(axis_x, -pitch * 0.5), 11);
        Q Qt = Qc * axis_angle(axis_z, -lean * 0.36) * axis_angle(axis_x, -pitch);
        hold(Thorax, Qt, hold_as.trunk_wn);
        wb.t[Abdomen].w = up * ((turn_now - turn_was) * 0.4 / dt);
        wb.t[Thorax].w = up * ((turn_now - turn_was) / dt);
        hold(Neck, qslerp(Qt, Qf, 0.5), 14);
        hold(Head, Qf, 14);
        for (int s = 0; s < 2; ++s)
            for (int k = 0; k < 8; ++k) {
                V3 want = in.arms_set ? in.arm[s][k] : (s ? guard_left[k] : guard_right[k]);
                V3& c = arm_cmd[s][k];
                V3 was = c;
                // (Coming up, the hands stay on the floor until the trunk is on its way.)
                double pace = straighten < 0.3 ? 0 : (in.arm_pace > 0 ? in.arm_pace : arm_speed);
                for (int a = 0; a < 3; ++a) c[a] = move_to(c[a], want[a], pace * dt);
                int seg = arm_segs[s][k];
                SegTrack& T = wb.t[seg];
                int tw = h.j(seg).def.twist;
                T.q = joint_rotation(mirror_angles(c, s), tw);
                T.w = qlog(T.q * conj(joint_rotation(mirror_angles(was, s), tw))) / dt;
                double firm = clamp(in.arm_stiffness, 0, 1.5) / 0.6;
                T.wn = 16 * dsqrt(max2(firm, 0.1)) * (firm < 1.5 && h.holds(s) >= 0 ? armed_ease : 1);
                T.servo = k >= 4 ? max2(in.grip, in.grip_reflex) * 0.8 : 0.2 * firm;
                T.torque = k < 4;
            }
        for (int s = 0; s < 2; ++s) {
            wb.t[toes(s)].servo = 0.5;
            wb.t[toes(s)].torque = false;
        }
    };
    // Where a foot's ankle is when that foot is flat where it stands.
    auto floor_ankle = [&](int side) {
        Q fq = yaw_q(foot_yaw(h, side));
        return sole(h, side) + rotate(fq, ankle_from_sole(h.plan, side));
    };
    // A leg that bears weight: its torques come from the floor's push; the
    // servo beneath only keeps the knee over the foot and the sole flat.
    auto plant = [&](int side) {
        for (int seg : {thigh(side), shin(side), foot(side), toes(side)}) wb.t[seg].kind = Track::Stance;
        // The way the foot was set down, not the way it has been twisted
        // since: the hip pulls a foot that has slipped round back again.
        double slip = wrap_angle(foot_yaw(h, side) - plant_yaw[side]);
        plant_yaw[side] = wrap_angle(foot_yaw(h, side) - clamp(slip, -foot_slip, foot_slip));
        Q fq = yaw_q(plant_yaw[side]);
        V3 hip = pel.x + rotate(pel.q, h.plan.anchor_parent(thigh(side)));
        Leg L = leg_ik(h, hip, floor_ankle(side), fq);
        drive_rel(h, thigh(side), conj(pel.q) * L.thigh, hold_as.hip_servo, hold_as.stance_damp);
        drive_rel(h, shin(side), conj(L.thigh) * L.shin, 0.12, hold_as.stance_damp);
        drive_rel(h, foot(side), conj(L.shin) * fq, 0.12, hold_as.stance_damp);
        drive_angles(h, toes(side), {0, 0, 0}, 0.5);
    };
    // A leg in the air: its segments follow the orientations that put the
    // foot on its path, with the speed of those orientations.
    auto reach = [&](int side, V3 ankle, const Q& foot_q, double wn) {
        V3 hip = pel.x + rotate(pel.q, h.plan.anchor_parent(thigh(side)));
        Leg L = leg_ik(h, hip, ankle, foot_q);
        const Q q[3] = {L.thigh, L.shin, foot_q};
        const int seg[3] = {thigh(side), shin(side), foot(side)};
        for (int k = 0; k < 3; ++k) {
            SegTrack& T = wb.t[seg[k]];
            T.kind = Track::World;
            T.q = q[k];
            T.w = reach_known ? clamp_len(qlog(q[k] * conj(reach_was[k])) / dt, 14) : V3{};
            T.wn = wn;
            T.servo = 0.15;
            reach_was[k] = q[k];
        }
        reach_known = true;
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
    auto reach_height = [&](int side, V3 ankle, double ahead = 0) {
        V3 hip = h.joint_world(thigh(side)) + flat(com_vel) * ahead;
        double L = hold_as.leg_full * (h.plan.thigh_len + h.plan.shin_len);
        double d = len(flat(hip - ankle));
        double up_ = d < L ? dsqrt(L * L - d * d) : 0;
        return ankle.y + up_ + (pel.x.y - hip.y);
    };
    auto hold_height = [&](double H) {
        wb.lift = clamp((H - pel.x.y) * hold_as.height_gain - pel.v.y * hold_as.height_damp, -6, 8);
    };
    auto solve = [&](const Support* s, int n) {
        wb.solve(h, s, n);
        for (int i = 0; i < seg_count; ++i) { plan_alpha[i] = wb.alpha_out[i]; plan_acc[i] = wb.acc_out[i]; }
        plan_push = wb.floor_push;
    };
    // Bear on two places at once, sharing the weight so that together their
    // centre of pressure is as near as can be to the one wanted.
    auto bear_two = [&](int segA, V3 pa, int segB, V3 pb, V3 want) {
        V3 d = pb - pa;
        double w = clamp(dot(want - pa, d) / max2(dot(d, d), 1e-6), 0, 1);
        Support s[2] = {{segA, pa, 1 - w}, {segB, pb, w}};
        cop_des = pa + d * w;
        solve(s, 2);
    };
    auto begin_step = [&](int side, double T, double transfer) {
        swing = side;
        phase_t = 0;
        shift_T = transfer;
        step_T = T + transfer;
        swing_start = sole(h, side);
        swing_target = swing_start;
        swing_pos = swing_start;
        swing_vel = {};
        swing_lift = 0;
        swing_yaw_start = foot_yaw(h, side);
        swing_yaw = hips;
        reach_known = false;
        settle_step = false;
        crossover = false;
        pending = -1;
        fixed_step = false;
        walk_step = false;
        set_mode(Mode::Step);
    };
    // A walk gathers and loses speed over a step or two; faster walking is
    // made of longer steps, hardly of quicker ones.
    {
        // He pulls up faster than he sets off.
        // Never faster than his legs are good for, that way.
        double tired = max2(h.fatigue[ThighR], h.fatigue[ThighL]);
        V3 to = unrotate(yaw_q(yaw), flat(in.move));
        double most = top_speed - tire_slow * tired, ask = len(to);
        if (ask > 0.01) most /= dsqrt(sqr(to.z / ask) + sqr(to.x / ask * top_speed / side_speed));
        V3 change = clamp_len(flat(in.move), most) - walk_v;
        // (Bending his way costs him less than going faster.)
        const double v = len(walk_v);
        const V3 on = v > 0.05 ? walk_v / v : normalize(change, fwd);
        const double more = dot(change, on), room = (more < 0 ? walk_brake : walk_accel + walk_start * max2(0, 0.5 - v)) * dt;
        const V3 across = change - on * more;
        walk_v += on * clamp(more, -room, room) + clamp_len(across, max2(walk_bend, room / dt) * dt);
    }
    if (mode == Mode::Stand && pending < 0 && len(flat(in.move)) < 0.1) walk_v = {};
    // His going lags a step or so behind his steps: on a bend he steps for a
    // course that much farther round.
    walk_slow += (walk_v - walk_slow) * min2(1, dt / bend_lag);
    const V3 mv = walk_v;
    V3 mv_ahead = mv;
    if (len(mv) > 0.05) {
        V3 on = normalize(mv), late = mv - walk_slow;
        mv_ahead += clamp_len(late - on * dot(late, on), bend_most) * bend_lead;
    }
    const double speed = len(flat(in.move));
    // (Quicker to the side, where every other step can only close up, and backward.)
    const double sideways = max2(0, absd(dot(mv, right)) - absd(dot(mv, fwd))), backward = max2(0, -dot(mv, fwd));
    const double stride_T = clamp(stride_time - cadence_gain * max2(0, len(mv) - 0.4) - side_quick * sideways - back_quick * backward, 0.26, 0.55);

    // Far to turn, he steps round on the spot: a walk that goes nowhere.
    const double to_face = wrap_angle(in.face - yaw);

    // ---- Modes. ---------------------------------------------------------------
    switch (mode) {
    case Mode::Stand: {
        carriage(0.06 + 0.45 * smoothstep(crouch));
        double align = max2(absd(wrap_angle(foot_yaw(h, 0) - hips)), absd(wrap_angle(foot_yaw(h, 1) - hips)));
        double share0 = h.foot_load(0) / max2(h.foot_load(0) + h.foot_load(1), 1.0);
        bool stepping = false;
        // Step when the capture point reaches the edge of the support: the
        // centre of pressure can no longer get past it to bring it back.
        if (margin > -0.012 && (bearing[0] || bearing[1]) && time_in_mode > 0.02) {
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
                double cc = d + 0.05 * share + 0.06;
                bool cr = lat < 0.0 && cc < c;
                if (cr) c = cc;
                if (c < best) { best = c; side = s; crossing = cr; }
            }
            begin_step(side, 0.32, 0);
            crossover = crossing;
            stepping = true;
        }
        // Steps that are not urgent wait for the weight to come off the foot:
        // the capture point is brought over the other foot first.
        if (!stepping && pending < 0 && in.kneel && speed <= 0.1 && time_in_mode > 0.1) {
            pending = 1;
            pend_t = 0;
            pend_why = 2;
        }
        if (in.lunge <= 0) lunging = false;
        // A lunge is made from a level stance, facing where he means to go.
        if (absd(dot(sole(h, 0) - sole(h, 1), fwd)) < 0.35 && !lunging) was_out = false;
        const bool spread = was_out;
        if (!stepping && pending < 0 && in.lunge > 0 && !lunging && speed <= 0.1 && !in.kneel && crouch < 0.1 && !spread &&
            absd(wrap_angle(in.face - yaw)) < 0.15 && align < 0.36) {
            pending = 0;
            pend_t = 0;
            pend_why = 3;
        }
        // (Out in a lunge he recovers his feet before he goes anywhere.)
        // (From feet that a stumble has left astray he would only stumble on.)
        const V3 apart = sole(h, 0) - sole(h, 1);
        const bool neat = absd(dot(apart, rotate(yaw_q(foot_yaw(h, 1) + 0.5 * wrap_angle(foot_yaw(h, 0) - foot_yaw(h, 1))), {0, 0, -1}))) < neat_long && len(apart) < 0.4 && absd(wrap_angle(foot_yaw(h, 0) - foot_yaw(h, 1))) < neat_splay;
        const bool goes = speed > 0.1, settled = len(flat(com_vel)) < 0.15 && time_in_mode > 0.3,
                   spins = !goes && settled && neat && told_round && !in.kneel && in.lunge <= 0;
        if (!stepping && pending < 0 && (goes || spins) && !lunging && !spread && time_in_mode > 0.04) {
            double lat = goes ? dot(flat(in.move), right) : -to_face;  // Turning, the foot on that side first.
            pending = !goes || absd(lat) > 0.5 * speed ? (lat > 0 ? 0 : 1) : (share0 < 0.5 ? 0 : 1);
            pend_t = 0;
            pend_why = 1;
        }
        // Tidying: after recovery steps a stance that is too wide, too long
        // or turned away from the heading is put right, one foot at a time.
        {
            V3 d = sole(h, 0) - sole(h, 1);
            double wide = dot(d, right), longi = absd(dot(d, fwd));
            bool odd = wide > 0.34 || wide < 0.12 || longi > (walk_step ? 0.1 : 0.2) || align > 0.35;
            // (About to step round, he does not tidy his feet first.)
            const bool soon_round = neat && told_round && speed <= 0.1 && !in.kneel && in.lunge <= 0 && !spread && time_in_mode < 1;
            untidy = odd && !lunging && !soon_round ? untidy + dt : 0;
            if (!stepping && pending < 0 && (speed <= 0.1 || spread) && len(flat(com_vel)) < 0.25 && untidy > 0.12) {
                untidy = 0;
                // The foot more out of place against the heading, else the lighter.
                double e0 = absd(wrap_angle(foot_yaw(h, 0) - hips)), e1 = absd(wrap_angle(foot_yaw(h, 1) - hips));
                pending = absd(e0 - e1) > 0.15 ? (e0 > e1 ? 0 : 1) : (share0 < 0.5 ? 0 : 1);
                pend_t = 0;
                pend_why = 0;
            }
        }
        if (!stepping && pending >= 0) {
            pend_t += dt;
            int ps = 1 - pending;
            double sg = pending == 0 ? 1 : -1;
            // Near enough over the other foot: on the side of the step a
            // steady gait has it 4 cm in.
            V3 off = flat(xi) - sole(h, ps);
            // (Before a kneel he is on one leg for long, with the other reaching
            // back: he starts from the middle of the foot, not its inner edge.)
            double inward = dot(off, right) * sg;
            bool ready = pend_why == 1 || pend_why == 3 ? inward < 0.05
                                       : absd(inward - (pend_why == 2 ? -0.002 : 0.0)) < (pend_why == 2 ? 0.008 : 0.018) &&
                                             absd(dot(off, fwd)) < 0.05 && len(flat(com_vel)) < (pend_why == 2 ? 0.08 : 0.15);
            if (ready) {
                int why = pend_why, side = pending;
                begin_step(side, why == 1 ? stride_T : 0.45, 0);
                walk_step = why == 1;
                settle_step = why != 1 && why != 3;
                if (why == 3) {
                    lunging = was_out = fixed_step = true;
                    step_T = lunge_time;
                    swing_target = sole(h, 1) + fwd * min2(in.lunge, lunge_most) + right * 0.17;
                }
                if (why == 2) {
                    mode = Mode::Kneel;
                    steadying = false;
                    fixed_step = true;
                    swing_target = sole(h, 0) - fwd * way.stride - right * way.side;
                }
                stepping = true;
            } else if (pend_t > 1.2 || (pend_why == 1 && !goes && absd(to_face) < 0.2) || (pend_why == 2 && !in.kneel) || (pend_why == 3 && in.lunge <= 0)) {
                pending = -1;
            }
        }
        V3 mid = bearing[0] && bearing[1] ? (sole(h, 0) + sole(h, 1)) * 0.5 : (bearing[0] ? sole(h, 0) : sole(h, 1));
        if (!bearing[0] && !bearing[1]) mid = (sole(h, 0) + sole(h, 1)) * 0.5;
        V3 aim = mid;
        double gain = 1.5;
        if (pending >= 0) { aim = sole(h, 1 - pending); gain = 2.0; }
        target_point = aim;
        V3 pd = flat(xi) + flat(xi - aim) * gain;
        V3 core[2][8];
        int nc[2];
        V3 p[2];
        for (int s = 0; s < 2; ++s) {
            plant(s);
            nc[s] = foot_core(s, 0.008, 0.02, core[s]);
            p[s] = inside(core[s], nc[s], pd);
        }
        double H = stand_h;
        for (int s = 0; s < 2; ++s) H = min2(H, reach_height(s, floor_ankle(s)));
        hold_height(H);
        bear_two(foot(0), p[0], foot(1), p[1], pd);
        break;
    }
    case Mode::Step:
    case Mode::Kneel: {
        // Going down on a knee and coming up, the trunk leans over the front foot.
        double down = mode == Mode::Kneel ? (swing >= 0 ? smoothstep(phase_t / 0.4) : 1 - 0.8 * smoothstep(kneel_depth)) : 0;
        carriage(0.06 + 0.45 * smoothstep(crouch) + way.lean * down);
        if (mode == Mode::Kneel && swing < 0) {
            // ---- Down on one knee, or up from it. -------------------------
            // First the weight goes back between the feet, and only then down:
            // lowered over the front foot, the back hip and the front ankle
            // both come to their stops and throw him forward.
            bool settled = len(flat(kneel_aim - target_point)) < 0.03 && len(flat(xi - target_point)) < 0.06;
            // Come up onto the knee from the floor, he steadies himself there
            // before he goes on.
            if (steadying) {
                V3 b = h.joint_world(toes(1));
                if (time_in_mode < 0.5 && b.y > 0.035) kneel_ball = flat(b);  // The back foot is still coming down.
                bool steady = len(flat(xi - target_point)) < 0.06 && len(com_vel) < 0.15 && tilt < 20 * deg;
                if ((time_in_mode > 0.5 && steady) || time_in_mode > 1.5) steadying = false;
            }
            // Down, his weight is inside the triangle of foot, knee and toes;
            // before he comes up it goes back over the line of the two feet,
            // which is all he will have once the knee is lifted.
            // Told to rise when he is nearly down, he comes to rest on the knee first.
            if (kneel_depth > 0.5 && in.kneel) must_rest = true;
            if (must_rest && kneel_depth >= 1 && (knee_load > 0.9 * way.share || rest_t > 2)) must_rest = false;
            rest_t = must_rest && !in.kneel && kneel_depth >= 1 ? rest_t + dt : 0;
            bool wants_down = in.kneel || steadying || must_rest;
            knee_lean = move_to(knee_lean, wants_down ? 1 : 0, 3.0 * dt);
            rise_wait = wants_down ? 0 : rise_wait + dt;
            bool over = knee_lean <= 0 && absd(off_line) < 0.015 && len(flat(com_vel)) < 0.1;
            bool stay = wants_down || (kneel_depth > 0.98 && !over && rise_wait < 1);
            if (!stay || settled || kneel_depth > 0.02) kneel_depth = move_to(kneel_depth, stay ? 1 : 0, dt / way.lower);
            double k = smoothstep(kneel_depth);
            // The front foot bears flat; the back leg on the ball of its foot
            // and, once he is down, more and more on its knee.
            plant(0);
            for (int seg : {thigh(1), shin(1), foot(1), toes(1)}) wb.t[seg].kind = Track::Stance;
            V3 knee = flat(h.joint_world(shin(1)));
            // (Leant on only once it is felt to bear.)
            bool knee_down = h.knee_force(1) > 20;
            bent = bent || bow_now > 0.02;
            knee_load = move_to(knee_load, stay && kneel_depth > 0.95 ? (knee_down ? way.share : (steadying && time_in_mode < way.trust ? knee_load : min2(knee_load, 0.05))) : 0, 0.7 * dt);
            // Where the ball of the foot came down: the leg is steered from
            // there, or it would follow its own slipping.
            V3 ball = kneel_ball;
            // The back leg's shape: the ankle rises about the ball of the foot
            // as the knee goes down.
            Q fq = yaw_q(plant_yaw[1]);  // Its own heading means nothing with the heel this high.
            double pitch = lerp(0.9, 1.2, k);  // Heel up.
            Q fp = fq * axis_angle(axis_x, -pitch);
            V3 ankle = ball + up * 0.028 + rotate(fp, h.plan.seg[foot(1)].joint - h.plan.seg[toes(1)].joint);
            // No higher than both legs reach, or the back foot would be drawn along.
            double high = min2(stand_h, min2(reach_height(0, floor_ankle(0)), reach_height(1, ankle)));
            double H = lerp(high - 0.01, way.height, k);
            // Down there he feels for the floor with the knee.
            if (stay && kneel_depth > 0.9 && !knee_down) knee_feel = min2(knee_feel + way.seek * dt, way.deepest);
            H -= knee_feel * k;
            // Upright, he lets his weight settle on the knee. Bent forward, or just
            // up from the floor, he sinks no further: all of it has to be his to
            // share out, or he cannot keep his balance.
            if (knee_down && stay && kneel_depth > 0.9 && (bent || from_floor)) H = max2(H, pel.x.y - 0.004);
            V3 hip = pel.x + rotate(pel.q, h.plan.anchor_parent(thigh(1)));
            Leg L = leg_ik(h, hip, ankle, fq);
            drive_rel(h, thigh(1), conj(pel.q) * L.thigh, way.back, 0.04);
            drive_rel(h, shin(1), conj(L.thigh) * L.shin, 0.2, 0.04);
            drive_rel(h, foot(1), conj(L.shin) * fp, way.ball, 0.03);
            drive_angles(h, toes(1), {min2(pitch, 1.0), 0, 0}, 0.6);
            // The two bear along one line; across it there is only the width
            // of a foot. So the weight is taken along that line, and any
            // drift across it is met at once, by both together.
            V3 front = sole(h, 0);
            // (Balanced over where that foot is, not where it was set down.)
            V3 bears_at = flat(h.joint_world(toes(1)));
            V3 along = normalize(bears_at - front, -fwd), across = cross(up, along);
            double span = len(bears_at - front);
            double to = way.between * span;
            // To bring the back foot up at the end, over the front foot.
            if (!stay && kneel_depth <= 0.45) to *= 1 - smoothstep((0.45 - kneel_depth) / 0.45);
            target_point = front + along * to;
            double at_now = dot(kneel_aim - front, along);
            kneel_aim = front + along * move_to(at_now, to, way.shift * dt);
            // With the knee down there is a third corner, off that line, and
            // the weight goes inside the triangle: there he can be held from
            // tipping either way. Going down or coming up there is the line.
            double sk = dot(knee - front, along), dk = dot(knee - front, across);
            V3 mean = kneel_aim + across * (dk * way.inside * knee_load * knee_lean);
            V3 off = flat(xi - mean);
            off_line = dot(xi - front, across);
            // What he feels under him is never quite what he meant: the
            // difference he learns to make up.
            {
                V3 felt{};
                double load = 0;
                for (int seg = 0; seg < seg_count; ++seg) {  // Whatever of him is on the floor.
                    felt += h.b(seg).floor_point * h.b(seg).floor_force;
                    load += h.b(seg).floor_force;
                }
                if (load > 0.3 * weight && meant_known) drawn = clamp(drawn + way.feel_rate * dot(meant - felt / load, across) * dt, -way.feel_most, way.feel_most);
            }
            V3 p = mean + along * (way.along_gain * dot(off, along)) + across * (way.across_gain * dot(off, across));
            double go = dot(p - front, along), drift = dot(p - front, across);
            V3 core[8];
            int nc = foot_core(0, 0.006, 0.03, core);
            V3 side = across * clamp(drift - knee_load * knee_lean * way.inside * dk, -way.reach, way.reach);
            V3 corner[3] = {inside(core, nc, front + along * min2(go, 0.05) + side * 1.5), front + along * span + side, knee};
            // How the three share the weight: as near as can be to where the
            // pressure is wanted, and otherwise the back leg's part mostly on
            // its knee. 
            double back = clamp(go / max2(span, 0.1), 0, 1);
            double usual[3];
            usual[2] = min2(knee_load * clamp(go / max2(sk, 0.1), 0, 1), 0.8);
            usual[1] = clamp(back - usual[2] * sk / max2(span, 0.1), 0, 1 - usual[2]);
            usual[0] = 1 - usual[1] - usual[2];
            double share[3];
            share_three(corner, p, usual, knee_load, way.pull, share);
            hold_height(H);
            Support bears[3] = {{foot(0), corner[0], share[0]}, {foot(1), corner[1], share[1]}, {h.floor_force(thigh(1)) > h.floor_force(shin(1)) ? thigh(1) : shin(1), corner[2], share[2]}};
            cop_des = corner[0] * share[0] + corner[1] * share[1] + corner[2] * share[2];
            meant = cop_des;
            meant_known = true;
            for (int k = 0; k < 2; ++k) bears[k].p += across * drawn;
            solve(bears, 3);
            // (Feet too far apart to get his weight over the front one, he takes
            // it from there standing, and brings them together that way.)
            up_t = !stay && kneel_depth <= 0 ? up_t + dt : 0;
            // (So too if he begins to tip off the line of his feet: up as he is,
            // he can step, and need not wait for it to be too late.)
            if (up_t > 6 || (!stay && kneel_depth < 0.02 && absd(off_line) > 0.03 && absd(off_line + 0.1 * dot(com_vel, across)) > 0.03)) {
                set_mode(Mode::Stand);
                break;
            }
            if (!stay && kneel_depth <= 0 && len(flat(xi) - sole(h, 0)) < 0.06) {
                begin_step(1, 0.45, 0);  // Bring the back foot up beside the front one.
                settle_step = true;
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
        V3 core[8];
        int nc = foot_core(st, 0.010, 0.025, core);
        const bool walking = walk_step && mode == Mode::Step;
        // Recovering, the centre of pressure goes as near the capture point
        // as the foot allows, to hold it back; walking, it stays at the
        // middle of the foot and lets the body fall forward over it.
        V3 p_st = walking ? s_c : inside(core, nc, flat(xi) + (settle_step ? flat(xi - s_c) * (mode == Mode::Kneel ? 2.5 : 1.5) : V3{}));
        if (lunging) {
            // He throws his weight after the foot: pressed from where it will
            // carry him to between the two by the time it lands.
            double e = dexp(omega0 * max2(step_T - phase_t, 0.05));
            V3 there = s_c + flat(swing_target - s_c) * lunge_carry;
            p_st = inside(core, nc, (there - flat(xi) * e) * (1 / (1 - e)));
        }
        auto plan_at = [&](double Tr, double& cost) {
            V3 xT = p_st + flat(xi - p_st) * dexp(omega0 * Tr);
            // The leg itself, thrown forward and stopped again, takes him with it.
            if (walking) xT += (flat(swing_target - swing_pos) * (omega0 * dexp(0.5 * omega0 * Tr)) - swing_vel * dexp(omega0 * Tr)) * leg_swing;
            V3 u;
            if (settle_step && len(flat(xT - s_c)) < 0.16) {
                // Tidying, while the capture point stays over the stance:
                // beside the other foot, square to the heading.
                u = s_c + right * (sg * 0.19);
            } else if (walking) {
                double Tn = stride_T + handover, E = dexp(omega0 * Tn);
                // (Of the step after this one too, his leg will do a part.)
                V3 d = ((mv_ahead + walk_trim) * Tn - mv * (next_leg * 2 * Tn * leg_swing * omega0 * dexp(0.5 * omega0 * Tn))) * (1 / (E - 1));
                u = xT - d + right * (sg * track_width / (1 + E));
            } else {
                V3 out = flat(xT - p_st);
                u = xT + normalize(out, right * sg) * min2(0.06, 0.25 * len(out));
            }
            V3 rel = u - s_c;
            double lat = dot(rel, right) * sg, fw = dot(rel, fwd);
            double latc = clamp(lat, least_width, 0.6), fwc = clamp(fw, -0.5, 0.7);
            if (crossover) {
                // Past the stance foot, in front of it or behind it, clear of it.
                latc = clamp(lat, -0.35, -0.02);
                fwc = fw >= -0.05 ? clamp(fw, 0.17, 0.55) : clamp(fw, -0.4, -0.2);
            }
            double r = dsqrt(latc * latc + fwc * fwc);
            if (r > 0.75) { latc *= 0.75 / r; fwc *= 0.75 / r; }
            V3 uc = s_c + right * (sg * latc) + fwd * fwc;
            double travel = len(uc - swing_pos) - (3.6 * Tr + 0.04);
            cost = len(u - uc) + max2(0, travel);
            return uc;
        };
        if (!fixed_step && phase_t < step_T - 0.04) {
            double Tmin = max2(0.2 + shift_T - phase_t, 0.04);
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
            // Turning, the foot goes on ahead of the trunk.
            // (Unless it only tidies his stance, before he steps round.)
            swing_yaw = settle_step && told_round ? hips : wrap_angle(hips + clamp(to_face, -0.45, 0.45));
        }
        bool shifting = phase_t < shift_T;
        double ph = shifting ? 0 : (phase_t - shift_T) / max2(step_T - shift_T, 0.05);
        // The sole's path over the floor: lift first, then travel so as to
        // arrive with the time left (a time-to-go law that is re-aimed each
        // tick as the target moves).
        if (!shifting) {
            double tau = step_T - phase_t;
            V3 acc{};
            if (ph > 0.06) {
                if (tau > 0.03) acc = (swing_target - swing_pos) * (6 / (tau * tau)) - swing_vel * (4 / tau);
                else acc = (swing_target - swing_pos) * 900 - swing_vel * 60;
            }
            acc = clamp_len(flat(acc), hold_as.swing_peak);
            swing_vel += acc * dt;
            swing_pos += swing_vel * dt;
            swing_pos.y = 0;
        }
        double fy = swing_yaw_start + wrap_angle(swing_yaw - swing_yaw_start) * smoothstep(min2(1, ph * 1.2));
        // Up quickly, along, and down softly.
        double lift = ph < 0.88 ? hold_as.foot_clear * dsin(pi * dsqrt(min2(ph / 0.88, 1))) : -0.05 * min2(1, (ph - 0.88) / 0.15);
        double to_go = len(swing_target - sole(h, swing));
        // Kept clear of the floor until it is nearly over its spot.
        if (ph > 0.1 && ph < 1.0) lift = max2(lift, min2(foot_carry, 0.5 * (to_go - 0.02)));
        // Never lowered faster than a foot is set down.
        swing_lift = max2(lift, swing_lift - hold_as.drop_speed * dt);
        lift = swing_lift;
        Q fq = yaw_q(fy);
        // Set down flat, or, stepping back to kneel, on the ball of the foot
        // with the heel raised.
        double heel = mode == Mode::Kneel ? 0.9 : 0;
        auto ankle_at = [&](V3 sole_at, double pitch) {
            V3 to_ankle = ankle_from_sole(h.plan, swing);
            if (pitch <= 0) return sole_at + rotate(fq, to_ankle);
            V3 from_ball = h.plan.seg[foot(swing)].joint - h.plan.seg[toes(swing)].joint;
            V3 ball = sole_at + rotate(fq, to_ankle - from_ball);
            return ball + rotate(fq * axis_angle(axis_x, -pitch), from_ball);
        };
        double heel_now = heel * smoothstep(ph * 1.3);
        V3 ankle = ankle_at(swing_pos, heel_now) + up * lift;
        target_point = swing_target;
        plant(st);
        V3 a_t = ankle_at(swing_target, heel);
        double H = min2(stand_h, reach_height(st, floor_ankle(st)));
        // Come down only as far as the landing needs, and only as it nears.
        H = lerp(H, min2(H, reach_height(swing, a_t, max2(step_T - phase_t, 0))), smoothstep(ph * 1.5));
        hold_height(max2(H, stand_h - 0.18));
        if (shifting) {
            // Double support: the weight goes over to the new stance foot.
            plant(swing);
            double w = phase_t / shift_T;
            V3 c2[8];
            int n2 = foot_core(swing, 0.008, 0.02, c2);
            Support s[2] = {{foot(st), p_st, w}, {foot(swing), inside(c2, n2, xi), 1 - w}};
            cop_des = s[0].p * w + s[1].p * (1 - w);
            solve(s, 2);
        } else {
            reach(swing, ankle, fq, hold_as.swing_wn);
            if (heel > 0) {
                wb.t[foot(swing)].q = fq * axis_angle(axis_x, -heel_now);
                wb.t[toes(swing)].q = joint_rotation({heel_now, 0, 0}, 0);
            }
            Support s[1] = {{foot(st), p_st, 1}};
            cop_des = p_st;
            solve(s, 1);
        }
        double fl = h.foot_load(swing);
        bool landed = !shifting && ((ph > 0.5 && to_go < 0.06 && fl > 0.1 * weight) || (ph > 0.85 && fl > 0.12 * weight));
        if (landed || phase_t > step_T + 0.25) {
            plant_yaw[swing] = fy;
            ++steps;
            int other = 1 - swing;
            // (Told to stop, he walks on till he has slowed: four or five
            // steps from 0.4 m/s, five or six from 1 m/s.)
            bool on = walking && margin < 0.3 && (max2(speed, len(mv)) > 0.1 || absd(to_face) > 0.1 || len(flat(com_vel)) > walk_out);
            // Learn how fast these steps really go, and lean the next ones.
            if (on) {
                if (walk_since > 0 && walk_since < 1) {
                    V3 went = flat(com - walk_from) / walk_since;
                    walk_trim = clamp_len(walk_trim + (mv - went) * speed_learn, 0.4 * len(mv) + 0.05);
                }
                walk_from = com;
                walk_since = 0;
            } else {
                walk_trim = {};
            }
            swing = -1;
            if (mode == Mode::Kneel) {
                time_in_mode = 0;  // Now lower onto the knee.
                kneel_depth = 0;
                drawn = 0;
                meant_known = false;
                must_rest = false;
                knee_load = 0;
                bent = false;
                knee_feel = 0;
                kneel_aim = flat(xi);
                target_point = V3{9, 0, 9};
                kneel_ball = flat(h.joint_world(toes(1)));
            } else {
                set_mode(Mode::Stand);
                if (on) {  // The next step of a walk.
                    begin_step(other, stride_T, handover);
                    walk_step = true;
                }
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
        reach_on(0.5);
        bool caught = loaded[0] && loaded[1] && tilt < 20 * deg && pel.x.y > 0.78 && margin < 0;
        if (caught && time_in_mode > 0.2) { set_mode(Mode::Stand); break; }
        if (time_in_mode > 0.5 && len(com_vel) < 0.35 && com.y < 0.6) set_mode(Mode::Down);
        break;
    }
    case Mode::Down: {
        if (tilt < 25 * deg && pel.x.y > 0.78 && bearing[0] && bearing[1]) { set_mode(Mode::Stand); break; }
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
        reach_on(0.4);
        if (in.rise && time_in_mode > 1.0) { set_mode(Mode::Rise); rise_known = false; }
        break;
    }
    case Mode::Rise: {
        // Getting up is a run of postures, each sought at a limited speed:
        // over onto the front, up on hands and knees, a foot set forward.
        // From there balance takes over: the trunk comes up over foot and
        // knee, and it is the rise from a kneel.
        double belly = rotate(tho.q, {0, 0, -1}).y;  // -1 with the chest to the floor.
        auto next = [&](int st) { stage = st; time_in_mode = 0; };
        if (!rise_known) {
            // Start from the posture he lies in.
            for (int i = 1; i < seg_count; ++i) rise_cmd[i] = joint_angles_of(conj(h.b(h.plan.seg[i].parent).q) * h.b(i).q, h.j(i).def.twist);
            rise_known = true;
            // The side already higher goes over.
            rise_side = rotate(tho.q, {1, 0, 0}).y > 0 ? 0 : 1;
            next(belly < -0.4 ? 2 : 0);
        }
        // Thrown onto the back again: begin again, over the other side.
        if (stage >= 2 && belly > 0.3) { rise_side = 1 - rise_side; next(0); }
        const RisePose& P = rise_table[stage];
        // Rolling, the leading side is the one that goes over; after that it
        // is the right leg that comes forward, as the kneel expects.
        int lead = stage < 2 ? rise_side : 0;
        auto seek = [&](int seg, V3 want) {
            V3& c = rise_cmd[seg];
            for (int a = 0; a < 3; ++a) c[a] = move_to(c[a], want[a], P.speed * dt);
            drive_angles(h, seg, c, P.firm, 0.04, dt);
        };
        V3 turn = lead ? V3{1, -1, -1} : V3{1, 1, 1};
        for (int k = 0; k < 4; ++k) seek(Abdomen + k, mul(P.trunk[k], turn));
        for (int s = 0; s < 2; ++s) {
            int side = s ? 1 - lead : lead;
            for (int k = 0; k < 4; ++k) {
                seek(arm_segs[side][k], mirror_angles(P.arm[s][k], side));
                seek(arm_segs[side][k + 4], mirror_angles(slack_arm[k + 4], side));
            }
            const int leg[4] = {thigh(side), shin(side), foot(side), toes(side)};
            for (int k = 0; k < 4; ++k) seek(leg[k], mirror_angles(P.leg[s][k], side));
        }
        double t = time_in_mode;
        switch (stage) {
        case 0: if (t > P.time) next(1); break;
        case 1:
            if (belly < -0.5) next(2);
            else if (t > P.time) { rise_side = 1 - rise_side; next(0); }
            break;
        case 2: case 3: case 4: if (t > P.time) next(stage + 1); break;
        default:
            if (t > P.time) {
                set_mode(Mode::Kneel);
                rise_known = false;
                steadying = true;
                from_floor = true;
                bent = false;
                knee_feel = off_the_floor.start;
                drawn = 0;
                meant_known = false;
                must_rest = false;
                straighten = 0;
                for (int i = Pelvis; i <= Head; ++i) lean_from[i] = h.b(i).q;
                for (int s = 0; s < 2; ++s)
                    for (int k = 0; k < 8; ++k) arm_cmd[s][k] = mirror_angles(rise_cmd[arm_segs[s][k]], s);
                kneel_aim = flat(xi);
                kneel_ball = flat(h.joint_world(toes(1)));
                knee_load = off_the_floor.share;
                swing = -1;
                kneel_depth = 1;
                yaw = heading(pel.q);
                plant_yaw[0] = foot_yaw(h, 0);
                plant_yaw[1] = yaw;
            }
        }
        break;
    }
    }
}

}  // namespace misura
