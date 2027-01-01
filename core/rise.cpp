// Struck in the face with the point he goes down, and it takes him a while to be up again.
//
//   1  He lies as he fell: nobody has drawn it, he falls as a body falls.
//   2  He finds out where he is: over on his belly, up on an elbow, the knees drawn in.
//   3  On hands and knees.
//   4  A foot under him, and his hands off the floor.
//   5  On both feet, still bent.
//   6  He stands.
//
// From 3 on he goes where he is told all the while: on all fours, then on a knee and a foot, then stooping. From 4 on he has a
// hand for his sword, and wards with it; from 5 on he strikes. Lost, he takes it up from wherever he is, if it is in reach of
// him, but not on hands and knees: there they bear him. Told to stay low (crouch, or kneel) he stays at the stage he is at.
//
// 2 and 3 are postures of their own, here; 4 and 5 are how he kneels and stoops anyway (motion.cpp), so that everything he does on
// his feet he does there as well. Between how he is and how he is to be he always goes through the angles of his joints, and
// however he lies, what is lowest of him is on the floor.
#include "duel.hpp"

namespace misura {
void stay_in_yard(V3& move, const V3& at, double yard);      // duel.cpp
// A sword in the hand does not go through the floor: it is turned up about the fist.
bool over_floor(const SwordDef& d, const V3& fist_at, Q& q, V3& x) {
    const V3 along = rotate(q, axis_y);
    const double ahead = d.blade - d.lead, behind = d.grip_len + d.lead + 2 * d.pommel_r, up_ = clamp(along.y, (0.012 - fist_at.y) / ahead, max2((fist_at.y - 0.012) / behind, (0.012 - fist_at.y) / ahead));
    if (absd(up_ - along.y) < 1e-6) return false;
    const double s = clamp(up_, -0.99, 0.99);
    const Q turn = from_to(along, normalize(flat(along), {0, 0, -1}) * dsqrt(1 - s * s) + up * s);
    q = qnormalize(turn * q);
    x = fist_at + rotate(turn, x - fist_at);
    return true;
}

namespace {
constexpr double dg = pi / 180;
V3 other(const V3& a) { return {a.x, -a.y, -a.z}; }      // The same bend on the left.
double whole(double x) { return static_cast<double>(static_cast<long long>(x * 1e6 + (x < 0 ? -0.5 : 0.5))) * 1e-6; }
// (How a body has come to lie is known to a tenth of a millimetre and no better: the same fall, seen from the other end of the
// court, is to be the same.)
double rough(double x) { return static_cast<double>(static_cast<long long>(x * 1e4 + (x < 0 ? -0.5 : 0.5))) * 1e-4; }
V3 rough(const V3& v) { return {rough(v.x), rough(v.y), rough(v.z)}; }
Q rough(const Q& q) { const double s = q.w < 0 ? -1 : 1; return qnormalize({rough(q.w * s), rough(q.x * s), rough(q.y * s), rough(q.z * s)}); }

// A posture on the floor: how the hips lie to the way he faces (bent forward, rolled to his right), and the angles of his joints, deg.
struct Posture {
    double bow, roll;
    V3 belly, chest, neck, head;
    V3 arm[2][4];      // Each as for the right side: shoulder girdle, shoulder, elbow, hand.
    V3 leg[2][3];      // Hip, knee, ankle.
};
// On his left side, drawn together: so he comes over from his back.
const Posture aside = {86, -78,
    {-12, 0, 0}, {-10, 0, 0}, {-6, 0, 0}, {-4, 0, 0},
    {{{0, 14, 0}, {62, 20, 6}, {84, 40, 0}, {0, 0, 0}}, {{0, 10, 6}, {70, 0, 8}, {112, 30, 0}, {0, 0, 0}}},
    {{{62, 0, 6}, {-84, 0, 0}, {-20, 0, 0}}, {{46, 0, 4}, {-78, 0, 0}, {-20, 0, 0}}}};
// On his left elbow, his right hand on the floor before him, the left knee drawn in.
const Posture propped = {84, -24,
    {12, 4, 0}, {16, 8, 0}, {14, 10, 0}, {2, 12, 6},
    {{{0, 6, 6}, {112, 10, 34}, {62, 50, 0}, {0, 0, 24}}, {{0, 8, 12}, {66, -20, 26}, {98, 60, 0}, {0, 0, 0}}},
    {{{10, 0, 10}, {-24, 0, 0}, {-34, 0, 0}}, {{58, 0, 34}, {-92, 0, 0}, {-30, 0, 0}}}};
const Posture all_fours = {80, 0,
    {5, 0, 0}, {6, 0, 0}, {26, 0, 0}, {20, 0, 0},
    {{{0, 8, 0}, {74, 0, 8}, {10, 60, 0}, {0, 0, 60}}, {{0, 8, 0}, {74, 0, 8}, {10, 60, 0}, {0, 0, 60}}},
    {{{78, 0, 6}, {-88, 0, 0}, {-42, 0, 0}}, {{78, 0, 6}, {-88, 0, 0}, {-42, 0, 0}}}};
const V3 loose_hand[4] = {{0, 0, -0.35}, {0, 0, -0.30}, {0.1, 0, -0.2}, {0, 0, -0.2}};
const V3 fist[4] = {{0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}};

Posture mix(const Posture& a, const Posture& b, double t) {
    Posture r;
    r.bow = lerp(a.bow, b.bow, t); r.roll = lerp(a.roll, b.roll, t);
    r.belly = vlerp(a.belly, b.belly, t); r.chest = vlerp(a.chest, b.chest, t); r.neck = vlerp(a.neck, b.neck, t); r.head = vlerp(a.head, b.head, t);
    for (int s = 0; s < 2; ++s) {
        for (int k = 0; k < 4; ++k) r.arm[s][k] = vlerp(a.arm[s][k], b.arm[s][k], t);
        for (int k = 0; k < 3; ++k) r.leg[s][k] = vlerp(a.leg[s][k], b.leg[s][k], t);
    }
    return r;
}

// Every part of him, hung one on the other.
void hang(const BodyPlan& plan, const Performer::Figure& f, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x) {
    q[Pelvis] = f.q[Pelvis];
    x[Pelvis] = f.at;
    for (int i = 1; i < seg_count; ++i) {
        const int on = plan.seg[i].parent;
        q[i] = q[on] * f.q[i];
        x[i] = x[on] + rotate(q[on], plan.anchor_parent(i)) - rotate(q[i], plan.anchor_child(i));
    }
}
// How far the lowest of him is over the floor. (`arms`: or only of what he lies on, if they are not to bear him.)
double lowest(const BodyPlan& plan, const std::array<Q, seg_count>& q, const std::array<V3, seg_count>& x, bool arms = true) {
    double low = 9;
    for (int i = 0; i < seg_count; ++i) {
        if ((i >= FingersR && i <= ThumbtipR) || (i >= FingersL && i <= ThumbtipL)) continue;
        if (!arms && i >= ClavR && i <= ThumbtipL) continue;
        for (const auto& c : plan.seg[i].shapes)
            for (const V3* e : {&c.a, &c.b}) low = min2(low, x[i].y + rotate(q[i], *e).y - c.r);
    }
    return low;
}
}  // namespace

// ---- How he is moved. -----------------------------------------------------------------------------------------------

Performer::Figure Performer::figure(const World& w, const Human& h, int weapon) {
    Figure f;
    f.at = h.b(Pelvis).x;
    f.q[Pelvis] = h.b(Pelvis).q;
    for (int i = 1; i < seg_count; ++i) f.q[i] = conj(h.b(h.plan.seg[i].parent).q) * h.b(i).q;
    if (weapon >= 0) {
        const Body &H = h.b(HandR), &W = w.bodies[weapon];
        blade_was_ = conj(H.q) * W.q;
        blade_off_ = unrotate(H.q, W.x - H.x);
    }
    return f;
}

void Performer::sets_out(const World& w, const Human& h, int weapon, double takes, bool upright) {
    was_ = figure(w, h, weapon);
    const Q Qy = yaw_q(yaw);
    was_.at = rotate(Qy, rough(unrotate(Qy, was_.at - root)));
    was_.q[Pelvis] = Qy * rough(conj(Qy) * was_.q[Pelvis]);
    for (int i = 1; i < seg_count; ++i) was_.q[i] = rough(was_.q[i]);
    blade_was_ = rough(blade_was_);
    blade_off_ = rough(blade_off_);
    melds_ = 0;
    meld_takes_ = takes;
    melds_world_ = upright;
}

// From how he was to how he is drawn.
void Performer::melds(const BodyPlan& plan, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, bool armed, Q& sword_q, V3& sword_x, double dt) {
    melds_ = min2(1, melds_ + dt / meld_takes_);
    const double k = smoothstep(melds_);
    const Q lies = conj(q[HandR]) * sword_q;
    const V3 off = armed ? unrotate(q[HandR], sword_x - x[HandR]) : V3{};
    Figure f;
    f.at = vlerp(was_.at + root, x[Pelvis], k);
    f.q[Pelvis] = qslerp(was_.q[Pelvis], q[Pelvis], k);
    // (Off the floor each part goes its own short way to where it will be; over from his back he goes with all his joints.)
    std::array<Q, seg_count> then;
    then[Pelvis] = was_.q[Pelvis];
    for (int i = 1; i < seg_count; ++i) then[i] = then[plan.seg[i].parent] * was_.q[i];
    std::array<Q, seg_count> now;
    now[Pelvis] = f.q[Pelvis];
    for (int i = 1; i < seg_count; ++i) {
        const int on = plan.seg[i].parent;
        f.q[i] = melds_world_ ? conj(now[on]) * qslerp(then[i], q[i], k) : qslerp(was_.q[i], conj(q[on]) * q[i], k);
        now[i] = now[on] * f.q[i];
    }
    V3 ankle[2];
    Q sole[2], tip[2];
    if (melds_world_) {
        // His feet: from where they were to where they are to be, a little over the floor.
        std::array<Q, seg_count> q_;
        std::array<V3, seg_count> x_;
        Figure before = was_;
        before.at = was_.at + root;
        hang(plan, before, q_, x_);
        for (int s = 0; s < 2; ++s) {
            const V3 there = x[foot(s)] + rotate(q[foot(s)], plan.anchor_child(foot(s))), was = x_[foot(s)] + rotate(q_[foot(s)], plan.anchor_child(foot(s)));
            ankle[s] = vlerp(was, there, k) + up * ((s ? 0.03 : 0.07) * dsin(pi * k));
            sole[s] = qslerp(q_[foot(s)], q[foot(s)], k);
            tip[s] = qslerp(q_[toes(s)], q[toes(s)], k);
        }
    }
    hang(plan, f, q, x);
    if (melds_world_) {
        const V3 ahead = rotate(yaw_q(yaw), V3{0, -0.15, -1});
        for (int s = 0; s < 2; ++s) {
            const V3 hip = x[Pelvis] + rotate(q[Pelvis], plan.anchor_parent(thigh(s)));
            const V3 knee = bent(hip, ankle[s], plan.thigh_len, plan.shin_len, ahead);
            q[thigh(s)] = hangs(hip, knee, ahead);
            q[shin(s)] = hangs(knee, hip + normalize(ankle[s] - hip) * min2(len(ankle[s] - hip), plan.thigh_len + plan.shin_len - 1e-4), ahead);
            q[foot(s)] = sole[s];
            q[toes(s)] = tip[s];
            for (int i : {thigh(s), shin(s), foot(s), toes(s)}) x[i] = x[plan.seg[i].parent] + rotate(q[plan.seg[i].parent], plan.anchor_parent(i)) - rotate(q[i], plan.anchor_child(i));
        }
        const double low = lowest(plan, q, x);
        if (low < 0) for (V3& v : x) v.y -= low;
    }
    if (armed) {
        sword_q = qnormalize(q[HandR] * qslerp(blade_was_, lies, k));
        sword_x = x[HandR] + rotate(q[HandR], vlerp(blade_off_, off, k));
    }
}

// However he comes from the one to the other, no joint goes round quicker than a man's does, and his hips go no faster than he can
// bring them there. Whether he was held back by it.
bool Performer::bridles(const Human& h, std::array<Q, seg_count>& q, std::array<V3, seg_count>& x, bool armed, Q& sword_q, V3& sword_x, double dt, const SwordDef* lifts) {
    const Q lies = conj(q[HandR]) * sword_q;
    const V3 off = armed ? unrotate(q[HandR], sword_x - x[HandR]) : V3{};
    Figure f;
    bool held = false;
    const V3 goes = x[Pelvis] - h.b(Pelvis).x;
    f.at = h.b(Pelvis).x + clamp_len(goes, 5.0 * dt);
    held = len(goes) > 5.0 * dt;
    for (int i = 0; i < seg_count; ++i) {
        const Q now = i ? conj(q[h.plan.seg[i].parent]) * q[i] : q[0], was = i ? conj(h.b(h.plan.seg[i].parent).q) * h.b(i).q : h.b(0).q;
        const V3 turn = qlog(now * conj(was));
        const double most = (i ? 19 : 13) * dt;
        f.q[i] = len(turn) > most ? qnormalize(qexp(clamp_len(turn, most)) * was) : now;
        held = held || len(turn) > most;
    }
    if (armed && lifts) { const V3 at = x[HandR] + rotate(q[HandR], V3{-0.030, -0.028, 0}); if (!held) return over_floor(*lifts, at, sword_q, sword_x); }
    if (!held) return false;
    hang(h.plan, f, q, x);
    // (Nor does any of him go through the floor for it.)
    if (const double low = min2(lowest(h.plan, q, x, false), lowest(h.plan, q, x) + 0.05); low < -0.03) for (V3& v : x) v.y -= low + 0.03;
    if (armed) {
        sword_q = qnormalize(q[HandR] * lies);
        sword_x = x[HandR] + rotate(q[HandR], off);
        if (lifts) over_floor(*lifts, x[HandR] + rotate(q[HandR], V3{-0.030, -0.028, 0}), sword_q, sword_x);
    }
    return true;
}

void Performer::lands(World& w, Human& h) {
    const V3 along = flat(h.b(Thorax).x - h.b(Pelvis).x);
    // (He goes on the way his head lies.)
    if (len(along) > 0.05) yaw = datan2(-along.x, -along.z);
    yaw = rough(yaw);
    root = rough(flat(h.b(Pelvis).x));
    vel = {};
    on = true;
    grabs_ = 0;
    fours.on = false;
    footing.stands();
    w.forget_contacts(h.first_body, seg_count);
}

// So his arm lies drawn up to his chest when it bears him no longer. (A leg he drags out straight behind him.)
const V3 tucked[4] = {{0, 12, 4}, {34, 48, 0}, {128, 20, 0}, {0, 0, -15}};

void Performer::crawls(World& w, Human& h, int weapon, const Low& low) {
    const double dt = w.params.dt;
    const BodyPlan& plan = h.plan;
    const double up_ = clamp(low.level - 2, 0, 1);
    // (Over on his side first; then on his elbow; and from there up on his hands.)
    Posture p = up_ < 0.30 ? aside : up_ < 0.62 ? mix(aside, propped, smoothstep((up_ - 0.30) / 0.32)) : mix(propped, all_fours, smoothstep((up_ - 0.62) / 0.38));
    if (low.writhes > 0) {
        // His knees come up and go out again, one after the other, and he curls about himself.
        const double a = dsin(low.at), b = dsin(low.at * 0.73 + 1.1), much = low.writhes * (1 - 0.7 * up_);
        p.leg[0][0].x += 34 * much * a; p.leg[0][1].x -= 30 * much * max2(0, a);
        p.leg[1][0].x += 30 * much * b; p.leg[1][1].x -= 26 * much * max2(0, b);
        p.belly.x -= 9 * much * (0.5 + 0.5 * a); p.chest.x -= 8 * much * (0.5 + 0.5 * b);
        p.neck.x -= 10 * much * b; p.roll += 9 * much * b;
        p.arm[1][1].x += 16 * much * b; p.arm[1][2].x += 12 * much * a;
    }
    Limbs limbs = low.limbs;
    if (low.armed) limbs.s[ArmR] *= 0.90;       // (On his knuckles.)
    double useless[limb_count];
    for (int k = 0; k < limb_count; ++k) useless[k] = smoothstep((0.42 - limbs.s[k]) / 0.16) * smoothstep((up_ - 0.45) / 0.35);
    for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 4; ++k) p.arm[s][k] = vlerp(p.arm[s][k], tucked[k], useless[ArmR + s]);
    const auto bends = [&](Figure& f, int i, const V3& angles) { f.q[i] = joint_rotation(angles * dg, plan.seg[i].j.twist); };
    const auto drawn_so = [&](const Q& hips) {
        Figure f;
        f.q[Pelvis] = hips * axis_angle(axis_x, -p.bow * dg) * axis_angle(axis_y, p.roll * dg);
        bends(f, Abdomen, p.belly); bends(f, Thorax, p.chest); bends(f, Neck, p.neck); bends(f, Head, p.head);
        for (int s = 0; s < 2; ++s) {
            const int arm[4] = {clav(s), upper_arm(s), forearm(s), hand(s)}, leg[3] = {thigh(s), shin(s), foot(s)};
            const bool holds = s == 0 && (low.armed || low.grabs);
            for (int k = 0; k < 4; ++k) {
                V3 at = p.arm[s][k];
                if (holds && k == 3) at = at * 0.15;      // (On his knuckles, for what he has in them.)
                bends(f, arm[k], s ? other(at) : at);
            }
            for (int k = 0; k < 3; ++k) bends(f, leg[k], s ? other(p.leg[s][k]) : p.leg[s][k]);
            bends(f, toes(s), {8, 0, 0});
            const int tips[4] = {fingers(s), fingertips(s), thumb(s), thumbtip(s)};
            for (int k = 0; k < 4; ++k) { const V3 v = holds ? fist[k] : loose_hand[k]; f.q[tips[k]] = joint_rotation(s ? other(v) : v, plan.seg[tips[k]].j.twist); }
        }
        return f;
    };
    std::array<Q, seg_count> q;
    std::array<V3, seg_count> x;
    const V3 behind{0, 0, 0.16 * up_};          // (His hips are behind the middle of him.)
    const V3 palm{-0.030, -0.028, 0};
    auto palm_of = [&](int s) { return s ? V3{-palm.x, palm.y, palm.z} : palm; };

    // Where his hands and knees belong, as he faces; how they lie; and how high his hips are on them.
    V3 home[limb_count];
    Q lay[2];
    double palm_y[2], hips_y = 0;
    {
        const Q Qy = yaw_q(yaw);
        Figure f = drawn_so(Qy);
        f.at = root + rotate(Qy, behind);
        hang(plan, f, q, x);
        const double lift = -lowest(plan, q, x);
        hips_y = f.at.y + lift;
        for (int s = 0; s < 2; ++s) {
            const V3 hand_ = x[hand(s)] + rotate(q[hand(s)], palm_of(s)), knee = x[shin(s)] + rotate(q[shin(s)], plan.anchor_child(shin(s)));
            home[ArmR + s] = flat(hand_);
            home[LegR + s] = flat(knee);
            lay[s] = conj(Qy) * q[hand(s)];
            palm_y[s] = hand_.y + lift;
        }
    }
    // It is they that take him on, and round, and that he hangs on: see footing.hpp.
    const double quick = lerp(0.9, 2.6, up_), turn = wrap_angle(low.face - yaw);
    const V3 middle = root + rotate(yaw_q(yaw), V3{0, 0, -0.06 * up_});
    if (!fours.on || up_ < 0.55) fours.begin(home, yaw);
    if (up_ < 0.55) {
        // (On his side and his elbow he shoves himself about, as he can.)
        const double push = wheels(limbs, turn < 0 ? -1 : 1);
        yaw = wrap_angle(yaw + clamp(turn, -quick * push * dt, quick * push * dt));
        vel += clamp_len(flat(low.move) * paces(limbs) - vel, 9 * dt);
    } else {
        fours.step(home, middle, yaw, vel, flat(low.move), turn, limbs, quick, dt);
        yaw = wrap_angle(yaw + fours.spin * dt);
    }
    // (What it adds up to stays: so it is taken no finer than it is known.)
    vel = {whole(vel.x), 0, whole(vel.z)};
    yaw = whole(yaw);
    root += vel * dt;
    const Q Qy = yaw_q(yaw);
    const double stands_on = smoothstep((up_ - 0.55) / 0.30);
    // How he hangs on them: down toward the one that gives.
    const Q hangs_so = Qy * axis_angle(axis_x, -fours.pitch * stands_on) * axis_angle(axis_z, -fours.roll * stands_on);
    Figure f = drawn_so(hangs_so);
    f.at = root + rotate(Qy, behind);
    f.at.y = hips_y - 0.5 * fours.drop * stands_on;
    hang(plan, f, q, x);
    if (stands_on > 0) {
        // His knees stay where they are on the floor, and his hands; the rest of him goes over them.
        for (int s = 0; s < 2; ++s) {
            const double k = stands_on, drags = useless[LegR + s];
            const Fours::Prop& prop = fours.prop[LegR + s];
            const V3 hip = x[Pelvis] + rotate(q[Pelvis], plan.anchor_parent(thigh(s))), back = rotate(yaw_q(prop.turned), {0, 0, 1});
            const double floor_ = 0.056 + prop.at.y, high = clamp(hip.y - floor_, 0.1, plan.thigh_len - 1e-3), far = dsqrt(sqr(plan.thigh_len) - sqr(high));
            V3 to = flat(prop.at - hip);
            // (Its length is what it is: what is over goes behind him.)
            const double l = len(to);
            if (l > far) to = to * (far / l);
            else { const double b = dot(to, back); to += back * (-b + dsqrt(max2(0, b * b + far * far - l * l))); }
            const V3 knee = flat(hip) + to + up * floor_, ankle = knee + back * (plan.shin_len * 0.985) + up * (0.02 + 0.6 * prop.at.y);
            Q up_leg = hangs(hip, knee, rotate(Qy, {0, 0, -1})), low_leg = hangs(knee, ankle, {0, -1, 0});
            if (drags > 0) {
                const double all = plan.thigh_len + plan.shin_len - 0.012, down = clamp(hip.y - 0.085, 0, all - 0.05);
                const V3 heel = flat(hip) + back * dsqrt(sqr(all) - sqr(down)) + up * (hip.y - down), bends_to = rotate(Qy, {0, -0.6, -1});
                const V3 at = bent(hip, heel, plan.thigh_len, plan.shin_len, bends_to);
                up_leg = qslerp(up_leg, hangs(hip, at, bends_to), drags);
                low_leg = qslerp(low_leg, hangs(at, heel, bends_to), drags);
            }
            f.q[thigh(s)] = qslerp(f.q[thigh(s)], conj(q[Pelvis]) * up_leg, k);
            f.q[shin(s)] = qslerp(f.q[shin(s)], conj(up_leg) * low_leg, k);
        }
        hang(plan, f, q, x);
        // (On the floor with his knees, whatever his hands do.)
        for (V3 lift = {0, -lowest(plan, q, x, false), 0}; V3& v : x) v += lift;
        f.at = x[Pelvis];
        const Q in_chest = conj(q[Thorax]);
        for (int s = 0; s < 2; ++s) {
            const double k = stands_on * (1 - useless[ArmR + s]);
            if (k <= 0) { for (int j = 0; j < 4; ++j) prop_arm_[s][j] = p.arm[s][j] * dg; continue; }
            const Fours::Prop& prop = fours.prop[ArmR + s];
            V3 want = rotate(in_chest, V3{prop.at.x, palm_y[s] + prop.at.y, prop.at.z} - x[Thorax]);
            Q turned = in_chest * yaw_q(prop.turned) * lay[s];
            // (No farther than his arm is long.)
            const V3 shoulder = V3{s ? -0.185 : 0.185, 0.085, 0};
            want = shoulder + clamp_len(want - shoulder, 0.585);
            if (s) { want = {-want.x, want.y, want.z}; turned = {turned.w, turned.x, -turned.y, -turned.z}; }
            // (From how the arm was, or the elbow might go over to the other side from one moment to the next.)
            V3 angles[4];
            for (int j = 0; j < 4; ++j) angles[j] = props_known_ ? prop_arm_[s][j] : p.arm[s][j] * dg;
            arm_reach(plan, palm, want, turned, axis_y, 0.3, angles, props_known_ ? 4 : 12);
            for (int j = 0; j < 4; ++j) {
                if (props_known_) angles[j] = prop_arm_[s][j] + clamp_len(angles[j] - prop_arm_[s][j], 13 * dt);
                prop_arm_[s][j] = angles[j] = rough(angles[j]);
            }
            const int seg[4] = {clav(s), upper_arm(s), forearm(s), hand(s)};
            for (int j = 0; j < 4; ++j) {
                V3 v = vlerp(p.arm[s][j] * dg, angles[j], k);
                v = rough(v);
                f.q[seg[j]] = joint_rotation(s ? other(v) : v, plan.seg[seg[j]].j.twist);
            }
        }
        props_known_ = true;
        hang(plan, f, q, x);
        const double low_ = lowest(plan, q, x);
        if (low_ < 0) for (V3& v : x) v.y -= low_;
    } else { props_known_ = false; for (V3 lift = {0, -lowest(plan, q, x), 0}; V3& v : x) v += lift; }
    grabs_ = clamp(grabs_ + (low.grabs ? dt : -dt) / 0.16, 0, 1);
    if (low.grabs) grab_at_ = low.grab;
    if (grabs_ > 0) {
        // His right arm goes out after it along the floor.
        const Q in_chest = conj(q[Thorax]);
        const V3 to = rotate(in_chest, grab_at_ - x[Thorax]);
        V3 angles[4];
        static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
        for (int k = 0; k < 4; ++k) angles[k] = p.arm[0][k] * dg;
        arm_reach(plan, {-0.030, -0.028, 0}, to, from_to(-axis_y, normalize(to)), axis_y, 0, angles, 30);
        for (int k = 0; k < 4; ++k) f.q[seg[k]] = joint_rotation(vlerp(p.arm[0][k] * dg, angles[k], smoothstep(grabs_)), plan.seg[seg[k]].j.twist);
        hang(plan, f, q, x);
        for (V3 lift = {0, -lowest(plan, q, x), 0}; V3& v : x) v += lift;
    }
    Q sword_q;
    V3 sword_x;
    if (low.armed) {
        const SwordDef& d = sword_def(low.kind);
        sword_q = qnormalize(q[HandR] * ArmPose{}.in_hand(low.kind));
        const V3 held = V3{0, d.lead, 0} - d.com, at = x[HandR] + rotate(q[HandR], V3{-0.030, -0.028, 0});
        // It lies along the floor before him, whichever way his hand would have it.
        const V3 along = rotate(sword_q, axis_y), level = normalize(flat(along) + up * clamp((0.03 - at.y) / d.blade, -0.25, 0.05), rotate(Qy, {0, 0, -1}));
        sword_q = qnormalize(from_to(along, level) * sword_q);
        sword_x = at - rotate(sword_q, held);
    }
    if (melds_ < 1) {
        melds(plan, q, x, low.armed, sword_q, sword_x, dt);
        // (Nor does he hang in the air on the way.)
        // (Lying on them his arms do not lift him; but nor are they under it.)
        const double whole_ = lowest(plan, q, x), over = up_ > 0.45 ? whole_ : min2(lowest(plan, q, x, false), whole_ + 0.05);
        for (V3& v : x) v.y -= over;
        sword_x.y -= over;
    }
    if (bridles(h, q, x, low.armed, sword_q, sword_x, dt)) {
        const double lift = max2(0, max2(-lowest(plan, q, x, false), -lowest(plan, q, x) - 0.05));
        for (V3& v : x) v.y += lift;
        sword_x.y += lift;
    }
    if (low.armed) over_floor(sword_def(low.kind), x[HandR] + rotate(q[HandR], V3{-0.030, -0.028, 0}), sword_q, sword_x);
    auto carry = [&](Body& b, const V3& to, const Q& as) {
        b.led = true;
        b.v = (to - b.x) / dt;
        b.w = qlog(as * conj(b.q)) / dt;
    };
    for (int i = 0; i < seg_count; ++i) carry(h.b(i), x[i], qnormalize(q[i]));
    if (low.armed) {
        carry(w.bodies[weapon], sword_x, sword_q);
        for (auto& g : w.grips)
            if (g.weapon == weapon && g.hand == h.first_body + HandR) { g.on = true; g.rest = ArmPose{}.in_hand(low.kind); g.at_weapon = g.nominal_at; g.in_fingers = g.seating = g.fast = false; g.strain = 0; }
    }
}

void Performer::gets_off(World& w, Human& h, int weapon, Sword kind) {
    sets_out(w, h, weapon, 0.30, true);
    bridled_ = true;
    fours.on = false;
    footing.stands();
    went_ = vel;
    const Style& style = school(kind).style;
    const Q Qy = yaw_q(yaw);
    for (int s = 0; s < 2; ++s) {
        foot_[s] = Foot{};
        V3 at = style.foot[s];
        at.z += s ? 0.16 : -0.12;
        foot_[s].at = root + rotate(Qy, at);
        foot_[s].turned = yaw + style.turned[s];
    }
    for (int s = 0; s < 2; ++s) {
        const int seg[4] = {clav(s), upper_arm(s), forearm(s), hand(s)};
        for (int k = 0; k < 4; ++k) {
            const V3 a = joint_angles_of(was_.q[seg[k]], h.plan.seg[seg[k]].j.twist);
            arm_[s][k] = s ? V3{a.x, -a.y, -a.z} : a;
            arm_[s][k] = {whole(arm_[s][k].x), whole(arm_[s][k].y), whole(arm_[s][k].z)};
        }
    }
    for (V3& v : aside_) v = {};
    for (int k = 0; k < 4; ++k) told_[k] = arm_[0][k];
    hand_off_ = hand_round_ = {};
    for (int k = 0; k < 4; ++k) fingers_[k] = loose_hand[k];
    arms_known_ = true;
    fresh_ = false;
    seized_ = 1;
    kneel_ = 1;
    crouch_ = lean_ = reach_ = reach_v_ = press_ = press_v_ = turn_ = hop_ = stoop_ = stoop_v_ = 0;
    bow_ = 0.5; bow_v_ = side_ = side_v_ = low_ = low_v_ = twist_ = twist_v_ = limp_ = nod_ = nod_v_ = dip_ = dip_v_ = 0;
    sink_ = 0;
    sway_ = sway_v = snap_ = snap_v_ = pace_ = {};
    skips_ = kicks_ = false;
}

// ---- What he does. ---------------------------------------------------------------------------------------------------

namespace {
// How long each stage takes a sound man, s: from 1 on. (The first lasts till he has come to lie, this long at the least.)
constexpr double stays[6] = {0, 0.55, 0.60, 0.42, 0.42, 0.36};
constexpr double longest = 1.00;
}

void Combatant::fells(World& w, const V3& push) {
    go(Doing::Floored, 1);
    rise = 1;
    lain_ = 0;
    act = Act::None;
    foul = Foul::None;
    spent = true;
    strong = running = answering = guesses = braced = rich = winds_ = false;
    charge = open_for = owed_ = wrests = shoved_for_ = slides_for_ = finds_ = coiled_ = 0;
    coil = -1;
    told_ = 0;
    skip_for_ = foul_for_ = 0;
    takes_up_ = founds_ = false;
    presses = -1;
    on_it = false;
    caught = Caught{};
    lets_be();
    p.let_go(w, h, has_ ? weapon : -1);
    h.clings = has_;
    for (auto& g : w.grips) if (g.weapon == weapon && g.hand == h.first_body + HandR) g.fast = has_;
    // His head goes first, and the rest of him after it; his knees only give.
    for (int i = 0; i < seg_count; ++i) {
        Body& b = h.b(i);
        b.v = b.v * 0.4 + push * smoothstep(b.x.y / 1.55);
        b.w = b.w * 0.3;
    }
    if (has_) { Body& W = w.bodies[weapon]; W.v = h.b(HandR).v; W.w = {}; }
    h.set_limp(true);
    h.update_muscles(w.params.dt);
}

// Struck on his knee or bent he is back on his knee. (Lower he does not sink: nobody is to be kept on the floor by being struck there.
// He rolls away from it.)
void Combatant::sinks_back(const V3& push) {
    if (rise < 2) return;
    if (rise >= 4) rise = max2(4, rise - 1);
    else p.lies_at(p.root, clamp_len(flat(push), 1) * 2.2);
}

void Combatant::rises(const Order& o, double dt) {
    const int at = static_cast<int>(rise);
    if (at < 2 || at > 5) return;
    // (One who is done for comes no farther than his hands and knees; and before long not so far.)
    if (trauma.down()) {
        if (!trauma.may_crawl()) { rise = max2(2.45, rise - dt / 0.9); return; }
        if (rise > 3.90) return;
    }
    // (He stays down if he is told to; and what is hurt makes it slower.)
    if ((o.crouch || o.kneel) && !trauma.down()) return;
    // It is his arms that push him up off the floor, the better leg that is put under him, the one before him that lifts him, and both
    // that straighten him.
    const Limbs l = limbs();
    const double arms = 0.5 * (l.s[ArmR] + l.s[ArmL]), better = max2(l.s[LegR], l.s[LegL]);
    const double by = at == 2 ? 0.65 * arms + 0.175 * (l.s[LegR] + l.s[LegL]) : at == 3 ? 0.35 * arms + 0.40 * better + 0.25 * l.legs() : at == 4 ? 0.70 * l.s[LegR] + 0.30 * l.s[LegL] : 0.5 * (l.s[LegR] + l.s[LegL]);
    const double slow = (1.15 - 0.15 * h.vigor) * (wind < 0.15 ? 1.15 : 1) / max2(by, 0.35);
    rise += dt / (stays[at] * slow);
    if (rise >= 6 - 1e-9) rise = 0;
}

void Combatant::gets_up(World& w, const Order& o, const Combatant& him) {
    const double dt = w.params.dt;
    lain_ += dt;
    pressed = o.press;            // (What he is told meanwhile he does not do afterwards, but for a parry he holds.)
    told_ = 0;
    skipped_ = o.skip;
    if (o.foul >= 0) fouls_told_ = o.foul;
    steady = 0;
    if (lies()) {
        h.update_muscles(dt);
        p.lies_at(h.b(Pelvis).x, h.b(Pelvis).v);
        const bool still = len(h.b(Pelvis).v) < 0.45 && len(h.b(Thorax).v) < 0.6 && h.b(Thorax).x.y < 0.45;
        if (lain_ < stays[1] || (!still && lain_ < longest)) return;
        h.set_limp(false);
        h.clings = false;
        p.lands(w, h);
        p.sets_out(w, h, has_ ? weapon : -1, 0.30);
        rise = 2;
        lain_ = 0;
    }
    // (He cannot be told to face farther round than he comes.)
    faces = wrap_angle(p.yaw + clamp(wrap_angle(faces - p.yaw) + clamp(o.turn, -1, 1) * 3.4 * dt, -0.6, 0.6));
    Performer::Low low;
    low.level = clamp(rise, 2, 3);
// (He tries, and falls back on his side, and tries again, and it is the less each time.)
    if (trauma.down()) {
        const double since = max2(0, trauma.down_for() - Trauma::crawls), ebbs = dexp(-0.13 * since);
        if (!trauma.may_crawl() && rise < 2.62) low.level = 2.06 + 0.66 * ebbs * sqr(dsin(1.45 * since));
        low.writhes = ebbs * clamp(trauma.down_for() - 0.8, 0, 1) * (trauma.may_crawl() ? 0.35 : 1);
        low.at = trauma.down_for() * 3.1;
    }
    low.face = faces;
    low.armed = has_;
    low.kind = sword;
    low.limbs = limbs(0.66);      // (On the floor they have the less to bear.)
    const double speed = 1.0 * (rise < 3 ? 0.35 * smoothstep(rise - 2) : 1) * (trauma.down() ? 0.55 : 1);
    const double both = max2(1, dsqrt(sqr(clamp(o.fwd, -1, 1)) + sqr(clamp(o.side, -1, 1))));
    low.move = rotate(yaw_q(faces), V3{clamp(o.side, -1, 1), 0, -clamp(o.fwd, -1, 1)}) * (speed / both);
    if (!has_ && o.act == Act::TakeUp && o.hold && numb <= 0) {
        const V3 handle = w.bodies[weapon].point(V3{0, sword_def(sword).lead, 0} - sword_def(sword).com), to = flat(handle - p.root);
        // On his elbow he can reach it; on hands and knees he goes to it.
        // (What he has not got hold of in a while he leaves till he is up.)
        if (rise < 3 && lain_ < 1.3 && len(handle - h.b(UpperArmR).x) < 0.78) {
            low.grabs = true;
            low.grab = handle;
            if (len(h.b(HandR).point({-0.030, -0.028, 0}) - handle) < 0.16) {
                has_ = true;
                w.forget_contacts(weapon, 1);
                p.sets_out(w, h, weapon, 0.22);
                low.armed = true;
                low.grabs = false;
            }
        } else if (len(to) > 0.35) low.move = to * (max2(speed, 0.2) / len(to));
    }
    const V3 away = rough(flat(p.root - him.h.b(Pelvis).x));      // (As he stood in the last tick, whoever is asked first.)
    if (len(away) < 0.85 && !him.flesh.out) { const V3 n = normalize(away, {0, 0, 1}); const double into = -dot(low.move, n); if (into > 0) low.move += n * into; }
    stay_in_yard(low.move, p.root, w.params.yard);
    p.crawls(w, h, weapon, low);
    if (!low.grabs) rises(o, dt);
    if (rise >= 4) {
        p.gets_off(w, h, has_ ? weapon : -1, sword);
        doing = has_ ? Doing::Guarding : Doing::Unarmed;
        t = 0;
        takes = 0.12;
        from = rest_ = p.told();
        flow_.stop();
        // (A parry he holds already he takes up as soon as he has a hand for it.)
        if (o.act == Act::Parry && o.hold) { told_ = o.press; told_for_ = 0; told_to_ward_ = true; }
    }
}

}  // namespace misura
