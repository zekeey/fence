// The things no gentleman does, and what comes of them.
//
// The masters of the time teach them and the duelling codes forbid them, now and then in one breath.
//   Shove: Gelli, Codice cavalleresco italiano (1923 ed.), book II, ch. XIII, art. 187, forbids it.
//   Kick: Marozzo, Opera Nova, 1536, book 1, third assault, teaches one (higher than ours).
//   Dust: McBane, The Expert Sword-Man's Companion, 1728: ruffians carry it in their pockets; no
//     gentleman should throw it, except at such a one.
//   Hilt in the face: Marozzo, book 3, teaches it; Gelli, book IV, ch. XI, art. 367 no. 5, forbids it.
//   The sword torn from his hand after a parry: Angelo, The School of Fencing.
//   Taking hold of him, and what comes of it: see clinch.cpp.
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
        {"shove", 0.20, 0.42, 1.20, 1.55, 0.12},
        {"kick", 0.24, 0.50, 1.12, 1.50, 0.13},
        {"dust", 0.26, 0.46, 2.30, 2.30, 0.08},
        {"hilt", 0.24, 0.52, 1.08, 1.45, 0.14},
        {"grab", 0.20, 0.40, 1.42, 1.75, 0.15},
        {"spurn", 0.24, 0.46, 1.20, 1.40, 0.05},
        {"clinch", 0.38, 0.56, 1.35, 1.95, 0.12},
        {"stab", 0, 0, 0, 0, 0},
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

Foul Combatant::foul_for(const World& w, const Combatant& him, Foul f, const V3& at) const {
    if (f == Foul::Kick && !him.armed() && len(flat(w.bodies[him.weapon].x - p.root)) < foul_def(Foul::Spurn).from) return Foul::Spurn;
    // (After a perfect parry there is the sword itself to take; else the man.)
    if (f == Foul::Grab) return wrests > 0 && him.armed() ? Foul::Grab : Foul::Clinch;
    if (f == Foul::Shove && has_ && at.y > him.h.b(Head).x.y - 0.16) return Foul::Hilt;
    return f;
}
double Combatant::wary(Foul f) const {
    double k = 1;
    for (int n = knows[static_cast<int>(f)]; n > 0 && k > 0.35; --n) k *= 0.70;
    return max2(k, 0.35);
}

bool Combatant::may_foul(Foul f) const {
    if (f == Foul::None || foul != Foul::None || flesh.out || (owed_ > 0 && open_for <= 0)) return false;
    const bool free = doing == Doing::Guarding || doing == Doing::Unarmed || (doing == Doing::Recovering && t > max2(0.5, exposed_) * takes) ||
                      (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0));
    if (f == Foul::Hilt) return has_ && free;
    return free || doing == Doing::Raising || doing == Doing::Raised;
}

void Combatant::try_foul(World& w, const Order& o, const Combatant& him) {
    if (o.foul < 0) { foul = Foul::None; return; }     // (It is over.)
    if (foul != Foul::None) {
        foul_t += w.params.dt;
        if (foul_t >= foul_lasts) foul = Foul::None;
    }
    if (o.foul != fouls_told_) { fouls_told_ = o.foul; foul_for_ = 0.30; }
    if (foul_for_ <= 0) return;
    foul_for_ -= w.params.dt;
    const Foul f = foul_for(w, him, o.which, o.marked ? o.mark : him.h.b(Thorax).x);
    auto refuse = [&](Refused why) { refused = why; refused_at = w.tick; no_skip = true; };
    if (!may_foul(f)) {
        if (foul_for_ <= 0) refuse(Refused::Busy);
        return;
    }
    foul_for_ = 0;
    const double costs = foul_def(f).costs * (fouled_ago_ < 3.0 ? 2 : 1);
    if (wind < costs + 0.02) return refuse(Refused::Spent);
    if (f == Foul::Dust && dust == 0) return refuse(Refused::NoDust);
    if (f == Foul::Grab && flesh.left[HandL] < 0.75) return refuse(Refused::CutHand);
    if (f == Foul::Clinch && unclinched < clinching::again) return refuse(Refused::JustNow);
    refused = Refused::No;
    wind -= costs;
    shaken = max2(shaken, 0.5);
    foul = f;
    foul_t = 0;
    foul_lasts = foul_def(f).lasts;
    foul_done = foul_missed = false;
    fouled_ago_ = 0;
    ++fouled[static_cast<int>(f)];
    if (f == Foul::Dust) --dust;
    // It takes him out of a parry, and out of a stroke he is drawn back for.
    if (f == Foul::Hilt) { act = Act::None; go(Doing::Recovering, foul_lasts); exposed_ = 0.9; }
    else if (doing == Doing::Parrying || doing == Doing::Raising || doing == Doing::Raised) go(Doing::Recovering, timing::parry_after);
    // (A parry still held he takes up again after it.)
    if (o.act == Act::Parry && o.hold) { told_ = o.press; told_for_ = 0; told_to_ward_ = true; }
}

// It has met nothing: he is off his balance, and slow to come back from it.
void Combatant::misses_foul() {
    foul_missed = true;
    foul_lasts += foul == Foul::Clinch ? 0.50 : 0.30;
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
void Combatant::body_for_foul(const World& w, const Combatant& him, Wish& in) {
    if (foul == Foul::None) return;
    const V3 to = flat(him.p.root - p.root), way = normalize(to, {0, 0, -1});
    const double far = len(to);
    const FoulDef& d = foul_def(foul);
    const double there = d.touches, u = clamp(foul_t / there, 0, 1);
    const double k = foul_t < there ? smoothstep(u) : 1 - smoothstep((foul_t - there) / max2(foul_lasts - there, 0.1));
    // He steps in with it, as far as he must.
    if (foul != Foul::Dust && foul != Foul::Spurn && foul_t < there && far > 0.98) {
        in.move = way * clamp((far - 0.98) / max2(there - foul_t, 0.03) + max2(0, dot(him.p.vel, way)), 0, foul == Foul::Clinch ? 1.7 : 3.4) * (hobbled > 0 ? 0.4 : 1);
        in.brisk = 60;
    }
    const V3 chest = h.b(Thorax).x;
    switch (foul) {
        case Foul::Shove:
            in.left = Wish::Palm;
            in.left_to = vlerp(chest + way * 0.24 + V3{0, -0.05, 0}, him.h.b(Thorax).x - way * 0.11 + V3{0, 0.04, 0}, k);
            in.twist = -0.95 * k;
            in.bow += 0.24 * k;
            in.reach = max2(in.reach, 0.30 * k);
            break;
        case Foul::Grab:
            in.left = Wish::Fist;
            in.left_to = vlerp(chest + way * 0.24, blade_for(w, him), k);
            in.twist = -0.85 * k;
            in.bow += 0.14 * k;
            break;
        case Foul::Clinch:
            // In with the whole of him, his free hand to the other's sword arm.
            in.left = Wish::Fist;
            in.left_to = vlerp(chest + way * 0.30 + V3{0, 0.02, 0}, him.h.b(ForearmR).x, k);
            in.twist = -0.60 * k;
            in.bow += 0.20 * k;
            in.reach = max2(in.reach, 0.22 * k);
            in.press = 1;
            break;
        case Foul::Dust: {
            // From his belt, and up into the other man's face.
            const V3 belt = h.b(Pelvis).x + rotate(yaw_q(p.yaw), V3{-0.24, 0.06, -0.05}), out = chest + way * 0.62 + V3{0, 0.24, 0};
            in.left = u < 0.45 ? Wish::Fist : Wish::Palm;
            in.left_to = u < 0.45 ? belt : vlerp(belt, out, smoothstep((u - 0.45) / 0.55));
            in.twist = -0.70 * smoothstep((u - 0.4) / 0.6) * k;
            break;
        }
        case Foul::Kick:
        case Foul::Spurn: {
            in.kick = foul_t < there ? 0.5 * u : 0.5 + 0.5 * clamp((foul_t - there) / max2(d.lasts - there, 0.1), 0, 1);
            const V3 at = foul == Foul::Kick ? him.h.b(ShinR).x - way * 0.06 : w.bodies[him.weapon].x + V3{0, 0.03, 0};
            // (No farther than his leg is long.)
            in.kick_to = p.root + clamp_len(flat(at - p.root), 0.88) + V3{0, clamp(at.y - 0.05, 0.04, 0.42), 0};
            if (in.kick >= 1) in.kick = -1;
            in.bow -= 0.10 * k;
            break;
        }
        default: break;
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
        q.much = B.wary(A.foul);
        const V3 n = normalize(flat(B.p.root - A.p.root), {0, 0, -1});
        const double far = len(flat(B.p.root - A.p.root));
        const bool before = dot(n, rotate(yaw_q(A.p.yaw), {0, 0, -1})) > 0.5, sees = dot(-n, rotate(yaw_q(B.p.yaw), {0, 0, -1})) > 0.2;
        q.met = before && far <= (A.foul == Foul::Grab ? 1.80 : foul_def(A.foul).reach) && !B.flesh.out && B.doing != Doing::Clinched;
        q.wards = B.doing == Doing::Parrying;
        if (A.foul == Foul::Dust) q.met = q.met && sees && B.doing != Doing::Skipping;
        // (After a perfect parry there is nothing behind his sword. It comes away.)
        if (A.foul == Foul::Grab) q.met = q.met && B.armed() && A.wrests > 0 && B.doing != Doing::Skipping;
        // (A man whose stroke is on its way is not taken hold of: he strikes.)
        if (A.foul == Foul::Clinch) q.met = q.met && B.doing != Doing::Skipping && (B.through() < 0 || B.spent);
        if (A.foul == Foul::Spurn) q.met = !B.armed() && len(flat(w.bodies[B.weapon].x - A.p.root)) < foul_def(A.foul).reach;
    }
    // (A hilt in his face at the same moment, and he does not get hold.)
    for (int i = 0; i < 2; ++i)
        if (now_foul[i] == Foul::Clinch && now_foul[1 - i] == Foul::Hilt && now[1 - i].met && !now[1 - i].wards) now[i].met = false;
    const bool both_hold = now[0].met && now[1].met && now_foul[0] == Foul::Clinch && now_foul[1] == Foul::Clinch;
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
                B.shove(n * (2.0 * much));
                B.p.jolt(n * 2.6);
                B.steady = 0;
                B.charge = 0;
                B.puts_down();
                break;
            case Foul::Kick:
                if (!met) break;
                B.hobbled = 0.9 * much;
                B.steady = min2(B.steady, 0.2);
                B.p.jolt(n * 1.2);
                break;
            case Foul::Dust:
                if (met) B.blind = 0.9 * much;
                break;
            case Foul::Hilt:
                if (met && now[i].wards) {
                    // His sword is before him: steel meets steel.
                    events.push_back({Event::Clash, w.tick, 1 - i, vlerp(A.h.b(HandR).x, B.h.b(HandR).x, 0.5), 1.4, {}});
                    met = false;
                }
                if (!met) break;
                // (Thrown back already, he is not the sooner himself again for it.)
                B.wounded(max2(0.16 + 0.24 * much, B.doing == Doing::Beaten ? B.takes - B.t : 0), n * 3.0);
                exchange.blow(w.tick);
                break;
            case Foul::Grab:
                if (!met) break;
                events.push_back({Event::Clash, w.tick, i, w.bodies[B.weapon].x, 0.7, {}});
                B.disarm(w, (n * -0.5 + rotate(yaw_q(A.p.yaw), {-0.8, 0, 0})));
                break;
            case Foul::Clinch:
                // (Both at once, they have each other.)
                met = met && !held.on && A.doing != Doing::Hurt && A.doing != Doing::Beaten;
                if (!met) { met = held.on && both_hold; if (met) break; }
                if (!met) break;
                lock(i);
                if (both_hold) { for (auto& M : man) M.settled = -clinching::settles; ++man[i].knows[static_cast<int>(Foul::Clinch)]; }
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
        if (met && f != Foul::Clinch) ++B.knows[static_cast<int>(f)];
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
        next_ = tick + 4;
        return;
    }
    if (him.fouls() == 0 || level == 0 || tick < foul_at_ || me.wind < 0.35) return;
    const double far = len(flat(him.p.root - me.p.root)), roll = rng.range(0, 1);
    Foul f = Foul::None;
    if (!him.armed()) { if (len(flat(w.bodies[him.weapon].x - me.p.root)) < 1.1) f = Foul::Spurn; }
    else if (me.wrests > 0 && far < 1.6) f = Foul::Grab;
    else if (him.doing == Doing::Parrying && him.t > 0.35 && far < 1.7) f = roll < 0.6 ? Foul::Clinch : Foul::Kick;
    else if (him.doing == Doing::Raised && him.t > 0.15 && far < 1.45) f = roll < 0.6 ? Foul::Shove : Foul::Kick;
    else if (far < 1.25) f = roll < 0.35 ? Foul::Clinch : roll < 0.6 ? Foul::Hilt : roll < 0.85 ? Foul::Shove : Foul::Kick;
    else if (me.dust > 0 && far > 1.5 && far < 2.2 && means_ && roll < 0.02) f = Foul::Dust;
    if (f == Foul::None || !me.may_foul(f) || (f == Foul::Grab && me.flesh.left[HandL] < 0.75) || (f == Foul::Clinch && me.unclinched < clinching::again)) return;
    order.which = f == Foul::Clinch ? Foul::Grab : f;
    ++order.foul;
    foul_at_ = tick + static_cast<long>(rng.range(1, 2.2) * (level == 1 ? 700 : 480));
}

}  // namespace misura
