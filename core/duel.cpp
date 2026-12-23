#include "duel.hpp"

namespace misura {
namespace {

// Heavier swords are slower, and hit harder.
double slowness(Sword s) { return s == Sword::Great ? 1.05 : s == Sword::Rapier ? 0.92 : s == Sword::Scimitar ? 0.96 : 1; }
double weight(Sword s) { return s == Sword::Great ? 1.70 : s == Sword::Rapier ? 0.84 : s == Sword::Scimitar ? 0.78 : 0.94; }
double pierces(Sword s) { return s == Sword::Rapier ? 1.7 : s == Sword::Scimitar ? 0.8 : s == Sword::Great ? 1.3 : 1; }
// The part of a stroke in which it strikes.
constexpr double strikes_from = 0.22, strikes_to = 0.86;
constexpr double in_the_way = 0.045;    // How long a parry takes to come into the way, s.

// The places a man can be open at: where on him, in the reference pose, and how much each is worth going for.
struct Place { int seg; V3 at; double worth; };
constexpr int places = 10;
const Place place[places] = {
    {Head, {0, 1.70, -0.06}, 0.95}, {Neck, {0, 1.55, -0.04}, 0.88}, {Thorax, {-0.03, 1.345, -0.10}, 1.0},
    {Thorax, {0.14, 1.42, -0.07}, 0.85}, {Thorax, {-0.14, 1.42, -0.07}, 0.85}, {Abdomen, {0, 1.12, -0.09}, 0.92},
    {Abdomen, {0.11, 1.10, -0.06}, 0.85}, {Abdomen, {-0.11, 1.10, -0.06}, 0.85}, {ThighR, {0.09, 0.74, -0.07}, 0.55}, {ThighL, {-0.09, 0.74, -0.07}, 0.55}};
constexpr double open_near = 0.080, open_near_cut = 0.15, clean_near = 0.050;   // How near is near enough, m.

int sort_of(Act a, Cut c) { return a == Act::Cut ? 10 + static_cast<int>(c) : static_cast<int>(a); }
double off_line(const V3& p, const V3& a, const V3& b) {
    const V3 d = b - a;
    return len(p - (a + d * clamp(dot(p - a, d) / max2(len2(d), 1e-9), 0, 1)));
}
// How near two straight blades come to each other.
double apart(const V3& a, const V3& b, const V3& c, const V3& d) {
    double least = 1e9;
    for (int i = 0; i <= 16; ++i) least = min2(least, off_line(vlerp(a, b, i / 16.0), c, d));
    return least;
}
void blade_of(const World& w, const Combatant& m, V3& hilt, V3& point) {
    const SwordDef& d = sword_def(m.sword);
    hilt = w.bodies[m.weapon].point(V3{} - d.com);
    point = w.bodies[m.weapon].point(V3{0, d.blade, d.curve} - d.com);
}

}  // namespace

const char* doing_name(Doing d) {
    static const char* n[] = {"on guard", "raising", "raised", "striking", "recovering", "parrying", "lunging", "beaten", "hurt", "taking up his sword", "unarmed", "down", "skipping"};
    return n[static_cast<int>(d)];
}
const char* refused_name(Refused r) {
    static const char* n[] = {"", "no sword in hand", "not on his feet", "still at the last one", "out of breath"};
    return n[static_cast<int>(r)];
}

bool parry_covers(Cut p, Cut c) { return p == c; }
V3 place_on(const Human& h, int k) { return h.b(place[k].seg).point(place[k].at - h.plan.seg[place[k].seg].com); }
bool guard_covers(Guard g, Cut c) {
    switch (g) {
        case Guard::High: return c == Cut::Down;
        case Guard::Low: return c == Cut::Rising;
        case Guard::Middle: return c == Cut::Thrust;
        // (His right is the other man's left.)
        case Guard::Right: return c == Cut::LeftLevel || c == Cut::LeftDown;
        case Guard::Left: return c == Cut::RightLevel || c == Cut::RightDown;
        default: return false;
    }
}

Guard guard_at(double x, double y) {
    y += 0.05;
    if (x * x + y * y < 0.30 * 0.30) return Guard::Middle;
    return absd(y) > 1.2 * absd(x) ? (y > 0 ? Guard::High : Guard::Low) : (x > 0 ? Guard::Right : Guard::Left);
}
V3 place_of(Guard g) {
    switch (g) {
        case Guard::High: return {0.06, 0.60, 0};
        case Guard::Low: return {0.02, -0.72, 0};
        case Guard::Right: return {0.58, 0.05, 0};
        case Guard::Left: return {-0.58, 0.05, 0};
        default: return {0, 0, 0};
    }
}

void Beat::blow(long tick) {
    if (tick == last) return;
    const double since = (tick - last) / 240.0;
    if (since > lives) {
        blows = 0;
        period = 0.40;
    } else if (since >= shortest - near_enough) {
        // As many beats lie between two blows as come nearest to the beat that is going.
        // (The longest is twice the shortest, so that some whole number of them always fits.)
        // (A hand is never quite even: once there is a beat, a little beyond either end is still that.)
        const double loose = blows > 1 ? 0.5 * near_enough : 0;
        double best = period, by = 9;
        for (int n = 1; n < 12; ++n) {
            const double each = since / n;
            if (each < shortest - loose || each > 2 * shortest + loose) continue;
            if (absd(each - period) < by) { by = absd(each - period); best = each; }
        }
        period = lerp(period, best, blows > 1 ? 0.5 : 1);
    }
    ++blows;
    last = tick;
}
double Beat::off(long tick) const {
    const double since = (tick - last) / 240.0, n = std::floor(since / period + 0.5);
    return n < 1 ? 9 : since - n * period;
}

// The hand has let a stroke go: was it in time?
void Combatant::judge() {
    if (judged_) return;
    judged_ = true;
    in_time = on_it_;
    times += in_time;
}
// The stroke itself goes: now it counts, once, for what he has made of the time and of variety.
void Combatant::settle(bool alive) {
    const int sort = sort_of(act, cut);
    again_ = sort == last_sort_ && since_ < 3.5 ? again_ + 1 : 1;
    last_sort_ = sort;
    since_ = 0;
    if (in_time) {
        // (The same thing again is no music.)
        if (same == 0) flow = flow < 4 ? flow + 1 : 4;
    } else if (alive && flow > 0) --flow;
}
double Combatant::fresh() const { return 0.6 + 0.4 * clamp(wind / 0.30, 0, 1); }
double Combatant::dear() const { return (1 + 0.40 * (same < 4 ? same : 4)) * (in_time ? 0.6 : 1) * (1 - 0.05 * flow); }

// Whether that settles it: he has skipped, or cannot. (If he is only busy, it is kept in mind.)
bool Combatant::skip(World& w, const Order& o, const Beat& beat) {
    const bool may = doing == Doing::Guarding || doing == Doing::Unarmed || doing == Doing::Raising || doing == Doing::Raised ||
                     (doing == Doing::Recovering && t > max2(0.5, exposed_) * takes) || (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0));
    if (!may) return false;
    const bool again = skipped < timing::skip_again;
    const double costs = 0.17 * (again ? 2 : 1) * (beat.on(w.tick) ? 0.6 : 1);
    if (wind < min2(costs, 0.30)) { refused = Refused::Spent; refused_at = w.tick; no_skip = true; return true; }
    wind = max2(0, wind - costs);
    shaken = max2(shaken, timing::tired);
    double x = clamp(o.skip_x, -1, 1), y = clamp(o.skip_y, -1, 1);
    const double l = dsqrt(x * x + y * y);
    if (l < 0.1) { x = 0; y = -1; } else { x /= l; y /= l; }
    const double legs = min2(flesh.left[ThighR], flesh.left[ThighL]);
    const double far = (y > 0.5 ? 0.95 : y < -0.5 ? 1.05 : 0.90) * (again ? 0.6 : 1) * (0.6 + 0.4 * legs);
    skips_to_ = rotate(yaw_q(p.yaw), V3{x, 0, -y}) * (far / timing::skip);
    running = y > 0.5;
    skipped = 0;
    ++skips;
    act = Act::None;
    refused = Refused::No;
    // What he was about is given up for it; what he was told since is not, nor a parry he still holds.
    if ((o.press != skip_press_ && told_ == o.press) || (o.act == Act::Parry && o.hold)) { told_ = o.press; told_for_ = 0; }
    else told_ = 0;
    go(Doing::Skipping, timing::skip);
    return true;
}

double Combatant::pace() const {
    const double arm = min2(min2(flesh.left[UpperArmR], flesh.left[ForearmR]), flesh.left[HandR]);
    return slowness(sword) / ((0.80 + 0.20 * arm) * (0.88 + 0.12 * h.vigor));
}

void Combatant::enter(World& w, int id, V3 at, double yaw, Sword s) {
    sword = s;
    h = Human::spawn(w, make_body_plan(), at, yaw, id);
    faces = yaw;
    weapon = give_sword(w, h, s);
    from = rest_ = drawn(s).point_at(0, 0);
    p.place(w, h, at, yaw);
}

void Combatant::go(Doing d, double seconds) {
    from = p.now();
    doing = d;
    t = 0;
    takes = max2(seconds, 1e-3);
    if (d != Doing::Striking && d != Doing::Lunging) in_him = false;
    exposed_ = 0;
}

void Combatant::stop(double seconds, const V3& push) {
    // The blade springs back the way it came.
    const ArmPose back = swing.at(max2(t / takes - 0.42, 0));
    go(Doing::Beaten, seconds);
    via = back;
    spent = true;
    told_ = 0;
    p.jolt(push);
}

void Combatant::gather_again() {
    spent = true;
    go(Doing::Recovering, 0.7 * timing::recover * pace());
}

void Combatant::wounded(double seconds, const V3& push) {
    go(Doing::Hurt, seconds);
    spent = true;
    told_ = 0;
    open_for = 0;
    p.jolt(push);
}

void Combatant::disarm(World& w, const V3& push) {
    if (!has_) return;
    has_ = false;
    numb = 0.8;
    Body& W = w.bodies[weapon];
    W.led = false;
    // (Not with its point through the wall: that would fling it.)
    if (w.params.yard > 0)
        for (int pass = 0; pass < 2; ++pass)
            for (const auto& c : W.shapes)
                for (const V3* e : {&c.a, &c.b}) {
                    const V3 at = W.point(*e);
                    const double room = w.params.yard - c.r - 0.05;
                    W.x.x += clamp(at.x, -room, room) - at.x;
                    W.x.z += clamp(at.z, -room, room) - at.z;
                    if (at.y < c.r + 0.02) W.x.y += c.r + 0.02 - at.y;
                }
    W.x_prev = W.x;
    W.v = push * 2.2 + up * 2.0;
    W.w = cross(up, normalize(push, {1, 0, 0})) * 9 + up * 3;
    w.forget_contacts(weapon, 1);
    for (auto& g : w.grips)
        if (g.weapon == weapon) { g.on = false; g.free_for = 0; }
}

void Combatant::begin(World& w, const Order& o, bool again, const Beat& beat) {
    auto refuse = [&](Refused why) {
        // (Told a moment too soon, or still told, he keeps it in mind.)
        const bool keeps = why == Refused::Busy;
        if (keeps && !again) { told_ = o.press; told_for_ = 0; }
        if (!keeps) told_ = 0;
        if (!again) { refused = why; refused_at = keeps ? refused_at : w.tick; no_skip = false; }
    };
    if (o.act == Act::None || o.act == Act::TakeUp) return;  // (Taking up is held, not pressed.)
    if (!has_) return refuse(Refused::NoSword);
    const bool parry_too = o.act == Act::Parry;
    // (A thrust out of a skip forward has his whole weight behind it: it is a lunge.)
    const bool fresh_from_it = running && skipped < 0.60;
    const bool runs = fresh_from_it || (running && act == Act::Lunge && (doing == Doing::Raising || doing == Doing::Raised));
    const Act wants = o.act == Act::Thrust && runs ? Act::Lunge : o.act;
    // The same parry told again is the same parry: it goes on.
    if (parry_too && doing == Doing::Parrying && o.cut == cut && (o.hold || t < timing::parry_least)) { told_ = 0; refused = Refused::No; return; }
    const bool free_now = doing == Doing::Guarding || doing == Doing::Raised || (doing == Doing::Raising && (parry_too || (wants == Act::Cut && o.cut != cut) || wants != act)) ||
                          (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0 || (parry_too && o.cut != cut && t > 0.10))) ||
                          (doing == Doing::Recovering && (t > max2(parry_too ? 0.35 : 0.6, exposed_) * takes || (running && skipped < 0.40 && !parry_too)));
    if (!free_now) return refuse(Refused::Busy);
    if (!parry_too && wind < 0.10) return refuse(Refused::Spent);
    told_ = 0;
    // (A parry he was told after a skip and can make first goes before it: the skip is forgotten.)
    if (parry_too && doing != Doing::Parrying && o.press != skip_press_) skip_for_ = 0;
    refused = Refused::No;
    // Shown and changed: that too costs breath, or he could show him things all day.
    if (!parry_too && (doing == Doing::Raising || doing == Doing::Raised)) wind = max2(0, wind - 0.07);
    const double was_up = doing == Doing::Raised ? 1 : doing == Doing::Raising ? clamp(t / takes, 0, 1) : 0;
    act = wants;
    cut = o.act == Act::Cut || parry_too ? o.cut : Cut::Thrust;
    strong = o.strong && act == Act::Cut;
    charge = 0;
    dip = clamp(o.dip, -1, 1);
    mark = o.marked ? o.mark : p.root + rotate(yaw_q(p.yaw), V3{0, 0, -2}) + up * 1.25;
    spent = false;
    running = false;
    if (!parry_too) {
        same = sort_of(act, cut) == last_sort_ && since_ < 3.5 ? again_ : 0;
        // (Changed for another on the way up, it is still the one stroke, and is judged once.)
        if (was_up <= 0) in_time = judged_ = false;
        if (!o.hold) judge();
        running = fresh_from_it && act != Act::Cut;
    }
    if (parry_too) {
        go(Doing::Parrying, timing::parry * (0.7 + 0.3 * pace()));
        wind -= 0.035;
        return;
    }
    const Drawn& d = drawn(sword);
    swing = act == Act::Lunge ? d.lunge : d.cut[static_cast<int>(cut)];
    double raise = act == Act::Lunge ? timing::raise_lunge : act == Act::Thrust ? timing::raise_thrust : strong ? timing::raise_strong : timing::raise;
    if (running) raise = timing::raise_running;
    else if (open_for > 0) raise *= 0.6;
    raise *= 1 - 0.05 * flow;
    // (Out of breath he is slow, and there is little behind it.)
    raise *= 1 + 0.8 * (1 - fresh());
    // (Going over from one cut to another costs less than beginning afresh.)
    // By as much as the sword is up already.
    raise *= 1 - 0.2 * was_up;
    go(Doing::Raising, raise * pace() * tempo);
}

void Combatant::think(World& w, const Order& o, const Combatant& him, const Beat& beat) {
    const double dt = w.params.dt;
    t += dt;
    numb = max2(0, numb - dt);
    open_for = max2(0, open_for - dt);
    shaken = max2(0, shaken - dt);
    skipped += dt;
    since_ += dt;
    if (!beat.alive(w.tick)) flow = 0;
    // The moment the hand gives the word, by a press or by letting go, is what is in time or not,
    // even if he can act on it only a little later.
    if ((o.press != pressed && !o.hold) || (held_ && !o.hold)) on_it_ = beat.on(w.tick);
    held_ = o.hold;
    if (o.skip != skipped_) {
        skipped_ = o.skip;
        skip_for_ = timing::keep;
        skip_press_ = pressed;
    }
    if (skip_for_ > 0) {
        skip_for_ -= dt;
        if (skip(w, o, beat)) skip_for_ = 0;
        else if (skip_for_ <= 0 && o.press == pressed && told_ == 0) { refused = Refused::Busy; refused_at = w.tick; no_skip = true; }
    }
    if (o.press != pressed) {
        pressed = o.press;
        told_ = 0;
        begin(w, o, false, beat);
    } else if (told_ == o.press && told_ != 0) {
        told_for_ = o.hold ? 0 : told_for_ + dt;     // (So long from when he let it go.)
        if (o.act == Act::None || (!o.hold && told_for_ > timing::keep)) {
            // Too late for it now.
            if (o.act != Act::None) { refused = Refused::Busy; refused_at = w.tick; no_skip = false; }
            told_ = 0;
        } else begin(w, o, true, beat);
    }
    const Drawn& d = drawn(sword);
    Wish in;
    in.armed = has_;
    in.kind = sword;

    // ---- Where he goes. ----
    const double legs = min2(min2(flesh.left[ThighR], flesh.left[ShinR]), min2(flesh.left[ThighL], flesh.left[ShinL]));
    const bool at_it = doing == Doing::Striking || doing == Doing::Lunging;
    faces = wrap_angle(faces + clamp(o.turn, -1, 1) * (at_it ? 1.2 : 3.4) * dt);
    in.face = faces;
    double speed = (0.70 + 0.30 * legs) * (0.85 + 0.15 * h.vigor);
    if (doing == Doing::Parrying) speed *= 0.6;
    else if (doing == Doing::Raising || doing == Doing::Raised) speed *= 0.92;
    else if (at_it) speed *= doing == Doing::Lunging ? 0 : 0.45;
    else if (doing == Doing::Hurt || doing == Doing::Beaten) speed *= 0.25;
    if (o.crouch) speed *= 0.6;
    if (o.kneel) speed = 0;
    // (Aslant he is no faster than straight.)
    const double both = max2(1, dsqrt(sqr(clamp(o.fwd, -1, 1)) + sqr(clamp(o.side, -1, 1))));
    const double fwd = clamp(o.fwd, -1, 1) / both, side = clamp(o.side, -1, 1) / both;
    in.move = rotate(yaw_q(p.yaw), V3{side * 1.9, 0, -(fwd > 0 ? fwd * Performer::top_speed : fwd * 2.0)}) * speed;
    // Never into the other man, nor into the wall.
    {
        const V3 to = flat(him.p.root - p.root);
        const double far = len(to);
        if (far < 0.95 && far > 1e-6 && !him.flesh.dead) {
            const V3 n = to / far;
            const double toward = dot(in.move, n);
            if (toward > 0) in.move -= n * (toward * clamp((0.95 - far) / 0.15, 0, 1));
            if (far < 0.75) in.move -= n * ((0.75 - far) * 6);
        }
        // A lunge carries him forward, whatever he was told.
        if (doing == Doing::Lunging && t < 0.68 * takes && far > 0.95) in.move = rotate(yaw_q(p.yaw), {0, 0, -2.7 - 1.2 * charge - (running ? 1.3 : 0)});
        // Off the ground he goes where he sprang.
        if (doing == Doing::Skipping) {
            in.skip = clamp(t / takes, 0, 1);
            in.move = skips_to_ * (half_pi * dsin(pi * in.skip));
            if (far < 0.95 && far > 1e-6) {
                const V3 n = to / far;
                const double toward = dot(in.move, n);
                if (toward > 0) in.move -= n * toward;
            }
        }
        const double room = w.params.yard - 0.40;
        if (w.params.yard > 0) {
            in.move.x = clamp(in.move.x, (-room - p.root.x) * 8, (room - p.root.x) * 8);
            in.move.z = clamp(in.move.z, (-room - p.root.z) * 8, (room - p.root.z) * 8);
        }
    }
    {
        // How steady he is: he loses it at once and has it again by and by.
        const double be = doing == Doing::Skipping ? 0 : doing == Doing::Hurt || doing == Doing::Beaten ? 0.3 : 1 - 0.55 * min2(1, len(p.vel) / Performer::top_speed);
        steady = be < steady ? max2(be, steady - dt / 0.08) : min2(be, steady + dt / 0.35);
    }
    in.lean = clamp(o.lean, -1, 1);
    in.crouch = o.crouch ? 1 : 0;
    in.kneel = o.kneel;

    // ---- Without his sword. ----
    if (!has_) {
        const bool wants = o.act == Act::TakeUp && o.hold && numb <= 0 && doing != Doing::Hurt;
        if (doing != Doing::TakingUp && doing != Doing::Unarmed && !((doing == Doing::Hurt || doing == Doing::Skipping) && t < takes)) go(Doing::Unarmed, 1);
        if (wants && doing == Doing::Unarmed) go(Doing::TakingUp, 1);
        if (!wants && doing == Doing::TakingUp) go(Doing::Unarmed, 1);
        if (doing == Doing::TakingUp) {
            // To it, and down for it as he comes.
            const V3 handle = w.bodies[weapon].point(V3{0, sword_def(sword).lead, 0} - sword_def(sword).com);
            const V3 to = flat(handle - p.root);
            const double far = len(to), aside = 0.50;
            if (far > aside + 0.08) in.move = clamp_len(to * (6 * (far - aside) / far), Performer::top_speed) * speed;
            else in.move = {};
            // (He looks to it.)
            if (far > 0.15) {
                const double way = datan2(-to.x, -to.z);
                faces = wrap_angle(faces + clamp(wrap_angle(way - faces), -6 * dt, 6 * dt));
                in.face = faces;
            }
            if (far < aside + 0.45) in.stoop = 1;
            in.grab = handle;
            const V3 palm = h.b(HandR).point({-0.030, -0.028, 0});
            // It is in his reach: the hand closes on it as it gets there.
            if (far < aside + 0.25 && (len(palm - handle) < 0.16 || t > 1.2)) {
                has_ = true;
                p.seize(w, weapon);
                go(Doing::Recovering, 0.34);
                act = Act::None;
            } else if (far > aside + 0.25) t = min2(t, 0.6);
        }
        if (!has_) {
            p.step(w, h, weapon, in);
            return;
        }
        in.armed = true;
        in.arm = p.now();
        p.step(w, h, weapon, in);
        return;
    }

    // ---- With it. ----
    {
        // The point goes where he is told, after it and not with it.
        const V3 to = o.points ? V3{clamp(o.x, -tip_wide, tip_wide), clamp(o.y, tip_low, tip_high), 0} : place_of(o.guard);
        const double k = 15 / pace() * (0.70 + 0.30 * steady);
        point_v_ += ((to - point_) * k - point_v_ * 2) * k * dt;
        point_v_ = clamp_len(point_v_, 6.5);
        point_ += point_v_ * dt;
        guard = guard_at(point_.x, point_.y);
        if (doing == Doing::Guarding) {
            const V3 really = p.tip(w, weapon, sword);
            astray_ = clamp_len(astray_ + V3{point_.x - really.x, point_.y - really.y, 0} * (6 * dt), 0.75);
        }
        rest_ = d.point_at(point_.x + astray_.x, point_.y + astray_.y);
    }
    const ArmPose& rest = rest_;
    // A thrust is drawn back and sent along the line to its mark.
    const bool thrusts = act == Act::Thrust || act == Act::Lunge;
    double way_a = 0, way_b = 0;
    if (thrusts && (doing == Doing::Raising || doing == Doing::Raised || doing == Doing::Striking || doing == Doing::Lunging)) {
        // He sees to it till it is nearly there: then it goes where it goes.
        if (o.marked && (doing == Doing::Raising || doing == Doing::Raised || ((o.act == Act::Thrust || o.act == Act::Lunge) && t < 0.4 * takes))) mark += clamp_len(o.mark - mark, 6 * dt);
        p.way_to(h, mark, way_a, way_b);
        // On its way out the point is kept to its line, as a hand does that sees where it goes.
        if (doing == Doing::Striking || doing == Doing::Lunging) {
            const V3 now = w.bodies[weapon].point(V3{0, sword_def(sword).blade, sword_def(sword).curve} - sword_def(sword).com);
            double a, b;
            p.way_to(h, now, a, b);
            if (t > 0.25 * takes) {
                stray_.x = clamp(stray_.x + (way_a - a) * 22 * dt, -0.20, 0.20);
                stray_.y = clamp(stray_.y + (way_b - b) * 22 * dt, -0.20, 0.20);
            }
        } else stray_ = {};
        way_a += stray_.x;
        way_b += stray_.y;
        swing = d.thrust(way_a, way_b);
    }
    const double u = clamp(t / takes, 0, 1);
    switch (doing) {
        case Doing::Raising:
            // Drawn back quickly and far, and held there a moment before it comes.
            in.arm = mix(from, swing.from, smoothstep(u / (1 - timing::loaded)));
            in.press = -1.0 * smoothstep(u / (1 - timing::loaded));
            if (o.act == Act::None) { go(Doing::Recovering, 0.22); break; }  // Told to leave it.
            if (!o.hold) judge();
            if (t >= takes) go(Doing::Raised, 1);
            if (doing != Doing::Raised) break;
            [[fallthrough]];
        case Doing::Raised:
            in.arm = swing.from;
            in.press = -1.0;
            // Kept back, he gathers himself: more goes into it, and it shows.
            in.crouch = max2(in.crouch, 0.45 * charge);
            // (Left too long, he has to put it down: his breath is gone.)
            if (o.act == Act::None || (o.hold && wind < 0.06)) { go(Doing::Recovering, 0.22); break; }
            if (!o.hold) judge();
            if (o.hold) {
                charge = min2(1, charge + dt / timing::charge);
                wind -= (charge < 1 ? 0.10 : 0.24) * dt;
            } else {
                if (act == Act::Cut && charge > 0.9) strong = true;
                const bool lunge = act == Act::Lunge;
                settle(beat.alive(w.tick));
                wind -= (lunge ? 0.15 + 0.07 * charge : act == Act::Thrust ? 0.09 : strong ? 0.20 : 0.11) * (0.8 + 0.2 * weight(sword)) * dear();
                go(lunge ? Doing::Lunging : Doing::Striking, (lunge ? timing::strike_lunge : timing::strike) * pace());
            }
            break;
        case Doing::Lunging:
        case Doing::Striking: {
            const bool out = doing == Doing::Lunging;
            in.arm = swing.at(u);
            in.reach = out ? 1 : act == Act::Thrust ? 0.55 : strong ? 0.50 : 0.36;
            in.press = 1;
            in.dip = thrusts ? 0 : dip;
            if (u >= 1) {
                const bool met_nothing = !spent;
                go(Doing::Recovering, (out ? timing::recover_lunge * (running ? 1.6 : 1) : strong ? timing::recover_strong : timing::recover) * (spent ? 1 : timing::missed) * pace());
                if (met_nothing) exposed_ = running ? timing::exposed_running : timing::exposed;
            }
            break;
        }
        case Doing::Parrying:
            in.arm = mix(from, d.parry[static_cast<int>(cut)], smoothstep(u));
            in.press = 0.15;
            if (o.hold && o.act == Act::Parry) wind -= 0.06 * dt;
            if (t > timing::parry_least && (!(o.act == Act::Parry && o.hold) || wind < 0.03)) go(Doing::Recovering, timing::parry_after * pace());
            break;
        case Doing::Beaten: {
            const double first = min2(0.12 / takes, 0.4);
            in.arm = u < first ? mix(from, via, smoothstep(u / first)) : mix(via, rest, smoothstep((u - first) / (1 - first)));
            in.press = -0.8 * (1 - smoothstep(u));
            if (t >= takes) go(Doing::Guarding, 0.12);
            break;
        }
        case Doing::Hurt:
            in.arm = mix(from, rest, smoothstep(u) * 0.8);
            in.press = -0.7 * (1 - smoothstep(u));
            if (t >= takes) go(Doing::Guarding, 0.16);
            break;
        case Doing::Skipping:
            in.arm = mix(from, rest, smoothstep(u));
            if (t >= takes) go(Doing::Recovering, timing::landing);
            break;
        case Doing::Recovering:
            // (Out of a lunge the foot comes back with the arm.)
            in.arm = mix(from, rest, smoothstep(u));
            if (t >= takes) go(Doing::Guarding, 0.12);
            break;
        default: {
            // On guard: from one to another as he chooses, never still quite.
            doing = Doing::Guarding;
            const ArmPose now = p.now();
            const double k = 1 - dexp(-30 / pace() * dt);
            in.arm = mix(now, rest, k);
        }
    }
    p.step(w, h, weapon, in);
}

void Combatant::after(World& w) {
    const bool was = flesh.out;
    flesh.live(h, w.tick, w.params.dt);
    if (flesh.out) {
        if (!was || p.on) {
            // He is let go, and falls.
            p.let_go(w, h, weapon);
            has_ = false;
            doing = Doing::Down;
            for (auto& g : w.grips)
                if (g.weapon == weapon) { g.on = false; g.free_for = 0; }
        }
        h.set_limp(true);
        h.update_muscles(w.params.dt);
        return;
    }
    // Breath comes back, soonest when he does nothing; slower the more hurt he is.
    const bool quiet = doing == Doing::Guarding || doing == Doing::Unarmed;
    wind = clamp(wind + w.params.dt * (shaken > 0 ? 0 : quiet ? 0.17 : doing == Doing::Raised || doing == Doing::Raising ? 0 : 0.07) * (0.6 + 0.4 * h.vigor) * (0.5 + 0.5 * flesh.breath), 0, 0.5 + 0.5 * h.vigor);
}

// ---- The computer's judgement. ------------------------------------------------

Order Mind::think(const Combatant& me, const Combatant& him, long tick, const Beat& beat) {
    // He sees the other as he was a moment ago.
    Seen& s = seen_[tick % 96];
    s = {him.p.root, him.p.vel, him.doing, him.cut, him.act, him.guard, him.strong, him.armed(), him.pressed, him.t, him.takes};
    const int late = level == 0 ? 80 : level == 1 ? 62 : 50;
    const Seen& o = seen_[(tick + 96 - (tick < late ? tick : late)) % 96];
    const V3 to = flat(him.p.root - me.p.root);      // (Where he is he knows; what he is about he learns late.)
    const double far = len(to), bearing = datan2(-to.x, -to.z), off = wrap_angle(bearing - me.faces);
    order.turn = clamp(off * 5, -1, 1);
    // (He thrusts at the trunk, mostly, and at the head now and then.)
    order.marked = true;
    // (Where he will be, as well as he can judge it.)
    // (He aims at where he saw him go a moment ago: a man who walks he meets, one who springs aside he does not.)
    order.mark = (at_opening_ ? place_on(him.h, spot_) : him.h.b(aims_).x) + flat(o.at - him.p.root) + o.v * (late / 240.0 + (level == 0 ? 0.05 : level == 1 ? 0.10 : 0.14)) + rotate(yaw_q(me.p.yaw), wide_);
    order.lean = 0;
    order.kneel = order.crouch = false;
    if (!me.armed()) {
        order.act = Act::TakeUp;
        order.hold = true;
        order.fwd = order.side = order.turn = 0;
        // (Not with the other man's point at his back.)
        means_ = false;
        return order;
    }
    if (order.act == Act::TakeUp) { order.act = Act::None; order.hold = false; }

    const double longer = sword_def(me.sword).blade - 0.93;
    const double cuts_at = 1.68 + longer, thrusts_at = 1.88 + longer, lunges_at = 2.35 + longer;
    if (tick < 2) next_ = static_cast<long>(rng.range(130, 330));   // They take each other's measure first.
    if (tick >= until_) {
        want_ = lunges_at + rng.range(-0.15, 0.25);
        round_ = rng.range(0, 1) < 0.35 ? 0 : (rng.range(0, 1) < 0.5 ? -1 : 1) * rng.range(0.3, 0.8);
        until_ = tick + static_cast<long>(rng.range(150, 420));
    }
    if (me.doing == Doing::Beaten && was_ != Doing::Beaten && me.takes <= timing::blocked + 1e-9) ++stopped_;
    if (me.doing == Doing::Hurt || him.doing == Doing::Hurt) stopped_ = 0;
    was_ = me.doing;
    const bool busy = me.doing != Doing::Guarding && me.doing != Doing::Recovering;
    const bool attacks = (o.doing == Doing::Raising || o.doing == Doing::Raised || o.doing == Doing::Striking || o.doing == Doing::Lunging) && o.armed && far < lunges_at + 0.25;

    // His stroke is seen coming: it is met, or he gives ground, or he misses it.
    // (Shown another while he parries the first, he may still go over to it. And what is kept raised he looks at once more.)
    const bool parries = me.doing == Doing::Parrying;
    const bool afresh = o.pressed != answered_ && (!busy || me.doing == Doing::Raising || parries);
    const bool once_more = o.pressed == answered_ && o.pressed != twice_ && o.doing == Doing::Raised && o.t > 0.30 && parry_at_ < 0 && !parries && (!busy || me.doing == Doing::Raising);
    if (attacks && (afresh || once_more)) {
        if (once_more) twice_ = o.pressed;
        answered_ = o.pressed;
        const double roll = rng.range(0, 1), meets = min2(0.95, (level == 0 ? 0.30 : level == 1 ? 0.52 : 0.74) + 0.09 * level * him.same) * (parries ? 0.75 : 1);
        if (roll < meets) {
            parry_ = o.act == Act::Cut ? o.cut : Cut::Thrust;
            // The apprentice often reads it wrong.
            if (rng.range(0, 1) < (level == 0 ? 0.30 : level == 1 ? 0.12 : 0.03)) parry_ = static_cast<Cut>(static_cast<int>(rng.range(0, 6.99)));
            means_ = false;
            // He knows by now about when it will land. Mostly he is safe rather than exact.
            const double lands = o.doing == Doing::Raising ? o.takes - o.t + 0.12 - late / 240.0 : 0;
            const double early = rng.range(0, 1) < (level == 0 ? 0.08 : level == 1 ? 0.20 : 0.42) ? rng.range(0.07, 0.12) : rng.range(0.16, 0.30);
            parry_at_ = tick + static_cast<long>(max2(0, lands - early) * 240);
        } else if (rng.range(0, 1) < (level == 0 ? 0.15 : level == 1 ? 0.45 : 0.70) && me.wind > 0.35 && me.skipped > timing::skip_again) {
            // Out of it with a skip: back from a cut, aside from a thrust, just before it lands.
            const double lands = o.doing == Doing::Raising ? o.takes - o.t + 0.12 - late / 240.0 : 0;
            skip_at_ = tick + static_cast<long>(max2(0, lands - 0.24) * 240);
            const bool straight = o.act == Act::Thrust || o.act == Act::Lunge;
            skip_x_ = straight ? (rng.range(0, 1) < 0.5 ? -1 : 1) : 0;
            skip_y_ = straight ? 0 : -1;
            means_ = false;
        } else if (roll < meets + 0.22) {
            want_ = lunges_at + 0.5;
            until_ = tick + 110;
        }
    }
    if (skip_at_ >= 0 && tick >= skip_at_) {
        skip_at_ = -1;
        order.skip_x = skip_x_;
        order.skip_y = skip_y_;
        ++order.skip;
        // The other has struck at nothing: now it is his turn.
        next_ = tick + 70;
    }
    // While the other keeps his cut raised, he keeps his parry.
    if (order.act == Act::Parry && o.doing == Doing::Raised && o.pressed == answered_ && far < lunges_at + 0.25) parry_till_ = tick + 60 > parry_till_ ? tick + 60 : parry_till_;
    if (parry_at_ >= 0 && tick >= parry_at_) {
        parry_at_ = -1;
        order.act = Act::Parry;
        order.cut = parry_;
        order.hold = true;
        ++order.press;
        parry_till_ = tick + 84;
    }
    if (order.act == Act::Parry && (tick >= parry_till_ || me.open_for > 0)) {
        const bool met = me.open_for > 0;
        order.hold = false;
        order.act = Act::None;
        // Having met it, he strikes back at once if he is any good.
        if (met && rng.range(0, 1) < (level == 0 ? 0.35 : level == 1 ? 0.7 : 0.92)) {
            order.act = far > cuts_at ? Act::Thrust : Act::Cut;
            order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 5.99)));
            order.strong = level > 0 && rng.range(0, 1) < 0.25;
            order.hold = false;
            ++order.press;
        }
        next_ = tick + static_cast<long>(rng.range(60, level == 0 ? 260 : 140));
        want_ = cuts_at;
        until_ = tick + 120;
    }
    // His own attack: he makes up his mind to one, goes in to where it reaches, and makes it there.
    if (order.act != Act::Parry && !busy && parry_at_ < 0) {
        const bool spent = me.wind < (level == 0 ? 0.18 : 0.32), helpless = o.doing == Doing::Beaten || o.doing == Doing::Hurt || !o.armed;
        if (!means_ && (tick >= next_ || (helpless && level > 0 && far < lunges_at && tick >= next_ - 90 * level))) {
            if (!spent && far < lunges_at + 0.8) {
                const double roll = rng.range(0, 1);
                plan_ = roll < 0.20 ? Act::Lunge : roll < 0.38 ? Act::Thrust : Act::Cut;
                order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 5.99)));
                // (Not the same thing twice: it tires him, and the other expects it.)
                if (level > 0 && plan_ == me.act) plan_ = plan_ == Act::Cut ? plan_ : rng.range(0, 1) < 0.5 ? Act::Cut : plan_ == Act::Lunge ? Act::Thrust : Act::Lunge;
                if (level > 0 && plan_ == Act::Cut && order.cut == me.cut) order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 1 + static_cast<int>(rng.range(0, 3.99))) % 6);
                // A better man does not strike into a standing guard, or strikes through it.
                if (plan_ == Act::Cut && guard_covers(o.guard, order.cut) && rng.range(0, 1) < 0.3 + 0.35 * level) order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 2) % 6);
                order.strong = plan_ == Act::Cut && rng.range(0, 1) < max2(guard_covers(o.guard, order.cut) ? 0.7 : 0.16, 0.3 * level * stopped_);
                feints_ = plan_ == Act::Cut && level > 0 && rng.range(0, 1) < 0.10 * level;
                means_ = true;
                given_up_ = tick + 300;
            } else {
                // Between whiles he shifts his guard.
                if (rng.range(0, 1) < 0.35) order.guard = static_cast<Guard>(static_cast<int>(rng.range(0, 4.99)));
                next_ = tick + static_cast<long>(rng.range(30, 110));
            }
        }
        if (means_) {
            // (Going after a man who gives ground, he strikes for where he will be.)
            const double flees = max2(0, dot(him.p.vel, normalize(to)));
            const double need = max2(1.05, (plan_ == Act::Lunge ? lunges_at : plan_ == Act::Thrust ? thrusts_at : cuts_at) - 0.30 * flees);
            if (far < lunges_at + 0.3 && given_up_ < tick + 60) given_up_ = tick + 60;
            want_ = need - 0.12;
            until_ = tick + 40;
            // From just out of reach he may come in with a skip, and strike out of it.
            if (!waits_beat_ && level > 0 && plan_ != Act::Cut && far > lunges_at + 0.15 && far < lunges_at + 0.9 && me.wind > 0.55 && me.skipped > 2.5 && rng.range(0, 1) < 0.004 * level) {
                order.skip_x = 0;
                order.skip_y = 1;
                ++order.skip;
                order.act = plan_ = Act::Lunge;
                aims_ = Thorax;
                at_opening_ = rng.range(0, 1) < 0.4 * level;
                spot_ = him.opening_at;
                wide_ = {rng.range(-0.1, 0.1), rng.range(-0.1, 0.1), 0};
                order.hold = false;
                ++order.press;
                means_ = false;
                next_ = tick + static_cast<long>(rng.range(200, 330));
            } else if (far < need && absd(off) < 0.25) {
                // If there is a beat he may wait for it: the better he is the surer.
                if (!waits_beat_ && beat.alive(tick) && rng.range(0, 1) < (level == 0 ? 0.10 : level == 1 ? 0.40 : 0.70)) { waits_beat_ = true; strike_at_ = tick + 110; }
                if (waits_beat_ && tick < strike_at_ && beat.alive(tick) && absd(beat.off(tick)) > (level == 2 ? 0.02 : 0.045)) {
                    // (He holds the distance meanwhile.)
                } else {
                waits_beat_ = false;
                order.act = plan_;
                {
                    const double where = rng.range(0, 1);
                    aims_ = where < 0.50 ? Thorax : where < 0.85 ? Abdomen : Head;
                    // (No surer of the exact place than a man would be.)
                    const double loose = level == 0 ? 0.17 : level == 1 ? 0.12 : 0.08;
                    at_opening_ = rng.range(0, 1) < (level == 0 ? 0.15 : level == 1 ? 0.45 : 0.75);
                    spot_ = him.opening_at;
                    wide_ = {rng.range(-loose, loose), rng.range(-loose, loose), 0};
                }
                // Now and then, seeing him wait, he gathers himself for a great lunge.
                gathers_ = plan_ == Act::Lunge && level > 0 && rng.range(0, 1) < 0.35 + 0.3 * stopped_;
                order.hold = feints_ || gathers_;
                strike_at_ = tick + (gathers_ ? static_cast<long>((timing::raise_lunge * me.pace() * me.tempo + timing::charge) * 240) : 50);
                ++order.press;
                means_ = false;
                next_ = tick + static_cast<long>(rng.range(1, 2.2) * (level == 0 ? 300 : level == 1 ? 190 : 130));
                }
            } else if (tick > given_up_ || spent) {
                means_ = waits_beat_ = false;
                next_ = tick + 60;
            }
        }
    } else if (gathers_ && order.hold && order.act == Act::Lunge && tick >= strike_at_) {
        order.hold = false;
        gathers_ = false;
    } else if (feints_ && order.hold && order.act == Act::Cut && tick >= strike_at_) {
        // Shown on one side, it comes from the other.
        order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 3) % 6);
        order.hold = false;
        feints_ = false;
        ++order.press;
    } else if (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) {
        if (me.doing == Doing::Beaten || me.doing == Doing::Hurt) order.hold = false;
        if (me.doing == Doing::Recovering || me.doing == Doing::Beaten || me.doing == Doing::Hurt) { want_ = lunges_at + 0.2; until_ = tick + 90; }
    }
    // Winded, he keeps off a while. Drawing back to strike, he stays where the stroke reaches.
    double want = want_;
    if ((me.doing == Doing::Raising || me.doing == Doing::Raised) && order.act != Act::Parry) want = (order.act == Act::Lunge ? lunges_at - 0.35 : order.act == Act::Thrust ? thrusts_at - 0.15 : cuts_at - 0.12);
    else if (me.wind < 0.3) want = max2(want, lunges_at + 0.4);
    const double gap = far - want;
    order.fwd = absd(gap) < 0.05 ? 0 : clamp(gap * 4, -1, 1);
    if (means_ && gap > 0) order.fwd = 1;
    order.side = absd(gap) < 0.5 && !means_ ? round_ : 0;
    if (absd(off) > 0.9) order.fwd = min2(order.fwd, 0);
    return order;
}

// ---- The duel. ------------------------------------------------------------------

void Duel::start(Sword a, Sword b, int level, uint64_t seed) {
    *this = Duel{};
    w.params.yard = yard;
    man[0].enter(w, 0, {0, 0, 1.6}, 0, a);
    man[1].enter(w, 1, {0, 0, -1.6}, pi, b);
    for (int i = 0; i < 2; ++i) {
        mind[i].level = level;
        mind[i].rng = Rng(seed * 2 + 11 + i);
        minded[i] = i == 1;
        if (i == 1) man[i].tempo = level == 0 ? 1.30 : level == 1 ? 1.12 : 1;
        // (The world has grown since he was put in it.)
        man[i].h.world = &w;
    }
}

void Duel::meet() {
    struct { bool flesh = false, steel = false; int seg = 0; V3 at, in, along; double speed = 0; } met[2];
    double u[2];
    for (int i = 0; i < 2; ++i) u[i] = man[i].spent || !man[i].armed() ? -1 : man[i].through();
    auto live = [&](int i) { return u[i] >= strikes_from && u[i] <= strikes_to; };
    for (const auto& e : w.touches)
        for (int i = 0; i < 2; ++i) {
            if (!live(i)) continue;
            const Combatant &A = man[i], &B = man[1 - i];
            const bool first = e.a == A.weapon;
            if (!first && e.b != A.weapon) continue;
            const Body &W = w.bodies[A.weapon], &O = w.bodies[first ? e.b : e.a];
            const Capsule& c = W.shapes[first ? e.sa : e.sb];
            if (c.half_a <= 0) continue;                       // Only the blade strikes.
            if (O.steel) {
                if (B.armed() && (first ? e.b : e.a) == B.weapon) { met[i].steel = true; if (!met[i].flesh) met[i].at = e.at; }
            } else if (O.owner == 1 - i && !B.flesh.out && !met[i].flesh) {
                met[i].flesh = true;
                met[i].seg = O.seg;
                met[i].at = e.at;
                met[i].in = first ? e.n : -e.n;
                met[i].along = rotate(W.q, normalize(c.b - c.a));
                met[i].speed = len(e.speed);
            }
        }
    // A sword held out stops a cut from its side. A thrust it stops only if it is really where the thrust goes.
    auto stands_in_the_way = [&](int b) {
        const Combatant &A = man[1 - b], &B = man[b];
        if (A.cut != Cut::Thrust) return guard_covers(B.guard, A.cut);
        V3 a0, a1, b0, b1;
        blade_of(w, A, a0, a1);
        blade_of(w, B, b0, b1);
        return apart(a0, a1, b0, b1) < 0.10;
    };
    // Judged both from how things stood, so that neither is before the other.
    const Doing doing[2] = {man[0].doing, man[1].doing};
    auto say = [&](Event::Kind k, int who, const V3& at, double strength) { events.push_back({k, w.tick, who, at, strength, {}}); };
    struct { int what = 0; } fate[2];  // 1 parried, 2 blocked, 3 hits, 4 clash.
    for (int i = 0; i < 2; ++i) {
        if (!live(i) || (!met[i].flesh && !met[i].steel)) continue;
        const Combatant &A = man[i], &B = man[1 - i];
        const V3 to = flat(A.p.root - B.p.root);
        const bool faced = dot(normalize(to), rotate(yaw_q(B.p.yaw), {0, 0, -1})) > 0.35;
        if (faced && B.armed() && doing[1 - i] == Doing::Parrying && B.t >= in_the_way && parry_covers(B.cut, A.cut)) fate[i].what = 1;
        else if (faced && B.armed() && doing[1 - i] == Doing::Guarding && stands_in_the_way(1 - i)) fate[i].what = 2;
        else if (met[i].flesh) fate[i].what = 3;
        else if (met[i].steel && live(1 - i)) fate[i].what = 4;
    }
    // Two strokes that meet each other stop each other.
    if (fate[0].what == 4 || fate[1].what == 4) {
        if (fate[0].what != 3 && fate[1].what != 3 && live(0) && live(1)) {
            const V3 at = fate[0].what == 4 ? met[0].at : met[1].at, apart = normalize(flat(man[0].p.root - man[1].p.root));
            for (int i = 0; i < 2; ++i) man[i].stop(timing::blocked, apart * (i ? -1.6 : 1.6));
            say(Event::Clash, 0, at, 1.6);
            beat.blow(w.tick);
            return;
        }
    }
    for (int i = 0; i < 2; ++i) {
        Combatant &A = man[i], &B = man[1 - i];
        const V3 back = normalize(flat(A.p.root - B.p.root), {0, 0, 1});
        const bool heavy = A.strong || A.act == Act::Lunge;
        if (fate[i].what) beat.blow(w.tick);
        if (fate[i].what == 1) {
            // (What he has seen again and again he meets the more exactly.)
            const bool perfect = B.t <= timing::perfect + 0.03 * min2(3, A.same);
            const double longer = A.running ? 1.3 : 1;      // (Run onto it, he takes longer to come to himself.)
            A.lose_time();
            if (perfect && B.flow < 4) ++B.flow;
            A.stop((perfect ? timing::beaten_perfect : timing::beaten) * longer, back * 2.4);
            A.wind = max2(0, A.wind - 0.06);
            B.open_for = timing::riposte;
            B.wind = min2(1, B.wind + (perfect ? 0.10 : 0));
            B.p.jolt(back * -0.7);
            say(Event::Clash, 1 - i, met[i].at, perfect ? 2.6 : 1.9);
            say(perfect ? Event::Perfect : Event::Parried, 1 - i, met[i].at, 1);
            if (perfect && heavy) A.disarm(w, back + rotate(yaw_q(A.p.yaw), {0.8, 0, 0}));
        } else if (fate[i].what == 2) {
            const bool breaks = A.strong || B.wind < 0.12 || (A.act == Act::Lunge && A.charge > 0.9);
            B.wind = max2(0, B.wind - (breaks ? 0.24 : 0.20) * weight(A.sword));
            B.shaken = timing::shaken;
            say(Event::Clash, 1 - i, met[i].at, breaks ? 2.4 : 1.4);
            if (breaks) {
                // Struck through. Out of breath as well, he cannot hold on to his sword.
                const bool lost = A.strong && B.wind < 0.15;
                B.swing = drawn(B.sword).cut[0];
                B.act = Act::None;
                B.stop(timing::broken, back * -2.6);
                B.via = mix(B.from, drawn(B.sword).guard[static_cast<int>(Guard::Low)], 0.8);
                say(Event::Broken, 1 - i, met[i].at, 1);
                if (lost) B.disarm(w, back * -1.0);
                // (Through, he is quickly ready to go on.)
                A.gather_again();
            } else {
                A.stop(timing::blocked, back * 1.5);
                B.p.jolt(back * -0.8);
                say(Event::Blocked, 1 - i, met[i].at, 1);
            }
        } else if (fate[i].what == 3) {
            const bool thrust = A.act != Act::Cut;
            // How well it was struck.
            int how = 0;
            const V3 line = thrust ? normalize(met[i].along) : normalize(met[i].in);
            auto beside = [&](const V3& q) { const V3 v = q - met[i].at; return len(v - line * dot(v, line)); };
            if (beside(B.opening) < (thrust ? open_near : open_near_cut)) how |= Event::Open;
            if (thrust) {
                for (int q = 0; q < places; ++q)
                    if (beside(place_on(B.h, q)) < clean_near) how |= Event::Clean;
                if (!(how & (Event::Clean | Event::Open)) && dot(line, met[i].in) < 0.55) how |= Event::Glancing;
            }
            if (A.in_time) how |= Event::Timed;
            if (A.running) how |= Event::Running;
            if (doing[1 - i] == Doing::Skipping) how |= Event::Caught;
            double worth = 0.75 + 0.25 * A.steady;
            // A thrust is all in the aim: it is worth little beside the mark, and most upon it.
            if (how & Event::Open) worth *= thrust ? 1.55 : 1.30;
            if (how & Event::Clean) worth *= 1.45;
            else if (thrust && !(how & Event::Open)) worth *= 0.80;
            if (how & Event::Glancing) worth *= 0.65;
            if (how & Event::Timed) worth *= 1.25 + 0.06 * A.flow;
            worth *= A.fresh();
            if (how & Event::Caught) worth *= 1.40;
            worth = clamp(worth, 0.4, 2.8);
            // Struck where he is open, it gives heart: some breath comes back.
            if (how & Event::Open) A.wind = min2(1, A.wind + 0.08);
            const double force = thrust ? (A.act == Act::Lunge ? 0.14 + 0.08 * A.charge : 0.10) * pierces(A.sword) : (A.strong ? 150 : 70) * weight(A.sword);
            const Wound& x = B.flesh.blow(w, B.h, met[i].seg, met[i].at, met[i].in, met[i].along, thrust, force, A.strong || A.charge > 0.9, met[i].speed, A.weapon, worth);
            events.push_back({Event::Hit, w.tick, 1 - i, met[i].at, worth, x, how});
            B.lose_time();
            A.spent = true;
            A.in_him = thrust;
            A.in_deep = x.depth;
            const bool was_open = doing[1 - i] == Doing::Beaten;
            const V3 push = (back * -1 + met[i].in * 0.6) * (heavy ? 3.4 : 2.2);
            B.wounded(heavy ? timing::hurt_strong : timing::hurt, push);
            // A strong riposte takes his sword as well.
            if (was_open && A.strong && B.armed()) B.disarm(w, back * -1.0);
        }
    }
}

void Duel::openings() {
    for (int i = 0; i < 2; ++i) {
        Combatant& B = man[i];
        const Combatant& A = man[1 - i];
        if (B.flesh.out) continue;
        const V3 way = normalize(flat(B.p.root - A.p.root), {0, 0, -1});
        auto seen = [&](V3 v) { return v - way * dot(v, way); };      // As the other man sees it: near or far is all one.
        V3 hilt{}, point{};
        if (B.armed()) blade_of(w, B, hilt, point);
        double best = -1, now = -1;
        int which = 0;
        for (int k = 0; k < places; ++k) {
            const V3 at = place_on(B.h, k);
            const double far = (B.armed() ? min2(0.6, off_line(seen(at), seen(hilt), seen(point))) : 0.3) * place[k].worth;
            if (k == B.opening_at) now = far;
            if (far > best) { best = far; which = k; }
        }
        // It does not flit about: it stays till another place is plainly better, and a while at least.
        B.opening_for += w.params.dt;
        if (which != B.opening_at && B.opening_for > 0.40 && best > now + 0.05) { B.opening_at = which; B.opening_for = 0; }
        B.opening = place_on(B.h, B.opening_at);
    }
}

void Duel::step() {
    for (int i = 0; i < 2; ++i) {
        if (minded[i] && over < 0) order[i] = mind[i].think(man[i], man[1 - i], w.tick, beat);
        if (over >= 0 && !man[i].flesh.dead) { order[i] = Order{}; order[i].press = man[i].pressed; }
    }
    for (int i = 0; i < 2; ++i)
        if (!man[i].flesh.out) {
            const int skips = man[i].skips, flow = man[i].flow;
            man[i].think(w, order[i], man[1 - i], beat);
            if (man[i].skips != skips) events.push_back({Event::Skip, w.tick, i, man[i].p.root, 0, {}});
            if (man[i].flow > flow) events.push_back({Event::InTime, w.tick, i, man[i].middle(), static_cast<double>(man[i].flow), {}});
        }
    openings();
    w.step();
    if (over < 0) meet();
    for (int i = 0; i < 2; ++i) {
        Combatant& M = man[i];
        const bool was_dead = M.flesh.dead;
        M.after(w);
        if (M.flesh.dead && !was_dead) events.push_back({Event::Died, w.tick, i, M.h.b(Thorax).x, 0, {}});
        const bool has = M.armed();
        if (has != had_[i] && !M.flesh.out) events.push_back({has ? Event::TookUp : Event::Dropped, w.tick, i, w.bodies[M.weapon].x, 0, {}});
        had_[i] = has;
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
