// What a wound takes from a man, by where it is, and what he can do for it.
//
// That each attack has a place of its own to go for is the books' way of telling them: the cut to
// the head, to the arm, to the flank, the thrust to the thigh. (Which side of him goes with which is the game's.)
// A hand held to a wound is no book's advice. It is what anyone does, without being told.
#include "duel.hpp"

namespace misura {
namespace {

// A part's axis, in the world, end to end.
void axis_of(const Human& h, int seg, V3& a, V3& b) {
    const Body& B = h.b(seg);
    a = B.point(B.shapes[0].a);
    b = B.point(B.shapes[0].b);
}
// How far a place is from a line of sight through another.
double beside(const V3& p, const V3& at, const V3& along) {
    const V3 v = p - at;
    return len(v - along * dot(v, along));
}
// The place on that axis nearest to the line of sight through `at`.
V3 along_it(const V3& a, const V3& b, const V3& at, const V3& sight) {
    V3 best = a;
    double least = 1e9;
    for (int k = 0; k <= 8; ++k) {
        const V3 p = vlerp(a, b, k / 8.0);
        if (const double d = beside(p, at, sight); d < least) { least = d; best = p; }
    }
    return best;
}

}  // namespace

Where where_of(int seg) {
    if (seg == Head) return Where::Brow;
    if (seg == Neck || seg == Thorax) return Where::Chest;
    if (seg == Abdomen || seg == Pelvis) return Where::Belly;
    if (seg >= ClavR && seg <= ThumbtipR) return Where::SwordArm;
    if (seg >= ClavL && seg <= ThumbtipL) return Where::LeftArm;
    return Where::Legs;
}

Where place_near(const Human& h, const V3& at, const V3& from) {
    const V3 sight = normalize(at - from, {0, 0, -1});
    int best = Thorax;
    double least = 1e9;
    for (int seg : {Pelvis, Abdomen, Thorax, Neck, Head, UpperArmR, ForearmR, HandR, UpperArmL, ForearmL, HandL, ThighR, ShinR, ThighL, ShinL}) {
        V3 a, b;
        axis_of(h, seg, a, b);
        const double d = beside(along_it(a, b, at, sight), at, sight) - h.b(seg).shapes[0].r;
        if (d < least) { least = d; best = seg; }
    }
    return where_of(best);
}

// (Head, face or cheek, arm, flank, belly and thigh are the books'; to have them all, now and then one of them is the game's.)
Where goes_for(Sword s, Cut c) {
    using enum Where;
    static constexpr Where t[carried_count][cut_count] = {
        // From above, from the right and the left downward, level from the right and the left, from below; the thrust.
        {Brow, LeftArm, SwordArm, Belly, Belly, Legs, Chest},
        {Brow, Chest, SwordArm, Belly, Belly, Legs, Chest},          // (The bind goes to the flank, high.)
        {Brow, LeftArm, SwordArm, Belly, SwordArm, Legs, Chest}};   // (The level backhand goes to the arm that is held out.)
    return t[s == Sword::Epee ? 1 : s == Sword::Rapier ? 2 : 0][static_cast<int>(c)];
}

V3 on_him(const Human& h, const V3& at, Sword s, Cut c, const V3& from) {
    const bool point = c == Cut::Thrust || school(s).line[static_cast<int>(c)].point;
    const V3 low = h.b(Pelvis).x, high = h.b(Head).x;
    const V3 sight = normalize(flat(low - from), {0, 0, -1}), right = cross(sight, up);
    // Beside the middle of him by no more than that: a point set on the very edge of him would only graze.
    auto about = [&](const V3& axis, double y, double wide) {
        const V3 aside = clamp_len(flat(at - axis), wide);
        return V3{axis.x + aside.x, y, axis.z + aside.z};
    };
    auto level = [&](double from_y, double to_y) {
        const double y = clamp(at.y, low.y + from_y, low.y + to_y);
        return about(vlerp(low, high, clamp((y - low.y) / max2(high.y - low.y, 0.1), 0, 1)), y, point ? 0.07 : 0.14);
    };
    V3 a, b;
    switch (goes_for(s, c)) {
        case Where::Brow: return about(high, clamp(at.y, high.y - 0.05, high.y + (point ? -0.02 : 0.03)), point ? 0.03 : 0.06);
        case Where::Chest: return level(0.30, 0.46);
        // (A sweep comes in low, under the arm that hangs or is held out there.)
        case Where::Belly: return !point ? level(0.0, 0.06) : level(0.02, 0.22);
        case Where::Legs: {
            const double y = clamp(at.y, low.y - 0.36, low.y - 0.16);
            const int leg = absd(dot(h.b(ThighR).x - at, right)) < absd(dot(h.b(ThighL).x - at, right)) ? ThighR : ThighL;
            axis_of(h, leg, a, b);
            return along_it(a, b, {at.x, y, at.z}, sight);
        }
        default: {
            // The arm that is on that side, as he sees him: its upper half, and a little to the trunk's side of
            // the middle, so that what misses it goes in beside it.
            const double side = c == Cut::RightDown || c == Cut::RightLevel ? 1 : -1;
            const int arm = dot(h.b(UpperArmR).x - h.b(UpperArmL).x, right) * side > 0 ? UpperArmR : UpperArmL;
            axis_of(h, arm, a, b);
            return along_it(vlerp(a, b, 0.10), vlerp(a, b, 0.60), at, sight) - right * (side * 0.02);
        }
    }
}

V3 on_him(const Human& h, const V3& at, Sword s, double way, const V3& from) {
    Cut a, b;
    double t;
    among(way, a, b, t);
    return t < 1e-9 ? on_him(h, at, s, a, from) : vlerp(on_him(h, at, s, a, from), on_him(h, at, s, b, from), t);
}

double Combatant::dulled() const {
    double s = 0;
    for (int k = 0; k < where_count; ++k) s += hurting::dulls[k][hurt[k]];
    return min2(s + trauma.toll().late, hurting::dullest);
}
double Combatant::slowed_by() const {
    double s = hurting::raises[is_hurt(Where::SwordArm)];
    for (int k = 0; k < where_count; ++k) s += hurting::burdens[k][hurt[k]];
    return min2(s + trauma.toll().slow, hurting::slowest);
}

Limbs Combatant::limbs(double least_worn) const {
    Limbs l;
    int leg[2] = {leg_hurt[0], leg_hurt[1]};
    // (What is known of his legs together only is the lame one's.)
    const int more = is_hurt(Where::Legs) - (leg[0] + leg[1]);
    if (more > 0) leg[lame] += more;
    const int hurt_[limb_count] = {is_hurt(Where::SwordArm), is_hurt(Where::LeftArm), leg[0], leg[1]};
    for (int k = 0; k < limb_count; ++k) l.s[k] = hurting::bears[hurt_[k] > 3 ? 3 : hurt_[k]] * (cords[k] ? hurting::cut_cord : 1);
    // (And however whole they are, a man who is nearly done is not held up by them.)
    const double bears = max2(trauma.toll().bears, least_worn);
    for (int k = 0; k < limb_count; ++k) l.s[k] *= k >= LegR ? bears : 0.5 + 0.5 * bears;
    return l;
}

void Combatant::hurts(int seg, const V3& at, int much, bool grazed) {
    const int k = static_cast<int>(where_of(seg));
    const bool first = hurt[k] == 0;
    // Head, chest and belly are vital: struck there again when it is as bad as it can be, he dies of it.
    const Where place = static_cast<Where>(k);
    if (hurt[k] == 3 && !grazed && (place == Where::Brow || place == Where::Chest || place == Where::Belly)) flesh.slain = true;
    hurt[k] = hurt[k] + much > 3 ? 3 : hurt[k] + much;
    // (To his right is +x. Hurt on the other side as well, it stays with the first.)
    if (seg == Head && first) eye = at.x < 0 ? 1 : 0;
    if (seg == Head) dries_in = hurting::dries;
    const int limb = place == Where::SwordArm ? ArmR : place == Where::LeftArm ? ArmL : place == Where::Legs ? (seg >= ThighL ? LegL : LegR) : -1;
    if (limb >= LegR) { int& l = leg_hurt[limb - LegR]; l = l + much > 3 ? 3 : l + much; }
    if (limb >= 0 && !flesh.wounds.empty() && flesh.wounds.back().seg == seg) cords[limb] |= flesh.wounds.back().cords;
    // (He limps on the worse of the two.)
    if (limb >= LegR) { const Limbs l = limbs(); if (first || l.s[limb] < l.s[LegR + LegL - limb]) lame = limb - LegR; }
    if (static_cast<Where>(k) == Where::Belly && !flesh.wounds.empty()) flesh.wounds.back().pours += hurting::pours[much > 3 ? 3 : much];
}

void Combatant::dress() {
    for (int k = 0; k < where_count; ++k) {
        if (hurt[k] == 0) continue;
        bound[k] = true;
        if (hurt[k] > 1) --hurt[k];
    }
    for (int& l : leg_hurt) if (l > 1) --l;
    trauma.eased(0.45);
    for (auto& q : flesh.wounds) { q.opens = false; q.leaks = 1; q.pours *= hurting::dressed; q.bleeds *= hurting::dressed; }
    if (!flesh.wounds.empty()) flesh.blood = min2(1, flesh.blood + hurting::restores);
    bowel = Bowel{};
}

V3 Combatant::press_at(const Wound& q) const {
    const Body& B = h.b(q.seg);
    // On the skin, a little out from where the blade went in. What the hand cannot reach it holds above.
    switch (q.seg) {
        case ClavR: return h.b(ClavR).point({0.02, 0, -0.045});
        case UpperArmR: return B.point({0, clamp(q.at.y, -0.10, 0.06), -0.060});
        // (Round the side his fingers reach, the palm lies a little before it.)
        case Head: case Neck: { V3 at = q.at - q.in * 0.014; at.x = clamp(at.x, -0.075, 0.045); at.z = min2(at.z, q.seg == Head ? -0.070 - 0.4 * max2(0, 0.045 - absd(at.x)) : -0.035); return B.point(at); }
        case Thorax: case Abdomen: case Pelvis: { V3 at = q.at - q.in * 0.014; at.x = clamp(at.x, -0.12, 0.085); at.z = min2(at.z, -0.070); return B.point(at); }
        case ThighR: case ThighL: return B.point({clamp(q.at.x, -0.05, 0.05), clamp(q.at.y, 0.03, 0.14), -0.085});
        default: break;
    }
    if (q.seg >= ForearmR && q.seg <= ThumbtipR) return h.b(UpperArmR).point({0, -0.09, -0.060});
    return B.point(q.at - q.in * 0.014);
}

void Combatant::press_wound(World& w, Wish& in) {
    for (auto& q : flesh.wounds) q.leaks = 1;
    on_it = false;
    if (is_hurt(Where::Brow) > 0 && (dries_in -= w.params.dt) <= 0) { --hurt[static_cast<int>(Where::Brow)]; dries_in = hurting::dries; }
    // (Something better to do: a foul, a lunge, off the ground, or his sword on the floor; or an arm that is of no use.)
    const bool swings = doing == Doing::Striking || doing == Doing::Lunging;
    if (in.left != Wish::Idle || doing == Doing::Skipping || doing == Doing::Lunging || doing == Doing::TakingUp || shoved_for_ > 0 || is_hurt(Where::LeftArm) == 3) { presses = -1; return; }
    constexpr unsigned arteries = 1u << static_cast<int>(Part::Heart) | 1u << static_cast<int>(Part::Aorta) | 1u << static_cast<int>(Part::Carotid) | 1u << static_cast<int>(Part::Subclavian) |
                                  1u << static_cast<int>(Part::Brachial) | 1u << static_cast<int>(Part::Radial) | 1u << static_cast<int>(Part::Femoral);
    // The worst he can get at with that hand: not on that arm itself, nor below the knee, nor on his back.
    auto bad = [&](const Wound& q) {
        if ((q.seg >= ClavL && q.seg <= ThumbtipL) || (q.seg >= ShinR && q.seg <= ToesR) || q.seg >= ShinL) return 0.0;
        if (q.seg <= Head && q.at.z > 0.055) return 0.0;
        if (w.tick < q.beyond) return 0.0;
        // (His sword arm is not to be held while it strikes.)
        if (swings && q.seg > Head) return 0.0;
        const double flow = q.pours + q.bleeds * dexp(-static_cast<double>(w.tick - q.tick) / (240 * 35));
        return flow < 0.0006 ? 0.0 : flow * (q.parts & arteries ? 2.5 : 1);
    };
    int best = presses >= 0 && presses < static_cast<int>(flesh.wounds.size()) && bad(flesh.wounds[presses]) > 0 ? presses : -1;
    double worst = best >= 0 ? 1.3 * bad(flesh.wounds[best]) : 0;      // (He does not go to and fro between two.)
    for (int k = 0; k < static_cast<int>(flesh.wounds.size()); ++k)
        if (const double b = bad(flesh.wounds[k]); b > worst) { worst = b; best = k; }
    if (best != presses) off_it = 0;
    presses = best;
    if (best < 0) return;
    Wound& q = flesh.wounds[best];
    in.left = Wish::Press;
    in.left_quick = 8;
    if (q.seg == Head || q.seg == Neck) in.left_along = up + rotate(yaw_q(p.yaw), {0.35, 0, 0});   // (Up to it, from below.)
    if (q.seg == ClavR) in.left_along = up + rotate(yaw_q(p.yaw), {0.8, 0, 0});
    in.left_to = press_at(q);
    const bool leg = q.seg == ThighR || q.seg == ThighL;
    const int seg = q.seg >= ForearmR && q.seg <= ThumbtipR ? UpperArmR : q.seg;
    V3 a, b;
    axis_of(h, seg, a, b);
    const V3 to = b - a;
    in.left_in = normalize(a + to * clamp(dot(in.left_to - a, to) / max2(len2(to), 1e-9), 0, 1) - in.left_to, rotate(yaw_q(p.yaw), {0, 0, 1}));
    // He curls about it a little.
    in.twist = seg == UpperArmR || seg == ClavR ? -0.28 : -0.08;
    in.bow += leg ? 0.26 : where_of(seg) == Where::Belly ? 0.12 : 0.03;
    if (leg) in.crouch = max2(in.crouch, 0.30);
    on_it = len(h.b(HandL).point({-0.030, -0.028, 0}) - in.left_to) < 0.10;
    // (What he cannot get at he leaves, for the next.)
    off_it = on_it ? 0 : off_it + w.params.dt;
    if (off_it > 1.0) q.beyond = w.tick + 240 * 12;
    if (on_it) q.leaks = hurting::leaks + (1 - hurting::leaks) * (is_hurt(Where::LeftArm) ? 0.3 * is_hurt(Where::LeftArm) : 0);
}

// How he stands with his wounds: each place has a way of its own, by how badly it is hurt; the worst of them leads, and the
// others show through. It is the same for the player and for the computer, and to be read by either.
void Combatant::bears(Wish& in, double dt) {
    int worst = 0;
    for (int k = 0; k < where_count; ++k) if (hurt[k] > hurt[worst]) worst = k;
    // (A new wound tells on him in a moment, not at once.)
    for (int k = 0; k < where_count; ++k) {
        const double b = hurting::much(hurt[k]) * (k == worst ? 1 : 0.55);
        ails_[k] = b > ails_[k] ? min2(b, ails_[k] + 1.6 * dt) : max2(b, ails_[k] - 1.6 * dt);
    }
    auto of = [&](Where p) { return ails_[static_cast<int>(p)]; };
    const double head = of(Where::Brow), left = of(Where::LeftArm), chest = of(Where::Chest), belly = of(Where::Belly);
    // (In the middle of a stroke or a parry he masters himself: it shows the less.)
    const bool at_it = doing == Doing::Striking || doing == Doing::Lunging || doing == Doing::Skipping;
    const double wants = doing == Doing::TakingUp ? 0.1 : at_it ? 0.35 : doing == Doing::Parrying || doing == Doing::Raising || doing == Doing::Raised ? 0.7 : 1;
    masters_ += clamp(wants - masters_, -5 * dt, 5 * dt);
    const double k = masters_;
    // Breath: quicker and deeper the worse the chest is, and the shorter he is of it.
    const double pants = clamp(max2(chest, 0.7 * (1 - wind)), 0, 1);
    breath_ += dt * 2 * pi * (0.28 + 0.85 * pants);
    const double breathes = dsin(breath_);
    in.sink += 0.004 * breathes * (0.4 + 2.2 * pants) * k;
    in.bow += k * (0.80 * belly + 0.44 * chest + 0.12 * head) + 0.012 * breathes * pants;
    in.crouch = max2(in.crouch, k * (0.50 * belly + 0.22 * chest));
    // To the side of the wound: the chest drops a shoulder, the belly draws him over it.
    in.roll += k * (0.26 * chest - 0.10 * belly);
    in.nod += k * (0.22 * chest + 0.10 * belly);
    // Struck on the head he is not quite steady on his feet.
    if (head > 0) {
        const double t = static_cast<double>(breath_) * 0.55;
        in.roll += 0.20 * head * dsin(t * 1.3) * k;
        in.bow += 0.10 * head * dsin(t * 0.9 + 1) * k;
        in.nod += 0.55 * head * (0.7 + 0.3 * dsin(t)) * k;
    }
    // And the whole of it: the worse he is, the lower he stands. (What one wound has bent already is not bent once more.)
    const Toll& toll = trauma.toll();
    in.bow += k * max2(0, toll.bow - (0.80 * belly + 0.44 * chest + 0.12 * head));
    in.crouch = max2(in.crouch, k * toll.crouch);
    in.nod += k * max2(0, toll.nod - (0.22 * chest + 0.10 * belly));
    in.roll += k * toll.sways * dsin(breath_ * 0.43);
    in.bow += k * 0.6 * toll.sways * dsin(breath_ * 0.31 + 1);
    // The leg: a limp, a leg dragged; and when it hardly carries him he goes down on a knee wherever he stands still.
    const int leg = is_hurt(Where::Legs);
    in.limp = leg == 0 ? 0 : leg == 1 ? 0.45 : leg == 2 ? 0.85 : 1;
    // (To strike he gets up off it.)
    const bool stoops = doing == Doing::TakingUp, up_to_strike = doing == Doing::Raising || doing == Doing::Raised;
    if (leg == 3 && !at_it && !stoops && !up_to_strike && coiled_ < 0.3 && len(in.move) < 0.12 && shoved_for_ <= 0) in.kneel = true;
    else if (leg == 3) in.crouch = max2(in.crouch, 0.35);
    // (Standing, he keeps his weight off it.)
    else if (leg > 0 && !at_it) { in.roll += (lame == 0 ? -1 : 1) * (in.left == Wish::Press ? 0.02 : 0.34) * of(Where::Legs); in.crouch = max2(in.crouch, 0.55 * of(Where::Legs)); }
    // (On his knee he is low enough.)
    if (in.kneel) in.crouch = min2(in.crouch, 0.25);
    if (stoops) { in.crouch = min2(in.crouch, 0.10); in.stoop *= 1 - 0.60 * of(Where::Legs); }
    in.crouch = min2(in.crouch, 0.8);
    // An arm that hangs.
    in.hangs = left;
    // The sword arm sinks (Combatant::think); at the worst the other hand holds the wrist.
    if (is_hurt(Where::SwordArm) == 3 && has_ && in.left == Wish::Idle && is_hurt(Where::LeftArm) < 2 && (doing == Doing::Guarding || doing == Doing::Parrying)) {
        in.left = Wish::Press;
        in.left_quick = 7;
        in.left_to = h.b(ForearmR).point({0, -0.085, -0.045});
        in.left_in = normalize(h.b(ForearmR).point({0, -0.085, 0}) - in.left_to);
        in.twist = -0.22;
    }
}

}  // namespace misura
