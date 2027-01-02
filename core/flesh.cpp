// See flesh.hpp.
#include "flesh.hpp"

#include "solve.hpp"

namespace misura {
namespace {

// Where things lie, in the reference pose (as in anatomy.cpp): a round part
// from a to b, and what he loses when it is opened, as a share of all his
// blood a second. The rates are some three times those of life, so that a
// duel is decided in a minute rather than in five.
struct Organ {
    int seg;
    Part part;
    V3 a, b;
    double r;
    double pours;
    bool paired;      // The other side has the same.
};
const Organ organs[] = {
    {Head, Part::Brain, {0, 1.715, 0.01}, {0, 1.715, -0.03}, 0.060, 0.03, false},
    {Neck, Part::Carotid, {0.028, 1.50, -0.012}, {0.028, 1.60, -0.012}, 0.005, 0.066, true},
    {Neck, Part::Windpipe, {0, 1.50, -0.025}, {0, 1.60, -0.025}, 0.011, 0.002, false},
    {Neck, Part::Spine, {0, 1.50, 0.030}, {0, 1.60, 0.030}, 0.008, 0.001, false},
    {Thorax, Part::Heart, {-0.02, 1.36, -0.045}, {-0.04, 1.33, -0.05}, 0.038, 0.14, false},
    {Thorax, Part::Aorta, {0, 1.26, 0.045}, {0, 1.42, 0.02}, 0.011, 0.17, false},
    {Thorax, Part::Lung, {0.085, 1.29, 0}, {0.075, 1.42, 0}, 0.052, 0.010, true},
    {Thorax, Part::Spine, {0, 1.25, 0.080}, {0, 1.49, 0.080}, 0.010, 0.001, false},
    {ClavR, Part::Subclavian, {0.05, 1.455, -0.015}, {0.17, 1.45, 0}, 0.005, 0.045, true},
    {Abdomen, Part::Aorta, {0, 1.03, 0.05}, {0, 1.24, 0.05}, 0.010, 0.15, false},
    {Abdomen, Part::Liver, {0.08, 1.18, -0.01}, {0.01, 1.20, -0.03}, 0.045, 0.014, false},
    {Abdomen, Part::Stomach, {-0.04, 1.18, -0.03}, {-0.08, 1.15, -0.02}, 0.035, 0.006, false},
    {Abdomen, Part::Bowel, {-0.07, 1.08, -0.045}, {0.07, 1.08, -0.045}, 0.045, 0.007, false},
    {Abdomen, Part::Spine, {0, 1.03, 0.080}, {0, 1.24, 0.080}, 0.009, 0.001, false},
    {Pelvis, Part::Bowel, {-0.06, 0.99, -0.03}, {0.06, 0.99, -0.03}, 0.040, 0.007, false},
    {Pelvis, Part::Femoral, {0.03, 1.00, 0.0}, {0.085, 0.90, -0.05}, 0.005, 0.032, true},
    {UpperArmR, Part::Brachial, {0.158, 1.41, 0.005}, {0.165, 1.13, -0.01}, 0.003, 0.014, true},
    {ForearmR, Part::Radial, {0.175, 1.12, -0.012}, {0.180, 0.87, -0.022}, 0.0022, 0.006, true},
    {ThighR, Part::Femoral, {0.075, 0.88, -0.045}, {0.070, 0.55, 0.030}, 0.005, 0.028, true},
    {ShinR, Part::Tibial, {0.085, 0.50, 0.025}, {0.080, 0.10, 0.030}, 0.0025, 0.006, true},
};

// (Where they run to the bone, and are no more than cords: a cut there costs him the use of that joint.)
struct Tendon { int seg; Cord cord; V3 a, b; double r; };
const Tendon tendons[] = {
    {ThighR, Cord::Kneecap, {0.09, 0.60, -0.055}, {0.09, 0.51, -0.055}, 0.014},
    {ShinR, Cord::Kneecap, {0.09, 0.48, -0.045}, {0.09, 0.43, -0.040}, 0.011},
    {ThighR, Cord::Hamstring, {0.075, 0.62, 0.050}, {0.070, 0.51, 0.050}, 0.011},
    {ThighR, Cord::Hamstring, {0.105, 0.62, 0.050}, {0.110, 0.51, 0.050}, 0.011},
    {ShinR, Cord::Heel, {0.09, 0.24, 0.032}, {0.09, 0.09, 0.034}, 0.009},
    {FootR, Cord::Instep, {0.09, 0.085, -0.03}, {0.09, 0.045, -0.10}, 0.014},
    {UpperArmR, Cord::Elbow, {0.185, 1.22, 0.028}, {0.185, 1.15, 0.032}, 0.011},
    {UpperArmR, Cord::Elbow, {0.185, 1.20, -0.030}, {0.185, 1.15, -0.030}, 0.009},
    {ForearmR, Cord::Wrist, {0.170, 0.95, 0}, {0.170, 0.885, 0}, 0.012},
    {HandR, Cord::Wrist, {0.172, 0.855, 0}, {0.172, 0.80, 0}, 0.014},
};

// The bone in the middle of a part, by its thickness: the skull and the ribs
// are shells and are reckoned apart.
double bone_of(int seg) {
    switch (seg) {
        case UpperArmR: case UpperArmL: return 0.012;
        case ForearmR: case ForearmL: return 0.012;
        case ThighR: case ThighL: return 0.015;
        case ShinR: case ShinL: return 0.018;
        case HandR: case HandL: return 0.008;
        case Neck: return 0.018;
        case ClavR: case ClavL: return 0.008;
        case FootR: case FootL: return 0.02;
        default: return 0;
    }
}
constexpr double flesh_toughness = 7e3;    // J for each square metre cut through skin and muscle,
constexpr double bone_toughness = 60e3;    // and through bone.
// What it takes to come through the shell over what matters, J.
double shell(int seg) { return seg == Head ? 26 : seg == Thorax ? 9 : 0; }

int other_side(int seg) {
    if (seg >= ClavR && seg <= ThumbtipR) return seg + (ClavL - ClavR);
    if (seg >= ThighR && seg <= ToesR) return seg + (ThighL - ThighR);
    return seg;
}

// The nearest of a segment to a point.
double from_line(const V3& p, const V3& a, const V3& b) {
    const V3 d = b - a;
    return len(p - (a + d * clamp(dot(p - a, d) / max2(len2(d), 1e-12), 0, 1)));
}

}  // namespace

const char* part_name(Part p) {
    static const char* n[] = {"brain", "spine", "heart", "aorta", "carotid artery", "subclavian artery", "brachial artery", "radial artery",
                              "femoral artery", "tibial artery", "windpipe", "lung", "liver", "stomach", "bowel"};
    return n[static_cast<int>(p)];
}

const char* cord_name(Cord c) {
    static const char* n[] = {"knee tendon", "hamstring", "heel tendon", "foot tendon", "elbow tendon", "wrist tendon"};
    return n[static_cast<int>(c)];
}

double edge_depth(double energy, double radius, double bone, bool* reached_bone) {
    // Layer by layer: the wound is as wide as the part is there, and each
    // layer costs what it is tough.
    constexpr double step = 0.001;
    double depth = 0;
    if (reached_bone) *reached_bone = false;
    while (depth < 2 * radius) {
        const double s = depth + step / 2, wide = 2 * dsqrt(max2(0, 2 * radius * s - s * s));
        const double middle = absd(radius - s), in_bone = bone > middle ? 2 * dsqrt(bone * bone - middle * middle) : 0;
        const double cost = ((wide - in_bone) * flesh_toughness + in_bone * bone_toughness) * step;
        if (in_bone > 0 && reached_bone) *reached_bone = true;
        if (cost > energy) return depth + step * energy / cost;
        energy -= cost;
        depth += step;
    }
    return depth;
}

namespace {
constexpr unsigned arteries = 1u << static_cast<int>(Part::Heart) | 1u << static_cast<int>(Part::Aorta) | 1u << static_cast<int>(Part::Carotid) | 1u << static_cast<int>(Part::Subclavian) |
                              1u << static_cast<int>(Part::Brachial) | 1u << static_cast<int>(Part::Radial) | 1u << static_cast<int>(Part::Femoral) | 1u << static_cast<int>(Part::Tibial);
}  // namespace

double Flesh::spurts(long) const {
    double s = 0;
    for (const auto& w : wounds) if (w.parts & arteries) s += w.pours * w.leaks;
    return dead ? 0 : s;
}
double Flesh::loses(long tick) const {
    double s = 0;
    for (const auto& w : wounds) s += (w.pours + w.bleeds * dexp(-static_cast<double>(tick - w.tick) / (240 * 35))) * w.leaks;  // Flesh closes; vessels do not.
    // Less is driven out as less is left to drive.
    return s * clamp((blood - 0.2) / 0.6, 0.15, 1);
}

// What a wound crosses on its way down, and what that costs him.
void Flesh::reach(Wound& now, const Human& h, double radius, bool spared) {
    const int seg = now.seg;
    // What lies on the way.
    const SegmentDef& S = h.plan.seg[seg];
    for (const auto& o : organs) {
        if (spared && (o.part == Part::Heart || o.part == Part::Aorta || o.part == Part::Carotid)) continue;
        const bool mirrored = o.paired;
        for (int side = 0; side < (mirrored ? 2 : 1); ++side) {
            const int where = side ? other_side(o.seg) : o.seg;
            if (where != seg) continue;
            const double sx = side ? -1 : 1;
            const V3 a = V3{o.a.x * sx, o.a.y, o.a.z} - S.com, b = V3{o.b.x * sx, o.b.y, o.b.z} - S.com;
            bool reached = false;
            for (int i = 1; i <= 24 && !reached; ++i) {
                const V3 p = now.at + now.in * (now.depth * i / 24);
                if (now.kind == Wound::Pierced) reached = from_line(p, a, b) < o.r + 0.006;
                else
                    for (int j = -4; j <= 4 && !reached; ++j) reached = from_line(p + now.along * (now.length * j / 8), a, b) < o.r + 0.002;
            }
            if (reached && now.kind != Wound::Scratch && now.kind != Wound::Blunt) {
                now.parts |= 1u << static_cast<int>(o.part);
                now.pours += o.pours * (now.kind == Wound::Pierced ? 0.8 : 1);
            }
        }
    }
    if (now.kind == Wound::Cut || now.kind == Wound::Pierced)
        for (const auto& o : tendons)
            for (int side = 0; side < 2; ++side) {
                if ((side ? other_side(o.seg) : o.seg) != seg) continue;
                const double sx = side ? -1 : 1;
                const V3 a = V3{o.a.x * sx, o.a.y, o.a.z} - S.com, b = V3{o.b.x * sx, o.b.y, o.b.z} - S.com;
                bool cut = false;
                for (int i = 0; i <= 12 && !cut; ++i) {
                    const V3 p = now.at + now.in * (now.depth * i / 12);
                    if (now.kind == Wound::Pierced) cut = from_line(p, a, b) < o.r;
                    else for (int j = -4; j <= 4 && !cut; ++j) cut = from_line(p + now.along * (now.length * j / 8), a, b) < o.r;
                }
                if (cut) now.cords |= 1u << static_cast<int>(o.cord);
            }
    const double area = now.depth * now.length * 1e4;   // cm2.
    if (now.kind != Wound::Blunt) now.bleeds = min2(0.007, 0.00011 * area * (now.kind == Wound::Pierced ? 2 : 1));
    // What of the limb is left to pull with.
    if (now.kind == Wound::Cut || now.kind == Wound::Pierced) {
        const double part = clamp(now.kind == Wound::Pierced ? 0.25 * min2(1, now.depth / radius) : now.depth / (1.6 * radius), 0, 1);
        const bool trunk = seg == Pelvis || seg == Abdomen || seg == Thorax || seg == Neck || seg == Head;
        left[seg] = min2(left[seg], 1 - (trunk ? 0.45 : 0.9) * part);
        if (now.bone && now.depth > 1.1 * radius) left[seg] = min2(left[seg], 0.08);  // The bone is through.
        if (now.parts & 1u << static_cast<int>(Part::Spine)) {
            // Nothing below it answers any more.
            for (int i = ThighR; i < seg_count; ++i) left[i] = 0.03;
            if (seg == Neck) for (int i = 1; i < seg_count; ++i) left[i] = 0.02;
        }
    }
}

void Flesh::add(const Wound& now, int& place, long tick) {
    if (place >= 0) {
        wounds.erase(wounds.begin() + place);
        for (auto& m : met_) if (m.wound > place) --m.wound;
        for (auto& t : thrusts_) if (t.wound > place) --t.wound;
    }
    wounds.push_back(now);
    wounds.back().grew = tick;
    place = static_cast<int>(wounds.size()) - 1;
}

int Flesh::struck(World& w, Human& h) {
    int changed = 0;
    const int first = h.first_body, last = first + seg_count;
    for (const auto& e : w.touches) {
        const bool a_steel = w.bodies[e.a].steel;
        const int blade = a_steel ? e.a : e.b, flesh = a_steel ? e.b : e.a;
        if (!w.bodies[blade].steel || flesh < first || flesh >= last || w.held_by(blade, w.bodies[flesh].owner)) continue;
        const Body &W = w.bodies[blade], &F = w.bodies[flesh];
        const int seg = flesh - first, shape = a_steel ? e.sa : e.sb;
        const Capsule &c = W.shapes[shape], &f = F.shapes[a_steel ? e.sb : e.sa];
        const V3 in = a_steel ? e.n : -e.n;                  // Into the flesh.
        const V3 going = a_steel ? -e.speed : e.speed;       // Of the blade against it.
        const V3 y = rotate(W.q, normalize(c.b - c.a));
        // One blow is one wound: only if it drives harder than when it met does it go deeper.
        Met* met = nullptr;
        for (auto& m : met_)
            if (m.weapon == blade && m.seg == seg) met = &m;
        if (met && w.tick - met->tick > 30) *met = {blade, seg, w.tick, 0, -1};
        if (!met) { met_.push_back({blade, seg, w.tick, 0, -1}); met = &met_.back(); }
        met->tick = w.tick;

        Wound now;
        now.seg = seg;
        now.by = blade;
        now.tick = w.tick;
        now.at = unrotate(F.q, e.at - F.x);
        now.in = unrotate(F.q, in);
        now.along = unrotate(F.q, y);
        now.speed = len(going);
        const bool edged = c.half_a > 0;
        const V3 r = e.at - W.x;
        // (A thrust is reckoned below, when the point has gone in.)
        const bool lies = [&] { for (const auto& l : w.lodged) if (l.weapon == blade && w.bodies[l.body].owner == F.owner) return true; return false; }();
        if (lies) continue;
        const double into = dot(going, in);
        const V3 slides = going - in * into;
        double leads = 0;
        if (edged) {
            // The edge has to lead the way the blade goes, not merely face the skin.
            const V3 edge = rotate(W.q, c.wide), way = normalize(going - y * dot(going, y), in);
            // (The rapier's edges are there, but narrow; the scimitar has one.)
            leads = max2(dot(edge, way), W.shapes.size() > 6 ? 0 : -dot(edge, way)) * (c.half_b < 0.011 ? 0.45 : 1);
        }
        const bool cuts = leads > 0.35;
        // What it brings with it (the hands are behind it too), and while it is
        // pressed on him and drawn along, the work of that.
        if (into > 1.5) {
            const double blow = 0.65 * into * into / point_weight(W, r, in);
            if (blow * (cuts ? leads * leads : 1) > met->blow * (met->cuts ? 1 : 0) + (met->cuts || cuts ? 0 : met->blow)) {
                met->blow = blow * (cuts ? leads * leads : 1);
                met->cuts = cuts;
            }
        }
        if (cuts && len(going) > 2) met->drawn += e.impulse * len(slides) * leads;
        const double energy = met->blow + (met->cuts ? met->drawn : 0);
        if (energy < 0.8 || energy <= met->energy * 1.1) continue;
        if (met->cuts) {
            const double over = energy - shell(seg);
            now.kind = Wound::Cut;
            // Along the part, the cut is as much longer.
            const double length = absd(dot(f.b - f.a, now.along)), round = 2 * f.r;
            now.depth = edge_depth(max2(over, 0) * round / (round + length), f.r, bone_of(seg), &now.bone);
            if (over <= 0) now.depth = min2(0.0035, energy / 2000);
            const double under = min2(now.depth, f.r);
            now.length = 2 * dsqrt(max2(0, 2 * f.r * under - under * under)) + length;
            if (now.depth < 0.004) now.kind = Wound::Scratch;
        } else {
            if (energy < 4) continue;
            now.kind = Wound::Blunt;
        }
        now.speed = met->wound >= 0 ? max2(wounds[met->wound].speed, now.speed) : now.speed;
        met->energy = energy;
        reach(now, h, f.r);
        add(now, met->wound, w.tick);
        ++changed;
    }
    // Blades that are in him: a wound to each part they pass through.
    for (const auto& l : w.lodged) {
        if (l.body < first || l.body >= last) continue;
        const Body &W = w.bodies[l.weapon], &E = w.bodies[l.body];
        const Capsule* c = nullptr;
        for (const auto& x : W.shapes) if (x.half_a > 0) c = &x;
        const V3 y = rotate(W.q, normalize(c->b - c->a)), from = E.point(l.entry);
        const int steps = static_cast<int>(l.deepest / 0.01) + 1;
        for (int seg = 0; seg < seg_count; ++seg) {
            const Body& F = w.bodies[first + seg];
            int inside = 0, begins = -1;
            double radius = 0.05;
            for (int k = 0; k <= steps; ++k) {
                const V3 p = unrotate(F.q, from + y * min2(k * 0.01, l.deepest) - F.x);
                for (const auto& f : F.shapes)
                    if (from_line(p, f.a, f.b) < f.r) { if (begins < 0) begins = k; ++inside; radius = f.r; break; }
            }
            const bool here = first + seg == l.body;
            if (!inside && !here) continue;
            const double depth = here ? min2(l.deepest, max2(inside * 0.01, 0.01)) : inside * 0.01;
            Thrust* t = nullptr;
            for (auto& x : thrusts_) if (x.weapon == l.weapon && x.since == l.since && x.seg == seg) t = &x;
            if (!t) { thrusts_.push_back({l.weapon, seg, l.since, -1, 0}); t = &thrusts_.back(); }
            if (depth < t->depth + 0.01) continue;
            t->depth = depth;
            Wound now;
            now.kind = Wound::Pierced;
            now.seg = seg;
            now.by = l.weapon;
            now.tick = t->wound >= 0 ? wounds[t->wound].tick : w.tick;
            now.at = unrotate(F.q, from + y * (max2(begins, 0) * 0.01) - F.x);
            now.in = unrotate(F.q, y);
            now.along = unrotate(F.q, rotate(W.q, c->wide));
            now.depth = depth;
            now.length = 2 * c->half_b + 0.01;
            now.speed = dot(W.v - F.v, y);
            reach(now, h, radius);
            add(now, t->wound, w.tick);
            ++changed;
        }
    }
    return changed;
}

const Wound& Flesh::blow(World& w, Human& h, int seg, const V3& at, const V3& in, const V3& along, bool thrust, double force, bool deadly, double speed, int by, double worth, bool spared) {
    const Body& F = h.b(seg);
    const Capsule* f = &F.shapes[0];
    double near = 1e9;
    const V3 here = unrotate(F.q, at - F.x);
    for (const auto& c : F.shapes) {
        const double d = from_line(here, c.a, c.b) - c.r;
        if (d < near) { near = d; f = &c; }
    }
    Wound now;
    now.seg = seg;
    now.by = by;
    now.tick = w.tick;
    now.at = here;
    now.in = unrotate(F.q, in);
    now.along = unrotate(F.q, along);
    now.speed = speed;
    if (thrust) {
        now.kind = Wound::Pierced;
        now.depth = min2(force, 2 * f->r);
        now.length = 0.03;
    } else {
        now.kind = Wound::Cut;
        const double length = absd(dot(f->b - f->a, now.along)), round = 2 * f->r;
        now.depth = max2(0.006, edge_depth(max2(force - shell(seg), 0) * round / (round + length), f->r, bone_of(seg), &now.bone));
        const double under = min2(now.depth, f->r);
        now.length = 2 * dsqrt(max2(0, 2 * f->r * under - under * under)) + length;
    }
    reach(now, h, f->r, spared);
    if (!deadly) now.parts &= ~(1u << static_cast<int>(Part::Brain) | 1u << static_cast<int>(Part::Spine));
    now.bleeds *= 0.5;
    now.pours *= 0.5;
    // What it costs him at once: more in the trunk than in a limb, most in the head.
    const bool head = seg == Head || seg == Neck, trunk = seg == Pelvis || seg == Abdomen || seg == Thorax;
    const double hard = thrust ? now.depth / 0.10 : now.depth / 0.027;
    const double shed = (head ? 0.052 : trunk ? 0.036 : 0.024) * clamp(0.55 + 0.45 * hard, 0.6, 1.9) * worth;
    if (blood > keeps) blood = max2(keeps, blood - shed);
    now.shed = shed;
    // (A skull stops what has not all a man's strength behind it: that is a cut to the bone, or a point that slides along it.
    // What goes through it kills him, in `live`.)
    if (seg == Head && !(now.parts >> static_cast<int>(Part::Brain) & 1)) { now.depth = min2(now.depth, thrust ? 0.014 : 0.0105); now.bone = true; }
    // A hurt limb is slower; it is not lost to him.
    for (double& x : left) x = max2(x, 0.35);
    int place = -1;
    add(now, place, w.tick);
    return wounds.back();
}

void Flesh::live(Human& h, long tick, double dt) {
    if (dead) return;
    // What spurts goes on till he is dead of it; the rest comes to an end of itself.
    const double spurt = spurts(tick) * dt, seeps = loses(tick) * dt - spurt;
    if (blood > keeps) blood = max2(keeps, blood - seeps);
    blood = max2(0, blood - spurt);
    unsigned all = 0;
    int lungs = 0;
    bool neck = false;
    for (const auto& w : wounds) {
        all |= w.parts;
        neck = neck || (w.seg == Neck && (w.parts >> static_cast<int>(Part::Spine) & 1));
        lungs += (w.parts >> static_cast<int>(Part::Lung)) & 1;
    }
    auto has = [&](Part p) { return (all >> static_cast<int>(p)) & 1; };
    const double air = has(Part::Windpipe) ? 0.35 : lungs > 1 ? 0.45 : lungs ? 0.7 : 1;
    breath = move_to(breath, air, 0.08 * dt);
    // Strength ebbs, over a second or two; it does not vanish at a stroke.
    for (int i = 1; i < seg_count; ++i) h.limb_strength[i] = move_to(h.limb_strength[i], left[i], 0.8 * dt);
    h.vigor = clamp((blood - 0.45) / 0.35, 0.25, 1) * (0.5 + 0.5 * breath);
    if (slain) { dead = out = true; cause = cause ? cause : all; }
    if (has(Part::Brain)) { dead = out = true; cause = 1u << static_cast<int>(Part::Brain); }
    if (neck) out = true;             // He knows no more (the cord cut in the neck, he does not breathe),
    if (blood < faints || neck) { dead = out = true; cause = cause ? cause : all; }  // and dies.
    // (Senseless, he does not come to again: a few seconds, and it is over.)
    still = out ? still + dt : 0;
    if (still > 4 && !dead) { dead = true; cause = cause ? cause : all; }
    if (out && !h.limp) h.set_limp(true);
}

}  // namespace misura
