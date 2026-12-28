// What a wound takes from a man, by where it is, and what he can do for it.
//
// That each attack has a place of its own to go for is the books' way of telling them: the cut to
// the head, to the arm, to the flank, the thrust to the thigh. (Which side of him goes with which is the game's.)
// A hand held to a wound is no book's advice. It is what anyone does.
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
    binds = 0;
    binding = -1;
    // (To his right is +x. Hurt on the other side as well, it stays with the first.)
    if (seg == Head && first) eye = at.x < 0 ? 1 : 0;
    if (static_cast<Where>(k) == Where::Legs && first) lame = seg >= ThighL ? 1 : 0;
    if (static_cast<Where>(k) == Where::Belly && !flesh.wounds.empty()) flesh.wounds.back().pours += hurting::pours[much > 2 ? 2 : much];
}

int Combatant::to_bind() const {
    // (The one hand he has for it he cannot hold to itself.)
    if (is_hurt(Where::LeftArm) == 2) return -1;
    int best = -1;
    for (Where p : {Where::Belly, Where::SwordArm, Where::Legs, Where::Brow, Where::Chest}) {
        const int k = static_cast<int>(p);
        if (hurt[k] > 0 && !bound[k] && (best < 0 || hurt[k] > hurt[best])) best = k;
    }
    return best;
}

V3 Combatant::press_at(int place) const {
    // Beside the middle of him by as much as the wound is, where that is in front.
    double x = 0;
    for (const auto& q : flesh.wounds) if (static_cast<int>(where_of(q.seg)) == place) x = clamp(q.at.x, -0.09, 0.09);
    switch (static_cast<Where>(place)) {
        case Where::Brow: return h.b(Head).point({eye ? -0.045 : 0.040, 0.015, -0.105});
        case Where::SwordArm: return h.b(UpperArmR).point({0, -0.08, -0.06});
        case Where::Chest: return h.b(Thorax).point({x, 0.03, -0.125});
        case Where::Belly: return h.b(Abdomen).point({x, -0.02, -0.125});
        default: return h.b(lame ? ThighL : ThighR).point({0, 0.12, -0.075});
    }
}

void Combatant::hold_wound(World& w, const Order& o, Wish& in) {
    const double dt = w.params.dt;
    just_bound = -1;
    binding = -1;
    const int k = to_bind();
    const bool free = doing == Doing::Guarding || doing == Doing::Unarmed || (doing == Doing::Recovering && exposed_ <= 0 && t > 0.5 * takes);
    if (!o.bind || k < 0 || !free || foul != Foul::None || owed_ > 0 || shoved_for_ > 0) { binds = 0; return; }
    binding = k;
    binds += dt / (hurting::binds * hurting::fumbles[is_hurt(Where::LeftArm)]);
    in.move = in.move * 0.45;
    in.left = Wish::Press;
    in.left_quick = 8;
    if (k == static_cast<int>(Where::Brow)) in.left_along = up + rotate(yaw_q(this->p.yaw), {0.35, 0, 0});   // (Up to it, from below.)
    in.left_to = press_at(k);
    const Where p = static_cast<Where>(k);
    const int seg = p == Where::Brow ? Head : p == Where::SwordArm ? UpperArmR : p == Where::Chest ? Thorax : p == Where::Belly ? Abdomen : lame ? ThighL : ThighR;
    V3 a, b;
    axis_of(h, seg, a, b);
    const V3 to = b - a;
    in.left_in = normalize(a + to * clamp(dot(in.left_to - a, to) / max2(len2(to), 1e-9), 0, 1) - in.left_to, rotate(yaw_q(this->p.yaw), {0, 0, 1}));
    in.twist = p == Where::SwordArm ? -0.30 : -0.10;
    in.bow += p == Where::Legs ? 0.34 : p == Where::Belly ? 0.14 : 0.04;
    if (p == Where::Legs) in.crouch = max2(in.crouch, 0.45);
    if (binds < 1) return;
    --hurt[k];
    bound[k] = true;
    binds = 0;
    just_bound = k;
    if (p == Where::Belly) bowel.closed = true;
    for (auto& q : flesh.wounds)
        if (static_cast<int>(where_of(q.seg)) == k) { q.opens = false; q.pours *= 1 - hurting::stops; q.bleeds *= 1 - hurting::stops; }
}

void Mind::sees_to_wounds(const Combatant& me, const Combatant& him, double far, double safe, long tick) {
    order.bind = false;
    // (A stroke that is over is no order any more.)
    if ((order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) && !order.hold && me.doing == Doing::Guarding && me.pressed == order.press && me.t > 0.1) order.act = Act::None;
    const int k = me.to_bind();
    const bool helpless = !him.armed() || him.doing == Doing::Beaten;
    if (k < 0 || !me.armed()) { nurses_ = false; return; }
    if (nurses_ && (tick >= nurses_till_ || (helpless && level > 0 && far < safe))) { nurses_ = false; nurse_at_ = tick + static_cast<long>(rng.range(1.5, 3.0) * 240); }
    if (!nurses_ && tick >= nurse_at_ && order.act == Act::None && !means_ && !(helpless && far < safe)) {
        // Not at once: he has to think of it.
        nurse_at_ = tick + static_cast<long>(rng.range(0.5, 1.3) * 240);
        const double keen = (level == 0 ? 0.35 : level == 1 ? 0.65 : 0.85) * (me.hurt[k] == 2 ? 1.2 : 0.9);
        if (rng.range(0, 1) < keen) { nurses_ = true; nurses_till_ = tick + 3 * 240; }
    }
    if (!nurses_ || order.act != Act::None) return;
    means_ = false;
    if (next_ < tick + 12) next_ = tick + 12;
    order.side = 0;
    order.fwd = far < safe + 0.55 ? -1 : 0;
    order.bind = far > safe + 0.05 || helpless;
}

}  // namespace misura
