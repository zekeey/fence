#include "duel.hpp"

namespace misura {
namespace {

// Heavier swords are slower to raise.
double weight_of(Sword s) { return s == Sword::Great ? 1.6 : s == Sword::Scimitar ? 0.9 : 1; }

// How far apart two poses are: the turn, and the way the hands go.
double between_them(const SwordPose& a, const SwordPose& b) {
    return len(qlog(b.rotation() * conj(a.rotation()))) + 2 * len(b.at - a.at);
}

}  // namespace

const char* doing_name(Doing d) {
    static const char* n[] = {"on guard", "raising", "raised", "striking", "recovering", "parrying", "lunging", "taking up his sword", "unarmed", "down"};
    return n[static_cast<int>(d)];
}
const char* refused_name(Refused r) {
    static const char* n[] = {"", "no sword in hand", "not on his feet", "still at the last one", "out of breath", "no hand fit to hold it", "no footing for a lunge: a thrust instead"};
    return n[static_cast<int>(r)];
}

void Combatant::enter(World& w, int id, V3 at, double yaw, Sword s) {
    sword = m.kind = s;
    h = Human::spawn(w, make_body_plan(), at, yaw, id);
    faces = in.face = yaw;
    m.weapon = give_sword(w, h, s);
    now = from = guard_pose(Guard::Middle, s);
    m.keeps = true;
    m.ready(w, h, c, now, at, yaw, in);
}

void Combatant::go(Doing d, double seconds) {
    doing = d;
    t = 0;
    takes = seconds;
    from = now;
    fresh = d == Doing::Recovering;
}

void Combatant::begin(World& w, const Order& o, bool again) {
    // A new act is taken up from guard, or out of the end of the last one.
    auto refuse = [&](Refused why) {
        // (He is told once; and what is kept held he takes up as soon as he can.)
        waits = why == Refused::Busy && o.hold;
        if (!again || !waits) { refused = why; refused_at = w.tick; }
    };
    if (o.act == Act::None) return;
    if (o.act == Act::TakeUp) return;  // Held, not pressed.
    if (!armed()) return refuse(Refused::NoSword);
    if (!on_feet()) return refuse(Refused::Down);
    const bool free_now = doing == Doing::Guarding || doing == Doing::Parrying || doing == Doing::Raising || doing == Doing::Raised ||
                          (doing == Doing::Recovering && t > 0.12);
    if (!free_now) return refuse(Refused::Busy);
    if (o.act != Act::Parry && wind < 0.12) return refuse(Refused::Spent);
    waits = false;
    act = o.act;
    cut = o.cut;
    strong = o.strong && act == Act::Cut;
    refused = Refused::No;
    const double heavy = weight_of(sword);
    if (act == Act::Parry) {
        stroke = parry_stroke(cut, now);
        go(Doing::Parrying, stroke.time);
        wind -= 0.03;
    } else if (act == Act::Lunge) {
        stroke = lunge_thrust(sword);
        go(Doing::Raising, clamp(between_them(now, stroke.from) / 5.0, 0.12, 0.6) * heavy);
    } else {
        stroke = cut_stroke(act == Act::Thrust ? Cut::Thrust : cut, sword);
        go(Doing::Raising, (clamp(between_them(now, stroke.from) / 3.7, 0.25, 1.05) + (strong ? 0.25 : 0)) * heavy);
    }
}

void Combatant::think(World& w, const Order& o) {
    const double dt = w.params.dt;
    t += dt;
    numb = max2(0, numb - dt);
    in.turn = 0;
    if (o.press != pressed) {
        pressed = o.press;
        waits = false;
        begin(w, o, false);
    } else if (waits) {
        if (o.hold && o.act != Act::None) begin(w, o, true);
        else waits = false;
    }
    // Where he goes and how he stands.
    const double spin = on_feet() ? 2.2 : 0.8;
    faces = wrap_angle(faces + clamp(o.turn, -1, 1) * spin * dt);
    // (He turns himself; but not so far ahead of his feet that they cross.)
    const double ahead = wrap_angle(faces - c.yaw);
    if (absd(ahead) > 1.2) faces = wrap_angle(c.yaw + clamp(ahead, -1.2, 1.2));
    in.face = faces;
    const double fwd = clamp(o.fwd, -1, 1), side = clamp(o.side, -1, 1);
    const V3 going = rotate(yaw_q(c.yaw), V3{side * 0.65, 0, fwd > 0 ? -fwd * 1.15 : -fwd * 0.75}) * (0.5 + 0.5 * h.vigor);
    in.move = going;
    // To lunge he stops walking: it is made from both feet.
    if (act == Act::Lunge && (doing == Doing::Raising || doing == Doing::Lunging)) in.move = {};
    // He walks up to a wall, not into it.
    if (w.params.yard > 0) {
        const double room = w.params.yard - 0.45;
        if (c.com.x * (in.move.x > 0 ? 1 : -1) > room) in.move.x = 0;
        if (c.com.z * (in.move.z > 0 ? 1 : -1) > room) in.move.z = 0;
    }
    in.lean = clamp(o.lean, -1, 1);
    in.crouch = o.crouch ? 0.8 : 0;
    in.bow = 0;
    in.kneel = o.kneel;
    in.rise = true;

    if (!armed()) {
        if (doing == Doing::Raising || doing == Doing::Striking || doing == Doing::Lunging) in.lunge = 0;
        if (o.act == Act::TakeUp && o.hold) {
            if (doing != Doing::TakingUp) go(Doing::TakingUp, 0);
        } else if (doing != Doing::Unarmed) {
            m.leave_off(in);
            go(Doing::Unarmed, 0);
        }
    }
    // Down with his sword in his hand, he gets up with it, and only then has it ready again.
    if (armed() && (c.mode == Mode::Down || c.mode == Mode::Rise) && doing != Doing::Down) {
        m.leave_off(in);
        out_there = false;
        go(Doing::Down, 0);
    }
    if (doing == Doing::Down) {
        if (armed()) {
            in.lunge = 0;
            const bool busy = m.fetch(w, h, c, guard_pose(guard, sword), in, len(going) > 0.05 ? going : V3{});
            if (busy) return;
            m.leave_off(in);
            now = guard_pose(guard, sword);
            go(Doing::Guarding, 0);
            return;
        }
        m.leave_off(in);
        go(Doing::Unarmed, 0);
    }
    if (doing == Doing::TakingUp) {
        if (o.act != Act::TakeUp || !o.hold) {
            m.leave_off(in);
            go(armed() ? Doing::Recovering : Doing::Unarmed, 0.5);
        } else if (numb > 0) {
            // Not yet: his hands will not close.
            in.arms_set = false;
            in.grip = 0.2;
            return;
        } else {
            in.face = faces;
            const bool busy = m.fetch(w, h, c, guard_pose(guard, sword), in, len(going) > 0.05 ? going : V3{});
            // (Left to go to it himself he turns himself, too.)
            faces = in.face;
            if (busy) return;
            m.leave_off(in);
            if (armed()) {
                now = guard_pose(guard, sword);
                go(Doing::Guarding, 0);
                return;
            }
            // Neither hand can hold it: he says so, and may at least walk.
            if (refused != Refused::NoHand || w.tick - refused_at > 480) { refused = Refused::NoHand; refused_at = w.tick; }
            in.move = going;
            go(Doing::Unarmed, 0);
        }
    }
    if (doing == Doing::Unarmed) {
        if (armed()) go(Doing::Recovering, 0.6);
        in.arms_set = false;
        in.grip = 0.3;
        if (!armed()) return;
    }

    bool striking = false;
    in.lunge = 0;
    switch (doing) {
        case Doing::Raising: {
            if (o.act == Act::None) { go(Doing::Recovering, 0.4); break; }  // Told to leave it.
            now = between(from, stroke.from, smoothstep(t / takes));
            if (act == Act::Lunge) in.lunge = 0.5;
            if (t >= takes) go(act == Act::Lunge ? Doing::Lunging : Doing::Raised, 0);
            break;
        }
        case Doing::Raised:
            now = stroke.from;
            if (o.act == Act::None) { go(Doing::Recovering, 0.4); break; }
            if (!o.hold || o.press != pressed) {
                go(Doing::Striking, stroke.time);
                wind -= (act == Act::Thrust ? 0.08 : 0.13) * weight_of(sword) * (strong ? 1.6 : 1);
            }
            break;
        case Doing::Striking:
            now = stroke.at(t);
            striking = t < stroke.time + 0.1;
            if (t > stroke.time + (act == Act::Thrust ? 0.25 : 0.18)) go(Doing::Recovering, clamp(between_them(now, guard_pose(o.guard, sword)) / 2.6, 0.5, 1.3) * weight_of(sword));
            break;
        case Doing::Lunging: {
            // The thrust goes with the foot.
            in.lunge = !out_there || t - takes + lunge_lead(sword) < 0.8 ? 0.5 : 0;
            if (!out_there && c.lunging && c.mode == Mode::Step) { out_there = true; takes = t + lunge_lead(sword); wind -= 0.16 * weight_of(sword); }
            const double u = out_there ? t - takes : 0;
            now = stroke.at(max2(u, 0));
            striking = u > 0 && u < 0.9;
            if (!out_there && t > 1.6) {
                // (From a walk he needs a second to come to a stand.) His feet would not come together for it.
                in.lunge = 0;
                act = Act::Thrust;
                refused = Refused::NoStep;
                refused_at = w.tick;
                wind -= 0.08 * weight_of(sword);
                go(Doing::Striking, stroke.time);
                break;
            }
            if (out_there && u > 1.0) { out_there = false; go(Doing::Recovering, 0.7 * weight_of(sword)); }
            break;
        }
        case Doing::Parrying:
            now = stroke.at(t);
            striking = t < 0.5;
            if (t > stroke.time + 0.15 && !(o.act == Act::Parry && o.hold)) go(Doing::Recovering, 0.4 * weight_of(sword));
            break;
        case Doing::Recovering:
        case Doing::Guarding:
        default: {
            if (o.guard != guard || fresh) {
                const bool back = doing == Doing::Recovering;
                guard = o.guard;
                const double need = clamp(between_them(now, guard_pose(guard, sword)) / (back ? 2.6 : 3.6), back ? 0.4 : 0.2, 1.3) * weight_of(sword);
                go(back ? Doing::Recovering : Doing::Guarding, need);
                fresh = false;
            }
            now = takes > 0 ? between(from, guard_pose(guard, sword), smoothstep(t / takes)) : guard_pose(guard, sword);
            if (doing == Doing::Recovering && t >= takes) { doing = Doing::Guarding; }
        }
    }
    m.effort(in, striking);
    if (striking && strong) in.arm_stiffness *= 1.35;
    m.aim(w, h, c, now, in);
}

// What a blow on the blade does to his hold. It turns the handle in his hands,
// the more the farther out it lands; and past what they bear it opens them, and the
// sword goes where the blow sends it. He bears any blow in a parry, a great
// one on guard, and less in the middle of a stroke of his own or getting over it:
// least of all when that stroke has run into a parry. Nothing else takes it from him.
void Combatant::jar(World& w, bool parried) {
    jarred = armed() ? jarred * 0.85 : 0;
    const V3 at = h.b(hand(h.holds(0) == m.weapon ? 0 : 1)).x;
    for (const auto& e : w.touches)
        if (armed() && ((e.a == m.weapon && w.bodies[e.b].steel) || (e.b == m.weapon && w.bodies[e.a].steel)))
            jarred += len(cross(e.at - at, e.n)) * e.impulse;
    for (auto& g : w.grips)
        if (g.weapon == m.weapon && g.hand >= h.first_body && g.hand < h.first_body + seg_count) {
            g.fast = !h.limp;
            g.slack = g.fast && doing == Doing::Down && !on_feet();
        }
    if (!armed() || doing == Doing::Parrying) return;
    // (Coming out of a parry he is still on guard.)
    const bool ready = doing == Doing::Guarding || doing == Doing::Down || (doing == Doing::Recovering && act == Act::Parry);
    // One hand on a light sword bears less than two on a long one, or on the greatsword's long handle.
    const double hands = sword == Sword::Great ? 1.7 : sword == Sword::Long ? 1 : 0.5;
    const double arm = min2(h.limb_strength[ForearmR], h.limb_strength[HandR]);
    const double bears = (ready ? 8 : parried ? 2.5 : 4) * hands * lerp(0.6, 1, min2(arm, h.vigor));
    if (jarred < bears) return;
    for (auto& g : w.grips)
        if (g.weapon == m.weapon && g.on) { g.on = g.fast = g.slack = false; g.free_for = 0; }
    jarred = 0;
    numb = 0.9;
}

void Combatant::after(World& w, bool parried) {
    jar(w, parried);
    flesh.live(h, w.tick, w.params.dt);
    h.update_muscles(w.params.dt);
    // Breath comes back, slower the more hurt he is.
    wind = clamp(wind + w.params.dt * 0.09 * h.vigor * (0.4 + 0.6 * flesh.breath), 0, 0.35 + 0.65 * h.vigor);
}

// ---- The computer's judgement. ------------------------------------------------

Order Mind::think(const World& w, const Combatant& me, const Combatant& him, long tick) {
    // He sees the other as he was a moment ago.
    Seen& s = seen_[tick % 96];
    s = {flat(him.c.com), flat(him.c.com_vel), him.c.yaw, him.doing, him.cut, him.act, him.armed(), !him.on_feet(), him.pressed};
    const int late = level == 0 ? 80 : level == 1 ? 58 : 44;
    const Seen& o = seen_[(tick + 96 - (tick < late ? tick : late)) % 96];
    const V3 to = o.at + o.v * (late / 240.0) - flat(me.c.com);
    const double far = len(to), bearing = datan2(-to.x, -to.z), off = wrap_angle(bearing - me.faces);
    order.turn = clamp(off * 4, -1, 1);
    order.lean = 0;
    order.kneel = false;
    if (!me.armed() && me.refused == Refused::NoHand) {
        // He has no hand left to hold it with: he can only keep away.
        order.act = Act::None;
        order.hold = false;
        order.fwd = far < 2.6 ? -1 : 0;
        order.side = far < 3.2 ? (round_ < 0 ? -1 : 1) : 0;
        if (absd(off) > 0.9) order.fwd = order.side = 0;
        return order;
    }
    if (!me.armed()) {
        order.act = Act::TakeUp;
        order.hold = true;
        order.fwd = order.side = order.turn = 0;
        return order;
    }
    if (order.act == Act::TakeUp) { order.act = Act::None; order.hold = false; }

    // How near he wants to be: just out of reach, till he goes in.
    const double reach = me.sword == Sword::Great ? 1.5 : me.sword == Sword::Scimitar ? 1.25 : 1.35;
    if (tick >= until_) {
        want_ = reach + rng.range(0.25, 0.6);
        round_ = rng.range(-1, 1) * (level == 0 ? 0.3 : 0.7);
        until_ = tick + static_cast<long>(rng.range(200, 600));
    }
    const bool busy = me.doing != Doing::Guarding && me.doing != Doing::Recovering;
    const bool attacks = (o.doing == Doing::Raising || o.doing == Doing::Raised || o.doing == Doing::Striking || o.doing == Doing::Lunging) && o.armed && far < 2.1;

    // His stroke is seen coming: it is met, or he gives ground, or he misses it.
    if (attacks && o.pressed != answered_ && !busy) {
        answered_ = o.pressed;
        const double roll = rng.range(0, 1), meets = level == 0 ? 0.35 : level == 1 ? 0.6 : 0.8;
        if (roll < meets) {
            order.act = Act::Parry;
            order.cut = o.act == Act::Cut ? o.cut : Cut::Thrust;
            // The apprentice often reads it wrong.
            if (rng.range(0, 1) < (level == 0 ? 0.35 : level == 1 ? 0.15 : 0.04)) order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 6.99)));
            order.hold = true;
            ++order.press;
            next_ = tick + static_cast<long>(rng.range(100, 160));
        } else if (roll < meets + 0.25) {
            want_ = reach + 0.9;
            until_ = tick + 150;
        }
    }
    if (order.act == Act::Parry && tick >= next_) {
        order.hold = false;
        order.act = Act::None;
        // Having met it, he strikes back at once if he is any good.
        next_ = tick + static_cast<long>(rng.range(20, level == 0 ? 220 : 70));
        want_ = reach;
        until_ = tick + 200;
    }
    // His own attack: he makes up his mind to one, goes in to where it reaches,
    // and makes it there.
    const bool open = !attacks || o.doing == Doing::Recovering;
    if (order.act != Act::Parry && !busy) {
        const bool spent = me.wind < (level == 0 ? 0.2 : 0.35);
        if (!means_ && tick >= next_ && me.on_feet()) {
            if (!spent && open && far < reach + 1.2) {
                const double roll = rng.range(0, 1);
                plan_ = roll < 0.22 ? Act::Lunge : roll < 0.42 ? Act::Thrust : Act::Cut;
                order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 5.99)));
                if (o.down) {
                    plan_ = Act::Cut;
                    order.cut = roll < 0.6 ? Cut::Down : roll < 0.8 ? Cut::RightDown : Cut::LeftDown;
                }
                order.strong = plan_ == Act::Cut && rng.range(0, 1) < 0.2;
                means_ = true;
                given_up_ = tick + 420;
            } else {
                // Between whiles he shifts his guard.
                if (rng.range(0, 1) < 0.3) order.guard = static_cast<Guard>(static_cast<int>(rng.range(0, 4.99)));
                next_ = tick + static_cast<long>(rng.range(40, 140));
            }
        }
        if (means_) {
            const double need = plan_ == Act::Lunge ? reach + 0.40 : plan_ == Act::Thrust ? reach + 0.05 : o.down ? reach - 0.2 : reach;
            want_ = need - 0.08;
            until_ = tick + 60;
            if (far < need + 0.06 && absd(off) < 0.3 && me.on_feet()) {
                order.act = plan_;
                order.hold = false;
                ++order.press;
                means_ = false;
                next_ = tick + static_cast<long>(rng.range(1, 2.4) * (level == 0 ? 420 : level == 1 ? 240 : 170));
            } else if (tick > given_up_ || spent) {
                means_ = false;
                next_ = tick + 100;
            }
        }
    } else if (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) {
        if (me.doing == Doing::Recovering) { order.act = Act::None; want_ = reach + 0.45; until_ = tick + 160; }
    }
    // Hurt or winded, he keeps off a while; a man down he comes to.
    double want = want_;
    if (me.wind < 0.3) want += 0.4;
    if (o.down || !o.armed) want = min2(want, reach - 0.05);
    // (To reach a man on the floor he comes close and stoops to it.)
    if (o.down) want = min2(want, reach - 0.3);
    order.crouch = o.down && far < reach + 0.3;
    const double gap = far - want;
    order.fwd = absd(gap) < 0.06 ? 0 : clamp(gap * 3, -1, 1);
    order.side = absd(gap) < 0.6 ? round_ : 0;
    if (absd(off) > 0.9) order.fwd = min2(order.fwd, 0);
    return order;
}

// ---- The duel. ------------------------------------------------------------------

void Duel::start(Sword a, Sword b, int level, uint64_t seed) {
    *this = Duel{};
    w.params.yard = yard;
    man[0].enter(w, 0, {0, 0, 1.3}, 0, a);
    man[1].enter(w, 1, {0, 0, -1.3}, pi, b);
    for (int i = 0; i < 2; ++i) {
        mind[i].level = level;
        mind[i].rng = Rng(seed * 2 + 11 + i);
        minded[i] = i == 1;
        // (The world has grown since he was put in it.)
        man[i].h.world = &w;
    }
}

void Duel::step() {
    for (int i = 0; i < 2; ++i) {
        if (minded[i] && over < 0) order[i] = mind[i].think(w, man[i], man[1 - i], w.tick);
        if (over >= 0 && !man[i].flesh.dead) { order[i] = Order{}; order[i].press = man[i].pressed; }
        if (!man[i].flesh.out) man[i].think(w, order[i]);
        man[i].c.update(man[i].h, man[i].in, w.params.dt);
    }
    w.step();
    const Doing was[2] = {man[0].doing, man[1].doing};
    for (int i = 0; i < 2; ++i) {
        Combatant& M = man[i];
        M.flesh.struck(w, M.h);
        for (const Wound& x : M.flesh.wounds) {
            if (x.grew != w.tick) continue;
            const Body& B = M.h.b(x.seg);
            events.push_back({Event::Hit, w.tick, i, B.point(x.at), x.speed, x});
        }
        const bool was_out = M.flesh.out, was_dead = M.flesh.dead;
        M.after(w, was[1 - i] == Doing::Parrying);
        if (M.flesh.out && !was_out && !M.flesh.dead) events.push_back({Event::Out, w.tick, i, M.h.b(Thorax).x, 0, {}});
        if (M.flesh.dead && !was_dead) events.push_back({Event::Died, w.tick, i, M.h.b(Thorax).x, 0, {}});
        const bool has = M.armed(), down = !M.on_feet() && M.c.mode != Mode::Kneel;
        if (has != had_[i]) events.push_back({has ? Event::TookUp : Event::Dropped, w.tick, i, w.bodies[M.m.weapon].x, 0, {}});
        if (down && !down_[i]) events.push_back({Event::Fell, w.tick, i, M.h.b(Pelvis).x, 0, {}});
        had_[i] = has;
        down_[i] = down;
    }
    for (const auto& e : w.touches)
        if (w.bodies[e.a].steel && w.bodies[e.b].steel && e.impulse > 0.15 && w.tick - clash_ > 12) {
            clash_ = w.tick;
            events.push_back({Event::Clash, w.tick, 0, e.at, e.impulse, {}});
        }
    if (over < 0 && (man[0].flesh.dead || man[1].flesh.dead)) {
        over = w.tick;
        winner = man[0].flesh.dead ? 1 : 0;
    }
    // (He who is left may yet die of what he was given.)
    if (over >= 0 && man[0].flesh.dead && man[1].flesh.dead) winner = -1;
    if (events.size() > 400) events.erase(events.begin(), events.begin() + 200);
}

}  // namespace misura
