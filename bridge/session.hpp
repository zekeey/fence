#pragma once
// What the game window may ask of the simulation, as lines of text, and what
// it is told, as JSON. The window never changes anything but the orders of
// the player's own fighter.
//
//   start A B LEVEL SEED [demo]   A and B are 0 sabre, 1 epee, 2 rapier; demo 1: both by the computer; 2: neither
//   shapes                        what every body is made of, once after start
//   step N FWD SIDE TURN LEAN CROUCH KNEEL GUARD ACT CUT HOLD PRESS STRONG
//       X Y MARKED MX MY MZ SKIP SX SY FOUL WHICH KEEP   N ticks of 1/240 s with these orders, then the state
//   state                         the state as it is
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
//     answer K                    body to body he does that: 1 dagger, 3 throw, 4 pin, 9 tears loose, 0 nothing
//     lose                        the player's sword is on the floor
#include <array>
#include <cstdio>
#include <memory>
#include <string>

#include "../core/duel.hpp"

namespace misura {

class Session {
    std::unique_ptr<Duel> duel = std::make_unique<Duel>();
    bool started = false, alone = false;
    std::string out;

    // The partner in the lessons.
    struct {
        bool on = false, wards = false, warding = false, answers = false, met = false, told = false;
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
        // (Body to body he does what he is told, and no more.)
        if (partner.told && B.doing != Doing::Clinched) { partner.told = false; o.act = Act::None; o.hold = false; }
        if (B.doing == Doing::Clinched) { duel->man[0].wind = max2(duel->man[0].wind, 0.45); duel->man[1].wind = 1; return; }
        if (!B.armed()) { o.act = Act::TakeUp; o.hold = true; return; }
        if (o.act == Act::TakeUp) { o.act = Act::None; o.hold = false; }
        const bool shows = A.doing == Doing::Raising || A.doing == Doing::Raised, comes = A.doing == Doing::Striking || A.doing == Doing::Lunging;
        if (partner.wards && shows && !partner.warding) {
            // He goes by the first he sees, and stays with it.
            if (partner.ward_at == 0) partner.ward_at = duel->w.tick + (partner.answers ? 16 : 50);
            else if (duel->w.tick >= partner.ward_at) {
                o.act = Act::Parry;
                o.cut = A.act == Act::Cut ? A.cut : Cut::Thrust;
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
            for (const auto& t : a.line) { put("["); text(t.name); text(t.plain); text(t.book); put(t.point ? "1" : "0"); put("],"); }
            put("["); text(a.thrust_name); text(a.thrust_plain); text(a.thrust_book); put("1],");
            put("["); text(a.lunge_name); text(a.lunge_plain); text(a.lunge_book); put("1]");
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

    std::string state() {
        Duel& d = *duel;
        char s[512];
        const Exchange& x = d.exchange;
        std::snprintf(s, sizeof s, "{\"t\":%ld,\"over\":%ld,\"winner\":%d,\"exchange\":[%d,%.3f,%.3f,%d],\"b\":[", d.w.tick, d.over, d.winner, x.blows, x.heat(), x.gap, x.longest);
        out = s;
        for (const auto& b : d.w.bodies) { v3(b.x); num(b.q.x, 5); num(b.q.y, 5); num(b.q.z, 5); num(b.q.w, 5); }
        close(']');
        put(",\"m\":[");
        for (int i = 0; i < 2; ++i) {
            const Combatant& m = d.man[i];
            const Body& W = d.w.bodies[m.weapon];
            const double in_him = m.in_him ? m.in_deep : 0;
            std::snprintf(s, sizeof s,
                          "{\"blood\":%.4f,\"loses\":%.5f,\"breath\":%.3f,\"wind\":%.3f,\"vigor\":%.3f,\"doing\":\"%s\",\"open\":%.2f,\"strong\":%d,\"charge\":%.2f,\"through\":%.2f,\"steps\":%d,\"cut\":%d,\"act\":%d,\"refused\":\"%s\",\"refused_at\":%ld,"
                          "\"armed\":%d,\"feet\":%d,\"out\":%d,\"dead\":%d,\"faces\":%.4f,\"yaw\":%.4f,\"guard\":%d,\"lodged\":%.3f,\"press\":%d,",
                          m.flesh.blood, m.flesh.dead ? 0 : m.flesh.loses(d.w.tick), m.flesh.breath, m.wind, m.h.vigor, doing_name(m.doing), m.open_for, m.strong ? 1 : 0, m.charge, clamp(m.t / max2(m.takes, 1e-3), 0, 1), m.p.steps, static_cast<int>(m.cut),
                          static_cast<int>(m.act), refused_name(m.refused), m.refused_at, m.armed() ? 1 : 0, m.on_feet() ? 1 : 0, m.flesh.out ? 1 : 0, m.flesh.dead ? 1 : 0, m.faces, m.p.yaw,
                          static_cast<int>(m.guard), in_him, m.pressed);
            put(s);
            std::snprintf(s, sizeof s, "\"steady\":%.3f,\"no_skip\":%d,\"same\":%d,\"skipped\":%.2f,\"running\":%d,\"opening_at\":%d,\"opening_for\":%.2f,\"opening\":[", m.steady, m.no_skip ? 1 : 0, m.same, min2(m.skipped, 9), m.running ? 1 : 0, m.opening_at, min2(m.opening_for, 9));
            put(s);
            v3(m.opening);
            close(']');
            // What he is at with his other hand, and what has been done to him.
            std::snprintf(s, sizeof s, ",\"foul\":%d,\"dust\":%d,\"blind\":%.3f,\"hobbled\":%.2f,\"wrests\":%d,\"unarmed_hits\":%d,\"fouled\":[",
                          static_cast<int>(m.foul), m.dust, m.blind, m.hobbled, m.wrests > 0 ? 1 : 0, m.unarmed_hits);
            put(s);
            for (int k : m.fouled) num(k, 0);
            close(']');
            std::snprintf(s, sizeof s, ",\"lock\":\"%s\",\"can\":%d,\"heaves\":%.3f,\"locked\":%.3f,\"lock_t\":%.3f,\"settled\":%.3f,\"unclinched\":%.2f,\"dagger\":[%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f]", lock_name(m.lock), (m.may_lock(Lock::Stab) ? 1 : 0) | (m.may_lock(Lock::Pin) ? 2 : 0) | (m.may_lock(Lock::Throw) ? 4 : 0) | (m.may_lock(Lock::Loose) ? 8 : 0), m.heaves, d.held.on ? d.held.t : 0.0, m.lock_t, m.settled, m.unclinched,
                          static_cast<int>(m.dagger), m.dagger_x.x, m.dagger_x.y, m.dagger_x.z, m.dagger_q.x, m.dagger_q.y, m.dagger_q.z, m.dagger_q.w);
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
                std::snprintf(s, sizeof s, "[%d,%d,%.4f,%.4f,%.5f,%u,%ld,", w.seg, static_cast<int>(w.kind), w.depth, w.length, w.pours + w.bleeds * dexp(-static_cast<double>(d.w.tick - w.tick) / (240 * 35)), w.parts, w.tick);
                put(s);
                v3(B.point(w.at)); v3(rotate(B.q, w.in)); v3(rotate(B.q, w.along));
                close(']');
                put(",");
            }
            close(']');
            put("},");
        }
        close(']');
        put(",\"e\":[");
        for (const auto& e : d.events) {
            std::snprintf(s, sizeof s, "[%d,%ld,%d,%.3f,%d,%d,%.4f,%u,%.2f,", static_cast<int>(e.kind), e.tick, e.who, e.strength, e.wound.seg, static_cast<int>(e.wound.kind), e.wound.depth, e.wound.parts, e.wound.speed);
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

public:
    std::string run(const char* line) {
        char word[16] = {};
        if (std::sscanf(line, "%15s", word) != 1) return "{\"error\":\"nothing asked\"}";
        const std::string w = word;
        if (w == "start") {
            int a = 0, b = 0, level = 1, demo = 0;
            unsigned long long seed = 1;
            std::sscanf(line, "%*s %d %d %d %llu %d", &a, &b, &level, &seed, &demo);
            auto one = [](int k) { return carried[k < 0 || k >= carried_count ? 0 : k]; };
            duel->start(one(a), one(b), level < 0 ? 0 : level > 2 ? 2 : level, seed);
            duel->minded[0] = demo == 1;
            // (Left alone he stands open, his sword low.)
            if (demo == 2) { duel->minded[1] = false; duel->order[1].guard = Guard::Low; }
            alone = demo == 2;
            partner = {};
            started = true;
            return state();
        }
        if (!started) return "{\"error\":\"not started\"}";
        if (w == "shapes") return shapes();
        // (And so far from the other man, root to root.)
        if (w == "place" && alone) {
            double far = 2;
            std::sscanf(line, "%*s %lf", &far);
            duel->man[1].p.root = duel->man[0].p.root + V3{0, 0, -far};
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
            o.keep = true;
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
            // (Body to body: 1 the dagger, 4 the pin, 3 the throw, 9 he tears loose, 0 nothing.)
            if (w == "answer") {
                int k = 0;
                std::sscanf(line, "%*s %d", &k);
                partner.told = true;
                o.act = Act::None;
                o.hold = false;
                if (k == 1) { o.act = Act::Thrust; ++o.press; }
                if (k == 4) { o.act = Act::Parry; o.hold = true; ++o.press; }
                if (k == 3) { o.which = Foul::Shove; o.marked = false; ++o.foul; }
                if (k == 9) { o.skip_x = 0; o.skip_y = -1; ++o.skip; }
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
                o.hold = false;
                o.which = Foul::None;
                ++o.press;
                return state();
            }
        }
        if (w == "state") return state();
        if (w == "step") {
            int n = 0, crouch = 0, kneel = 0, guard = 0, act = 0, cut = 0, hold = 0, press = 0, strong = 0;
            Order o;
            int marked = 0, keep = 0, which = 0;
            if (std::sscanf(line, "%*s %d %lf %lf %lf %lf %d %d %d %d %d %d %d %d %lf %lf %d %lf %lf %lf %d %lf %lf %d %d %d", &n, &o.fwd, &o.side, &o.turn, &o.lean, &crouch, &kneel, &guard, &act, &cut, &hold, &press, &strong, &o.x, &o.y, &marked, &o.mark.x, &o.mark.y, &o.mark.z, &o.skip, &o.skip_x, &o.skip_y, &o.foul, &which, &keep) != 25)
                return "{\"error\":\"step wants twenty-five numbers\"}";
            o.points = true;
            o.marked = marked;
            o.keep = keep;
            o.which = static_cast<Foul>(which < 0 || which >= foul_count ? 0 : which);
            o.crouch = crouch; o.kneel = kneel; o.hold = hold; o.press = press; o.strong = strong;
            o.guard = static_cast<Guard>(guard < 0 || guard >= static_cast<int>(Guard::Hanging) ? 0 : guard);
            o.act = static_cast<Act>(act < 0 || act > 5 ? 0 : act);
            o.cut = static_cast<Cut>(cut < 0 || cut >= cut_count ? 0 : cut);
            for (int i = 0; i < n && i < 240; ++i) {
                if (!duel->minded[0]) duel->order[0] = o;
                if (partner.on) partner_acts();
                duel->step();
            }
            return state();
        }
        return "{\"error\":\"unknown word\"}";
    }
};

}  // namespace misura
