// The duel, tick by tick: see duel.hpp, and Duel::step at the end.
#include "duel.hpp"

namespace misura {
// How much of a blow on his guard, or of effort, there is in each.
double weight(Sword s) { return s == Sword::Sabre ? 0.95 : s == Sword::Epee ? 0.75 : 1.05; }
void stay_in_yard(V3& move, const V3& root, double yard) {
    if (yard <= 0) return;
    const double room = yard - 0.40;
    move.x = clamp(move.x, (-room - root.x) * 8, (room - root.x) * 8);
    move.z = clamp(move.z, (-room - root.z) * 8, (room - root.z) * 8);
}

namespace {
constexpr double stops_in = 0.05;      // A stroke that is stopped dies away in so long, s.
constexpr double touching = 0.020, found = 0.040;       // Two blades so near each other have met, m; and if the one was looking for the other.

// The places a man can be open at: where on him, in the reference pose, and how much each is worth going for.
struct Place { int seg; V3 at; double worth; };
constexpr int places = 10;
const Place place[places] = {
    {Head, {0, 1.70, -0.06}, 0.95}, {Neck, {0, 1.55, -0.04}, 0.88}, {Thorax, {-0.03, 1.345, -0.10}, 1.0},
    {Thorax, {0.14, 1.42, -0.07}, 0.85}, {Thorax, {-0.14, 1.42, -0.07}, 0.85}, {Abdomen, {0, 1.12, -0.09}, 0.92},
    {Abdomen, {0.11, 1.10, -0.06}, 0.85}, {Abdomen, {-0.11, 1.10, -0.06}, 0.85}, {ThighR, {0.09, 0.74, -0.07}, 0.55}, {ThighL, {-0.09, 0.74, -0.07}, 0.55}};
constexpr double open_near = 0.080, open_near_cut = 0.15, clean_near = 0.050;   // How near is near enough, m.

// How much later than it is drawn to each stroke meets a man standing where it is meant for, s, and
// how much later still for each metre he is farther off. Made by `tools/reach.sh meets`.
constexpr double sooner[carried_count][8][2] = {
#include "meets.inc"
};

int sort_of(Act a, Cut c) { return a == Act::Cut ? 10 + static_cast<int>(c) : static_cast<int>(a); }
double off_line(const V3& p, const V3& a, const V3& b) {
    const V3 d = b - a;
    return len(p - (a + d * clamp(dot(p - a, d) / max2(len2(d), 1e-9), 0, 1)));
}
// Whether a point that comes in there, that way, only runs along under the skin: it goes by what is in the middle of the part.
bool passes_by(const Body& b, const V3& at, const V3& way) {
    double least = 9;
    for (const auto& c : b.shapes) {
        const V3 p = b.point(c.a), q = b.point(c.b);
        for (int k = 0; k <= 8; ++k) {
            const V3 o = vlerp(p, q, k / 8.0) - at;
            least = min2(least, len(o - way * dot(o, way)) / c.r);
        }
    }
    return least > 0.80;
}
void blade_of(const World& w, const Combatant& m, V3& hilt, V3& point) {
    const SwordDef& d = sword_def(m.sword);
    hilt = w.bodies[m.weapon].point(V3{} - d.com);
    point = w.bodies[m.weapon].point(V3{0, d.blade, d.curve} - d.com);
}

}  // namespace

const char* doing_name(Doing d) {
    static const char* n[] = {"on guard", "raising", "raised", "striking", "recovering", "parrying", "lunging", "beaten", "hurt", "taking up his sword", "unarmed", "down", "skipping", "on the floor"};
    return n[static_cast<int>(d)];
}
const char* refused_name(Refused r) {
    static const char* n[] = {"", "no sword in hand", "not on his feet", "still at the last one", "out of breath", "no dust in your hand (kneel to take some up)", "your left arm is no use"};
    return n[static_cast<int>(r)];
}

// He need not have it exactly: a blade is long, and covers what comes from a little to either side.
constexpr double warded = 0.60;
bool ways_covered(Cut mine, double my_way, Cut his, double his_way) {
    if (his == Cut::Thrust || mine == Cut::Thrust) return his == mine;
    return ways_apart(his_way, my_way) <= warded;
}
bool parry_covers(const Combatant& B, const Combatant& A) { return ways_covered(B.cut, B.way, A.cut, A.way); }

// One ring is 40 cm at the opponent. Mirror the incoming line for the defender.
V3 Order::offset(Cut line, double way, bool defending) const {
    if (!cursor) return {};
    V3 target = line == Cut::Thrust ? V3{} : V3{dsin(way), dcos(way), 0} * 1.05;
    if (defending) target.x = -target.x;
    return ring - target;
}

bool Order::covers(Cut incoming, double way) const {
    return len(offset(incoming, way, true)) <= (incoming == Cut::Thrust ? 0.30 : 0.40);
}

// Keep small corrections fine near the ring, then carry the full cursor displacement into the swing.
static V3 cut_mark(const Human& him, const Order& o, Sword sword, double way, const V3& from) {
    const V3 centre = on_him(him, o.mark, sword, way, from);
    if (!o.cursor) return centre;
    const V3 right = cross(normalize(flat(him.b(Thorax).x - from), {0, 0, -1}), up);
    const V3 off = o.offset(Cut::Down, way, false);   // (As his hand was when the button came up: Combatant::told.)
    const double gain = lerp(0.10, 0.40, smoothstep((len(off) - 0.16) / 0.38));
    return centre + (right * off.x + up * off.y) * gain;
}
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

void Exchange::step(long tick) {
    if (blows > 0 && tick - last > lasts * 240) { longest = blows; blows = turns = 0; }
    if (longest > 0 && tick - last > (lasts + 0.5) * 240) longest = 0;
}
void Exchange::blow(long tick) {
    if (tick - last < 12) return;      // (The two of them in one.)
    gap = blows > 0 ? (tick - last) / 240.0 : 0.6;
    ++blows;
    last = tick;
    longest = 0;
}

// The stroke goes: how often running has he done the same?
void Combatant::settle() {
    const int sort = sort_of(act, cut);
    again_ = sort == last_sort_ && since_ < 3.5 ? again_ + 1 : 1;
    last_sort_ = sort;
    since_ = 0;
}
double Combatant::runs() const {
    const Technique* q = technique();
    return (q ? q->strike : act == Act::Lunge ? timing::strike_lunge : timing::quick_strike) * timing::unhurried * pace();
}
double Combatant::fresh() const { return 0.6 + 0.4 * clamp(wind / 0.30, 0, 1); }
double Combatant::dear() const { return 1 + 0.40 * (same < 4 ? same : 4); }

// Whether that settles it: he has skipped, or cannot. (If he is only busy, it is kept in mind.)
bool Combatant::skip(World& w, const Order& o) {
    if ((owed_ > 0 && open_for <= 0) || foul != Foul::None || (rise > 0 && rise < 5.5)) return false;
    const bool may = doing == Doing::Guarding || doing == Doing::Unarmed || doing == Doing::Raising || doing == Doing::Raised ||
                     (doing == Doing::Recovering && t > max2(0.5, exposed_) * takes) || (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0));
    if (!may) return false;
    const bool again = skipped < timing::skip_again;
    const double costs = 0.17 * (again ? 2 : 1);
    if (wind < min2(costs, 0.30)) { refused = Refused::Spent; refused_at = w.tick; no_skip = true; return true; }
    wind = max2(0, wind - costs);
    shaken = max2(shaken, timing::tired);
    double x = clamp(o.skip_x, -1, 1), y = clamp(o.skip_y, -1, 1);
    const double l = dsqrt(x * x + y * y);
    if (l < 0.1) { x = 0; y = -1; } else { x /= l; y /= l; }
    const double far = (y > 0.5 ? 0.95 : y < -0.5 ? 1.05 : 0.90) * (again ? 0.6 : 1) * hurting::springs[is_hurt(Where::Legs)] * (loaded() ? 1.2 : 1);
    coil = -1;
    winds_ = false;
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
    return school(sword).slow / (0.88 + 0.12 * h.vigor);
}

void Combatant::enter(World& w, int id, V3 at, double yaw, Sword s) {
    sword = s;
    h = Human::spawn(w, make_body_plan(1.0, true), at, yaw, id);
    faces = yaw;
    weapon = give_sword(w, h, s);
    from = rest_ = drawn(s).point_at(0, 0);
    p.place(w, h, at, yaw, s);
    p.bends(w, h, weapon, from, s);      // (With his sword up: it does not fly up from beside his knee, and through the floor.)
}

void Combatant::go(Doing d, double seconds) {
    if (d != Doing::Raised || doing != Doing::Raising) carries_on_ = d == Doing::Raising && doing == Doing::Parrying;
    if (carries_on_) for (int k = 0; k < 4; ++k) lets_[k] = clamp_len(flow_.goes(k), 5);
    from = p.told();
    doing = d;
    // (What he had found in the last parry is over with it: or his arm would go there once more as he comes on guard.)
    if (d != Doing::Parrying) finds_ = 0, founds_ = false;
    t = 0;
    takes = max2(seconds, 1e-3);
    if (d != Doing::Parrying && d != Doing::Recovering && d != Doing::Guarding) flow_.stop();
    // (Struck, stopped or off the ground, he gives up whatever else he was at.)
    if (d == Doing::Beaten || d == Doing::Hurt || d == Doing::Skipping) foul = Foul::None;
    exposed_ = 0;
}

void Combatant::stop(double seconds, const V3& push) {
    // The blade comes away the way it came, the heavier the slower, and he brings it round to his guard in one.
    go(Doing::Beaten, seconds);
    wards_ = 9;
    open_for = 0;
    answering = guesses = false;
    beaten_down_ = false;
    flow_.thrown(p.told(), sword == Sword::Sabre ? 0.30 : sword == Sword::Epee ? 0.38 : 0.26, min2(0.62 * seconds, 0.50));
    spent = true;
    if (!told_to_ward_) told_ = 0;
    shock_ += push;
}

// Struck down out of its place.
void Combatant::beaten_down() {
    beaten_down_ = true;
    via = mix(from, drawn(sword).low, 0.8);
    flow_.stop();
}

// He has parried: his blade gives, and the turn is his.
void Combatant::takes_blow(double beat, double how) {
    beat_ = beat;
    give_v_ = 5.5 * how / weight(sword);
}

void Combatant::gather_again() {
    spent = true;
    go(Doing::Recovering, 0.7 * timing::recover * pace());
}

void Combatant::wounded(double seconds, const V3& push) {
    // (Fright gives him some of his breath back: he who is struck is not the less dangerous for it. But not one who has only flailed.)
    if (flurry < 2 && hasty <= 0) wind = max2(wind, min2(0.85, wind + 0.50));
    go(Doing::Hurt, seconds);
    spent = true;
    if (!told_to_ward_) told_ = 0;
    open_for = 0;
    answering = guesses = false;
    shock_ += push;
}

void Combatant::disarm(World& w, const V3& push) {
    if (!has_) return;
    has_ = false;
    numb = 0.8;
    // (It takes the breath out of him.)
    wind = min2(wind, 0.35);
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

void Combatant::mend() {
    flesh = Flesh{};
    for (double& x : h.limb_strength) x = 1;
    h.vigor = 1;
    wind = 1;
    dust = 1;
    blind = hobbled = shaken = numb = shoved_for_ = slides_for_ = 0;
    shows_t_ = 9;
    for (int k = 0; k < foul_count; ++k) fouled[k] = knows[k] = 0;
    bowel = Bowel{};
    for (int k = 0; k < where_count; ++k) { hurt[k] = 0; bound[k] = false; }
    leg_hurt[0] = leg_hurt[1] = 0;
    for (unsigned& c : cords) c = 0;
    trauma = Trauma{};
    collapsed = false;
    presses = -1;
    unarmed_hits = fallen_hits = faced = 0;
}

void Combatant::begin(World& w, const Order& o, bool again, const Exchange& ex, const Human& him) {
    auto refuse = [&](Refused why) {
        // (Told a moment too soon, or still told, he keeps it in mind.)
        const bool keeps = why == Refused::Busy;
        if (keeps && !again) { told_ = o.press; told_for_ = 0; told_to_ward_ = o.act == Act::Parry; }
        if (!keeps) told_ = 0;
        if (!again) { refused = why; refused_at = keeps ? refused_at : w.tick; no_skip = false; }
    };
    if (o.act == Act::None || o.act == Act::TakeUp) return;  // (Taking up is held, not pressed.)
    if (!has_) return refuse(Refused::NoSword);
    const bool parry_too = o.act == Act::Parry;
    if (rise > 0 && rise < 5 && !parry_too) return refuse(Refused::Busy);      // (With a knee on the floor he can ward, and no more.)
    // He cannot ward while his hand or his foot is at something else.
    if (foul != Foul::None && (parry_too || !foul_done || foul_missed)) return refuse(Refused::Busy);
    // (A thrust out of a skip forward has his whole weight behind it: it is a lunge.)
    const bool fresh_from_it = running && skipped < 0.60;
    const bool runs = fresh_from_it || (running && act == Act::Lunge && (doing == Doing::Raising || doing == Doing::Raised));
    const Act wants = o.act == Act::Thrust && runs ? Act::Lunge : o.act;
    // The same parry told again is the same parry: it goes on. (And one from a little beside is no other.)
    const bool same_way = o.cut == Cut::Thrust || cut == Cut::Thrust ? o.cut == cut : ways_apart(o.from(), way) < 0.40;
    if (parry_too && doing == Doing::Parrying && same_way && (o.hold || t < timing::parry_least)) { told_ = 0; refused = Refused::No; return; }
    const bool free_now = !caught.on && (doing == Doing::Guarding || doing == Doing::Raised || (doing == Doing::Beaten && parry_too && t > wards_) || (doing == Doing::Raising && (parry_too || (wants == Act::Cut && !same_way) || (wants != act && !(wants == Act::Thrust && act == Act::Lunge)))) ||
                          (doing == Doing::Parrying && (t > timing::parry_least || open_for > 0 || (parry_too && !same_way && t > 0.10))) ||
                          (doing == Doing::Recovering && (t > max2(parry_too ? 0.35 : 0.6, exposed_) * takes || (running && skipped < 0.40 && !parry_too))));
    if (!free_now || (!parry_too && owed_ > 0 && open_for <= 0)) return refuse(Refused::Busy);
    if (!parry_too && wind < 0.10 && open_for <= 0 && !answering) return refuse(Refused::Spent);
    told_ = 0;
    // (A parry he was told after a skip and can make first goes before it: the skip is forgotten.)
    if (parry_too && doing != Doing::Parrying && o.press != skip_press_) skip_for_ = 0;
    refused = Refused::No;
    // Shown and changed: that too costs breath, or he could show him things all day.
    if (!parry_too && (doing == Doing::Raising || doing == Doing::Raised)) wind = max2(0, wind - (answering ? 0.02 : 0.07));
    const double was_up = doing == Doing::Raised ? 1 : doing == Doing::Raising ? clamp(t / takes, 0, 1) : 0;
    const bool turns = answering && (doing == Doing::Raising || doing == Doing::Raised);
    act = wants;
    cut = o.act == Act::Cut || parry_too ? o.cut : Cut::Thrust;
    if (cut != Cut::Thrust) { way = o.from(); cut = cut_of(way); }
    const bool turning_over = doing == Doing::Raising || doing == Doing::Raised;
    const double was_hasty = hasty;
    // What he wound himself up for goes into this, whatever it is.
    const bool wound = loaded() || (rich && (parry_too ? doing == Doing::Parrying : turning_over));
    const int have = gathered();
    const bool let_go_early = coil >= 0 && have == 0;
    rich = wound;
    if (wants == Act::Thrust || wants == Act::Lunge) ++thrusts;
    coil = -1;
    winds_ = false;
    braced = wound && parry_too;
    strong = (o.strong || wound) && act == Act::Cut && is_hurt(Where::SwordArm) < 3;
    charge = 0;
    power = 0;
    if (act == Act::Lunge && !runs) {
        // (Told outright, with nothing gathered, it is the plain one. Let go before there was anything in it, it is but a thrust.)
        if (let_go_early) act = Act::Thrust;
        else power = have > 0 ? have : 1;
    } else if (act == Act::Lunge) power = 1;
    // (An answer from too far off for a thrust goes out with the foot.)
    else if (act == Act::Thrust && open_for > 0 && away_ > 1.78) { act = Act::Lunge; power = 1; }
    if (act == Act::Lunge) charge = min2(timing::heaves_by[power], hurting::gathers[is_hurt(Where::SwordArm)]);
    mark = o.marked ? (act == Act::Cut ? cut_mark(him, told(o), sword, way, p.root) : o.mark) : p.root + rotate(yaw_q(p.yaw), V3{0, 0, -2}) + up * 1.25;
    spent = false;
    running = false;
    if (!parry_too) {
        same = sort_of(act, cut) == last_sort_ && since_ < 3.5 ? again_ : 0;
        running = fresh_from_it && act != Act::Cut;
    }
    // (Told in time. Gone over from side to side any longer, it is no answer: the other is let go.)
    answering = !parry_too && !running && open_for > 0;
    if (parry_too) {
        if (doing == Doing::Beaten) owed_ = takes - t;
        parry_drift_ = 0;
        // (Is it on its way already, he goes straight to where it will be.)
        finds_ = comes_.on && comes_.in < 0.25 ? 0.5 : 0;
        if (!founds_) found_ = warding();
        founds_ = comes_.on;
        if (founds_) found_ = crosses(comes_, warding(), found_);
        go(Doing::Parrying, timing::parry * (0.7 + 0.3 * pace()) + 0.8 * dulled());
        // (In an exchange he need not throw it up: it comes round, and is there a little before the blow.)
        flow_.begin(sword, from, warding(), owed_ > 0 ? clamp(due_ - 0.10, takes, 0.32) : takes, due_ - 0.07);   // (There a little before it.)
        if (owed_ <= 0) wind -= 0.035;
        return;
    }
    const Technique* q = technique();
    // (Wound up already, he has the less to do.)
    const double drawing = wound ? 1.15 : timing::raise_strong;
    double raise = q ? q->raise * (strong ? drawing : 1) : act == Act::Lunge ? (have > 0 || open_for > 0 ? timing::sets_off[power] : timing::raise_lunge) : timing::quick;
    if (running) raise = timing::raise_running;
    // (Going over from one to another costs less than beginning afresh, by as much as the sword is up already.)
    else if (was_up > 0) raise = lerp(raise, timing::change, was_up);
    // (An exchange quickens him; but not a thrust or a change of side so much that it could not be answered.)
    raise *= 1 - (was_up > 0 ? 0 : act == Act::Cut ? 0.15 : 0.05) * heat;
    // (Out of breath he is slow, and there is little behind it.)
    raise *= 1 + 0.8 * (1 - fresh());
    // (The epee has the least of a warning in it, being all point: it is drawn back a little longer.)
    if (sword == Sword::Epee) raise *= 1.085;
    // (Nor is a hurt arm quick.)
    raise *= slowed_by();
    // One stroke on the heels of another, with nothing of the other man's between, is made in haste: it comes later, there
    // is less behind it, and it costs more breath; the more of them, the worse. (An answer to a parry is another matter.)
    hasty = answering ? 0 : clamp(1 - (idle_ - 0.25) / 0.95, 0, 1) * min2(1, 0.45 + 0.30 * flurry);
    if (turning_over) hasty = was_hasty;
    raise *= 1 + 0.60 * hasty;
    stray_ = {};
    carried_from_ = carried_;
    // (From the computer a thrust is seen coming for long enough; and from anybody one on the heels of a foul act, which
    // wins a moment and not the fight.)
    if (act == Act::Thrust && (tempo > 1 || fouled_ago_ < 1.6)) raise = max2(raise, timing::shown_quick - (answering ? 0.06 : 0));
    // (Going over he is as quick as anyone.)
    go(Doing::Raising, raise * pace() * lerp(tempo, 1, was_up));
    aim(w, o, him);
    // His answer lands with the beat, if he is told in time; and is seen coming for so long, whenever it is.
    if (answering) {
        const double ago = timing::riposte - max2(0, open_for), bt = beat_ * (sharp ? timing::early : 1) * tempo;
        takes = max2(bt + (turns ? timing::shows : 0) + (strong && technique() ? (drawing - 1) * technique()->raise * pace() : 0) - ago - lands, max2(0.20, timing::raise_least * bt) * slowed_by());
        const Technique* k = technique();
        step_to = (k ? k->far - (sword == Sword::Epee ? 0.17 : 0.09) : (act == Act::Lunge ? 2.15 : 1.68) + sword_def(sword).blade - 0.93) - 0.11;
    }
    // (What a man has begun to parry he has to see is another, and take his hand there.)
    if (was_up > 0) takes = max2(takes, turns_in - lands);
    // The way up: round, if that is how it is made, and straight from one to another.
    up_.n = 2;
    up_.when[0] = 0;
    up_.arm[0] = from;
    up_.when[up_.n - 1] = 1;
    // Over from one side to another it goes round him, not through him.
    over_ = was_up > 0.15 && (!answering || turns);
    if (over_) up_ = drawn(sword).over(sword, from, swing.ready());
    // An answer goes round from the parry in one: the point swings up and about, back beyond where it is drawn to, and is
    // coming already when he lets it go. The heavier the sword, the wider.
    if (answering && !turns) {
        // (And the less time he has, the straighter.)
        const double wide = (sword == Sword::Sabre ? 0.55 : sword == Sword::Epee ? 0.22 : 0.38) * clamp((takes - 0.20) / 0.32, 0, 1);
        const double side = (from.a[1].z + swing.ready().a[1].z) > 0 ? 1 : -1;
        up_.n = 4;
        up_.when[1] = 0.36;
        up_.when[2] = 0.80;
        up_.when[3] = 1;
        up_.arm[1] = mix(mix(from, swing.ready(), 0.42), drawn(sword).point_at(side * 0.30, tip_high), wide);
        up_.arm[2] = mix(from, swing.ready(), 1 + 0.45 * wide);
        // (No farther than a joint goes.)
        static const int seg[4] = {ClavR, UpperArmR, ForearmR, HandR};
        for (int k = 0; k < 4; ++k) {
            const auto& j = h.plan.seg[seg[k]].j;
            const V3 &r = swing.ready().a[k], &f = from.a[k];
            V3& x = up_.arm[2].a[k];
            x.x = clamp(x.x, min2(j.lo.x, min2(r.x, f.x)), max2(j.hi.x, max2(r.x, f.x)));
            x.y = clamp(x.y, min2(j.lo.y, min2(r.y, f.y)), max2(j.hi.y, max2(r.y, f.y)));
            x.z = clamp(x.z, min2(j.lo.z, min2(r.z, f.z)), max2(j.hi.z, max2(r.z, f.z)));
        }
        up_.arm[3] = swing.ready();
    }
}

double Combatant::would_land() const {
    if (doing == Doing::Raised) return lands;
    if (doing == Doing::Raising) return takes - t + lands;
    return timing::quick * (open_for > 0 ? 0.8 : 1 - 0.05 * heat) * (1 + 0.8 * (1 - fresh())) * slowed_by() * pace() * tempo + 0.10;
}

// Where the stroke under way is going, and the way it takes there.
void Combatant::aim(const World& w, const Order& o, const Human& him) {
    const double dt = w.params.dt;
    const bool ready = doing == Doing::Raising || doing == Doing::Raised, goes = doing == Doing::Striking || doing == Doing::Lunging;
    if (!ready && !goes) return;
    const Drawn& d = drawn(sword);
    // He sees to it till it is nearly there: then it goes where it goes.
    if (o.marked && (ready || ((o.act == act || (o.act == Act::Thrust && act == Act::Lunge)) && progress < 0.4))) {
        V3 to = o.mark;
        if (const Technique* q = technique()) {
            to = cut_mark(him, told(o), sword, way, p.root);
            // (From above and close to, it has to come down the more.)
            if (cut == Cut::Down && q->point) to.y -= (goes_for(sword, cut) == Where::Brow ? 0.15 : 0.35) * clamp(q->far - away_, 0, 0.8);
        }
        mark += clamp_len(to - mark, 6 * dt);
    }
    if (ready) aims = static_cast<int>(act == Act::Cut ? goes_for(sword, cut) : place_near(him, mark, p.root + up * 1.4));
    double a, b;
    p.way_to(h, mark, a, b);
    const bool lunge = act == Act::Lunge;
    // On its way out the point is kept to its line, as a hand does that sees where it goes.
    if (goes && act == Act::Cut && with_point() && progress > swing.meets * 0.55) {
        const V3 now = w.bodies[weapon].point(V3{0, sword_def(sword).blade, sword_def(sword).curve} - sword_def(sword).com);
        double x, y;
        p.way_to(h, now, x, y);
        stray_.x = clamp(stray_.x + (a - x) * 14 * dt, -0.20, 0.20);
        stray_.y = clamp(stray_.y + (b - y) * 14 * dt, -0.20, 0.20);
    }
    a += stray_.x;
    b += stray_.y;
    swing = act == Act::Cut ? d.attack(way, a, b) : d.thrust(a, b, lunge);
    // (Near to him it meets him a little sooner: by how much was measured, see meets.inc.)
    if (ready) {
        const Technique* q = technique();
        const double meant = q ? q->far : (lunge ? 2.25 : 1.75) + sword_def(sword).blade - 0.93;
        const double (&later)[8][2] = sooner[sword == Sword::Epee ? 1 : sword == Sword::Rapier ? 2 : 0];
        double m[2] = {later[lunge ? 7 : 6][0], later[lunge ? 7 : 6][1]};
        if (q) {
            Cut one, two;
            double on;
            among(way, one, two, on);
            for (int k = 0; k < 2; ++k) m[k] = lerp(later[static_cast<int>(one)][k], later[static_cast<int>(two)][k], on);
        }
        lands = max2(0.08, swing.meets * runs() + (m[0] + m[1] * clamp(away_ - meant, -0.6, 0.3)) * pace());
    }
}

Sight Combatant::seen() const {
    Sight s;
    s.root = p.root;
    s.vel = p.vel;
    s.doing = doing;
    s.due = through() >= 0 && !spent ? should() - t : doing == Doing::Raising ? takes - t + lands : doing == Doing::Raised ? lands + 0.05 : 9;
    s.open_for = open_for;
    s.answering = answering;
    s.answer_comes = answering && (doing == Doing::Raising || doing == Doing::Striking || doing == Doing::Lunging || (doing == Doing::Raised && t < 0.35));
    s.armed = armed();
    s.just_disarmed = !armed() && numb >= 0.15;
    s.floored = floored();
    s.cut = cut;
    s.way = way;
    return s;
}

// He winds himself back: his weight on the foot behind, his arm drawn in, his chest out of the other's reach. By itself it is
// nothing; it goes into what he does next.
void Combatant::winds(const Order& o, long tick, double dt) {
    const bool can = has_ && !flesh.out && foul == Foul::None && shoved_for_ <= 0 && numb <= 0 && blind <= 0 &&
                     (doing == Doing::Guarding || (doing == Doing::Parrying && (owed_ <= 0 || open_for > 0)) || (doing == Doing::Recovering && t > max2(0.5, exposed_) * takes));
    if (o.winds && !wound_) winds_ = true;
    if (!o.winds) winds_ = false;
    wound_ = o.winds;
    if (coil < 0) {
        if (!winds_) return;
        if (has_ && wind < 0.08) { winds_ = false; refused = Refused::Spent; refused_at = tick; no_skip = false; return; }
        if (!can) return;
        winds_ = false;
        wind -= 0.03;
        coil = uncoils_ = 0;
        return;
    }
    coil += dt;
    uncoils_ = o.winds ? 0 : uncoils_ + dt;
    // (Wound up he does not rest.)
    shaken = max2(shaken, 0.1);
    if (coil > timing::ripe) wind = max2(0, wind - 0.08 * dt);
    if (!can || coil > timing::coils_most || uncoils_ > timing::uncoils || wind < 0.05) coil = -1;
}
// Where the sword is to be for the parry he is in.
ArmPose Combatant::warding() const { return cut == Cut::Thrust ? drawn(sword).parry[static_cast<int>(cut)] : drawn(sword).ward(way); }

void Combatant::think(World& w, const Order& o, const Combatant& him, const Sight& was, const Exchange& ex) {
    const double dt = w.params.dt;
    // (A blow goes through him in a few hundredths of a second, not between one tick and the next.)
    const V3 now_ = shock_ * (1 - dexp(-dt / 0.015));
    p.jolt(now_);
    shock_ -= now_;
    t += dt;
    away_ = len(flat(was.root - p.root));
    due_ = was.due;
    comes_ = was.comes;
    numb = max2(0, numb - dt);
    give_v_ += (-give_ * 420 - give_v_ * 30) * dt;
    give_ = clamp(give_ + give_v_ * dt, 0, 0.35);
    flow_.watch(p.told(), dt);
    open_for = max2(0, open_for - dt);
    shaken = max2(0, shaken - dt);
    owed_ = max2(0, owed_ - dt);
    // (While the answer is on its way he does nothing but parry it. Kept back too long, it has lost its turn.)
    if (was.answer_comes) {
        if (doing == Doing::Beaten) takes = max2(takes, t + 0.05);
        else if (owed_ > 0) owed_ = max2(owed_, 0.05);
    }
    skipped += dt;
    since_ += dt;
    if (doing == Doing::Striking || doing == Doing::Lunging) idle_ = 0;
    else if (doing != Doing::Raising && doing != Doing::Raised && !caught.on) idle_ += dt;      // (With his blade in the other man he does not rest.)
    if (idle_ > 1.2) flurry = 0, hasty = 0;
    fouled_ago_ += dt;
    wrests = max2(0, wrests - dt);
    if (floored()) { gets_up(w, o, him); return; }
    // Down on his knee he takes up a handful of dust.
    scoops_ = o.kneel && foul == Foul::None ? scoops_ + dt : 0;
    if (scoops_ > 0.70 && dust == 0) dust = 1;
    heat = ex.heat();
    if (o.skip != skipped_) {
        skipped_ = o.skip;
        skip_for_ = timing::keep;
        skip_press_ = pressed;
    }
    if (skip_for_ > 0) {
        skip_for_ -= dt;
        if (skip(w, o)) skip_for_ = 0;
        else if (skip_for_ <= 0 && o.press == pressed && told_ == 0) { refused = Refused::Busy; refused_at = w.tick; no_skip = true; }
    }
    winds(o, w.tick, dt);
    try_foul(w, o, him, was);
    if (takes_up_) {
        takes_up_ = false;
        if (o.act == Act::Parry && o.hold && told_ == 0) { told_ = o.press; told_for_ = 0; told_to_ward_ = true; }
    }
    // (A cut goes where his hand was as the button came up, wherever it goes afterwards.)
    if (o.hold || held_ || o.press != pressed) ring_ = o.ring;
    held_ = o.hold;
    if (o.press != pressed) {
        pressed = o.press;
        told_ = 0;
        begin(w, o, false, ex, him.h);
    } else if (told_ == o.press && told_ != 0) {
        told_for_ = o.hold ? 0 : told_for_ + dt;     // (So long from when he let it go.)
        if (o.act == Act::None || (!o.hold && told_for_ > (o.act == Act::Parry ? timing::keep_parry : timing::keep))) {
            // Too late for it now.
            if (o.act != Act::None) { refused = Refused::Busy; refused_at = w.tick; no_skip = false; }
            told_ = 0;
        } else begin(w, o, true, ex, him.h);
    }
    // While he keeps his cut drawn back, or his parry, he may take it round with him, as fast as an arm goes: it is seen going.
    // (Farther than so much at once it is another: that he has to be told anew.)
    if ((o.hold || doing == Doing::Raising) && o.press == pressed && o.way >= 0 && cut != Cut::Thrust && o.cut != Cut::Thrust &&
        ((act == Act::Cut && o.act == Act::Cut && (doing == Doing::Raising || doing == Doing::Raised)) || (doing == Doing::Parrying && o.act == Act::Parry))) {
        const double to = wrap_angle(o.from() - way), most = (doing == Doing::Parrying ? 5.5 : 3.2) * dt;
        if (absd(to) < (doing == Doing::Parrying ? 0.75 : 1.10)) { way = turn_whole(way + clamp(to, -most, most)); cut = cut_of(way); }
    }
    const Drawn& d = drawn(sword);
    Wish in;
    in.armed = has_;
    in.kind = sword;

    // ---- Where he goes. ----
    const bool at_it = doing == Doing::Striking || doing == Doing::Lunging;
    const Limbs limbs_ = limbs();
    // (It is his legs that turn him.)
    faces = wrap_angle(faces + clamp(o.turn, -1, 1) * (at_it ? 1.2 : 3.4) * limbs_.turns(o.turn) * dt);
    in.limbs = limbs_;
    in.face = faces;
    double speed = hurting::steps[is_hurt(Where::Legs)] * (0.85 + 0.15 * h.vigor) * trauma.toll().pace;
    if (doing == Doing::Parrying) speed *= 0.6;
    else if (doing == Doing::Raising || doing == Doing::Raised) speed *= 0.92;
    else if (at_it) speed *= doing == Doing::Lunging ? 0 : 0.45;
    else if (doing == Doing::Hurt || doing == Doing::Beaten) speed *= 0.25;
    if (hobbled > 0) speed *= 0.35;
    if (o.crouch) speed *= 0.6;
    if (o.kneel) speed = 0;
    if (rise > 0) speed = (rise < 5 ? 0.45 : 0.72) * hurting::steps[is_hurt(Where::Legs)];     // (Getting up he goes on a knee and a foot, and then bent.)
    // (Aslant he is no faster than straight.)
    const double both = max2(1, dsqrt(sqr(clamp(o.fwd, -1, 1)) + sqr(clamp(o.side, -1, 1))));
    const double fwd = clamp(o.fwd, -1, 1) / both, side = clamp(o.side, -1, 1) / both;
    in.move = rotate(yaw_q(p.yaw), V3{side * 1.55, 0, -(fwd > 0 ? fwd * Performer::top_speed : fwd * 1.65)}) * speed;
    // Never into the other man, nor into the wall.
    {
        const V3 to = flat(was.root - p.root);
        const double far = len(to);
        if (far < 0.95 && far > 1e-6 && !him.flesh.dead) {
            const V3 n = to / far;
            const double toward = dot(in.move, n);
            if (toward > 0) in.move -= n * (toward * clamp((0.95 - far) / 0.15, 0, 1));
            if (far < 0.75) in.move -= n * ((0.75 - far) * 6);
        }
        const double springs = hurting::springs[is_hurt(Where::Legs)];
        // A lunge carries him forward, whatever he was told.
        if (doing == Doing::Lunging && progress > 0.16 && progress < 0.72 && far > 0.95) in.move = rotate(yaw_q(p.yaw), {0, 0, (-3.4 - 1.4 * charge - (running ? 1.6 : 0)) * (hobbled > 0 ? 0.45 : 1) * springs});
        // And so does an attack, as far as it is made to.
        if (const Technique* q = technique(); q && doing == Doing::Striking) {
            if (progress < swing.meets && far > 1.0) in.move += rotate(yaw_q(p.yaw), {0, 0, -q->carries / max2(lands, 0.05) * (hobbled > 0 ? 0.3 : 1) * springs});
            in.brisk = 45;
        }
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
        // In an exchange their feet go with it: he who answers comes in to where it reaches, the other gives way.
        if (!him.flesh.dead && len2(to) > 1e-6) {
            const V3 n = to / far;
            // (Not if he is told to go back, nor for longer than his turn lasts.)
            const bool raises = (doing == Doing::Raising || (doing == Doing::Raised && t < 0.35)) && !o.kneel && o.fwd > -0.99;
            if (answering && raises) in.move = in.move * 0.3 + n * (clamp((far - step_to) * 8, 0, 2.4) * hurting::steps[is_hurt(Where::Legs)] + clamp(dot(was.vel, n), 0, 0.8));
            else if ((doing == Doing::Beaten || (doing == Doing::Parrying && owed_ > 0)) && ex.turns > 0 && was.open_for + (was.answering ? 1 : 0) > 0) in.move = in.move * 0.5 - n * 0.55;
        }
        body_for_foul(w, him, was, in);
        body_fouled(dt, in);
        press_wound(w, in);
        // Pushed, he goes where he is pushed.
        if (shoved_for_ > 0) {
            shoved_for_ -= dt;
            in.move = shoved_ * (0.15 + 0.85 * clamp(shoved_for_ / shoved_all_, 0, 1)) + in.move * 0.2;
            in.brisk = 70;
        }
        // Struck with the point he goes back off it.
        if (slides_for_ > 0) {
            slides_for_ = max2(0, slides_for_ - dt);
            in.move = slides_ * (smoothstep(1.6 * slides_for_ / slides_all_) * smoothstep((slides_all_ - slides_for_) / 0.10)) + in.move * 0.3;
            in.brisk = max2(in.brisk, 45);
        }
        // His own weight takes him along, where his legs do not hold it.
        if (p.footing.unsteady() > 0) in.move = in.move * (1 - 0.45 * p.footing.unsteady()) + p.footing.staggers();
        stay_in_yard(in.move, p.root, w.params.yard);
    }
    // And now and then a hurt leg gives under him altogether.
    const bool stands = doing == Doing::Guarding || doing == Doing::Recovering || doing == Doing::Parrying || doing == Doing::Hurt || doing == Doing::Beaten || doing == Doing::Unarmed;
    if (stands && (rise == 0 || rise >= 5) && p.footing.gives(trauma.toll().bears < 0.55 ? 1.6 : 4)) { rise = 4; p.buckles(1.5); }
    {
        // How steady he is: he loses it at once and has it again by and by.
        double be = doing == Doing::Skipping || shoved_for_ > 0 ? 0 : blind > 0 || hobbled > 0.5 ? 0.25 : doing == Doing::Hurt || doing == Doing::Beaten ? 0.3 : 1 - 0.55 * min2(1, len(p.vel) / Performer::top_speed);
        be *= 1 - 0.6 * p.footing.unsteady();
        steady = be < steady ? max2(be, steady - dt / 0.08) : min2(be, steady + dt / 0.35);
    }
    in.lean = clamp(o.lean, -1, 1);
    in.crouch = o.crouch ? 1 : 0;
    in.kneel = o.kneel;
    in.lame = lame;
    if (rise > 0) {
        // A knee on the floor yet; then both feet under him, and he comes up.
        in.kneel = rise < 4.9;
        in.crouch = rise < 5 ? 0.3 : 0.9 * (1 - smoothstep((rise - 5.2) / 0.8));
        if (doing != Doing::TakingUp) in.bow += 0.80 * (1 - 0.15 * clamp(rise - 4, 0, 1)) * (1 - smoothstep((rise - 5.3) / 0.7));
        rises(o, dt);
    }

    // ---- Without his sword. ----
    if (!has_) {
        const bool wants = o.act == Act::TakeUp && o.hold && numb <= 0 && doing != Doing::Hurt && doing != Doing::Beaten;
        if (doing != Doing::TakingUp && doing != Doing::Unarmed && !((doing == Doing::Hurt || doing == Doing::Beaten || doing == Doing::Skipping) && t < takes)) go(Doing::Unarmed, 1);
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
                bears(in, dt);
            p.step(w, h, weapon, in);
            return;
        }
        in.armed = true;
        in.arm = p.told();
        bears(in, dt);
        p.step(w, h, weapon, in);
        return;
    }

    // ---- With it. ----
    {
        // The point goes where he is told, after it and not with it.
        V3 to = o.points ? V3{clamp(o.x, -tip_wide, tip_wide), clamp(o.y, tip_low, tip_high), 0} : place_of(o.guard);
        // (On his knee he keeps it up: there is not much room under it.)
        if (rise > 0) to.y = max2(to.y, lerp(0.25, -0.5, clamp((rise - 4.6) / 1.2, 0, 1)));
        const double k = 15 / pace() * (0.70 + 0.30 * steady);
        point_v_ += ((to - point_) * k - point_v_ * 2) * k * dt;
        point_v_ = clamp_len(point_v_, 6.5);
        point_ += point_v_ * dt;
        guard = guard_at(point_.x, point_.y);
        if (doing == Doing::Guarding) {
            // (Not while something holds it elsewhere, or he holds it back himself: the two would chase each other.)
            const V3 really = p.tip(w, weapon, sword);
            const double minds = held_off ? 0 : 1 - smoothstep(close / 0.04);
            astray_ = clamp_len(astray_ + V3{point_.x - really.x, point_.y - really.y, 0} * (6 * dt * minds), 0.75);
            if (minds < 1) astray_ = astray_ * dexp(-3 * (1 - minds) * dt);
            auto whole = [](double x) { return static_cast<double>(static_cast<long long>(x * 1e5 + (x < 0 ? -0.5 : 0.5))) * 1e-5; };
            astray_ = {whole(astray_.x), whole(astray_.y), whole(astray_.z)};
        }
        // (A head that swims lets the point wander; a hurt arm lets it sink, however he would have it.)
        const double swims = ails_[static_cast<int>(Where::Brow)], sinks = max2(ails_[static_cast<int>(Where::SwordArm)], trauma.toll().droop * masters_);
        coiled_ += clamp((coil >= 0 && doing != Doing::Parrying ? smoothstep(coil / timing::ripe) : 0) - coiled_, -dt / 0.18, dt / 0.18);
        if (sinks > 0) astray_ = astray_ * dexp(-3 * dt);
        rest_ = mix(d.point_at(point_.x + astray_.x + 0.16 * swims * dsin(0.8 * breath_), point_.y + astray_.y + 0.12 * swims * dsin(1.1 * breath_ + 1)), d.lowered, 0.42 * sinks);
        if (coiled_ > 0) rest_ = mix(rest_, d.thrust(0, 0, true).ready(), 0.9 * coiled_);
        // (Close to the other man he holds it back: his point is before him, and not in him.)
        close += clamp((min2(0.60, reaches_into(rest_, him)) - close) * 10, -0.7, 1.8) * dt;
        if (close > 0.003) rest_ = back_from(rest_, close);
    }
    const ArmPose& rest = rest_;
    if (doing == Doing::Striking || doing == Doing::Lunging) progress = clamp(t / run_, 0, 1);
    aim(w, o, him.h);
    if (doing != Doing::Raising && doing != Doing::Raised) carried_ = {};
    auto carried_so = [&](const Carriage& c) { carried_ = c; in.reach = c.reach; in.bow = c.bow; in.roll = c.roll; in.sink = c.sink; };
    const double u = clamp(t / takes, 0, 1);
    switch (doing) {
        case Doing::Raising: {
            // Drawn back quickly and far, and held there a moment before it comes.
            // (An answer he does not hold: it goes round and comes.)
            const double held = over_ ? timing::loaded_over : answering ? 0.05 : timing::loaded;
            // (His arm is under way as soon as he is told.)
            const double goes = clamp(u / (1 - held), 0, 1), up = over_ || answering ? smoothstep(goes) : 0.5 * smoothstep(goes) + 0.5 * (1 - sqr(1 - goes));
            up_.arm[up_.n - 1] = swing.ready();
            in.arm = up_.n == 2 ? mix(from, swing.ready(), up) : over_ ? up_.at(up) : answering ? up_.at(0.95 * lerp(smoothstep(u), u, 0.55)) : up_.at(clamp(u / (1 - held), 0, 1));
            // (His whole body goes to the side it comes from; and held there he does not stand still, but winds himself up.)
            const double winds = 0.25 * smoothstep((u - (1 - held)) / held);
            carried_so(mix(carried_from_, swing.carriage(0), up * (1 + winds)));
            in.press = -(0.7 + winds) * up;
            in.sights = act == Act::Cut ? 0 : smoothstep(u / 0.45);
            if (o.act == Act::None) { wind = max2(0, wind - 0.07); go(Doing::Recovering, 0.22); in.arm = from; break; }  // Told to leave it: that costs breath too.
            if (t >= takes) { go(Doing::Raised, 1); from = in.arm; }
            if (doing != Doing::Raised) break;
            [[fallthrough]];
        }
        case Doing::Raised: {
            in.arm = answering ? mix(from, swing.ready(), smoothstep(t / 0.12)) : swing.ready();
            carried_so(mix(Carriage{}, swing.carriage(0), 1.25));
            in.press = -0.95;
            in.sights = act == Act::Cut ? 0 : 1;
            // Kept back, he gathers himself: more goes into it, and it shows.
            in.crouch = max2(in.crouch, 0.45 * charge);
            // (Left too long, he has to put it down: his breath is gone.)
            if (o.act == Act::None || (o.hold && wind < 0.06)) { wind = max2(0, wind - 0.07); go(Doing::Recovering, 0.22); in.arm = from; break; }
            // (A thrust or a lunge has what was gathered for it: kept back it gets no better.)
            if (o.hold) {
                const double most = hurting::gathers[is_hurt(Where::SwordArm)];
                if (act == Act::Cut) charge = min2(most, charge + dt / timing::charge);
                wind -= (charge < most && act == Act::Cut ? 0.10 : 0.24) * dt;
            } else {
                if (act == Act::Cut && charge > 0.9) strong = true;
                const bool lunge = act == Act::Lunge;
                cut_error = act == Act::Cut ? len(told(o).offset(cut, way, false)) : 0;
                run_ = runs();
                settle();
                at_unarmed_ = !was.armed && !was.just_disarmed;
                at_fallen_ = was.floored;
                wind -= (lunge ? 0.15 + 0.07 * charge : act == Act::Thrust ? 0.09 : strong ? 0.20 : 0.11) * (0.8 + 0.2 * weight(sword)) * dear() * (answering ? timing::dances : 1) * (1 + 0.9 * hasty);
                flurry = answering ? 0 : hasty > 0.05 ? flurry + 1 : 1;
                idle_ = 0;
                go(lunge ? Doing::Lunging : Doing::Striking, run_);
                if (answering) from = in.arm;
                progress = 0;
            }
            break;
        }
        case Doing::Lunging:
        case Doing::Striking: {
            const bool out = doing == Doing::Lunging;
            in.arm = swing.at(progress);
            // (Out of an answer it comes without a stop.)
            if (answering && progress < 0.32) in.arm = mix(in.arm, from, sqr(1 - progress / 0.32));
            // (For a cut the body goes before the arm; for the point the arm goes first.)
            carried_so(swing.carriage(with_point() ? progress : min2(1, max2(progress, t / takes) + 0.12)));
            in.reach *= 0.3 + 0.7 * hurting::springs[is_hurt(Where::Legs)];
            in.press = 1;
            if (u >= 1) {
                const bool met_nothing = !spent;
                const Technique* q = technique();
                go(Doing::Recovering, (out ? timing::recover_lunge * (running ? 1.6 : 1) : (q ? q->recover : timing::recover) * (strong ? timing::recover_strong : 1)) * (met_nothing ? timing::missed : 1) * pace());
                if (met_nothing) exposed_ = running ? timing::exposed_running : timing::exposed;
            }
            break;
        }
        case Doing::Parrying:
            // Reach after a misplaced cursor instead of showing a perfect guard on a miss.
            if (o.cursor) {
                const double drift = smoothstep((len(o.offset(cut, way, true)) - 0.15) / 0.60);
                parry_drift_ = lerp(parry_drift_, drift, min2(1, dt * 20));
            }
            // (He looks for the blade only if he wards what comes: the other way he is where he thought it would be.)
            in.arm = wards(was.comes, him, ways_covered(cut, way, was.cut, was.way) && o.covers(was.cut, was.way), dt);
            in.press = 0.15;
            if (o.hold && o.act == Act::Parry && owed_ <= 0) wind -= 0.06 * dt;
            if (t > timing::parry_least && (!(o.act == Act::Parry && o.hold) || (wind < 0.03 && owed_ <= 0))) {
                go(Doing::Recovering, timing::parry_after * pace());
                flow_.begin(sword, in.arm, rest, takes);
            }
            break;
        case Doing::Beaten: {
            const double first = min2(0.12 / takes, 0.4);
            if (beaten_down_) in.arm = u < first ? mix(from, via, smoothstep(u / first)) : mix(via, rest, smoothstep((u - first) / (1 - first)));
            else in.arm = flow_.on() ? flow_.step(rest, dt) : rest;
            in.press = -0.8 * (1 - smoothstep(u));
            if (t >= takes) go(Doing::Guarding, 0.12);
            break;
        }
        case Doing::Hurt:
            in.arm = flow_.on() ? flow_.step(rest, dt) : mix(from, rest, smoothstep(u) * 0.8);
            in.press = -0.7 * (1 - smoothstep(u));
            if (t >= takes) go(Doing::Guarding, 0.16);
            break;
        case Doing::Skipping:
            in.arm = mix(from, rest, smoothstep(u));
            if (t >= takes) go(Doing::Recovering, timing::landing);
            break;
        case Doing::Recovering:
            // (Out of a lunge the foot comes back with the arm.)
            in.arm = flow_.on() ? flow_.step(rest, dt) : mix(from, rest, smoothstep(u));
            if (foul == Foul::Hilt) {
                flow_.stop();
                // His hilt goes into the other man's face, and comes back.
                const double there = foul_def(foul).touches;
                in.arm = foul_t < there ? mix(from, d.hilt, smoothstep(foul_t / there)) : mix(d.hilt, rest, smoothstep((foul_t - there) / max2(foul_lasts - there, 0.1)));
                in.press = 1;
                in.reach = 0.45 * smoothstep(foul_t / there);
            }
            if (t >= takes) go(Doing::Guarding, 0.12);
            break;
        default: {
            // On guard: from one to another as he chooses, never still quite.
            doing = Doing::Guarding;
            const ArmPose now = p.told();
            const double k = 1 - dexp(-30 / pace() * dt);
            in.arm = flow_.on() ? flow_.step(rest, dt) : mix(now, rest, k);
            // (Held on the side it comes from, his sword is not only there: it goes to meet it.)
            // (From a side, that is. A point he has to see coming, and parry.)
            const bool meets = was.comes.on && was.cut != Cut::Thrust && guard_covers(guard, was.cut) && o.covers(was.cut, was.way);
            if (flow_.on()) finds_ = 0, founds_ = false;
            else if (meets || finds_ > 1e-4) in.arm = wards(was.comes, him, meets, dt);
        }
    }
    if (coiled_ > 0) {
        // Back, down and coiled.
        const double k = coiled_;
        in.press = min2(in.press, -0.9 * k);
        in.bow -= 0.16 * k;
        in.crouch = max2(in.crouch, 0.40 * k);
        in.sink += 0.03 * k;
        in.sights = max2(in.sights, 0.8 * k);
        if (coil >= 0 && coil < 0.20 && doing != Doing::Parrying) in.move -= rotate(yaw_q(p.yaw), V3{0, 0, -1}) * (0.9 * dsin(pi * coil / 0.20));
    }
    if (carries_on_ && doing == Doing::Raising && t < 0.10)
        for (int k = 0; k < 4; ++k) in.arm.a[k] += lets_[k] * ((t + dt) * sqr(1 - t / 0.10));
    // (Stopped or struck, his arm does not come away from one tick to the next: what it had of speed dies away, his sword's with it.)
    if ((doing == Doing::Beaten || doing == Doing::Hurt) && t < stops_in) {
        const ArmPose was_ = p.told();
        if (t < 1.5 * dt) {
            for (int k = 0; k < 4; ++k) lets_[k] = flow_.goes(k) - (in.arm.a[k] - was_.a[k]) / dt;
            lets_[4] = flow_.goes(4) - V3{in.arm.turn - was_.turn, in.arm.tip - was_.tip, in.arm.roll - was_.roll} / dt;
        }
        const double on = t * sqr(1 - t / stops_in);
        for (int k = 0; k < 4; ++k) in.arm.a[k] += lets_[k] * on;
        in.arm.turn += lets_[4].x * on; in.arm.tip += lets_[4].y * on; in.arm.roll += lets_[4].z * on;
    }
    sword_for_foul(in);
    holds_on(w, him, in);
    bears(in, dt);
    p.step(w, h, weapon, in);
}

// His sword is in the other man: then the wound has as much to say about where it is as he has.
void Combatant::holds_on(const World& w, const Combatant& him, Wish& in) {
    if (!has_ || flesh.out) { caught = Caught{}; return; }
    if (caught.on) {
        in.arm = drags(w, him, in.arm);
        // (It is work to have it out again.)
        if (!him.flesh.out) wind = max2(min2(wind, 0.15), wind - 0.45 * w.params.dt);
        // (He goes no farther onto him than his blade does.)
        // (As he stood in the last tick: what he does in this one depends on who is asked first.)
        const V3 on = normalize(flat(him.h.b(Pelvis).x - h.b(Pelvis).x));
        in.move -= on * max2(0, dot(in.move, on));
        in.brisk = 30;
    }
    else if (caught.eases > 0) {
        // (Out again, he takes it back to what he is at.)
        caught.eases = max2(0, caught.eases - w.params.dt / 0.16);
        if (!flow_.on()) in.arm = mix(in.arm, p.told(), 0.94 * smoothstep(caught.eases));
    }
}

void Combatant::after(World& w) {
    blind = flesh.out ? 0 : max2(0, blind - w.params.dt);
    hobbled = max2(0, hobbled - w.params.dt);
    const bool was = flesh.out;
    flesh.live(h, w.tick, w.params.dt);
    if (flesh.out) {
        if (!was || p.on) {
            // He is let go, and falls.
            presses = -1;
            on_it = false;
            for (auto& q : flesh.wounds) q.leaks = 1;
            p.let_go(w, h, weapon);
            rise = 0;
            h.clings = false;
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
    wind = clamp(wind + w.params.dt * (shaken > 0 ? 0 : quiet ? 0.17 : doing == Doing::Raised || doing == Doing::Raising ? 0 : 0.07) * (0.6 + 0.4 * h.vigor) * hurting::breathes[is_hurt(Where::Chest)], 0, 0.5 + 0.5 * h.vigor);
}

// ---- The computer's judgement. ------------------------------------------------

double Mind::wards_much() const {
    const int all = warded_ + told_him_;
    return all < 3 ? 0 : clamp((static_cast<double>(warded_) / all - 0.45) / 0.35, 0, 1);
}

Order Mind::think(const World& w, const Combatant& me, const Combatant& him, long tick, const Exchange& ex) {
    // He sees the other as he was a moment ago.
    Seen& s = seen_[tick % 96];
    s = {him.p.root, him.p.vel, him.doing, him.cut, him.way, him.act, him.guard, him.strong, him.armed(), him.pressed, him.t, him.takes};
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
    // How long he keeps a stroke drawn back before he lets it go: never the same.
    auto waits = [&] { return level == 0 ? rng.range(0.15, 0.55) : level == 1 ? rng.range(0.03, 0.34) : rng.range(0, 0.30); };
    order.kneel = order.crouch = false;
    if (me.floored()) {
        // Up, and away from him meanwhile; for his sword, if he has lost it.
        means_ = feints_ = false;
        parry_at_ = skip_at_ = -1;
        order.act = me.armed() ? Act::None : Act::TakeUp;
        order.hold = !me.armed();
        order.winds = false;
        order.fwd = -1;
        order.side = 0;
        next_ = tick + 60;
        was_ = me.doing;
        return order;
    }
    if (!me.armed()) {
        order.act = Act::TakeUp;
        order.hold = true;
        order.fwd = order.side = order.turn = 0;
        // (Not with the other man's point at his back.)
        means_ = false;
        return order;
    }
    if (order.act == Act::TakeUp) { order.act = Act::None; order.hold = false; }

    const School& art = school(me.sword);
    const double longer = sword_def(me.sword).blade - 0.93;
    const double thrusts_at = 1.88 + longer, lunges_at = 2.35 + longer;
    auto attacks_at = [&](Cut c) { return art.line[c == Cut::Thrust ? 0 : static_cast<int>(c)].far + 0.10; };   // (There is no seventh.)
    const double shorter = 0.25 * (1 - hurting::springs[me.is_hurt(Where::Legs)]);     // (He knows what his legs still do.)
    const double cuts_at = attacks_at(order.cut == Cut::Thrust ? Cut::Down : order.cut);
    if (tick < 2) next_ = static_cast<long>(rng.range(130, 330));   // They take each other's measure first.
    if (tick >= until_) {
        want_ = lunges_at + rng.range(-0.15, 0.25);
        round_ = rng.range(0, 1) < 0.35 ? 0 : (rng.range(0, 1) < 0.5 ? -1 : 1) * rng.range(0.3, 0.8);
        until_ = tick + static_cast<long>(rng.range(150, 420));
    }
    if (me.doing == Doing::Beaten && was_ != Doing::Beaten && me.takes <= timing::blocked + 1e-9) ++stopped_;
    if (me.doing == Doing::Hurt || him.doing == Doing::Hurt) stopped_ = 0;
    if (me.doing == Doing::Beaten && was_ != Doing::Beaten && me.takes > timing::blocked + 1e-9) ++warded_;
    if (him.doing == Doing::Hurt && !hurt_him_) ++told_him_;
    hurt_him_ = him.doing == Doing::Hurt;
    // (His sword was in the other man: when he has it out again he stands off, and looks what he has done.)
    if (me.caught.on && !means_) {
        static constexpr int looks[3] = {150, 85, 45};
        next_ = std::max(next_, tick + looks[level]);
        want_ = lunges_at + 0.15;
        until_ = std::max(until_, tick + looks[level]);
    }
    was_ = me.doing;
    const bool busy = me.doing != Doing::Guarding && me.doing != Doing::Recovering;
    // What comes from the side of an eye with blood in it he sees late and badly.
    const bool from_right = o.cut == Cut::LeftDown || o.cut == Cut::LeftLevel, from_left = o.cut == Cut::RightDown || o.cut == Cut::RightLevel;
    const int dark = o.act == Act::Cut && (me.eye ? from_left : from_right) ? me.is_hurt(Where::Brow) : 0;
    const bool attacks = (o.doing == Doing::Raising || o.doing == Doing::Raised || o.doing == Doing::Striking || o.doing == Doing::Lunging) && o.armed && far < lunges_at + 0.25;

    // (Beaten back or struck himself, he looks to his guard first: it comes as soon as he can.)
    const bool reels = me.doing == Doing::Beaten || me.doing == Doing::Hurt;
    // What is shown him again and again and never comes he answers less and less.
    if (o.doing == Doing::Raising || o.doing == Doing::Raised) shown_ = o.pressed;
    else if (shown_ >= 0) {
        if (o.doing == Doing::Striking || o.doing == Doing::Lunging) empty_ = 0;
        else if (o.doing == Doing::Recovering || o.doing == Doing::Guarding) ++empty_;
        shown_ = -1;
    }
    // (Who has had the point in his face keeps his sword before it from then on.)
    if (me.faced > 0 && level > 0) order.guard = Guard::High;
    // (Whatever he meant to show or gather for is over when he is stopped.)
    if (reels) feints_ = false;
    // His stroke is seen coming: it is met, or he gives ground, or he misses it.
    // (Shown another while he parries the first, he may still go over to it. And what is kept raised he looks at once more.)
    const bool parries = me.doing == Doing::Parrying;
    const bool afresh = o.pressed != answered_ && (!busy || me.doing == Doing::Raising || parries || reels);
    const bool once_more = o.pressed == answered_ && o.pressed != twice_ && o.doing == Doing::Raised && o.t > 0.30 && parry_at_ < 0 && !parries && (!busy || me.doing == Doing::Raising);
    if (attacks && (afresh || once_more)) {
        if (once_more) twice_ = o.pressed;
        answered_ = o.pressed;
        // (One who has little else he comes to know.)
        double habit = 0;
        if (afresh) {
            const int sort = o.act == Act::Cut ? static_cast<int>(o.cut) : 6;
            if (known_all_ >= 3) habit = clamp((static_cast<double>(known_[sort]) / known_all_ - 0.35) / 0.40, 0, 1);
            ++known_[sort];
            ++known_all_;
        }
        // (What comes slowly, from a hurt arm, is the more easily met.)
        // In an exchange it is his turn to parry, and he does; but the quicker it goes, the sooner he is wrong or late.
        const double turn = max2(0, ex.turns - 1);
        const double hurried = min2(level == 0 ? 0.55 : level == 1 ? 0.92 + 0.04 * habit : 0.95 + 0.04 * habit, (level == 0 ? 0.62 - 0.08 * turn : level == 1 ? 0.95 - 0.035 * turn : 0.975 - 0.022 * turn) + 0.10 * level * habit) * (him.sharp && him.open_for > 0 ? 0.42 + 0.35 * habit : 1);
        const double calm = min2(0.96, (level == 0 ? 0.30 : level == 1 ? 0.52 : 0.74) + 0.09 * level * him.same + 0.22 * level * habit + 0.5 * (him.slowed_by() - 1));
        const double roll = rng.range(0, 1), meets = (reels || (me.reels() && ex.turns > 0) ? max2(0.1, hurried) : calm) * (parries ? (ex.turns > 0 ? 0.85 : 0.75) : 1) * (empty_ > 1 ? 1.0 / empty_ : 1) * (me.blind > 0 ? 0.55 : 1);
        // (Who has had the point in his face once looks to it.)
        const bool minds_it = me.faced > 0 && o.act != Act::Cut && !reels && level > 0;
        if (roll < (minds_it ? max2(meets, 0.78 + 0.08 * level) : meets)) {
            parry_ = o.act == Act::Cut ? o.cut : Cut::Thrust;
            // The apprentice often reads it wrong.
            if (rng.range(0, 1) < (me.blind > 0 ? 0.30 : level == 0 ? 0.30 : level == 1 ? 0.12 : 0.03) + hurting::misreads[dark]) parry_ = static_cast<Cut>(static_cast<int>(rng.range(0, 6.99)));
            means_ = false;
            // He knows by now about when it can land at the soonest. Mostly he is safe rather than exact;
            // now and then he trusts himself to parry just as it comes.
            double lands = o.doing == Doing::Raising ? o.takes - o.t + 0.15 - late / 240.0 : 0;
            const bool exact = rng.range(0, 1) < (level == 0 ? 0.08 : level == 1 ? 0.20 : 0.42);
            const double early = exact ? rng.range(0.07, 0.12) : rng.range(0.16, 0.30);
            // (Against all a man has, one who is good enough will now and then wait longer than is safe, to have the sword out of his hand.)
            const bool twists = level > 0 && !reels && (o.strong || (o.act == Act::Lunge && him.charge > 0.9)) && rng.range(0, 1) < (level == 1 ? 0.05 : 0.15);
            // (Thrown back from his own stroke he seldom chooses his moment: as soon as he can. But what he has seen coming each time he meets exactly.)
            const bool dares = reels && !me.guesses && rng.range(0, 1) < (0.05 + 0.40 * habit) * level;
            const double comes = o.takes - o.t + him.lands - late / 240.0 - rng.range(0.05, 0.11);
            parry_at_ = tick + static_cast<long>(((dares ? max2(0, comes) : reels ? 0 : max2(0, lands - (twists ? rng.range(0.02, 0.075) : early))) + hurting::sees_late[dark]) * 240);
        } else if (rng.range(0, 1) < (level == 0 ? 0.15 : level == 1 ? 0.45 : 0.70) && me.wind > 0.35 && me.skipped > timing::skip_again) {
            // Out of it with a skip: back from a cut, aside from a thrust, just before it lands.
            const double lands = o.doing == Doing::Raising ? o.takes - o.t + 0.15 - late / 240.0 : 0;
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
    if (me.open_for > 0 || me.answering) skip_at_ = -1;      // (It is his turn.)
    if (skip_at_ >= 0 && tick >= skip_at_) {
        skip_at_ = -1;
        order.skip_x = skip_x_;
        order.skip_y = skip_y_;
        ++order.skip;
        // The other has struck at nothing: now it is his turn.
        next_ = tick + 70;
    }
    // While the other keeps his cut raised, he keeps his parry.
    if (order.act == Act::Parry && (o.doing == Doing::Raised || o.doing == Doing::Raising) && o.pressed == answered_ && far < lunges_at + 0.25) parry_till_ = tick + 60 > parry_till_ ? tick + 60 : parry_till_;
    if (parry_at_ >= 0 && tick >= parry_at_) {
        parry_at_ = -1;
        feints_ = false;
        order.act = Act::Parry;
        order.cut = parry_;
        order.hold = true;
        ++order.press;
        parry_till_ = tick + (reels ? 170 : 84);
    }
    if (order.act == Act::Parry && (tick >= parry_till_ || me.open_for > 0)) {
        const bool met = me.open_for > 0;
        order.hold = false;
        order.act = Act::None;
        // Having met it, he strikes back at once if he is any good.
        if (met && rng.range(0, 1) < (level == 0 ? 0.70 : level == 1 ? 0.95 : 0.99)) {
            order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 5.99)));
            // (Thrown back he is a little farther off than his feet.)
            // (His feet bring him in: a lunge only from farther off than they can.)
            order.act = far < attacks_at(order.cut) + 0.30 && rng.range(0, 1) < 0.80 ? Act::Cut : Act::Thrust;
            // (All he has he puts into it only against a man who can do nothing.)
            const bool open = him.doing == Doing::Beaten && him.wards_part() < 0.3;
            order.strong = level > 0 && open && rng.range(0, 1) < 0.25;
            order.hold = true;
            // An answer comes at once; but the better he is, the oftener he shows one side first to a man who will throw up a hurried parry.
            feints_ = order.act == Act::Cut && rng.range(0, 1) < (0.08 + 0.09 * wards_much()) * level;
            strike_at_ = feints_ ? tick + static_cast<long>(rng.range(26, 46)) : 0;
            bides_ = 0;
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
                // (A lunge that is parried leaves him open: the better he is, the seldomer he throws one at a man on his guard.)
                plan_ = roll < (helpless ? 0.20 : (0.16 - 0.03 * level) * (1 - 0.5 * level * wards_much())) ? Act::Lunge : roll < 0.38 ? Act::Thrust : Act::Cut;
                order.cut = static_cast<Cut>(static_cast<int>(rng.range(0, 5.99)));
                // (Not the same thing twice: it tires him, and the other expects it.)
                if (level > 0 && plan_ == me.act) plan_ = plan_ == Act::Cut ? plan_ : rng.range(0, 1) < 0.5 ? Act::Cut : plan_ == Act::Lunge ? Act::Thrust : Act::Lunge;
                if (level > 0 && plan_ == Act::Cut && order.cut == me.cut) order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 1 + static_cast<int>(rng.range(0, 3.99))) % 6);
                // A better man does not strike into a standing guard, or strikes through it.
                if (plan_ == Act::Cut && guard_covers(o.guard, order.cut) && rng.range(0, 1) < 0.3 + 0.35 * level) order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 2) % 6);
                order.strong = plan_ == Act::Cut && rng.range(0, 1) < max2(guard_covers(o.guard, order.cut) ? 0.7 : 0.16, 0.3 * level * stopped_) * (helpless ? 1 : 1 - 0.45 * level * wards_much());
                // (Blood in his eye: then from that side.)
                if (plan_ == Act::Cut && him.is_hurt(Where::Brow) > 0 && rng.range(0, 1) < 0.25 * level) order.cut = him.eye ? (rng.range(0, 1) < 0.5 ? Cut::RightDown : Cut::RightLevel) : (rng.range(0, 1) < 0.5 ? Cut::LeftDown : Cut::LeftLevel);
                // (One who parries everything has to be shown something first.)
                if (level > 0 && plan_ != Act::Cut && !helpless && rng.range(0, 1) < 0.35 * level * wards_much()) plan_ = Act::Cut;
                feints_ = plan_ == Act::Cut && level > 0 && rng.range(0, 1) < (0.07 + 0.09 * wards_much()) * level;
                means_ = true;
                meant_at_ = tick;
                given_up_ = tick + 300;
            } else {
                // Between whiles he shifts his guard.
                if (rng.range(0, 1) < 0.35) order.guard = static_cast<Guard>(static_cast<int>(rng.range(0, 4.99)));
                next_ = tick + static_cast<long>(rng.range(30, 110));
            }
        }
        if (means_) {
            // (Going after a man who gives ground, he strikes for where he will be.)
            // (And cannot come up with him, he lunges from where he is.)
            const bool long_enough = level > 0 && tick > meant_at_ + 300 && far < lunges_at + 0.3;
            if (long_enough) { plan_ = Act::Lunge; feints_ = false; order.strong = false; }
            const double flees = long_enough ? 0 : max2(0, dot(him.p.vel, normalize(to)));
            const double need = max2(1.05, (plan_ == Act::Lunge ? lunges_at : plan_ == Act::Thrust ? thrusts_at : attacks_at(order.cut)) - 0.30 * flees - shorter);
            if (far < lunges_at + 0.3 && given_up_ < tick + 60) given_up_ = tick + 60;
            want_ = need - 0.12;
            until_ = tick + 40;
            // (Close to a man who shoves and kicks there is no time for that.)
            if (plan_ != Act::Cut && far < 1.55 && !order.winds) { plan_ = Act::Cut; feints_ = false; }
            // For a lunge he gathers himself on the way in: mostly for the first, now and then for more, seldom for all he has.
            if (plan_ != Act::Lunge || far > need + 0.45) order.winds = false;
            else if (!order.winds) {
                const double how = rng.range(0, 1);
                waits_ = (helpless && how < 0.25 ? timing::second : how < 0.72 ? timing::ripe : how < 0.94 ? timing::second : timing::third) + rng.range(0.02, level == 0 ? 0.25 : 0.10);
                order.winds = me.coil < 0;
                winds_at_ = tick;
            } else if (me.coil < 0 && tick > winds_at_ + 40) order.winds = false;
            // From just out of reach he may come in with a skip, and strike out of it.
            if (level > 0 && plan_ != Act::Cut && far > lunges_at + 0.15 && far < lunges_at + 0.9 && me.wind > 0.55 && me.skipped > 2.5 && rng.range(0, 1) < 0.004 * level) {
                order.skip_x = 0;
                order.skip_y = 1;
                ++order.skip;
                order.act = plan_ = Act::Lunge;
                feints_ = false;
                aims_ = Thorax;
                at_opening_ = rng.range(0, 1) < 0.4 * level;
                spot_ = him.opening_at;
                wide_ = {rng.range(-0.1, 0.1), rng.range(-0.1, 0.1), 0};
                order.hold = false;
                ++order.press;
                means_ = false;
                next_ = tick + static_cast<long>(rng.range(200, 330));
            } else if (far < need && absd(off) < 0.25 && (plan_ != Act::Lunge || (order.winds && me.coil >= waits_))) {
                order.act = plan_;
                {
                    const double where = rng.range(0, 1);
                    aims_ = where < 0.42 ? Thorax : where < 0.70 ? Abdomen : where < 0.80 ? Head : where < 0.92 ? (rng.range(0, 1) < 0.5 ? ThighR : ThighL) : UpperArmR;
                    // (No surer of the exact place than a man would be.)
                    const double loose = level == 0 ? 0.17 : level == 1 ? 0.12 : 0.08;
                    at_opening_ = rng.range(0, 1) < (level == 0 ? 0.15 : level == 1 ? 0.45 : 0.75);
                    spot_ = him.opening_at;
                    wide_ = {rng.range(-loose, loose), rng.range(-loose, loose), 0};
                }
                // He keeps it raised till it is time; shown first on one side, he goes over to the other a moment later.
                order.hold = true;
                strike_at_ = feints_ ? tick + static_cast<long>(rng.range(60, 130)) : 0;
                bides_ = feints_ ? 0 : waits();
                if (order.act != Act::Cut) order.hold = false;
                ++order.press;
                means_ = false;
                next_ = tick + static_cast<long>(rng.range(1, 2.2) * (level == 0 ? 360 : level == 1 ? 240 : 145));
            } else if (tick > given_up_ || spent) {
                means_ = false;
                next_ = tick + 60;
            }
        }
    } else if (feints_ && order.hold && order.act == Act::Cut && tick >= strike_at_) {
        // Shown on one side, it comes from the other.
        order.cut = static_cast<Cut>((static_cast<int>(order.cut) + 3) % 6);
        feints_ = false;
        ++order.press;
    } else if (order.hold && (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) && me.doing == Doing::Raised && !(feints_ && order.act == Act::Cut) && tick >= strike_at_ && me.t >= bides_) {
        order.hold = false;
    } else if (order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) {
        if (me.doing == Doing::Beaten || me.doing == Doing::Hurt) order.hold = false;
        if (me.doing == Doing::Recovering || me.doing == Doing::Beaten || me.doing == Doing::Hurt) { want_ = lunges_at + 0.2; until_ = tick + 90; }
    }
    // Winded, he keeps off a while. Drawing back to strike, he stays where the stroke reaches.
    if (!means_) order.winds = false;
    double want = want_;
    if ((me.doing == Doing::Raising || me.doing == Doing::Raised) && order.act != Act::Parry) want = (order.act == Act::Lunge ? lunges_at - 0.35 : me.act == Act::Lunge ? lunges_at - 0.35 : order.act == Act::Thrust ? thrusts_at - 0.30 : attacks_at(order.cut) - 0.22) - shorter;
    else if (me.wind < 0.3 && !(means_ && order.winds)) want = max2(want, lunges_at + 0.4);
    const double gap = far - want;
    order.fwd = absd(gap) < 0.05 ? 0 : clamp(gap * 4, -1, 1);
    if (means_ && gap > 0) order.fwd = 1;
    order.side = absd(gap) < 0.5 && !means_ ? round_ : 0;
    if (absd(off) > 0.9) order.fwd = min2(order.fwd, 0);
    // (A stroke that is over is no order any more.)
    if ((order.act == Act::Cut || order.act == Act::Thrust || order.act == Act::Lunge) && !order.hold && me.doing == Doing::Guarding && me.pressed == order.press && me.t > 0.1) order.act = Act::None;
    answer_in_kind(w, me, him, tick);
    // From just which way: never quite the same. What he parries he parries as he saw it come, as near as he can tell.
    if (order.press != told_) {
        told_ = order.press;
        const double loose = level == 0 ? 0.34 : level == 1 ? 0.24 : 0.16;
        if (order.act == Act::Cut) order.way = turn_whole(way_of(order.cut) + rng.range(-0.38, 0.38));
        else if (order.act == Act::Parry && order.cut != Cut::Thrust) order.way = turn_whole((order.cut == o.cut && o.act == Act::Cut ? o.way : way_of(order.cut)) + rng.range(-loose, loose));
    }
    return order;
}

// ---- The duel. ------------------------------------------------------------------

void Duel::start(Sword a, Sword b, int level, uint64_t seed, Terms t, Against who) {
    *this = Duel{};
    terms = t;
    w.params.yard = yard;
    man[0].enter(w, 0, {0, 0, 1.6}, 0, a);
    man[1].enter(w, 1, {0, 0, -1.6}, pi, b);
    for (int i = 0; i < 2; ++i) {
        mind[i].level = level;
        mind[i].rng = Rng(seed * 2 + 11 + i);
        minded[i] = i == 1 && who == Against::Computer;
        if (minded[i]) { man[i].tempo = level == 0 ? 1.45 : level == 1 ? 1.28 : 1.15; man[i].turns_in = level == 0 ? 0.82 : level == 1 ? 0.74 : 0.66; }
    }
}

// What a hit with a sword is to the whole of him, for Trauma: three or four good ones bring a man down, two of the hardest, and of
// mere scratches a good many.
static Harm harm_of(const Combatant& A, const Wound& x, int how, double worth) {
    const bool thrust = A.with_point();
    double much = A.act == Act::Lunge ? 0.27 + 0.27 * A.charge : A.strong ? 0.44 : !thrust ? 0.28 : A.act == Act::Cut || A.answering ? 0.25 : 0.165;      // (The quick thrust is shallow.)
    switch (where_of(x.seg)) {
        case Where::Brow: much *= 1.25; break;
        case Where::SwordArm: case Where::LeftArm: case Where::Legs: much *= x.cords ? 0.85 : 0.65; break;
        default: break;
    }
    if (how & Event::Glancing) much *= 0.40;
    much *= 1 - 0.45 * A.hasty;
    return {much * clamp(0.55 + 0.45 * worth, 0.6, 1.5), thrust ? Means::Point : Means::Edge};
}

// As a stick is twisted out of a hand: the force is what he himself put into the stroke, the lever is where the blades cross, and what
// holds is his grip.
bool Duel::wrenched(const Combatant& A, const Combatant& B, const Order& b) const {
    if (!A.strong && !(A.act == Act::Lunge && A.charge > 0.9)) return false;
    if (B.t + max2(0, A.should() - A.t) > timing::wrench || len(b.offset(A.cut, A.way, true)) > timing::wrench_aim) return false;
    double his = 0, own = 0;      // How far along each blade, from the hilt (0) to the point (1).
    blades_apart(w, B, A, &his);
    blades_apart(w, A, B, &own);
    const double grip = A.limbs().s[ArmR] * (0.7 + 0.3 * min2(1, A.wind / 0.5)), turns = B.limbs().s[ArmR];
    return his * (1 - own) * turns > timing::wrench_lever * grip;
}

void Duel::meet() {
    struct { bool flesh = false, steel = false; int seg = 0; V3 at, in, along; double speed = 0; } met[2];
    // (He who wards it on the right side may have his blade on it from the first: then it goes no farther.)
    auto sets_out = [&](int i) {
        const Combatant &A = man[i], &B = man[1 - i];
        return A.swings() || (!A.spent && A.armed() && A.through() >= 0 && A.through() < A.swing.meets && B.armed() && B.doing == Doing::Parrying && B.t > timing::parry_sets && parry_covers(B, A) && order[1 - i].covers(A.cut, A.way));
    };
    const bool tells[2] = {man[0].tells(), man[1].tells()}, swings[2] = {sets_out(0), sets_out(1)};
    auto live = [&](int i) { return tells[i]; };
    for (const auto& e : w.touches)
        for (int i = 0; i < 2; ++i) {
            if (!swings[i]) continue;
            const Combatant &A = man[i], &B = man[1 - i];
            const bool first = e.a == A.weapon;
            if (!first && e.b != A.weapon) continue;
            const Body &W = w.bodies[A.weapon], &O = w.bodies[first ? e.b : e.a];
            const Capsule& c = W.shapes[first ? e.sa : e.sb];
            if (c.half_a <= 0) continue;                       // Only the blade strikes.
            if (O.steel) {
                if (B.armed() && (first ? e.b : e.a) == B.weapon) { met[i].steel = true; if (!met[i].flesh) met[i].at = e.at; }
            } else if (O.owner == 1 - i && !B.flesh.out && live(i) && !met[i].flesh) {
                met[i].flesh = true;
                met[i].seg = O.seg;
                met[i].at = e.at;
                met[i].in = first ? e.n : -e.n;
                met[i].along = rotate(W.q, normalize(c.b - c.a));
                met[i].speed = len(e.speed);
            }
        }
    // Judged both from how things stood, so that neither is before the other.
    const Doing doing[2] = {man[0].doing, man[1].doing};
    auto say = [&](Event::Kind k, int who, const V3& at, double strength) { events.push_back({k, w.tick, who, at, strength, {}}); };
    struct { int what = 0; } fate[2];  // 1 parried, 2 blocked, 3 hits, 4 clash.
    for (int i = 0; i < 2; ++i) {
        if (!swings[i]) continue;
        const Combatant &A = man[i], &B = man[1 - i];
        // (Two blades that pass within a finger's breadth have met: so much they bend, and the arms behind them give. A hand that
        // goes after the other's blade finds it at two.)
        const bool looks = order[1 - i].covers(A.cut, A.way) && (man[1 - i].doing == Doing::Parrying ? parry_covers(B, A) && B.t > timing::parry_sets : man[1 - i].doing == Doing::Guarding && A.cut != Cut::Thrust && guard_covers(B.guard, A.cut));
        double on = 0;
        const double far = B.armed() ? blades_apart(w, A, B, &on) : 9;
        // (And if it is not the blade he finds but the arm behind it, that arm comes no farther either.)
        if (!met[i].steel && (far < (looks ? found : touching) || (looks && bars_arm(w, B, A)))) {
            met[i].steel = true;
            if (!met[i].flesh) met[i].at = (w.bodies[A.weapon].x + w.bodies[B.weapon].x) * 0.5;
        }
        if (!met[i].flesh && !met[i].steel) continue;
        const V3 to = flat(A.p.root - B.p.root);
        const bool faced = dot(normalize(to), rotate(yaw_q(B.p.yaw), {0, 0, -1})) > 0.35;
        const Doing his = doing[1 - i];
        const bool steel = met[i].steel && B.armed();
        // Only steel stops steel. Where his sword is not, the blow goes home, whatever he meant; and where it is it stops what
        // runs onto it, if he meant it or not. But it has to be the right parry to give him his turn.
        // (A parry that has only just been thought of holds no more than his sword did before.)
        if (steel && faced && his == Doing::Parrying && (looks || B.t > timing::parry_sets)) fate[i].what = looks ? 1 : 2;
        else if (steel && live(1 - i)) fate[i].what = met[i].flesh ? 3 : 4;
        // (A sword nobody holds against it gives way, if it is struck on its weak end.)
        else if (steel && faced && (looks || on < 0.55) && (his == Doing::Guarding || his == Doing::Raising || his == Doing::Raised || his == Doing::Recovering)) fate[i].what = 2;
        else if (met[i].flesh) fate[i].what = 3;
    }
    // Two strokes that meet each other stop each other.
    if (fate[0].what == 4 || fate[1].what == 4) {
        if (fate[0].what != 3 && fate[1].what != 3 && live(0) && live(1)) {
            const V3 at = fate[0].what == 4 ? met[0].at : met[1].at, apart = normalize(flat(man[0].p.root - man[1].p.root));
            for (int i = 0; i < 2; ++i) man[i].stop(timing::blocked, apart * (i ? -1.6 : 1.6));
            say(Event::Clash, 0, at, 1.6);
            exchange.blow(w.tick);
            return;
        }
    }
    bool drawn_blood[2] = {false, false};
    for (int i = 0; i < 2; ++i) {
        Combatant &A = man[i], &B = man[1 - i];
        const V3 back = normalize(flat(A.p.root - B.p.root), {0, 0, 1});
        const bool heavy = A.strong || A.act == Act::Lunge;
        if (fate[i].what) exchange.blow(w.tick);
        if (fate[i].what == 1) {
            // Was it an answer, it is the next turn; else the first.
            exchange.turns = A.answering ? exchange.turns + 1 : 1;
            const double beat = exchange.beat() * B.tempo;
            // (What he has seen again and again he meets the more exactly.)
            // (Nor does he meet it exactly who had to guess it.)
            const bool precise = len(order[1 - i].offset(A.cut, A.way, true)) <= 0.22 && (A.cut == Cut::Thrust || ways_apart(A.way, B.way) < 0.35);
            const bool perfect = precise && !plain && !(B.reels() && B.guesses) && B.t + max2(0, A.should() - A.t) <= timing::perfect + B.dulled() + 0.03 * min2(3, A.same);
            const bool takes_it = perfect && wrenched(A, B, order[1 - i]);      // (As the blades meet: a moment later he is thrown back.)
            const double longer = A.running ? 1.3 : 1;      // (Run onto it, he takes longer to come to himself.)
            A.stop((beat + 0.10) * longer, back * 2.4);
            A.guesses = perfect;
            // (A hurt man may begin it the sooner, as his takes the longer: it is there at the same time as another's.)
            A.wards_from(max2(0.05, beat * (perfect ? timing::wards_late : heavy ? timing::wards_heavy : timing::wards_again) - A.dulled()));
            const bool first = exchange.turns == 1;
            // (A parry he was wound up for beats the other's blade away: it takes his breath, but gives no surer hit.)
            if (B.braced) { A.wind = max2(0, A.wind - 0.12); A.shocks(back * 1.2); }
            if (first) A.wind = max2(0, A.wind - timing::parried_costs);
            B.open_for = timing::riposte;
            B.flurry = 0;
            B.takes_blow(exchange.beat(), heavy ? 1.5 : 1);
            B.sharp = perfect;
            if (perfect) B.wrests = timing::seizes;
            // (To take a blow on the blade costs him some breath, too; exactly met, it gives him heart.)
            B.wind = min2(1, max2(0, B.wind + (perfect ? 0.10 : !first || B.braced ? 0 : -timing::parrying_costs * weight(A.sword) * (heavy ? 1.6 : 1))));
            B.shocks(back * -0.7);
            say(Event::Clash, 1 - i, met[i].at, perfect ? 2.6 : 1.9);
            say(perfect ? Event::Perfect : Event::Parried, 1 - i, met[i].at, 1);
            // (Then there is nothing left to tear from him.)
            if (takes_it) B.wrests = 0;
            if (takes_it) A.disarm(w, back + rotate(yaw_q(A.p.yaw), {0.8, 0, 0}));
        } else if (fate[i].what == 2) {
            const bool breaks = A.strong || B.wind < 0.12 || (A.act == Act::Lunge && A.charge > 0.9);
            B.wind = max2(0, B.wind - (breaks ? 0.24 : 0.20) * weight(A.sword));
            B.shaken = timing::shaken;
            say(Event::Clash, 1 - i, met[i].at, breaks ? 2.4 : 1.4);
            if (breaks) {
                // Struck through. Out of breath as well, he cannot hold on to his sword.
                const bool lost = A.strong && B.wind < 0.15;
                B.act = Act::None;
                B.stop(timing::broken, back * -2.6);
                B.beaten_down();
                say(Event::Broken, 1 - i, met[i].at, 1);
                if (lost) B.disarm(w, back * -1.0);
                // (Through, he is quickly ready to go on.)
                A.gather_again();
            } else {
                A.stop(timing::blocked, back * 1.5);
                B.shocks(back * -0.8);
                say(Event::Blocked, 1 - i, met[i].at, 1);
            }
        } else if (fate[i].what == 3) {
            const bool thrust = A.with_point();
            // How well it was struck.
            int how = 0;
            const V3 line = thrust ? normalize(met[i].along) : normalize(met[i].in);
            // (The arm brings the point within a hand's breadth of where he aimed. How well he aimed is
            // judged by that, not by what the arm made of it.)
            V3 struck = met[i].at;
            {
                const V3 v = A.mark - struck, over = v - line * dot(v, line);
                if (thrust && len(over) < 0.11) struck += over;
            }
            auto beside = [&](const V3& q) { const V3 v = q - struck; return len(v - line * dot(v, line)); };
            if (beside(B.opening) < (thrust ? open_near : open_near_cut)) how |= Event::Open;
            if (thrust) {
                for (int q = 0; q < places; ++q)
                    if (beside(place_on(B.h, q)) < clean_near) how |= Event::Clean;
                // (The six are made to come in aslant, each its own way: that is no fault in them.)
                if (A.act != Act::Cut && !(how & (Event::Clean | Event::Open)) && passes_by(B.h.b(met[i].seg), met[i].at, line)) how |= Event::Glancing;
            }
            // A sweeping blade may still brush him when aimed well past the mark.
            // Judge that cut by the hand at release, not by where the cursor went afterwards.
            if (A.cut_error > 0.55) how = Event::Glancing;
            if (A.running) how |= Event::Running;
            if (doing[1 - i] == Doing::Skipping) how |= Event::Caught;
            double worth = 0.75 + 0.25 * A.steady;
            // A thrust is all in the aim: it is worth little beside the mark, and most upon it.
            if (how & Event::Open) worth *= thrust ? 1.55 : 1.30;
            if (how & Event::Clean) worth *= 1.45;
            else if (thrust && !(how & Event::Open)) worth *= 0.80;
            if (how & Event::Glancing) worth *= 0.65;
            worth *= 1 + 0.35 * exchange.heat();
            worth *= A.fresh() * (1 - 0.35 * A.hasty);
            if (how & Event::Caught) worth *= 1.40;
            worth = clamp(worth, 0.4, 2.8);
            // Struck where he is open, it gives heart: some breath comes back.
            if (how & Event::Open) A.wind = min2(1, A.wind + 0.08);
            const School& art = school(A.sword);
            const Technique* q = A.technique();
            // (The edge opens fewer arteries than the point does. It cuts the deeper for it, and lames a limb sooner.)
            const double bites = A.sword == Sword::Sabre ? 1.15 : A.sword == Sword::Rapier && q && !q->point ? 1.22 : 1;
            // (What only glances goes in no deeper than a finger is thick.)
            const double force = A.trauma.toll().force * (how & Event::Glancing ? thrust ? 0.28 : 0.45 : 1) * bites * (1 - 0.40 * A.hasty) * (q ? q->force * (!A.strong ? 1 : q->point ? 1.5 : 2.1) : A.act == Act::Lunge ? art.lunge_depth * (1 + 0.80 * A.charge) : art.thrust_depth * (A.answering ? 1 : timing::quick_force));
            // (A plain blow to a place still whole does not find the heart or the throat: for that it takes all a man has, or a second.)
            const bool spared = !(A.strong || A.charge > 0.9) && B.hurt[static_cast<int>(where_of(met[i].seg))] == 0;
            // (Fighting for first blood nobody drives it home.)
            const Wound& x = B.flesh.blow(w, B.h, met[i].seg, met[i].at, met[i].in, met[i].along, thrust, force * (terms == Terms::FirstBlood ? 0.72 : 1), !practice && (A.strong || A.charge > 0.9), met[i].speed, A.weapon, worth, spared);
            events.push_back({Event::Hit, w.tick, 1 - i, met[i].at, worth, x, how});
            const Where place = where_of(x.seg);
            B.trauma.takes(harm_of(A, x, how, worth));
            if (B.trauma.down() && !practice) B.flesh.slain = true;      // (He lay there, and could do no more.)
            const bool limb = place == Where::SwordArm || place == Where::LeftArm || place == Where::Legs, lames = limb && A.sword == Sword::Sabre && !thrust && !(how & Event::Glancing);
            if (practice) { for (int& k : B.hurt) k = k > 2 ? 2 : k; for (int& k : B.leg_hurt) k = k > 2 ? 2 : k; }     // (Nobody dies of it.)
            // A point that goes into his face, and does not only slide along the bone, hurts him badly, and throws him down. A second one
            // is his death; and with all a man's strength behind it the first is (Flesh::blow).
            // (Out of a skip, or one on the heels of another, the point has no aim to speak of: it slides along the bone.)
            const bool faces_it = thrust && x.seg == Head && !(how & Event::Glancing) && A.steady > 0.40 && A.hasty < 0.35;
            if (faces_it && !practice && ++B.faced > 1) B.flesh.slain = true;
            B.hurts(x.seg, x.at, A.strong || A.charge > 0.9 || lames || faces_it ? 2 : 1, how & Event::Glancing);
            // (To first blood it is over with that, and nobody falls; nor does he who stands there to be learned on. A cut to the head
            // does it too, with all a man has in it.)
            // And all a man has, through the body on the point, throws him down too.
            const bool trunk = x.seg <= Thorax && x.seg >= Pelvis, sound = !practice && terms == Terms::Death && !(how & Event::Glancing);
            const bool run_through = sound && thrust && trunk && A.act == Act::Lunge && A.charge > 0.9 && !A.running && A.steady > 0.40 && A.hasty < 0.35;
            const bool falls = (sound && x.seg == Head && (faces_it || (!thrust && A.strong))) || run_through;
            // (Half of it, or a second one in the same place, and his knee goes, and his hand to the wound.)
            const bool kneels = sound && thrust && trunk && !falls && B.rise == 0 && (B.hurt[static_cast<int>(place)] >= 2 || (A.act == Act::Lunge && A.charge > 0.4 && !A.running && A.hasty < 0.35));
            {
                Wound& y = B.flesh.wounds.back();
                const bool belly = y.seg == Abdomen || y.seg == Pelvis;
                if (!practice && y.kind == Wound::Cut && (belly || y.seg == Thorax) && y.depth > (belly ? 0.030 : 0.038) && B.hurt[static_cast<int>(where_of(y.seg))] >= 2) {
                    y.opens = true;
                    // (Behind there is the back, and only flesh.)
                    if (belly && y.at.z < 0.05) B.bowel.open(B.h, y.seg, y.at, y.in, y.along);
                    events.push_back({Event::Opened, w.tick, 1 - i, met[i].at, static_cast<double>(static_cast<int>(where_of(y.seg))), {}});
                }
            }
            A.spent = true;
            if (!falls || thrust) A.catches(w, B, x.seg, met[i].at, met[i].in, x.depth, x.bone, thrust);      // (Falling, he falls off the point.)
            // The part it meets goes with the blow: the head is knocked round, a leg gives.
            if (x.seg == Head || x.seg == Neck) B.p.snaps(cross(met[i].at - B.h.b(Neck).x + up * 0.05, normalize(met[i].in)) * ((thrust ? 30 : 62) * (heavy ? 1.3 : 1)));
            if (x.seg >= ThighR) B.p.buckles(heavy ? 1.9 : 1.3);
            if (!B.armed() && A.strikes_unarmed()) ++A.unarmed_hits;
            if (A.strikes_fallen()) ++A.fallen_hits;
            const bool was_open = doing[1 - i] == Doing::Beaten || B.reels();
            const V3 push = (back * -1 + met[i].in * 0.6) * ((heavy ? 3.4 : 2.2) * (thrust ? 0.45 : 1));      // (The point goes in before it pushes.)
            const bool low = B.floored();
            if (falls && !low) {
                B.fells(w, back * -(heavy ? 3.6 : 2.9) + up * 0.2);
                if (!B.flesh.slain) events.push_back({Event::Fell, w.tick, 1 - i, B.middle(), heavy ? 1.5 : 1, {}});
            } else if (low) B.sinks_back(back * -1);
            else {
                B.wounded(heavy ? timing::hurt_strong : timing::hurt, push);
                B.sinks_back(back * -1);
                if (kneels) B.rise = 4;
                // (And he goes back with it, off the point.)
                if (thrust) B.slides(normalize(flat(met[i].in) * 0.5 - back) * (heavy ? 2.3 : 1.7), heavy ? 0.42 : 0.34);
            }
            // A strong riposte to the arm that holds it takes his sword as well.
            if (was_open && A.strong && place == Where::SwordArm && !(how & Event::Glancing) && B.armed() && !B.floored()) B.disarm(w, back * -1.0);
            drawn_blood[i] = true;
        }
    }
    if (terms == Terms::FirstBlood && (drawn_blood[0] || drawn_blood[1])) halt(drawn_blood[0], drawn_blood[1]);
}

void Duel::halt(bool first, bool second) {
    halted = w.tick;
    drew = first && second ? -1 : first ? 0 : 1;
    if (drew >= 0) ++won[drew];
    // (One who has not so long to live is past binding: they wait for his end.)
    for (int i = 0; i < 2; ++i) {
        const Flesh& f = man[i].flesh;
        if (f.dead || (!f.slain && f.blood - f.spurts(w.tick) * hurting::mortal >= Flesh::faints)) continue;
        mortal = true;
        ebbs_[i] = max2(0, f.blood - 0.45) / (hurting::dies * 240);
    }
    events.push_back({Event::FirstBlood, w.tick, drew, man[drew < 0 ? 0 : 1 - drew].middle(), static_cast<double>(bout), {}});
}

// A neutral order would finish the stroke and put the point straight back
// into the other man. Break off instead, even in the middle of a lunge.
void Combatant::withdraw(World& w, const Combatant& him) {
    const double dt = w.params.dt;
    flow_.watch(p.told(), dt);
    doing = armed() ? Doing::Guarding : Doing::Unarmed;
    act = Act::None;
    foul = Foul::None;
    spent = true;
    answering = running = strong = false;
    open_for = wrests = charge = 0;
    shaken = max2(0, shaken - dt);

    Wish in;
    in.kind = sword;
    in.armed = armed();
    in.face = faces = p.yaw;
    in.lame = lame;
    press_wound(w, in);

    // Leave room for both weapons. If one has his back to the wall the
    // other takes the remaining distance, without turning either around.
    const V3 back = flat(p.root - him.p.root);
    const double gap = len(back);
    // Clear the other man's hands before bringing the point across to rest.
    const double lower = 7 * smoothstep((gap - 1.5) / 0.6);
    in.arm = mix(p.told(), drawn(sword).lowered, 1 - dexp(-lower * dt));
    in.move = normalize(back, rotate(yaw_q(p.yaw), axis_z)) * clamp((2.4 - gap) * 3, 0, 1.55);
    in.brisk = 55;
    // (It is still in him: first he draws it out.)
    if (caught.on) in.move = {};
    holds_on(w, him, in);
    stay_in_yard(in.move, p.root, w.params.yard);
    bears(in, dt);
    p.step(w, h, weapon, in);
}

// Nothing is asked of him; and what he was told meanwhile is not done afterwards.
void Duel::stands_down(int i) {
    const int skip = order[i].skip;
    man[i].hears(order[i]);
    order[i] = Order{};
    order[i].press = man[i].pressed;
    order[i].skip = skip;
    order[i].foul = -1;
}

void Duel::next_bout() {
    if (drew >= 0) ++bout;
    halted = -1;
    exchange = Exchange{};
    for (int i = 0; i < 2; ++i) {
        man[i].dress();
        man[i].again(w, {0, 0, i ? -1.6 : 1.6}, i ? pi : 0);
        stands_down(i);
        had_[i] = true;
    }
    for (int i = 0; i < 2; ++i) mind[i].again(man[1 - i], w.tick);
    events.push_back({Event::Bout, w.tick, 0, {}, static_cast<double>(bout), {}});
}

void Mind::again(const Combatant& him, long tick) {
    const int press = order.press, skip = order.skip, foul = order.foul;
    order = Order{};
    order.press = press; order.skip = skip; order.foul = foul;
    for (Seen& s : seen_) { s = Seen{}; s.at = him.p.root; s.armed = true; s.pressed = answered_ = him.pressed; }
    parry_at_ = skip_at_ = -1;
    parry_till_ = strike_at_ = until_ = 0;
    means_ = feints_ = spares_ = false;
    shown_ = -1;
    stopped_ = empty_ = 0;
    was_ = Doing::Guarding;
    next_ = tick + static_cast<long>(rng.range(130, 330));
    foul_at_ = foul_at_ > tick + 240 ? foul_at_ : tick + 240;
}

void Combatant::again(World& w, V3 at, double yaw) {
    Combatant n;
    n.h = h; n.flesh = flesh; n.weapon = weapon; n.sword = sword; n.tempo = tempo; n.turns_in = turns_in;
    for (int k = 0; k < where_count; ++k) { n.hurt[k] = hurt[k]; n.bound[k] = bound[k]; }
    n.leg_hurt[0] = leg_hurt[0]; n.leg_hurt[1] = leg_hurt[1];
    for (int k = 0; k < limb_count; ++k) n.cords[k] = cords[k];
    n.trauma = trauma; n.collapsed = collapsed;
    n.eye = eye; n.lame = lame; n.dries_in = dries_in;
    for (int k = 0; k < foul_count; ++k) { n.fouled[k] = fouled[k]; n.knows[k] = knows[k]; }
    n.unarmed_hits = unarmed_hits; n.fallen_hits = fallen_hits; n.faced = faced;
    // (What he was told last he was told in the bout before.)
    n.skips = skips; n.pressed = pressed; n.skipped_ = skipped_; n.skip_press_ = skip_press_; n.fouls_told_ = fouls_told_;
    n.refused_at = refused_at;
    *this = n;
    faces = yaw;
    from = rest_ = drawn(sword).point_at(0, 0);
    // Pose him now, including a sword left on the floor. Even a frame
    // ending on the exact restart tick must show a closed grip.
    w.forget_contacts(h.first_body, seg_count);
    w.forget_contacts(weapon, 1);
    p.place(w, h, at, yaw, sword);
    Wish in;
    in.face = yaw;
    in.kind = sword;
    in.armed = true;
    in.arm = rest_;
    p.step(w, h, weapon, in);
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

bool Duel::waits() {
    if (still > 0) { --still; return true; }
    if (slowed <= 0) { behind_ = 0; return false; }
    --slowed;
    behind_ += 3;
    if (behind_ < 10) return true;
    behind_ -= 10;
    return false;
}

void Duel::dwell(size_t from) {
    auto at_least = [](int& k, double s) { k = max2(k, s * 240); };
    for (size_t i = from; i < events.size(); ++i) switch (const Event& e = events[i]; e.kind) {
        case Event::Hit: at_least(still, e.how & Event::Open || e.wound.depth > 0.05 ? 0.10 : e.wound.depth > 0.03 ? 0.075 : 0.055); break;
        case Event::Foul: {
            const Foul f = static_cast<Foul>(static_cast<int>(e.strength));
            if (e.how) at_least(still, f == Foul::Hilt ? 0.08 : f == Foul::Kick ? 0.075 : f == Foul::Shove ? 0.05 : 0);
            break;
        }
        case Event::Perfect: at_least(still, 0.10); break;
        case Event::Broken: at_least(still, 0.06); break;
        case Event::Opened: at_least(still, 0.14); break;
        case Event::Died: at_least(slowed, 0.90); break;
        case Event::FirstBlood: at_least(slowed, 0.70); break;
        default: break;
    }
}

uint64_t Duel::hash() const {
    Digest mix;
    const uint64_t bodies = w.hash();
    mix(static_cast<double>(bodies >> 32)); mix(static_cast<double>(bodies & 0xffffffffu));
    for (const auto& m : man) m.digest(mix);
    mix(w.tick); mix(steps); mix(still); mix(slowed); mix(behind_);
    mix(exchange.blows); mix(exchange.last); mix(exchange.gap); mix(exchange.longest); mix(exchange.turns);
    mix(over); mix(winner); mix(bout); mix(won[0]); mix(won[1]); mix(halted); mix(mortal); mix(drew); mix(ebbs_[0]); mix(ebbs_[1]);
    return mix.h;
}

void Combatant::digest(Digest& mix) const {
    mix(p.root); mix(p.vel); mix(p.yaw); mix(p.steps); p.digest(mix); mix(faces);
    mix(static_cast<int>(sword)); mix(static_cast<int>(doing)); mix(t); mix(takes); mix(static_cast<int>(act)); mix(static_cast<int>(cut)); mix(strong); mix(charge); mix(mark); mix(spent);
    mix(static_cast<int>(guard)); mix(pressed); mix(open_for); mix(numb); mix(shaken); mix(steady); mix(lands); mix(progress); mix(same); mix(running); mix(skipped); mix(skips);
    mix(opening_at); mix(opening_for); mix(tempo); mix(turns_in); mix(wind);
    mix(static_cast<int>(foul)); mix(foul_t); mix(foul_lasts); mix(foul_done); mix(foul_missed); mix(unarmed_hits); mix(fallen_hits); mix(faced); mix(rise); mix(lain_); mix(at_fallen_); mix(dust); mix(blind); mix(hobbled);
    for (int k = 0; k < foul_count; ++k) { mix(fouled[k]); mix(knows[k]); }
    mix(sharp); mix(answering); mix(guesses); mix(step_to); mix(wrests);
    for (int k = 0; k < where_count; ++k) { mix(hurt[k]); mix(bound[k]); }
    for (int k : leg_hurt) mix(k);
    trauma.digest(mix); mix(collapsed);
    for (unsigned k : cords) mix(static_cast<int>(k));
    mix(rich); mix(thrusts); mix(power); mix(way); mix(breath_); mix(coiled_); mix(masters_); for (double a : ails_) mix(a); mix(coil); mix(braced); mix(heaves); mix(wound_); mix(winds_); mix(uncoils_); mix(idle_); mix(flurry); mix(hasty); mix(flesh.slain); mix(caught.on); mix(caught.x); mix(caught.t); mix(caught.depth); mix(caught.eases); mix(caught.from); mix(caught.beside); mix(thrusts_along); mix(led); mix(in_him); mix(in_him_for); mix(eye); mix(lame); mix(presses); mix(on_it); mix(off_it); mix(dries_in);
    mix(has_); mix(point_); mix(point_v_); mix(stray_); mix(astray_); mix(told_); mix(told_for_); mix(told_to_ward_); mix(skipped_); mix(skips_to_); mix(skip_for_); mix(skip_press_);
    mix(last_sort_); mix(again_); mix(since_); mix(exposed_); mix(owed_); mix(wards_); mix(run_); mix(beat_); mix(over_);
    for (const Carriage* c : {&carried_, &carried_from_}) { mix(c->reach); mix(c->bow); mix(c->roll); mix(c->sink); }
    mix(beaten_down_); mix(give_); mix(give_v_); mix(shock_); mix(cut_error); mix(parry_drift_); mix(finds_); mix(carries_on_); mix(held_off); mix(close); mix(leans); if (held_off) { mix(barred); mix(drawn_back); for (const V3& v : held_v) mix(v); } mix(founds_); if (founds_) for (const V3& a : found_.a) mix(a); mix(ring_); mix(held_);
    mix(shoved_); mix(shoved_for_); mix(shoved_all_); mix(slides_); mix(slides_for_); mix(static_cast<int>(shows_)); mix(shows_t_); mix(shows_much_); mix(himself_); mix(fouls_told_); mix(foul_for_); mix(fouled_ago_); mix(scoops_); mix(takes_up_); mix(at_unarmed_);
    mix(h.vigor); mix(h.limp);
    for (double x : h.limb_strength) mix(x);
    mix(flesh.blood); mix(flesh.breath); mix(flesh.still); mix(flesh.out); mix(flesh.dead);
    for (double x : flesh.left) mix(x);
    for (const auto& q : flesh.wounds) { mix(q.seg); mix(q.kind); mix(q.at); mix(q.depth); mix(q.length); mix(q.bleeds); mix(q.pours); mix(q.parts); mix(q.leaks); mix(q.tick); }
}

void Duel::clear_blades() {
    // Moving one arm can put it in the way of the other blade.
    // (Just after the halt a little at a time: he draws it out, it does not spring out.)
    const bool draws = halted >= 0 ? w.tick - halted < 200 : over >= 0 && w.tick - over < 800;
    for (int pass = 0; pass < (draws ? 1 : 3); ++pass) {
        bool changed = false;
        for (int i = 0; i < 2; ++i) {
            Combatant& m = man[i];
            const Combatant& other = man[1 - i];
            const Body* blade = other.armed() ? &w.bodies[other.weapon] : nullptr;
            if (m.caught.on || m.caught.eases > 0 || m.floored() || m.flesh.out) continue;
            if (m.armed() && m.p.clear_blade(m.h, w.bodies[m.weapon], other.h, blade, draws ? 3 : 90)) changed = true;
        }
        if (!changed) break;
    }
}

// The animation gives the solver velocities, not target poses. Check
// both targets together before the solver sweeps the blades between them.
// Only authored bodies take part. Loose weapons and falls stay physical.
void Duel::withdraw() {
    const double dt = w.params.dt;
    for (int i = 0; i < 2; ++i)
        if (man[i].flesh.out) continue;
        else if (man[i].floored()) man[i].gets_up(w, order[i], man[1 - i]);      // (He gets up all the same.)
        else man[i].withdraw(w, man[1 - i]);
    for (Body& b : w.bodies) {
        if (!b.led) continue;
        b.x_prev = b.x;
        b.q_prev = b.q;
        b.x += b.v * dt;
        b.q = qnormalize(qexp(b.w * dt) * b.q);
    }
    clear_blades();
    for (Body& b : w.bodies) {
        if (!b.led) continue;
        b.v = (b.x - b.x_prev) / dt;
        b.w = qlog(b.q * conj(b.q_prev)) / dt;
        b.x = b.x_prev;
        b.q = b.q_prev;
    }
}

void Duel::step() {
    ++steps;
    if (waits()) return;
    const size_t so_far = events.size();
    for (int i = 0; i < 2; ++i) {
        if (minded[i] && fights()) order[i] = mind[i].think(w, man[i], man[1 - i], w.tick, exchange);
        if (!fights() && !man[i].flesh.dead) stands_down(i);
        // (Past help, he does not linger.)
        if (halted >= 0 && over < 0) man[i].flesh.blood -= ebbs_[i];
    }
    const ArmPose was[2] = {man[0].p.now(), man[1].p.now()};
    Sight sight[2] = {man[0].seen(), man[1].seen()};
    for (int i = 0; i < 2; ++i) {
        const Combatant &A = man[i], &B = man[1 - i];
        if (order[1 - i].act == Act::Parry || (B.doing == Doing::Parrying && parry_covers(B, A)) || (B.doing == Doing::Guarding && A.cut != Cut::Thrust && guard_covers(B.guard, A.cut))) sight[i].comes = A.comes(B);
    }
    if (!fights()) withdraw();
    else {
        for (int i = 0; i < 2; ++i) {
            if (man[i].flesh.out) continue;
            const int skips = man[i].skips;
            man[i].think(w, order[i], man[1 - i], sight[1 - i], exchange);
            if (man[i].skips != skips) events.push_back({Event::Skip, w.tick, i, man[i].p.root, 0, {}});
        }
    }
    for (int i = 0; i < 2; ++i) {
        man[1 - i].dragged(w, man[i]);
        // (As long as the one has his blade in him, and is at pains to have it back, the other has not come to himself either.)
        if (man[i].caught.on && man[1 - i].doing == Doing::Hurt) man[1 - i].takes = max2(man[1 - i].takes, man[1 - i].t + 0.05);
    }
    exchange.step(w.tick);
    if (fights()) fouls();
    openings();
    solid(was);
    // Only a stroke under way can meet the other man. The two swords are always watched, to know on which side of each
    // other they are.
    if (man[0].armed() && man[1].armed()) w.sweeps.push_back({man[0].weapon, man[1].weapon, 1});
    for (int i = 0; i < 2; ++i)
        if (fights() && man[i].tells() && !man[1 - i].flesh.out && !man[1 - i].lies()) w.sweeps.push_back({man[i].weapon, man[1 - i].h.first_body, seg_count});
    w.step();
    if (fights()) meet();
    if (practice)
        for (auto& M : man) {
            M.flesh.blood = max2(M.flesh.blood, 0.94);
            for (double& x : M.flesh.left) x = max2(x, 0.80);
        }
    for (int i = 0; i < 2; ++i) {
        Combatant& M = man[i];
        const bool was_dead = M.flesh.dead;
        // All of it together wears him down, and in the end his legs go from under him; then it is a matter of moments.
        M.trauma.most = practice ? 0.30 : terms == Terms::FirstBlood ? 0.74 : 9;
        if (fights() && !M.flesh.out) {
            M.trauma.live(1 - M.flesh.blood, w.params.dt);
            if (M.trauma.down() && !M.collapsed) {
                M.collapsed = true;
                if (!M.floored()) M.fells(w, normalize(flat(M.p.root - man[1 - i].p.root), {0, 0, 1}) * 0.9);
                events.push_back({Event::Collapse, w.tick, i, M.middle(), M.trauma.harm(), {}});
            }
            if (M.trauma.spent()) M.flesh.slain = true;
        }
        M.after(w);
        M.bowel.step(w, M.h, !M.flesh.out && M.on_it && where_of(M.flesh.wounds[M.presses].seg) == Where::Belly);   // (A dead hand holds nothing.)
        if (M.flesh.dead && !was_dead) events.push_back({Event::Died, w.tick, i, M.h.b(Thorax).x, 0, {}});
        const bool has = M.armed();
        if (has != had_[i] && !M.flesh.out) events.push_back({has ? Event::TookUp : Event::Dropped, w.tick, i, w.bodies[M.weapon].x, 0, {}});
        had_[i] = has;
    }
    if (over < 0 && (man[0].flesh.dead || man[1].flesh.dead)) {
        over = w.tick;
        winner = man[0].flesh.dead ? 1 : 0;
    }
    if (over < 0 && halted >= 0 && w.tick - halted >= static_cast<long>(rests * 240) && !mortal && !man[0].flesh.out && !man[1].flesh.out) {
        if (won[0] * 2 > bouts || won[1] * 2 > bouts || won[0] + won[1] == bouts) {
            over = w.tick;
            winner = won[0] > won[1] ? 0 : won[1] > won[0] ? 1 : -2;
            // (And they are seen to for good.)
            for (Combatant& M : man) { M.dress(); for (auto& q : M.flesh.wounds) q.pours = q.bleeds = 0; }
        } else next_bout();
    }
    // The scoring tick was simulated as a live strike. Clear it before
    // it is shown. A falling body can also move after the posed arms.
    // (To first blood it stays as it struck, for that is what is seen while everything stands still; withdraw takes it out.)
    if (!fights() && ((over == w.tick && halted != w.tick) || man[0].flesh.out || man[1].flesh.out))
        clear_blades();
    // (He who is left may yet die of what he was given.)
    if (over >= 0 && man[0].flesh.dead && man[1].flesh.dead) winner = -1;
    if (dwells) dwell(so_far);
    if (events.size() > 400) events.erase(events.begin(), events.begin() + 200);
}

}  // namespace misura
