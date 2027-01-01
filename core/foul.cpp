// The things no gentleman does, and what comes of them.
//
// The masters of the time teach them and the duelling codes forbid them, now and then in one breath.
//   Shove: Gelli, Codice cavalleresco italiano (1923 ed.), book II, ch. XIII, art. 187, forbids it.
//   Kick: Marozzo, Opera Nova, 1536, book 1, third assault, teaches one.
//   Dust: McBane, The Expert Sword-Man's Companion, 1728: ruffians carry it in their pockets; no
//     gentleman should throw it, except at such a one.
//   Hilt in the face: Marozzo, book 3, teaches it; Gelli, book IV, ch. XI, art. 367 no. 5, forbids it.
//   The sword torn from his hand after a parry: Angelo, The School of Fencing.
//   Striking a man who has lost his sword: Chateauvillard, ch. V, arts. 17 and 18, and Gelli, art. 367 no. 13, who calls it murder.
//   (For kicking a fallen sword away no book was found. That one is ours.)
#include "duel.hpp"

namespace misura {
namespace {

// The part of a blade a hand would close on, from the cross, m.
constexpr double hold_from = 0.12, hold_to = 0.50;

}  // namespace

const FoulDef& foul_def(Foul f) {
    static const FoulDef d[foul_count] = {
        {"", 0, 0, 0, 0, 0},
        {"shove", 0.27, 0.60, 1.25, 1.60, 0.12},
        {"kick", 0.34, 0.76, 1.28, 1.60, 0.13},
        {"dust", 0.26, 0.46, 2.30, 2.30, 0.08},
        {"hilt", 0.24, 0.52, 1.08, 1.45, 0.14},
        {"grab", 0.20, 0.40, 1.42, 1.75, 0.15},
        {"spurn", 0.24, 0.46, 1.20, 1.40, 0.05},
    };
    return d[static_cast<int>(f)];
}

V3 Combatant::blade_for(const World& w, const Combatant& him, double* far) const {
    const Body& W = w.bodies[him.weapon];
    const V3 com = sword_def(him.sword).com;
    const V3 shoulder = h.b(UpperArmL).point(V3{0, 0.12, 0});
    V3 best{};
    double least = 9;
    for (int k = 0; k <= 8; ++k) {
        const V3 at = W.point(V3{0, lerp(hold_from, hold_to, k / 8.0), 0} - com);
        if (len(at - shoulder) < least) { least = len(at - shoulder); best = at; }
    }
    if (far) *far = least;
    return best;
}

Foul Combatant::foul_for(const World& w, const Combatant& him, const Sight& was, Foul f, const V3& at) const {
    if (f == Foul::Kick && !was.armed && len(flat(w.bodies[him.weapon].x - p.root)) < foul_def(Foul::Spurn).from) return Foul::Spurn;
    // (After a perfect parry there is the sword to take; else nothing.)
    if (f == Foul::Grab && (wrests <= 0 || !was.armed)) return Foul::None;
    if (f == Foul::Shove && has_ && at.y > him.h.b(Head).x.y - 0.16) return Foul::Hilt;
    return f;
}
double Combatant::wary(Foul f) const {
    double k = 1;
    for (int n = knows[static_cast<int>(f)]; n > 0 && k > 0.35; --n) k *= 0.70;
    return max2(k, 0.35);
}

bool Combatant::may_foul(Foul f) const {
    if (f == Foul::None || foul != Foul::None || flesh.out || rise > 0 || (owed_ > 0 && open_for <= 0)) return false;
    const bool free = doing == Doing::Guarding || doing == Doing::Unarmed || (doing == Doing::Recovering && t > max2(0.5, exposed_) * takes) ||
                      (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0));
    if (f == Foul::Hilt) return has_ && free;
    return free || doing == Doing::Raising || doing == Doing::Raised;
}

void Combatant::try_foul(World& w, const Order& o, const Combatant& him, const Sight& was) {
    if (o.foul < 0) { foul = Foul::None; return; }     // (It is over.)
    if (foul != Foul::None) {
        foul_t += w.params.dt;
        if (foul_t >= foul_lasts) foul = Foul::None;
    }
    if (o.foul != fouls_told_) { fouls_told_ = o.foul; foul_for_ = 0.30; }
    if (foul_for_ <= 0) return;
    foul_for_ -= w.params.dt;
    const Foul f = foul_for(w, him, was, o.which, o.marked ? o.mark : him.h.b(Thorax).x);
    if (f == Foul::None) { foul_for_ = 0; return; }
    auto refuse = [&](Refused why) { refused = why; refused_at = w.tick; no_skip = true; };
    if (!may_foul(f)) {
        if (foul_for_ <= 0) refuse(Refused::Busy);
        return;
    }
    foul_for_ = 0;
    const double costs = foul_def(f).costs * (fouled_ago_ < 3.0 ? 2 : 1);
    if (wind < costs + 0.02) return refuse(Refused::Spent);
    if (f == Foul::Dust && dust == 0) return refuse(Refused::NoDust);
    if ((f == Foul::Shove || f == Foul::Dust || f == Foul::Grab) && is_hurt(Where::LeftArm) == 3) return refuse(Refused::CutHand);
    refused = Refused::No;
    wind -= costs;
    shaken = max2(shaken, 0.5);
    foul = f;
    foul_t = 0;
    foul_lasts = foul_def(f).lasts;
    foul_done = foul_missed = false;
    heaves = loaded();
    coil = -1;
    fouled_ago_ = 0;
    ++fouled[static_cast<int>(f)];
    if (f == Foul::Dust) --dust;
    // It takes him out of a parry, and out of a stroke he is drawn back for.
    if (f == Foul::Hilt) { act = Act::None; go(Doing::Recovering, foul_lasts); exposed_ = 0.9; }
    else if (doing == Doing::Parrying || doing == Doing::Raising || doing == Doing::Raised) {
        go(Doing::Recovering, timing::parry_after);
        flow_.begin(sword, p.told(), rest_, takes);
    }
    // (A parry still held he takes up again after it.)
    if (o.act == Act::Parry && o.hold) { told_ = o.press; told_for_ = 0; told_to_ward_ = true; }
}

// It has met nothing: he is off his balance, and slow to come back from it.
void Combatant::misses_foul() {
    foul_missed = true;
    foul_lasts += 0.30;
    steady = 0;
    if (foul == Foul::Hilt && doing == Doing::Recovering) takes += 0.30;
}

void Combatant::puts_down() {
    if (doing != Doing::Raising && doing != Doing::Raised) return;
    go(Doing::Recovering, 0.22);
    act = Act::None;
    told_ = 0;
}
// What his body does for it.
void Combatant::body_for_foul(const World& w, const Combatant& him, const Sight& was, Wish& in) {
    if (foul == Foul::None) return;
    const V3 to = flat(was.root - p.root), way = normalize(to, {0, 0, -1});
    const double far = len(to);
    const FoulDef& d = foul_def(foul);
    const double there = d.touches, u = clamp(foul_t / there, 0, 1);
    const double k = foul_t < there ? smoothstep(u) : 1 - smoothstep((foul_t - there) / max2(foul_lasts - there, 0.1));
    // He steps in with it, as far as he must.
    // (For a kick he keeps so far off that the leg can go out.)
    const double near = foul == Foul::Kick ? 1.10 : 0.98;
    if (foul != Foul::Dust && foul != Foul::Spurn && foul_t < there && far > near) {
        in.move = way * clamp((far - near) / max2(there - foul_t, 0.03) + max2(0, dot(was.vel, way)), 0, 3.4) * (hobbled > 0 ? 0.4 : 1);
        in.brisk = 60;
    }
    const V3 chest = h.b(Thorax).x;
    // First he gathers himself for it, and it is seen; then all of him goes into it, and stays there a moment.
    const double gathers = smoothstep(u / 0.40) * (1 - smoothstep((u - 0.45) / 0.35));
    const double drives = foul_t < there ? smoothstep((u - 0.45) / 0.55) : 1 - smoothstep((foul_t - there - 0.09) / max2(foul_lasts - there - 0.09, 0.1));
    switch (foul) {
        case Foul::Shove: {
            // The palm drawn back to his own shoulder, that shoulder with it; then the arm, the shoulder and the front foot
            // go in together, and the palm goes on with the man it has met.
            in.left = Wish::Palm;
            in.left_quick = 30;
            const V3 cocked = chest + rotate(yaw_q(p.yaw), V3{-0.24, 0.02, -0.16});
            in.left_to = vlerp(cocked, him.h.b(Thorax).x - way * 0.11 + V3{0, 0.04, 0}, drives);
            in.twist = 0.34 * gathers - 1.10 * drives;
            in.bow += 0.36 * drives - 0.10 * gathers;
            in.sink += 0.05 * gathers + 0.04 * drives;
            in.press = drives - 0.8 * gathers;
            in.reach = max2(in.reach, 0.50 * drives);
            break;
        }
        case Foul::Grab:
            in.left = Wish::Fist;
            in.left_to = vlerp(chest + way * 0.24, blade_for(w, him), k);
            in.twist = -0.85 * k;
            in.bow += 0.14 * k;
            break;
        case Foul::Dust: {
            // From his belt, and up into the other man's face.
            const V3 belt = h.b(Pelvis).x + rotate(yaw_q(p.yaw), V3{-0.24, 0.06, -0.05}), out = chest + way * 0.62 + V3{0, 0.24, 0};
            in.left = u < 0.45 ? Wish::Fist : Wish::Palm;
            in.left_to = u < 0.45 ? belt : vlerp(belt, out, smoothstep((u - 0.45) / 0.55));
            // (Hidden from him behind his own hip, and then thrown with the whole shoulder.)
            in.left_quick = 28;
            in.twist = 0.30 * gathers - 0.85 * drives;
            in.bow += 0.16 * drives;
            in.reach = max2(in.reach, 0.18 * drives);
            break;
        }
        case Foul::Kick:
        case Foul::Spurn: {
            in.kick = foul_t < there ? 0.5 * u : 0.5 + 0.5 * clamp((foul_t - there) / max2(d.lasts - there, 0.1), 0, 1);
            // The ball of the foot goes into his belly, or to the sword on the floor: the place told is a foot's length short of
            // it, and no farther out than his leg is long.
            const bool body = foul == Foul::Kick;
            const V3 at = body ? him.h.b(Pelvis).x - way * 0.27 : w.bodies[him.weapon].x - way * 0.10;
            const V3 hip = h.joint_world(ThighL);
            V3 to_it = V3{at.x, body ? at.y + 0.02 : 0.05, at.z} - hip;
            in.kick_high = body ? 1 : 0;
            const double leg = 0.955 * (h.plan.thigh_len + h.plan.shin_len);
            if (len(to_it) > leg) {
                const double down = -to_it.y, out = dsqrt(max2(0, leg * leg - down * down));
                to_it = clamp_len(flat(to_it), out) + V3{0, to_it.y, 0};
            }
            in.kick_to = hip + to_it;
            if (in.kick >= 1) in.kick = -1;
            // His weight over the other foot, that hip thrown forward, the trunk a little back from it.
            in.twist = body ? 0.22 * gathers - 0.55 * drives : -0.38 * k;
            in.bow -= (body ? 0.34 : 0.17) * k;
            in.roll += 0.07 * k;
            if (body) in.press = 0.6 * drives - 0.4 * gathers;
            if (foul_t >= there) in.move = in.move * 0.3;
            break;
        }
        default: break;
    }
}

double Combatant::shown(double* sword) const {
    const double e = shows_much_ * (shows_ == Foul::Shove ? smoothstep(shows_t_ / 0.10) * (1 - smoothstep((shows_t_ - 0.22) / 0.40))
                                  : shows_ == Foul::Kick ? smoothstep(shows_t_ / 0.09) * (1 - smoothstep((shows_t_ - 0.34) / 0.56))
                                  : shows_ == Foul::Dust ? smoothstep(shows_t_ / 0.12) * (1 - smoothstep((shows_t_ - 0.50) / 0.45)) : 0);
    // (Once he wards or strikes again he is himself, or nearly.)
    const bool busy = doing == Doing::Parrying || doing == Doing::Striking || doing == Doing::Lunging || doing == Doing::Raising || doing == Doing::Raised || doing == Doing::Skipping;
    if (sword) *sword = busy || himself_ || shows_ == Foul::Dust ? 0 : e;
    return busy && shows_ != Foul::Dust ? 0.3 * e : e;
}

void Combatant::body_fouled(double dt, Wish& in) {
    shows_t_ = min2(shows_t_ + dt, 9);
    const double e = shown();
    // (His sword once in hand again, it is not thrown aside anew.)
    if (doing == Doing::Parrying || doing == Doing::Striking || doing == Doing::Lunging || doing == Doing::Raising || doing == Doing::Raised || doing == Doing::Skipping) himself_ = true;
    if (e < 1e-3) return;
    const Q face = yaw_q(p.yaw);
    // (What he is at with that hand himself comes first.)
    const bool hand = in.left == Wish::Idle && foul == Foul::None && is_hurt(Where::LeftArm) < 3 && e > 0.12;
    switch (shows_) {
        case Foul::Shove:
            // His chest goes and his head stays behind; his arms fly open, and his hips drop as he catches himself.
            in.bow -= 0.50 * e;
            in.nod = 0.40 * e;
            in.sink += 0.07 * e;
            in.press = -e;
            if (hand) { in.left = Wish::Palm; in.left_quick = 26; in.left_to = h.b(Thorax).x + rotate(face, V3{-0.52, 0.16, -0.22}); }
            break;
        case Foul::Kick:
            // He is bent double over it, his hand on the place.
            in.bow += 0.72 * e;
            in.nod = 0.45 * e;
            in.sink += 0.11 * e;
            in.press = -e;
            if (hand) {
                in.left = Wish::Press;
                in.left_quick = 24;
                const Body& B = h.b(Abdomen);
                in.left_to = B.x + rotate(B.q, V3{0, -0.03, -(B.shapes[0].r + 0.05)});
                in.left_in = rotate(B.q, V3{0, 0, 1});
            }
            break;
        case Foul::Dust:
            // His head goes back from it, and his hand comes up before his eyes.
            in.bow -= 0.20 * e;
            in.nod = -0.38 * e;
            if (hand) {
                in.left = Wish::Press;
                in.left_quick = 24;
                const Body& H = h.b(Head);
                in.left_to = H.x + rotate(H.q, V3{0, 0.02, -(H.shapes[0].r + 0.04)});
                in.left_in = rotate(H.q, V3{0, 0, 1});
                in.left_along = up + rotate(face, V3{0.35, 0, 0});
            }
            break;
        default: break;
    }
}

void Combatant::sword_for_foul(Wish& in) const {
    const Drawn& d = drawn(sword);
    double e = 0;
    shown(&e);
    // Thrown wide, or fallen.
    if (e > 1e-3) in.arm = mix(in.arm, shows_ == Foul::Kick ? d.point_at(0.45, -0.85) : d.point_at(0.80, 0.30), 0.80 * e);
    // Shoving he keeps his own out of the way.
    if (foul == Foul::Shove && (doing == Doing::Guarding || doing == Doing::Recovering)) {
        const double there = foul_def(foul).touches;
        const double k = foul_t < there ? smoothstep(foul_t / there) : 1 - smoothstep((foul_t - there) / max2(foul_lasts - there, 0.1));
        in.arm = mix(in.arm, d.point_at(0.70, -0.10), 0.75 * k);
    }
}

void Duel::fouls() {
    // Judged both from how things stood, so that neither is before the other.
    const Foul now_foul[2] = {man[0].foul, man[1].foul};
    struct { bool due = false, met = false, wards = false; double much = 1; } now[2];
    for (int i = 0; i < 2; ++i) {
        const Combatant &A = man[i], &B = man[1 - i];
        if (A.flesh.out || A.foul == Foul::None || A.foul_done || A.foul_t < foul_def(A.foul).touches) continue;
        auto& q = now[i];
        q.due = true;
        q.much = (A.heaves ? 1.25 : 1) * B.wary(A.foul) * (A.foul == Foul::Shove || A.foul == Foul::Dust ? hurting::feeble[A.is_hurt(Where::LeftArm)] : 1);
        const V3 n = normalize(flat(B.p.root - A.p.root), {0, 0, -1});
        const double far = len(flat(B.p.root - A.p.root));
        const bool before = dot(n, rotate(yaw_q(A.p.yaw), {0, 0, -1})) > 0.5, sees = dot(-n, rotate(yaw_q(B.p.yaw), {0, 0, -1})) > 0.2;
        q.met = before && far <= (A.foul == Foul::Grab ? timing::seizes_at + 0.20 : foul_def(A.foul).reach) && !B.flesh.out;
        q.wards = B.doing == Doing::Parrying;
        if (A.foul == Foul::Dust) q.met = q.met && sees && B.doing != Doing::Skipping;
        // (After a perfect parry there is nothing behind his sword. It comes away.)
        if (A.foul == Foul::Grab) q.met = q.met && B.armed() && A.wrests > 0 && B.doing != Doing::Skipping;
        if (A.foul == Foul::Spurn) q.met = !B.armed() && len(flat(w.bodies[B.weapon].x - A.p.root)) < foul_def(A.foul).reach;
    }
    for (int i = 0; i < 2; ++i) {
        if (!now[i].due) continue;
        Combatant &A = man[i], &B = man[1 - i];
        const Foul f = now_foul[i];
        const V3 n = normalize(flat(B.p.root - A.p.root), {0, 0, -1});
        const double much = now[i].much;
        bool met = now[i].met;
        A.foul_done = true;
        switch (f) {
            case Foul::Shove:
                if (!met) break;
                // He is out of whatever he was at, a parry too, and staggers back the length of a stride and more.
                B.wounded(0.10 + 0.18 * much, n * 5.0);
                B.shove(n * (3.9 * much), 0.44);
                B.shows(f, much);
                B.steady = 0;
                B.charge = 0;
                break;
            case Foul::Kick:
                if (!met) break;
                // In the belly: the breath goes out of him, and for a moment none comes back.
                B.wounded(0.16 + 0.24 * much, n * -1.5);
                B.shove(n * (2.4 * much), 0.30);
                B.shows(f, much);
                B.wind = max2(0, B.wind - 0.24 * much);
                B.shaken = max2(B.shaken, 1.2 * much);
                B.hobbled = 0.9 * much;
                B.trauma.takes({0.08 * much, Means::Blunt});
                B.steady = min2(B.steady, 0.1);
                B.charge = 0;
                break;
            case Foul::Dust:
                if (met) { B.blind = 1.3 * much; B.shows(f, much); }
                break;
            case Foul::Hilt:
                if (met && now[i].wards) {
                    // His sword is before him: steel meets steel.
                    events.push_back({Event::Clash, w.tick, 1 - i, vlerp(A.h.b(HandR).x, B.h.b(HandR).x, 0.5), 1.4, {}});
                    met = false;
                }
                if (!met) break;
                {
                    // (Thrown back already, he is not the sooner himself again for it; but he can parry.)
                    const double still = B.doing == Doing::Beaten ? B.takes - B.t : 0;
                    B.wounded(0.16 + 0.24 * much, n * 3.0);
                    B.reels_for(still);
                    B.trauma.takes({0.11 * much, Means::Blunt});
                }
                exchange.blow(w.tick);
                break;
            case Foul::Grab:
                if (!met) break;
                events.push_back({Event::Clash, w.tick, i, w.bodies[B.weapon].x, 0.7, {}});
                B.disarm(w, (n * -0.5 + rotate(yaw_q(A.p.yaw), {-0.8, 0, 0})));
                break;
            case Foul::Spurn: {
                Body& W = w.bodies[B.weapon];
                if (!met) break;
                // Away from the man it belongs to.
                const V3 off = normalize(flat(W.x - B.p.root) * 0.7 + n * 0.5, n);
                W.v = off * 5.5 + up * 1.0;
                W.w = up * 7;
                w.forget_contacts(B.weapon, 1);
                break;
            }
            default: break;
        }
        if (met) ++B.knows[static_cast<int>(f)];
        else A.misses_foul();
        events.push_back({Event::Foul, w.tick, i, f == Foul::Dust ? A.h.b(HandL).x : B.middle(), static_cast<double>(static_cast<int>(f)), {}, met ? 1 : 0});
    }
}

void Mind::answer_in_kind(const World& w, const Combatant& me, const Combatant& him, long tick) {
    // Nor does he strike a man who has no sword, so long as that man has fought fair: he waits till he has it again. Once: who
    // loses it a second time has had his chance.
    if (him.armed() && spares_) { spares_ = false; ++spared_; }
    // (The answer that follows at once on the loss of it is still fair: so Gelli, art. 367 no. 10.)
    if (!him.armed() && him.fouls() == 0 && spared_ == 0 && him.numb < 0.15) {
        spares_ = true;
        means_ = false;
        if (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) { order.act = Act::None; order.hold = false; }
        // (Near enough to be at him as soon as he has.)
        want_ = 2.2;
        until_ = tick + 60;
        next_ = tick + 4 + 90 * level;      // (Against a helpless man he would be so much the sooner. He only waits.)
        return;
    }
    // Nor one who is on the floor, or has a knee on it still.
    if (him.rise > 0 && him.rise < 5 && him.fouls() == 0) {
        means_ = false;
        if (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) { order.act = Act::None; order.hold = false; }
        want_ = 2.3;
        until_ = tick + 30;
        next_ = tick + 50 + 40 * (2 - level);
        return;
    }
    if (him.fouls() == 0 || level == 0 || tick < foul_at_ || me.wind < 0.35) return;
    const double far = len(flat(him.p.root - me.p.root)), roll = rng.range(0, 1);
    Foul f = Foul::None;
    if (!him.armed()) { if (len(flat(w.bodies[him.weapon].x - me.p.root)) < 1.1) f = Foul::Spurn; }
    else if (me.wrests > 0 && far < timing::seizes_at - 0.05) f = Foul::Grab;
    else if (him.doing == Doing::Parrying && him.t > 0.35 && far < 1.7) f = roll < 0.4 ? Foul::Shove : Foul::Kick;
    else if (him.doing == Doing::Raised && him.t > 0.15 && far < 1.45) f = roll < 0.6 ? Foul::Shove : Foul::Kick;
    else if (far < 1.25) f = roll < 0.4 ? Foul::Hilt : roll < 0.75 ? Foul::Shove : Foul::Kick;
    else if (me.dust > 0 && far > 1.5 && far < 2.2 && means_ && roll < 0.02) f = Foul::Dust;
    if (f == Foul::None || !me.may_foul(f) || (me.is_hurt(Where::LeftArm) == 3 && (f == Foul::Shove || f == Foul::Dust || f == Foul::Grab))) return;
    order.which = f;
    ++order.foul;
    foul_at_ = tick + static_cast<long>(rng.range(1, 2.2) * (level == 1 ? 700 : 480));
}

}  // namespace misura
