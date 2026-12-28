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
        {Chest, LeftArm, SwordArm, Belly, SwordArm, Belly, Chest}};  // (The overhand thrust comes down on the breast, the level backhand on the arm that is held out; the ducking thrust goes in under it.)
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

void Combatant::hurts(int seg, const V3& at, int much) {
    const int k = static_cast<int>(where_of(seg));
    const bool first = hurt[k] == 0;
    hurt[k] = hurt[k] + much > 2 ? 2 : hurt[k] + much;
    // (To his right is +x. Hurt on the other side as well, it stays with the first.)
    if (seg == Head && first) eye = at.x < 0 ? 1 : 0;
    if (seg == Head) dries_in = hurting::dries;
    if (static_cast<Where>(k) == Where::Legs && first) lame = seg >= ThighL ? 1 : 0;
    if (static_cast<Where>(k) == Where::Belly && !flesh.wounds.empty()) flesh.wounds.back().pours += hurting::pours[much > 2 ? 2 : much];
}

void Combatant::dress() {
    for (int k = 0; k < where_count; ++k) {
        if (hurt[k] == 0) continue;
        bound[k] = true;
        if (hurt[k] == 2) hurt[k] = 1;
    }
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
    if (in.left != Wish::Idle || doing == Doing::Skipping || doing == Doing::Lunging || doing == Doing::TakingUp || shoved_for_ > 0 || is_hurt(Where::LeftArm) == 2) { presses = -1; return; }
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
    if (on_it) q.leaks = hurting::leaks + (1 - hurting::leaks) * (is_hurt(Where::LeftArm) ? 0.5 : 0);
}

}  // namespace misura
