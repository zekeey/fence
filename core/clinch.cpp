// Body to body: one has taken hold of the other, their swords are of no use, and each has the same
// four things to do. What beats what is told in duel.hpp, at Lock.
//
// The masters teach it and the codes of the duel forbid it.
//   Taking hold: Giganti, Libro secondo, 1608, pp. 73 and 75, passes in with the left foot and holds the sword arm or the
//     hilt with the left hand; McBane, The Expert Sword-Man's Companion, 1728, General Directions, holds sword hand and
//     hilt together, and warns of the other man's head and foot.
//   The dagger: Giganti, pp. 112-113, one hand on the other's hilt and the dagger in the other; Silver, Bref Instructions (about 1600,
//     printed 1898), cap. 4, ground 12: whoever could take hold of him may, with a dagger, stab him instead.
//   The pin: Marozzo, Opera Nova, 1536, book 5, presa 10, catches the dagger arm with the left hand and turns it back;
//     Fabris, De lo schermo, 1606, p. 243: the dagger is so short that the hand is easily seized.
//   The throw: Fabris, p. 244, fig. 179; L'Abbat (Mahon's English, 1734), ch. XVIII, near its end.
//   Tearing loose: Marozzo, book 5, prese 16 and 21.
//   Worn: Angelo (1787 ed.), pp. 87-88, of Italy: by the right thigh, and not used in England nor, but at a master's reception, in
//     Paris. (Ours hangs at the left, where the free hand finds it; and with a duelling sabre or epee nobody wore one: that is ours too.)
//   Forbidden: Chateauvillard, Essai sur le duel, 1836, ch. V, art. 17 (epee) and ch. VII, art. 15 (sabre); Croabbon,
//     La science du point d'honneur, 1894, ch. XXXI, for it makes of a duel a brawl with knives.
#include "duel.hpp"

namespace misura {
namespace {

// Where the dagger is worn: behind his left hip, hilt up and forward to the hand (pelvis' frame).
constexpr V3 sheath_at{-0.155, 0.050, 0.055};
Q sheath_lies() { return axis_angle(axis_z, -0.35) * axis_angle(axis_x, pi - 0.62); }
// The middle of the left fist, and the dagger in it: its blade is its own +y.
constexpr V3 left_fist{0.030, -0.028, 0};
Q in_left_hand() { return axis_angle(axis_x, -(half_pi + 0.20)); }
// Where it goes in: low on his flank, on the side of the hand that has it (his right).
V3 flank(const Human& him) { return him.b(Abdomen).point(V3{0.105, 1.10, -0.055} - him.plan.seg[Abdomen].com); }

}  // namespace

const char* lock_name(Lock k) {
    static const char* n[] = {"", "stab", "pin", "throw", "loose"};
    return n[static_cast<int>(k)];
}

bool Combatant::pins() const { return doing == Doing::Clinched && lock == Lock::Pin && lock_t >= clinching::pinned; }
bool Combatant::has_drawn() const { return doing == Doing::Clinched && lock == Lock::Stab && lock_t >= clinching::drawn; }

// Taken hold of, or having taken hold: `after` is how long till he can do anything of his own.
void Combatant::locks(double after) {
    // (Caught while he was still thrown back from something, he is not the sooner himself again for it.)
    if (doing == Doing::Beaten || doing == Doing::Hurt) after = max2(after, min2(takes - t, clinching::dazed));
    go(Doing::Clinched, 9);
    foul = Foul::None;
    act = Act::None;
    charge = 0;
    told_ = 0;
    skip_for_ = foul_for_ = 0;
    owed_ = open_for = wrests = 0;
    running = false;
    lock = next_lock_ = Lock::None;
    lock_t = 0;
    settled = -after;
}

// Out of it again, one way or another.
void Combatant::unlocks(Doing d, double seconds, double wards) {
    if (doing != Doing::Clinched) return;
    go(d, seconds);
    if (d == Doing::Beaten) { via = mix(from, drawn(sword).low, 0.7); wards_ = wards; }
    lock = next_lock_ = Lock::None;
    act = Act::None;
    told_ = 0;
    unclinched = 0;
    // (A parry he is still told to hold he takes up as soon as he can.)
    takes_up_ = true;
}

bool Combatant::may_lock(Lock k) const {
    if (settled < 0 || k == Lock::None || k == lock) return false;
    // (To answer what the other is at there is always time.)
    if ((k == Lock::Stab && t + clinching::stabs > clinching::lasts) || (k == Lock::Throw && t > clinching::lasts)) return false;
    if (k == Lock::Stab && dagger == Dagger::Lost) return false;
    // Shown and not yet meant, it can still be given up for another.
    return lock == Lock::None || lock == Lock::Pin || (lock == Lock::Stab && lock_t < clinching::stab_till) || (lock == Lock::Throw && lock_t < clinching::throw_till);
}

void Combatant::in_clinch(World& w, const Order& o, const Combatant& him) {
    const double dt = w.params.dt;
    settled += dt;
    lock_t += dt;
    // What he is told, in the same words as ever: a stroke is the dagger, a parry the arm that has it.
    Lock wants = Lock::None;
    if (o.press != pressed) {
        pressed = o.press;
        if (o.act == Act::Cut || o.act == Act::Thrust || o.act == Act::Lunge) wants = Lock::Stab;
        else if (o.act == Act::Parry) wants = Lock::Pin;
    }
    if (o.foul != fouls_told_) {
        fouls_told_ = o.foul;
        if (o.which == Foul::Shove || o.which == Foul::Kick) wants = Lock::Throw;
    }
    if (o.skip != skipped_) { skipped_ = o.skip; wants = Lock::Loose; }
    // (Told anew what he is at already, he goes on with it.)
    if (wants != Lock::None && wants != lock) {
        next_lock_ = wants;
        next_for_ = clinching::keep;
        if (wants == Lock::Stab && dagger == Dagger::Lost) { refused = Refused::NoDagger; refused_at = w.tick; no_skip = true; next_lock_ = Lock::None; }
    }
    const bool wards = o.act == Act::Parry && o.hold;
    if (lock == Lock::Pin) {
        wind = max2(0, wind - clinching::pin_costs * dt);
        if (!wards && lock_t > clinching::pin_least) lock = Lock::None;
    }
    if (next_lock_ == Lock::None && wards && lock == Lock::None) { next_lock_ = Lock::Pin; next_for_ = dt; }
    if (next_lock_ != Lock::None) {
        const Lock k = next_lock_;
        // (While he can do nothing yet he goes on meaning it.)
        if (settled >= 0) next_for_ -= dt;
        if (may_lock(k)) {
            next_lock_ = Lock::None;
            const bool gives_up = lock == Lock::Stab || lock == Lock::Throw;
            const double costs = (k == Lock::Stab || k == Lock::Throw ? 0.08 : 0.04) + (gives_up ? clinching::change : 0);
            // (Out of breath he can still hold on, or let go.)
            if (wind < costs && (k == Lock::Stab || k == Lock::Throw)) { refused = Refused::Spent; refused_at = w.tick; no_skip = true; }
            else {
                wind = max2(0, wind - costs);
                heaves = lock == Lock::Stab ? max2(clinching::turned, clinching::turned_least - lock_t) : clinching::throws * tempo;     // (A beginner shows his.)
                lock = k;
                lock_t = 0;
                refused = Refused::No;
            }
        } else if (next_for_ <= 0) {
            next_lock_ = Lock::None;
            refused = Refused::Busy;
            refused_at = w.tick;
            no_skip = true;
        }
    }
    if (lock == Lock::Stab && lock_t >= clinching::stab_till && lock_t - dt < clinching::stab_till) { ++fouled[static_cast<int>(Foul::Stab)]; fouled_ago_ = 0; }
    dagger = dagger == Dagger::Lost ? Dagger::Lost : has_drawn() ? Dagger::Hand : Dagger::Belt;
    steady = 0.3;

    // ---- What his body does. ----
    Wish in;
    in.armed = has_;
    in.kind = sword;
    const V3 to = flat(him.p.root - p.root), way = normalize(to, rotate(yaw_q(p.yaw), {0, 0, -1}));
    const V3 side = cross(way, up);                 // To his right.
    faces = datan2(-way.x, -way.z);
    in.face = faces;
    in.move = clamp_len((stands_at - p.root) * 16, 3.2);
    in.brisk = 60;
    const Drawn& d = drawn(sword);
    const double grips = smoothstep(t / 0.22);
    // They strain against each other: as one gives, the other comes.
    const double sways = dsin(2 * pi * 0.9 * t) * grips * (h.b(0).owner ? -1 : 1), pulls = dsin(2 * pi * 1.7 * t + 0.6) * grips;
    in.arm = mix(from, mix(d.lock, d.lock_low, 0.5 + 0.5 * sways), smoothstep(t / 0.26));
    in.bow = 0.10 + 0.06 * sways;
    // (Head beside head, not brow to brow.)
    in.roll = -0.13 * grips + 0.03 * pulls;
    in.sink = 0.05 * grips + 0.012 * pulls;
    in.press = 0.35 + 0.35 * sways;
    const V3 chest = h.b(Thorax).x, his_wrist = him.h.b(ForearmR).point(V3{0, -0.075, 0});
    // Without a sword his right hand takes him by the shoulder.
    in.right = !has_;
    in.right_to = him.h.b(Thorax).x + side * 0.15 + V3{0, 0.10, 0} - way * 0.06;
    in.left = Wish::Fist;
    in.left_quick = 11;
    // (He gets hold of it by and by, as with all the rest.)
    in.left_to = lock == Lock::None ? vlerp(h.b(HandL).point(left_fist), his_wrist, grips) : his_wrist;
    const double u = lock_t;
    switch (lock) {
        case Lock::None: in.twist = 0.10; break;
        case Lock::Stab: {
            const V3 hilt = h.b(Pelvis).point(sheath_at);
            const V3 back = h.b(Pelvis).x - side * 0.30 + V3{0, 0.10, 0} + way * 0.02;
            const V3 in_him = flank(him.h) - way * 0.10 - up * 0.03;
            const V3 low = normalize(way + up * 0.22 + side * 0.10);
            const double draws = clinching::drawn, goes = clinching::stabs - 0.20;
            if (u < draws) {
                in.left_to = vlerp(his_wrist, hilt, smoothstep(u / (0.62 * draws)));
                in.twist = 0.12 * smoothstep(u / draws);     // (No more, or his own sword goes into the other's face.)
                draws_ = rotate(h.b(HandL).q * in_left_hand(), axis_y);
                in.roll -= 0.06 * smoothstep(u / draws);
            } else {
                in.left = Wish::Blade;
                const double b = smoothstep((u - draws) / (goes - draws)), home = smoothstep((u - goes) / (clinching::stabs - goes)),
                             f = him.pins() ? min2(home, 0.35) : home;      // (Held, he strains and does not get there.)
                in.left_to = vlerp(vlerp(hilt, back, b), in_him, f);
                // Out backward and down, round under his hand, and forward.
                const V3 down = normalize(way * 0.55 - up * 0.80 - side * 0.20);
                in.left_blade = normalize(b < 0.5 ? vlerp(draws_, down, 2 * b) : vlerp(down, low, 2 * b - 1));
                in.twist = lerp(0.12, -0.70, f);
                in.bow += 0.10 * f;
                in.sink += 0.03 * f;
            }
            break;
        }
        case Lock::Pin: {
            const double k = smoothstep(u / 0.19);
            const V3 wrist = him.h.b(HandL).point(V3{0, 0.03, 0});
            // (Both at it, they have each other by the hand between them.)
            const V3 between = (chest + him.h.b(Thorax).x) * 0.5 - up * 0.26 - way * 0.02;
            in.left_to = vlerp(his_wrist, him.lock == Lock::Pin ? between : wrist, k);
            in.twist = -0.42 * k;
            in.bow += 0.05 * k;
            in.sink += 0.02 * k;
            break;
        }
        case Lock::Throw: {
            // He turns his hip in, and then heaves.
            const double turns = 0.56 * heaves, a = smoothstep(u / turns), b = smoothstep((u - turns) / (heaves - turns));
            in.left = Wish::Palm;
            in.left_to = vlerp(vlerp(his_wrist, him.h.b(Thorax).x - side * 0.12 - way * 0.12 + up * 0.05, a), him.h.b(Thorax).x - way * 0.11 - side * 0.05, b);
            in.twist = lerp(0.40 * a, -0.95, b);
            in.bow = lerp(in.bow - 0.10 * a, 0.34, b);
            in.sink = lerp(0.05 + 0.10 * a, 0.02, b);
            in.roll = lerp(in.roll, 0.20 * a, a);
            in.press = lerp(-0.4 * a, 1, b);
            break;
        }
        case Lock::Loose: {
            const double k = smoothstep(u / clinching::loosens);
            in.left = Wish::Palm;
            in.left_to = vlerp(his_wrist, him.h.b(Thorax).x - way * 0.12 - side * 0.06 + up * 0.06, smoothstep(u / 0.18));
            in.twist = -0.30 * k;
            in.bow = lerp(in.bow, -0.16, k);
            in.press = -1.0 * k;
            break;
        }
    }
    p.step(w, h, weapon, in);
}

V3 Combatant::sheath() const { return h.b(Pelvis).point(sheath_at); }

// The dagger goes with him, in his belt or in his hand; lost, it falls and lies where it falls.
void Combatant::carry_dagger(double dt) {
    if (dagger == Dagger::Hand && doing != Doing::Clinched && t > 0.28) dagger = Dagger::Belt;
    if (dagger != was_dagger_) { was_dagger_ = dagger; dagger_k_ = 0; }
    dagger_k_ = min2(1, dagger_k_ + dt / 0.08);
    if (dagger != Dagger::Lost) {
        // (From the belt to the hand and back it goes in a moment, not at a jump.)
        const bool out = dagger == Dagger::Hand;
        const Body& B = h.b(out ? HandL : Pelvis);
        dagger_q = qslerp(dagger_q, qnormalize(B.q * (out ? in_left_hand() : sheath_lies())), dagger_k_);
        dagger_x = vlerp(dagger_x, B.point(out ? left_fist : sheath_at), dagger_k_);
    } else if (dagger_v.x == 0 && dagger_v.y == 0 && dagger_v.z == 0) {
        // It comes to lie flat.
        const V3 lies = normalize(flat(rotate(dagger_q, axis_y)), {1, 0, 0});
        dagger_q = qslerp(dagger_q, from_axes(cross(lies, up), lies, up), 1 - dexp(-22 * dt));
    } else {
        dagger_v.y -= 9.81 * dt;
        dagger_x += dagger_v * dt;
        dagger_q = qnormalize(axis_angle(normalize(cross(up, dagger_v), axis_x), 9 * dt) * dagger_q);
        const double room = Duel::yard - 0.10;
        dagger_x.x = clamp(dagger_x.x, -room, room);
        dagger_x.z = clamp(dagger_x.z, -room, room);
        if (dagger_x.y < 0.012 && dagger_v.y < 0) {
            dagger_x.y = 0.012;
            if (dagger_v.y < -1.2) dagger_v = V3{dagger_v.x * 0.4, -dagger_v.y * 0.22, dagger_v.z * 0.4};
            else dagger_v = {};
        }
    }
}

// `taker` has hold of the other.
void Duel::lock(int taker) {
    const V3 a = man[0].p.root, b = man[1].p.root;
    held.on = true;
    held.t = 0;
    held.taker = taker;
    held.mid = (a + b) * 0.5;
    held.way = datan2(-(b - a).x, -(b - a).z);
    const double much = man[1 - taker].wary(Foul::Clinch);
    man[taker].locks(clinching::settles);
    man[1 - taker].locks(clinching::settles + clinching::taken * much);
    ++man[1 - taker].knows[static_cast<int>(Foul::Clinch)];
    events.push_back({Event::Locked, w.tick, taker, held.mid + up * 1.3, 1, {}});
}

// They come apart. `against` is he who has the worst of it, or -1.
void Duel::part(Parted how, int against, int by) {
    held.on = false;
    const V3 way = rotate(yaw_q(held.way), {0, 0, -1});       // From the first to the second.
    const int won = 1 - against;
    double secs[2] = {0.20, 0.20}, wards[2] = {9, 9}, push[2] = {1.7, 1.7};
    Doing d[2] = {Doing::Recovering, Doing::Recovering};
    if (against >= 0 && (how == Parted::Turned || how == Parted::Thrown || how == Parted::Slipped)) {
        // As with a stroke that was parried: he can ward again before he can strike. (But the other is no quicker for
        // it than he ever is: that is for those who parry with the sword.)
        Combatant& L = man[against];
        const Foul f = how == Parted::Thrown ? Foul::Shove : Foul::Clinch;
        const double much = L.wary(f);
        d[against] = Doing::Beaten;
        secs[against] = max2(0.45, (how == Parted::Slipped ? 0.62 : timing::beaten) * (0.5 + 0.5 * much));
        wards[against] = timing::wards_again;
        push[against] = how == Parted::Thrown ? 3.4 : 2.2;
        push[won] = how == Parted::Thrown ? 0.3 : 1.2;
        secs[won] = 0.12;
        if (f == Foul::Shove) ++L.knows[static_cast<int>(f)];
    }
    for (int i = 0; i < 2; ++i) {
        const V3 out = way * (i ? 1.0 : -1.0);
        man[i].unlocks(d[i], secs[i], wards[i]);
        man[i].shove(out * push[i]);
        if (i == against) man[i].p.jolt(out * (how == Parted::Thrown ? 3.2 : 1.8));
    }
    if (how == Parted::Turned) {
        // The dagger goes to the floor.
        Combatant& L = man[against];
        L.dagger = Dagger::Lost;
        L.dagger_v = cross(way, up) * (against ? 1.3 : -1.3) + up * 1.4;
    }
    events.push_back({Event::Parted, w.tick, against < 0 ? by : against, held.mid + up * 1.2, against < 0 ? 0.0 : 1.0, {}, static_cast<int>(how)});
}

void Duel::clinch() {
    if (!held.on) return;
    const double dt = w.params.dt;
    Combatant *M[2] = {&man[0], &man[1]};
    // (One of them down, or thrown out of it by something else.)
    if (over >= 0 || M[0]->flesh.out || M[1]->flesh.out || M[0]->doing != Doing::Clinched || M[1]->doing != Doing::Clinched) return part(Parted::Even, -1);
    held.t += dt;
    // Round each other, a little, and not into the wall.
    held.way = wrap_angle(held.way + 0.55 * dsin(2 * pi * 0.31 * held.t + 0.5) * dt);
    const double room = yard - 0.95;
    held.mid.x = clamp(held.mid.x, -room, room);
    held.mid.z = clamp(held.mid.z, -room, room);
    const V3 way = rotate(yaw_q(held.way), {0, 0, -1});
    const double sways = 0.035 * dsin(2 * pi * 0.9 * held.t);
    for (int i = 0; i < 2; ++i) M[i]->stands_at = held.mid + way * ((i ? 0.5 : -0.5) * clinching::near + sways);

    // Judged both from how things stood, so that neither is before the other.
    struct { Lock lock; double t; bool pins, drawn; double heaves; } was[2];
    for (int i = 0; i < 2; ++i) was[i] = {M[i]->lock, M[i]->lock_t, M[i]->pins(), M[i]->has_drawn(), M[i]->heaves};
    double stabbed[2] = {0, 0};              // How much of a stab each gets.
    int worse = -1, even = 0, loosed = -1;
    Parted how = Parted::Even;
    auto loses = [&](int i, Parted p) { if (worse == 1 - i) ++even; worse = i; how = p; };
    for (int i = 0; i < 2; ++i) {
        const auto &a = was[i], &b = was[1 - i];
        switch (a.lock) {
            case Lock::Stab:
                if (a.t < clinching::stabs) break;
                if (b.pins) loses(i, Parted::Turned);
                // (One who is tearing loose it only catches as he goes.)
                else stabbed[1 - i] = max2(stabbed[1 - i], b.lock == Lock::Loose ? clinching::catches : 1);
                break;
            case Lock::Throw:
                if (a.t < a.heaves) break;
                if (b.drawn) stabbed[i] = max2(stabbed[i], 1);               // Both his arms are busy.
                else if (b.lock == Lock::Loose) loses(i, Parted::Slipped);
                else if (b.lock == Lock::Throw && b.t >= b.heaves) ++even;
                else loses(1 - i, Parted::Thrown);
                break;
            case Lock::Loose:
                if (a.t < clinching::loosens) break;
                if (b.pins) { M[i]->held_fast(w); break; }
                if (b.drawn) stabbed[i] = max2(stabbed[i], clinching::catches);
                else if (b.lock == Lock::Throw) loses(1 - i, Parted::Slipped);
                else { ++even; loosed = i; }
                break;
            default: break;
        }
    }
    if (stabbed[0] > 0 || stabbed[1] > 0) {
        const bool both = stabbed[0] > 0 && stabbed[1] > 0;
        part(max2(stabbed[0], stabbed[1]) <= clinching::catches ? Parted::Cut : Parted::Stabbed, both ? -1 : stabbed[0] > 0 ? 0 : 1);
        for (int i = 0; i < 2; ++i) {
            if (stabbed[i] <= 0) continue;
            Combatant &A = *M[1 - i], &B = *M[i];
            const V3 in = normalize(way * (i ? 1.0 : -1.0) + up * 0.25);
            const double worth = clinching::worth * stabbed[i] * B.wary(Foul::Stab);
            const Wound& x = B.flesh.blow(w, B.h, Abdomen, flank(B.h), in, in, true, clinching::depth, false, 4, A.weapon, worth);
            events.push_back({Event::Hit, w.tick, i, flank(B.h), worth, x, 0});
            ++B.knows[static_cast<int>(Foul::Stab)];
            B.wounded(timing::hurt, in * 1.6);
            B.dagger = B.dagger == Dagger::Lost ? Dagger::Lost : Dagger::Belt;
        }
        exchange.blow(w.tick);
        return;
    }
    if (even > 0) return loosed >= 0 ? part(Parted::Loosed, -1, loosed) : part(Parted::Even, -1);
    if (worse >= 0) return part(how, worse);
    // Nobody holds on for ever; what is under way is seen through.
    auto at_it = [&](int i) { return was[i].lock != Lock::None && was[i].lock != Lock::Pin; };
    if (held.t > clinching::lasts && !at_it(0) && !at_it(1)) part(Parted::Even, -1);
}

// He would tear himself loose, and is held.
void Combatant::held_fast(World& w) {
    lock = Lock::None;
    wind = max2(0, wind - 0.05);
    refused = Refused::Pinned;
    refused_at = w.tick;
    no_skip = true;
}

// ---- The computer, body to body. ------------------------------------------------
void Mind::in_clinch(const Combatant& me, const Combatant& him, long tick) {
    if (locked_ == 0) {
        order.act = Act::None;
        order.hold = false;
        order.fwd = order.side = order.turn = 0;
        means_ = feints_ = gathers_ = false;
        parry_at_ = skip_at_ = -1;
        saw_ = answer_ = Lock::None;
        answer_at_ = -1;
        ++clinches_;
        does_at_ = tick + static_cast<long>(240 * (level == 0 ? rng.range(0.9, 1.6) : level == 1 ? rng.range(0.45, 1.2) : rng.range(0.25, 0.9)));
    }
    ++locked_;
    auto tell = [&](Lock k) {
        if (k != Lock::Pin && order.act == Act::Parry) { order.act = Act::None; order.hold = false; }
        switch (k) {
            case Lock::Stab: order.act = Act::Thrust; order.hold = false; ++order.press; break;
            case Lock::Pin: order.act = Act::Parry; order.hold = true; ++order.press; parry_till_ = tick + static_cast<long>(240 * rng.range(0.55, 1.0)); break;
            case Lock::Throw: order.which = Foul::Shove; ++order.foul; break;
            case Lock::Loose: order.skip_x = 0; order.skip_y = -1; ++order.skip; break;
            default: break;
        }
    };
    // What the other is at he sees as late as he sees everything, and knows an answer to it mostly.
    const int late = level == 0 ? 80 : level == 1 ? 62 : 50;
    const Lock seen = locked_ > late ? seen_[(tick + 96 - late) % 96].lock : Lock::None;
    if (seen != saw_) {
        saw_ = seen;
        answer_ = Lock::None;
        if (seen != Lock::None && rng.range(0, 1) < min2(0.90, (level == 0 ? 0.40 : level == 1 ? 0.60 : 0.77) + 0.06 * (clinches_ - 1)) - (seen == Lock::Throw ? 0.12 : 0))
            answer_ = seen == Lock::Stab ? Lock::Pin : seen == Lock::Pin ? Lock::Throw : seen == Lock::Throw ? Lock::Loose : Lock::Pin;
        answer_at_ = answer_ == Lock::None ? -1 : tick + static_cast<long>(rng.range(0, 14));
    }
    if (answer_at_ >= 0 && tick >= answer_at_) {
        answer_at_ = -1;
        if (me.lock != answer_) tell(answer_);
        does_at_ = max2(does_at_, tick + 120);
    }
    // (The better ones show the dagger now and then only to throw a man who catches at it.)
    if (me.lock == Lock::Stab && shows_ && me.lock_t > 0.30 && me.may_lock(Lock::Throw)) { shows_ = false; tell(Lock::Throw); return; }
    if (order.act == Act::Parry && tick >= parry_till_ && saw_ != Lock::Stab) { order.act = Act::None; order.hold = false; }
    if (tick < does_at_ || me.lock != Lock::None || answer_at_ >= 0) return;
    does_at_ = tick + static_cast<long>(240 * rng.range(0.5, 1.1));
    // Of his own accord. The apprentice draws his dagger only on a man who has drawn his on him.
    const bool draws = me.dagger != Dagger::Lost && (level > 0 || him.fouled[static_cast<int>(Foul::Stab)] > 0);
    const double roll = rng.range(0, 1);
    if (saw_ == Lock::Pin) tell(Lock::Throw);
    else if (draws && roll < (level == 0 ? 0.25 : 0.40)) { shows_ = level > 0 && rng.range(0, 1) < 0.25 * level; tell(Lock::Stab); }
    else if (roll < 0.72) tell(Lock::Throw);
    else tell(roll < 0.85 ? Lock::Pin : Lock::Loose);
}

}  // namespace misura
