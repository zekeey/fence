#pragma once
// What the game window may ask of the simulation, as lines of text, and what
// it is told, as JSON. The window never changes anything but the orders of
// the player's own fighter.
//
//   start A B LEVEL SEED [demo [TERMS]]   A and B are 0 sabre, 1 epee, 2 rapier; demo 1: both by the computer; 2: neither;
//                                 3: two players, on the same terms (LEVEL is nothing to them, and `both` takes the place of `step`);
//                                 TERMS 0: to the death; 1: to first blood, the best of six
//   shapes                        what every body is made of, once after start
//   step N FWD SIDE TURN LEAN CROUCH KNEEL GUARD ACT CUT HOLD PRESS STRONG
//       X Y MARKED MX MY MZ SKIP SX SY FOUL WHICH 0 [RING_X RING_Y]   N ticks of 1/240 s with these orders, then the state
//                                 (After a blow that tells some of them pass with everything still: DuelState::dwells.)
//   both N ORDERS ORDERS          the same for two players: twenty-four numbers for the one (or twenty-six), and then for the other
//   state                         the state as it is
//   floor STEPS [X Z ML SPEED]... blood that has fallen on the floor, and so many 1/30 s of its flowing; what has changed
//   place FAR                     the other man so far off (only after demo 2)
//   drop                          his sword on the floor (only after demo 2)
//   suffer F                      he does foul F (only after demo 2)
//   practice                      from now on he is a partner for the lessons: nobody dies, and he
//                                 faces the player and does what these tell him (only after demo 2):
//     keep FAR                    keeps so far off, root to root; 0: stands
//     ward 0|1                    parries, or not, the first side he is shown
//     he ACT CUT STRONG           makes that stroke, once
//     pace X                      takes so many times as long to raise one
//     mend                        both are whole and rested again
//     answers 0|1                 strikes back, or not, when he has parried
//     hurt P M SIDE               the player is hurt at place P (Where) so badly, 0..2; SIDE is which eye or leg
//     lose                        the player's sword is on the floor
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "../core/duel.hpp"
#include "spill.hpp"

namespace misura {

class Session {
    std::unique_ptr<Duel> duel = std::make_unique<Duel>();
    std::unique_ptr<Spill> spill = std::make_unique<Spill>();
    bool started = false, alone = false, two = false;
    std::string out;

    // The partner in the lessons.
    struct {
        bool on = false, wards = false, warding = false, answers = false, met = false;
        double open = 0;
        double keep = 0;
        int side = 0;
        long ward_at = 0;
    } partner;
    void partner_acts() {
        const Combatant &A = duel->man[0], &B = duel->man[1];
        Order& o = duel->order[1];
        const V3 to = flat(A.p.root - B.p.root);
        const double far = len(to);
        o.turn = clamp(wrap_angle(datan2(-to.x, -to.z) - B.faces) * 6, -1, 1);
        o.fwd = partner.keep > 0 && absd(far - partner.keep) > 0.06 ? clamp((far - partner.keep) * 4, -1, 1) : 0;
        if (o.which != Foul::Shove || !o.marked) o.mark = A.h.b(Thorax).x;
        // (His sword is never in the way of what the player is to learn.)
        o.guard = A.cut == Cut::Rising ? Guard::High : Guard::Low;
        if (!B.armed()) { o.act = Act::TakeUp; o.hold = true; return; }
        if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
        const bool shows = A.doing == Doing::Raising || A.doing == Doing::Raised, comes = A.doing == Doing::Striking || A.doing == Doing::Lunging;
        if (partner.wards && shows && !partner.warding) {
            // He goes by the first he sees, and stays with it.
            if (partner.ward_at == 0) partner.ward_at = duel->w.tick + (partner.answers ? 16 : 50);
            else if (duel->w.tick >= partner.ward_at) {
                o.act = Act::Parry;
                o.cut = A.act == Act::Cut ? A.cut : Cut::Thrust;
                o.way = A.act == Act::Cut ? A.way : -1;
                o.hold = true;
                ++o.press;
                partner.warding = true;
            }
        }
        // (He has met this one, and not only the one before.)
        if (B.open_for > partner.open) partner.met = true;
        partner.open = B.open_for;
        if (B.open_for <= 0) partner.met = false;
        if (partner.answers && partner.met && B.open_for < timing::riposte - 0.10 && partner.warding) {
            // He has met it: he strikes back, from one side after another.
            partner.side = (partner.side + 1) % 4;
            o.act = Act::Cut;
            o.cut = std::array{Cut::RightLevel, Cut::LeftDown, Cut::LeftLevel, Cut::RightDown}[partner.side];
            o.way = -1;
            o.hold = false;
            o.which = Foul::None;
            ++o.press;
            partner.warding = partner.met = false;
        }
        if (!shows && !comes) {
            if (partner.warding && !(partner.answers && partner.met)) { o.act = Act::None; o.hold = false; partner.warding = false; }
            partner.ward_at = 0;
        }
        duel->man[0].wind = max2(duel->man[0].wind, 0.45);
        duel->man[1].wind = 1;
    }

    void put(const char* s) { out += s; }
    void num(double v, int digits = 4) {
        char b[32];
        if (!(v == v) || v > 1e9 || v < -1e9) v = 0;
        std::snprintf(b, sizeof b, "%.*f,", digits, v);
        out += b;
    }
    void v3(const V3& v, int digits = 4) { num(v.x, digits); num(v.y, digits); num(v.z, digits); }
    void close(char c) { if (out.back() == ',') out.back() = c; else out += c; }

    std::string shapes() {
        out = "{\"bodies\":[";
        for (const auto& b : duel->w.bodies) {
            char s[96];
            std::snprintf(s, sizeof s, "{\"owner\":%d,\"seg\":%d,\"steel\":%d,\"shapes\":[", b.owner, b.seg, b.steel ? 1 : 0);
            put(s);
            for (const auto& c : b.shapes) {
                put("[");
                v3(c.a); v3(c.b); num(c.r); v3(c.wide); num(c.half_a); num(c.half_b);
                close(']');
                put(",");
            }
            close(']');
            put("},");
        }
        close(']');
        // Where each part's centre lies in the reference pose, its joint and its tip.
        put(",\"plan\":[");
        const BodyPlan& p = duel->man[0].h.plan;
        for (const auto& s : p.seg) { put("["); v3(s.com); v3(s.joint); v3(s.tip); close(']'); put(","); }
        close(']');
        put(",\"swords\":[");
        for (int i = 0; i < 2; ++i) {
            const SwordDef& d = sword_def(duel->man[i].sword);
            char s[256];
            std::snprintf(s, sizeof s, "{\"name\":\"%s\",\"body\":%d,\"blade\":%.4f,\"width0\":%.4f,\"width1\":%.4f,\"thick\":%.4f,\"curve\":%.4f,\"guard\":%.4f,\"cup\":%d,\"grip\":%.4f,\"grip_r\":%.4f,\"pommel\":%.4f,\"com\":[%.4f,%.4f,%.4f]},",
                          d.name, duel->man[i].weapon, d.blade, d.width0, d.width1, d.thick, d.curve, d.guard_half, d.cup ? 1 : 0, d.grip_len, d.grip_r, d.pommel_r, d.com.x, d.com.y, d.com.z);
            put(s);
        }
        close(']');
        // What each weapon is fought with, for the words on the screen.
        put(",\"schools\":[");
        auto text = [&](const char* q) { put("\""); for (; *q; ++q) { if (*q == '"' || *q == '\\') put("\\"); out += *q; } put("\","); };
        for (Sword k : carried) {
            const School& a = school(k);
            put("{\"name\":"); text(a.name);
            put("\"guard\":["); text(a.guard_name); text(a.guard_book); close(']');
            put(",\"lines\":[");
            for (int c = 0; c < cut_count - 1; ++c) { const Technique& t = a.line[c]; put("["); text(t.name); text(t.plain); text(t.book); put(t.point ? "1," : "0,"); num(static_cast<int>(goes_for(k, static_cast<Cut>(c))), 0); close(']'); put(","); }
            put("["); text(a.thrust_name); text(a.thrust_plain); text(a.thrust_book); put("1,3],");
            put("["); text(a.lunge_name); text(a.lunge_plain); text(a.lunge_book); put("1,3]");
            put("],\"parries\":[");
            for (const char* q : a.parry_name) text(q);
            close(']');
            put("},");
        }
        close(']');
        // From how far each is meant: the six, the thrust and the lunge.
        put(",\"far\":[");
        for (Sword k : carried) {
            put("[");
            for (const auto& t : school(k).line) num(t.far, 2);
            const double longer = sword_def(k).blade - 0.93;
            num(1.75 + longer, 2); num(2.25 + longer, 2);
            close(']');
            put(",");
        }
        close(']');
        put("}");
        return out;
    }

    double part = 0;
    bool between = false;
    // As everything stood between the last two ticks, so that it moves evenly however many pictures a second are drawn.
    std::string state() {
        if (!between || !duel) return state_now();
        const double back = (1 - duel->shown(part)) * duel->w.params.dt;
        std::vector<Body>& all = duel->w.bodies;
        std::vector<std::pair<V3, Q>> was;
        was.reserve(all.size());
        for (Body& b : all) {
            was.push_back({b.x, b.q});
            b.x -= b.v * back;
            b.q = qnormalize(qexp(b.w * -back) * b.q);
        }
        std::string said = state_now();
        for (size_t i = 0; i < all.size(); ++i) { all[i].x = was[i].first; all[i].q = was[i].second; }
        return said;
    }
    std::string state_now() {
        Duel& d = *duel;
        char s[512];
        const Exchange& x = d.exchange;
        std::snprintf(s, sizeof s, "{\"t\":%ld,\"pace\":%.1f,\"over\":%ld,\"winner\":%d,\"terms\":%d,\"bout\":%d,\"won\":[%d,%d],\"halted\":%ld,\"mortal\":%d,\"waited\":%d,\"exchange\":[%d,%.3f,%.3f,%d,%d,%.3f],\"b\":[", d.w.tick, d.pace(), d.over, d.winner, static_cast<int>(d.terms), d.bout, d.won[0], d.won[1], d.halted, d.mortal ? 1 : 0, d.mind[1].waited() ? 1 : 0, x.blows, x.heat(), x.gap, x.longest, x.turns, x.beat());
        out = s;
        for (const auto& b : d.w.bodies) { v3(b.x); num(b.q.x, 5); num(b.q.y, 5); num(b.q.z, 5); num(b.q.w, 5); }
        close(']');
        put(",\"m\":[");
        for (int i = 0; i < 2; ++i) {
            const Combatant& m = d.man[i];
            const Body& W = d.w.bodies[m.weapon];
            const double in_him = m.caught.on ? max2(m.caught.depth, 0.001) : 0;
            std::snprintf(s, sizeof s,
                          "{\"blood\":%.4f,\"loses\":%.5f,\"breath\":%.3f,\"wind\":%.3f,\"vigor\":%.3f,\"doing\":\"%s\",\"open\":%.2f,\"strong\":%d,\"charge\":%.2f,\"through\":%.2f,\"steps\":%d,\"cut\":%d,\"act\":%d,\"refused\":\"%s\",\"refused_at\":%ld,"
                          "\"armed\":%d,\"feet\":%d,\"out\":%d,\"dead\":%d,\"faces\":%.4f,\"yaw\":%.4f,\"guard\":%d,\"lodged\":%.3f,\"press\":%d,",
                          m.flesh.blood, m.flesh.dead ? 0 : m.flesh.loses(d.w.tick), m.flesh.breath, m.wind, m.h.vigor, doing_name(m.doing), m.open_for, m.strong ? 1 : 0, m.charge, clamp(m.t / max2(m.takes, 1e-3), 0, 1), m.p.steps, static_cast<int>(m.cut),
                          static_cast<int>(m.act), refused_name(m.refused), m.refused_at, m.armed() ? 1 : 0, m.on_feet() ? 1 : 0, m.flesh.out ? 1 : 0, m.flesh.dead ? 1 : 0, m.faces, m.p.yaw,
                          static_cast<int>(m.guard), in_him, m.pressed);
            put(s);
            put(d.order[i].covers(m.cut, m.way) ? "\"covered\":true," : "\"covered\":false,");
            std::snprintf(s, sizeof s, "\"coil\":%.3f,\"way\":%.4f,\"braced\":%d,\"hasty\":%.2f,\"spurts\":%.5f,\"slain\":%d,\"answering\":%d,\"thrusts\":%d,\"power\":%d,", m.coil, m.way, m.braced ? 1 : 0, m.hasty, m.flesh.spurts(d.w.tick), m.flesh.slain ? 1 : 0, m.answering ? 1 : 0, m.thrusts, m.power);
            put(s);
            std::snprintf(s, sizeof s, "\"steady\":%.3f,\"lands\":%.3f,\"no_skip\":%d,\"same\":%d,\"skipped\":%.2f,\"running\":%d,\"opening_at\":%d,\"opening_for\":%.2f,\"opening\":[", m.steady, (m.doing == Doing::Striking || m.doing == Doing::Lunging) && !m.spent ? max2(0, m.should() - m.t) : -1.0, m.no_skip ? 1 : 0, m.same, min2(m.skipped, 9), m.running ? 1 : 0, m.opening_at, min2(m.opening_for, 9));
            put(s);
            v3(m.opening);
            close(']');
            // What he is at with his other hand, and what has been done to him.
            std::snprintf(s, sizeof s, ",\"foul\":%d,\"dust\":%d,\"blind\":%.3f,\"hobbled\":%.2f,\"wrests\":%d,\"wards\":%.3f,\"unarmed_hits\":%d,\"fallen_hits\":%d,\"rise\":%.2f,\"fouled\":[",
                          static_cast<int>(m.foul), m.dust, m.blind, m.hobbled, m.wrests > 0 && len(flat(d.man[1 - i].p.root - m.p.root)) < timing::seizes_at ? 1 : 0, m.wards_part(), m.unarmed_hits, m.fallen_hits, m.rise);
            put(s);
            for (int k : m.fouled) num(k, 0);
            close(']');
            // How each place on him is hurt (Where), which of them are bound; and which wound his hand is at.
            put(",\"hurt\":[");
            for (int k : m.hurt) num(k, 0);
            close(']');
            // (And what each limb is good for, which is lame, and the cords that are cut.)
            put(",\"limbs\":[");
            for (const Limbs l = m.limbs(); double x : l.s) num(x, 2);
            close(']');
            put(",\"cords\":[");
            for (unsigned k : m.cords) num(static_cast<int>(k), 0);
            close(']');
            std::snprintf(s, sizeof s, ",\"unsteady\":%.2f,\"gave\":%d,\"harm\":%.3f,\"stage\":%d,\"spent\":%d", m.p.footing.unsteady(), m.p.footing.gave, m.trauma.harm(), static_cast<int>(m.trauma.stage()), m.trauma.spent() ? 1 : 0);
            put(s);
            put(",\"bound\":[");
            for (bool k : m.bound) num(k ? 1 : 0, 0);
            close(']');
            std::snprintf(s, sizeof s, ",\"eye\":%d,\"lame\":%d,\"presses\":%d,\"on_it\":%d,\"aims\":%d", m.eye, m.lame, m.flesh.out ? -1 : m.presses, m.on_it && !m.flesh.out ? 1 : 0, m.doing == Doing::Raising || m.doing == Doing::Raised ? m.aims : -1);
            put(s);
            put(",\"tip\":[");
            v3(W.point(V3{0, sword_def(m.sword).blade, sword_def(m.sword).curve} - sword_def(m.sword).com));
            close(']');
            put(",\"com\":[");
            v3(m.middle());
            close(']');
            // Where he is weakened, for the figure and the words.
            put(",\"left\":[");
            for (int k = 0; k < seg_count; ++k) num(m.flesh.left[k], 2);
            close(']');
            put(",\"wounds\":[");
            for (const auto& w : m.flesh.wounds) {
                if (w.kind == Wound::Blunt) continue;
                const Body& B = m.h.b(w.seg);
                std::snprintf(s, sizeof s, "[%d,%d,%.4f,%.4f,%.5f,%u,%ld,", w.seg, static_cast<int>(w.kind), w.depth, w.length, (w.pours + w.bleeds * dexp(-static_cast<double>(d.w.tick - w.tick) / (240 * 35))) * w.leaks, w.parts, w.tick);
                put(s);
                v3(B.point(w.at)); v3(rotate(B.q, w.in)); v3(rotate(B.q, w.along));
                num(w.opens ? 1 : 0, 0);
                close(']');
                put(",");
            }
            close(']');
            // What hangs out of him, as a string of places.
            put(",\"bowel\":[");
            if (m.bowel.on) for (const V3& x : m.bowel.x) v3(x);
            close(']');
            put("},");
        }
        close(']');
        put(",\"e\":[");
        for (const auto& e : d.events) {
            std::snprintf(s, sizeof s, "[%d,%ld,%d,%.3f,%d,%d,%.4f,%u,%.2f,", static_cast<int>(e.kind), e.tick, e.who, e.kind == Event::Hit ? e.wound.shed : e.strength, e.wound.seg, static_cast<int>(e.wound.kind), e.wound.depth, e.wound.parts, e.wound.speed);
            put(s);
            v3(e.at);
            num(e.how, 0);
            close(']');
            put(",");
        }
        d.events.clear();
        close(']');
        put("}");
        return out;
    }

    // One man's orders: twenty-four numbers. They may come from another machine: whatever is no number, or no order a hand
    // could give, is made one.
    // (`ring`: with where his cursor is on the ring round the other man, too.)
    // And with the way a cut is to come from, or to be parried (misura::way_of): then the ring may be 99, for none.
    static bool order_from(const char*& p, Order& o, int many) {
        double v[27] = {};
        v[26] = -1;
        for (int k = 0; k < many; ++k) {
            char* end;
            const double x = std::strtod(p, &end);
            if (end == p) return false;
            p = end;
            v[k] = x == x ? clamp(x, -1e9, 1e9) : 0;
        }
        auto part = [&](int k, double most) { return clamp(v[k], -most, most); };
        auto count = [&](int k) { return static_cast<int>(max2(v[k], 0)); };     // (These only ever grow. Less than none is for the duel itself to say.)
        auto one_of = [&](int k, int n) { const int i = static_cast<int>(v[k]); return i < 0 || i >= n ? 0 : i; };
        o = Order{};
        o.fwd = part(0, 1); o.side = part(1, 1); o.turn = part(2, 1); o.lean = part(3, 1);
        o.crouch = v[4] != 0; o.kneel = v[5] != 0;
        o.guard = static_cast<Guard>(one_of(6, static_cast<int>(Guard::Hanging)));
        o.act = static_cast<Act>(one_of(7, 6));
        o.cut = static_cast<Cut>(one_of(8, cut_count));
        o.hold = v[9] != 0;
        o.press = count(10);
        o.strong = static_cast<int>(clamp(v[11], 0, 3)) & 1;
        o.winds = static_cast<int>(clamp(v[11], 0, 3)) & 2;
        o.points = true;
        o.x = part(12, 10); o.y = part(13, 10);
        o.marked = v[14] != 0;
        o.mark = {part(15, 20), part(16, 20), part(17, 20)};
        o.skip = count(18); o.skip_x = part(19, 1); o.skip_y = part(20, 1);
        o.foul = count(21);
        o.which = static_cast<Foul>(one_of(22, foul_count));
        o.cursor = many >= 26 && v[24] < 90;
        o.way = many == 27 && v[26] >= 0 && v[26] < 7 ? v[26] : -1;
        o.ring = {part(24, 10), part(25, 10), 0};
        return true;
    }
    static int numbers(const char* p) {
        for (int n = 0;; ++n) { char* end; std::strtod(p, &end); if (end == p) return n; p = end; }
    }

public:
    // The duel itself, for whoever keeps two of them together.
    const Duel& now() const { return *duel; }
    std::string run(const char* line) {
        char word[16] = {};
        if (std::sscanf(line, "%15s", word) != 1) return "{\"error\":\"nothing asked\"}";
        const std::string w = word;
        if (w == "start") {
            int a = 0, b = 0, level = 1, demo = 0, terms = 0;
            unsigned long long seed = 1;
            std::sscanf(line, "%*s %d %d %d %llu %d %d", &a, &b, &level, &seed, &demo, &terms);
            auto one = [](int k) { return carried[k < 0 || k >= carried_count ? 0 : k]; };
            duel->start(one(a), one(b), level < 0 ? 0 : level > 2 ? 2 : level, seed, terms == 1 ? Terms::FirstBlood : Terms::Death, demo == 3 ? Against::Player : Against::Computer);
            duel->dwells = true;
            duel->minded[0] = demo == 1;
            two = demo == 3;
            // (Left alone he stands open, his sword low.)
            if (demo == 2) { duel->minded[1] = false; duel->order[1].guard = Guard::Low; }
            alone = demo == 2;
            partner = {};
            started = true;
            *spill = Spill{};
            return state();
        }
        if (w == "floor") { blood::ground_of(); return started ? spill->run(line + 5) : "[]"; }
        if (!started) return "{\"error\":\"not started\"}";
        if (w == "shapes") return shapes();
        // (And so far from the other man, root to root.)
        if (w == "place" && alone) {
            double far = 2, round = 0;
            std::sscanf(line, "%*s %lf %lf", &far, &round);      // (And so far round him, deg, to his left.)
            duel->man[1].p.root = duel->man[0].p.root + rotate(yaw_q(round * pi / 180), V3{0, 0, -far});
            return state();
        }
        // (Or his sword on the floor before him.)
        if (w == "drop" && alone) { duel->man[1].disarm(duel->w, V3{0, 0, 0.35}); return state(); }
        // (Or he does one of the fouls, by number.)
        if (w == "suffer" && alone) {
            int f = 0;
            std::sscanf(line, "%*s %d", &f);
            Order& o = duel->order[1];
            o.which = static_cast<Foul>(f < 0 || f >= foul_count ? 0 : f);
            o.mark = duel->man[0].h.b(f == 4 ? Head : Thorax).x;
            if (f == 4) { o.which = Foul::Shove; o.marked = true; }
            ++o.foul;
            return state();
        }
        if (w == "practice" && alone) { partner.on = duel->practice = true; duel->order[1].marked = true; return state(); }
        if (partner.on) {
            Order& o = duel->order[1];
            if (w == "keep") { std::sscanf(line, "%*s %lf", &partner.keep); return state(); }
            if (w == "ward") { int on = 0; std::sscanf(line, "%*s %d", &on); partner.wards = on; return state(); }
            if (w == "answers") { int on = 0; std::sscanf(line, "%*s %d", &on); partner.answers = duel->plain = on; return state(); }
            // (The player is pierced, so deep, at belly 0, chest 1, thigh 2, sword arm 3, head 4 or throat 5, so far to his right; and it is an artery, or not.)
            if (w == "bleed") {
                int which = 0, artery = 0;
                double x = 0, deep = 0.08;
                std::sscanf(line, "%*s %d %lf %lf %d", &which, &x, &deep, &artery);
                Combatant& M = duel->man[0];
                const int seg = std::array{Abdomen, Thorax, ThighR, UpperArmR, Head, Neck}[which < 0 || which > 5 ? 0 : which];
                const V3 out = rotate(yaw_q(M.p.yaw), {0, 0, -1}), side = rotate(yaw_q(M.p.yaw), {1, 0, 0});
                M.flesh.blow(duel->w, M.h, seg, M.h.b(seg).x + out * M.h.b(seg).shapes[0].r + side * x, -out, side, true, deep, false, 9, 0, 0.1);
                Wound& y = M.flesh.wounds.back();
                if (artery) { y.parts |= 1u << static_cast<int>(Part::Femoral); y.pours = max2(y.pours, 0.018); }
                return state();
            }
            // (For whoever draws them: he is cut open, at belly 0 or chest 1, by such a cut: `slant` from level, + down to his left.)
            if (w == "gape") {
                int which = 0, much = 1;
                double slant = 0;
                std::sscanf(line, "%*s %d %lf %d", &which, &slant, &much);
                Combatant& M = duel->man[1];
                const int seg = which == 2 ? ThighR : which == 3 ? UpperArmR : which == 4 ? Head : which ? Thorax : Abdomen;
                const V3 out = rotate(yaw_q(M.p.yaw), {0, 0, -1}), side = rotate(yaw_q(M.p.yaw), {1, 0, 0});
                const double r = M.h.b(seg).shapes[0].r;
                M.flesh.blow(duel->w, M.h, seg, M.h.b(seg).x + out * r, -out, normalize(side * dcos(slant) + up * dsin(slant)), false, which == 4 ? 60 : 100, false, 20, 0, 0.1);
                Wound& y = M.flesh.wounds.back();
                y.opens = much && which < 2;
                if (y.opens && which == 0) M.bowel.open(M.h, y.seg, y.at, y.in, y.along);
                return state();
            }
            // (To see how it bleeds: a wound in the other man, chosen by `which`, so deep; a cut or a thrust; its artery open or not.)
            if (w == "slash" || w == "slash_me") {
                int which = 0, thrust = 0, artery = 0, open = 0;
                double slant = 0, deep = 0.05;
                std::sscanf(line, "%*s %d %lf %lf %d %d %d", &which, &slant, &deep, &thrust, &artery, &open);
                Combatant& M = duel->man[w == "slash" ? 1 : 0];
                const int seg = std::array{Head, Abdomen, Thorax, ThighR, Neck, UpperArmL}[which < 0 || which > 5 ? 0 : which];
                const V3 out = rotate(yaw_q(M.p.yaw), {0, 0, -1}), side = rotate(yaw_q(M.p.yaw), {1, 0, 0});
                M.flesh.blow(duel->w, M.h, seg, M.h.b(seg).x + out * M.h.b(seg).shapes[0].r, -out, normalize(side * dcos(slant) + up * dsin(slant)), thrust != 0, thrust ? deep : 90, false, 20, 0, 0.1);
                Wound& y = M.flesh.wounds.back();
                y.depth = deep;
                y.opens = open;
                if (artery) { y.parts |= 1u << static_cast<int>(Part::Femoral); y.pours = max2(y.pours, 0.018); }
                return state();
            }
            // (He is thrown down, or the player.)
            if (w == "fell") {
                int who = 1;
                std::sscanf(line, "%*s %d", &who);
                Combatant &M = duel->man[who ? 1 : 0], &O = duel->man[who ? 0 : 1];
                M.fells(duel->w, normalize(flat(M.p.root - O.p.root), {0, 0, 1}) * 2.9 + up * 0.5);
                return state();
            }
            // (One limb of one of them is hurt: who, which (Limb), how badly, 0..3, and which of its cords are cut, a bit each.)
            if (w == "limb") {
                int who = 0, which = 0, much = 0, cords = 0;
                std::sscanf(line, "%*s %d %d %d %d", &who, &which, &much, &cords);
                Combatant& M = duel->man[who ? 1 : 0];
                which = which < 0 || which >= limb_count ? 0 : which;
                much = much < 0 ? 0 : much > 3 ? 3 : much;
                M.cords[which] = static_cast<unsigned>(cords);
                if (which >= LegR) { M.leg_hurt[which - LegR] = much; M.lame = which - LegR; }
                M.hurt[static_cast<int>(which == ArmR ? Where::SwordArm : which == ArmL ? Where::LeftArm : Where::Legs)] = much;
                return state();
            }
            if (w == "kill") { duel->man[1].flesh.dead = true; return state(); }
            if (w == "hurt") {
                int p = 0, much = 0, side = 0;
                std::sscanf(line, "%*s %d %d %d", &p, &much, &side);
                Combatant& M = duel->man[0];
                if (p >= 0 && p < where_count) { M.hurt[p] = much < 0 ? 0 : much > 3 ? 3 : much; M.bound[p] = false; }
                if (p == static_cast<int>(Where::Brow)) M.eye = side ? 1 : 0;
                if (p == static_cast<int>(Where::Legs)) { M.lame = side ? 1 : 0; M.leg_hurt[0] = M.leg_hurt[1] = 0; }
                return state();
            }
            if (w == "pace") { double x = 1; std::sscanf(line, "%*s %lf", &x); duel->man[1].tempo = clamp(x, 0.5, 4); return state(); }
            if (w == "mend") { for (auto& m : duel->man) m.mend(); return state(); }
            if (w == "lose") { duel->man[0].disarm(duel->w, V3{0.35, 0, 0.25}); return state(); }
            if (w == "he") {
                int act = 0, cut = 0, strong = 0;
                std::sscanf(line, "%*s %d %d %d", &act, &cut, &strong);
                o.act = act == 1 ? Act::Cut : act == 2 ? Act::Thrust : act == 3 ? Act::Lunge : Act::None;
                o.cut = static_cast<Cut>(cut < 0 || cut >= cut_count ? 0 : cut);
                o.strong = strong;
                o.way = -1;
                o.hold = false;
                o.which = Foul::None;
                ++o.press;
                return state();
            }
        }
        if (w == "state") return state();
        // (How far the screen is into the next tick, 0..1: what is told after this is as it was between the two.)
        if (w == "at") { std::sscanf(line, "%*s %lf", &part); part = part >= 0 && part < 1 ? part : 0; between = true; return "{}"; }
        if (w == "step" || w == "both") {
            if (two != (w == "both")) return two ? "{\"error\":\"two players: both, not step\"}" : "{\"error\":\"one player: step, not both\"}";
            const char* p = std::strstr(line, w.c_str()) + w.size();
            char* end;
            const long n = std::strtol(p, &end, 10);
            Order o[2];
            const bool told = end != p;
            p = end;
            const int men = two ? 2 : 1;
            const int given = numbers(p), many = given == 27 * men ? 27 : given == 26 * men ? 26 : 24;
            if (!told || given != many * men || !order_from(p, o[0], many) || (two && !order_from(p, o[1], many))) return two ? "{\"error\":\"both wants forty-nine numbers\"}" : "{\"error\":\"step wants twenty-five numbers\"}";
            for (long i = 0; i < n && i < 240; ++i) {
                for (int k = 0; k <= (two ? 1 : 0); ++k)
                    if (!duel->minded[k]) duel->order[k] = o[k];
                if (partner.on && duel->still == 0) partner_acts();
                duel->step();
            }
            return state();
        }
        return "{\"error\":\"unknown word\"}";
    }
};

}  // namespace misura
