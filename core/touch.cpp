// Shapes meeting shapes, and hands holding handles.
#include "physics.hpp"
#include "solve.hpp"

namespace misura {
namespace {

// Closest points of two segments; s and t in 0..1.
void closest(const V3& p1, const V3& q1, const V3& p2, const V3& q2, double& s, double& t) {
    V3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
    double a = dot(d1, d1), e = dot(d2, d2), f = dot(d2, r);
    if (a < 1e-12 && e < 1e-12) { s = t = 0; return; }
    if (a < 1e-12) { s = 0; t = clamp(f / e, 0, 1); return; }
    double c = dot(d1, r);
    if (e < 1e-12) { t = 0; s = clamp(-c / a, 0, 1); return; }
    double b = dot(d1, d2), den = a * e - b * b;
    s = den > 1e-9 * a * e ? clamp((b * f - c * e) / den, 0, 1) : 0.5;
    t = (b * s + f) / e;
    if (t < 0) { t = 0; s = clamp(-c / a, 0, 1); }
    else if (t > 1) { t = 1; s = clamp((b - c) / a, 0, 1); }
}

// How far a shape reaches from its centre line in a direction (world), and
// the point of its surface there, relative to the line.
double reach(const Capsule& c, const Q& q, double t, const V3& n, V3& at) {
    double half = c.half_a + (c.half_b - c.half_a) * t;
    if (half <= 0) { at = n * c.r; return c.r; }
    // A lens: its thickness everywhere, and its width where n looks along it.
    V3 w = rotate(q, c.wide);
    double u = dot(n, w);
    at = w * (sign(u) * half * min2(1, absd(u) * 8)) + n * c.r;
    return absd(u) * half * min2(1, absd(u) * 8) + c.r;
}

constexpr double part_speed = 0.5;  // How fast overlapping shapes are drawn apart, m/s.

bool digit(int seg) {
    return (seg >= FingersR && seg <= ThumbtipR) || (seg >= FingersL && seg <= ThumbtipL);
}

constexpr double bone = 4000;  // What a palm or the breadth of a fist can push with, N.
// Whether the handle lies against the palm (rather than out in the fingers),
// and what then can bear a push into it.
double palm_bears(const Grip& g, const Body& H, const Body& W, const V3& palm) {
    if (g.in_fingers) return 0;
    V3 off = g.nominal_at - g.at_weapon;  // From the palm's place to where the handle's middle is.
    off -= g.axis * dot(off, g.axis);
    (void)H;
    return dot(rotate(W.q, off), palm) < 0.004 ? bone : 0;
}

// Of a limit shared by two loads, what one leaves for the other (0..1).
double left(double used, double limit) {
    if (limit <= 0) return 0;
    return dsqrt(max2(0, 1 - sqr(used / limit)));
}

// The way the palm faces, square to the handle, world.
V3 palm_of(const Grip& g, const Body& H, const V3& along) {
    if (absd(g.at_hand.x) < 1e-6) return {};
    V3 p = rotate(H.q, V3{sign(g.at_hand.x), 0, 0});
    return normalize(p - along * dot(p, along), V3{});
}


}  // namespace

bool blade_near(const Body& weapon, const V3& at, const Q& rotation, const Body& body, double margin) {
    for (const Capsule& c : weapon.shapes) {
        if (c.half_a <= 0) continue;
        const V3 a = at + rotate(rotation, c.a), b = at + rotate(rotation, c.b);
        for (const Capsule& part : body.shapes) {
            const V3 p = body.point(part.a), q = body.point(part.b);
            double s, t;
            closest(a, b, p, q, s, t);
            if (len2(vlerp(a, b, s) - vlerp(p, q, t)) < sqr(c.r + max2(c.half_a, c.half_b) + part.r + margin)) return true;
        }
    }
    return false;
}

bool World::held(int weapon) const {
    for (const auto& g : grips)
        if (g.on && g.weapon == weapon) return true;
    return false;
}

// The hand of this hold, or the forearm behind it.
bool World::of_that_arm(const Grip& g, const Body& flesh) const {
    const Body& H = bodies[g.hand];
    return H.owner == flesh.owner && (flesh.seg == H.seg || flesh.seg == H.seg - 1);
}

// His arm, and that of him which it can lie on: all but the arm it is part of, and his feet.
bool World::on_himself(const Body& a, const Body& b) const {
    if (a.owner != b.owner || a.steel || b.steel || (!a.own && !b.own)) return false;
    if (a.own && b.own) return (a.seg <= ThumbtipR) != (b.seg <= ThumbtipR);
    const int s = a.own ? b.seg : a.seg;
    return s <= Head || s == ThighR || s == ThighL || s == ShinR || s == ShinL;
}

bool World::may_touch(int i, int j) const {
    const Body &a = bodies[i], &b = bodies[j];
    if (a.inv_mass <= 0 && b.inv_mass <= 0) return false;
    if (a.shapes.empty() || b.shapes.empty()) return false;
    // Fingers are too slight to stop anything: the hand meets it.
    if (digit(a.seg) || digit(b.seg)) return false;
    if (!a.steel && !b.steel) return a.owner != b.owner || on_himself(a, b);
    if (a.steel && b.steel) return true;
    // A blade meets any body, his own too, but not the arm it is held in,
    // which always lies against it.
    const Body& flesh = a.steel ? b : a;
    int blade = a.steel ? i : j;
    for (const auto& g : grips) {
        if (!g.on || g.weapon != blade) continue;
        if (of_that_arm(g, flesh)) return false;
        // Getting up with it, he has it flat on the floor under his hand, and
        // kneels and leans over it: it does not trip him.
        if (g.slack && bodies[g.hand].owner == flesh.owner) return false;
    }
    return true;
}

bool World::lodged_in(int weapon, int owner) const {
    for (const auto& l : lodged)
        if (l.weapon == weapon && bodies[l.body].owner == owner) return true;
    return false;
}

// The point of a blade, where its last edged piece ends.
static const Capsule* point_of(const Body& W) {
    const Capsule* last = nullptr;
    for (const auto& c : W.shapes)
        if (c.half_a > 0) last = &c;
    return last;
}

// What the skin and what lies right under it can bear: more against a broad
// point, much more over the skull.
static double tough(const Capsule& c, int seg) {
    return clamp(c.half_b / 0.012, 0.6, 2) * (seg == 4 ? 12 : seg == 2 ? 2 : 1);
}

void World::lodge(int weapon, int body, const V3& at, const V3& y) {
    Lodged l;
    l.weapon = weapon;
    l.body = body;
    l.entry = unrotate(bodies[body].q, at - bodies[body].x);
    l.line = unrotate(bodies[body].q, y);
    l.since = tick;
    lodged.push_back(l);
}

// In a man's own hand. (A sword he holds pushes on him like any other thing, but it
// neither cuts nor pierces him: he minds his own edge, falling and rising too.)
bool World::held_by(int weapon, int owner) const {
    for (const auto& g : grips)
        if (g.on && g.weapon == weapon && bodies[g.hand].owner == owner) return true;
    return false;
}

bool World::goes_in(int weapon, int body, int shape, double along, const V3& at, const V3& in) {
    const Body &W = bodies[weapon], &F = bodies[body];
    const Capsule* c = point_of(W);
    if (!c || &W.shapes[shape] != c || along < 0.97 || F.inv_mass <= 0 || digit(F.seg) || held_by(weapon, F.owner)) return false;
    const V3 y = rotate(W.q, normalize(c->b - c->a));
    const double closing = dot(W.velocity_at(at) - F.velocity_at(at), y);
    // (It has to be the sword that comes: a man who walks onto a still one is not run through.)
    if (dot(y, in) < 0.4 || closing < 1 || dot(W.velocity_at(at), y) < 0.6) return false;
    const double behind = 0.5 * closing * closing / (point_weight(W, at - W.x, y) + point_weight(F, at - F.x, y));
    if (behind < 0.6 * tough(*c, F.seg)) return false;
    lodge(weapon, body, at, y);
    return true;
}

// After a tick: a point that was brought up with some speed, and is pressed on
// the skin harder than it can bear, goes in. (One merely walked into does not.)
void World::pierce() {
    for (const auto& e : touches) {
        const bool a_steel = bodies[e.a].steel;
        const int weapon = a_steel ? e.a : e.b, body = a_steel ? e.b : e.a;
        if (!bodies[weapon].steel || bodies[body].steel || bodies[body].inv_mass <= 0 || digit(bodies[body].seg)) continue;
        const Body &W = bodies[weapon], &F = bodies[body];
        const Capsule* c = point_of(W);
        if (!c || &W.shapes[a_steel ? e.sa : e.sb] != c || (a_steel ? e.ta : e.tb) < 0.97) continue;
        const V3 y = rotate(W.q, normalize(c->b - c->a)), in = a_steel ? e.n : -e.n;
        if (dot(y, in) < 0.4 || held_by(weapon, F.owner)) continue;
        Point* p = nullptr;
        for (auto& x : points_)
            if (x.weapon == weapon && x.body == body) p = &x;
        const double came = dot(W.velocity_at(e.at), y);
        const double met = max2(dot(a_steel ? -e.speed : e.speed, y), 0);
        if (!p) { points_.push_back({weapon, body, tick, 0}); p = &points_.back(); }
        if (tick - p->tick > 24) p->speed = 0;
        p->tick = tick;
        p->speed = max2(p->speed * 0.97, min2(met, max2(came, 0) + 0.5 * met));
        if (p->speed < 0.8 || e.impulse * 240 * dot(y, in) < 60 * tough(*c, F.seg)) continue;
        if (!lodged_in(weapon, F.owner)) lodge(weapon, body, e.at, y);
    }
}

void World::hold_lodged(double h) {
    for (size_t i = 0; i < lodged.size();) {
        Lodged& l = lodged[i];
        Body &W = bodies[l.weapon], &F = bodies[l.body];
        const Capsule* c = point_of(W);
        const V3 y = rotate(W.q, normalize(c->b - c->a)), tip = W.point(c->b), at = F.point(l.entry);
        l.depth = dot(tip - at, y);
        l.deepest = max2(l.deepest, l.depth);
        if (l.depth < -0.004) { lodged.erase(lodged.begin() + i); continue; }
        // The place on the blade that is in the opening is kept there.
        const V3 off = (at - tip) + y * l.depth, rw = at - W.x, rf = at - F.x;
        const V3 v = W.velocity_at(at) - F.velocity_at(at), vy = y * dot(v, y);
        auto give = [&](const V3& p) { apply_impulse(W, rw, p, 1); apply_impulse(F, rf, p, -1); };
        const V3 lack = off * 40 - (v - vy);
        const double s = len(lack);
        if (s > 1e-9) {
            const V3 n = lack / s;
            give(n * min2(s / (point_weight(W, rw, n) + point_weight(F, rf, n)), 900 * h));
        }
        // Along it, the drag: the more the broader, more going in than coming out.
        const double along = dot(v, y), broad = clamp(c->half_b / 0.012, 0.6, 2);
        const bool going_in = along > 0;
        const double drag = (going_in ? 45 + 350 * max2(l.depth, 0) + (F.seg == 4 ? 900 : F.seg == 2 && l.depth < 0.03 ? 90 : 0) : 25 + 100 * max2(l.depth, 0)) * broad;
        give(y * -clamp(along / (point_weight(W, rw, y) + point_weight(F, rf, y)), -drag * h, drag * h));
        // And held to the line of the wound, as well as so much flesh can.
        const V3 line = rotate(F.q, l.line), turn = qlog(from_to(y, line)), w = F.w - W.w;
        const V3 spin = turn * 30 + (w - y * dot(w, y));
        const double a = len(spin);
        if (a > 1e-9 && l.depth > 0.01) {
            const V3 n = spin / a;
            const double most = min2(25, 160 * l.depth) * h, want = a / (angular_weight(W, n) + angular_weight(F, n));
            const V3 j = n * min2(want, most);
            W.w += W.inv_inertia_world(j);
            F.w -= F.inv_inertia_world(j);
            if (want > most) {
                // Torn wider: it lies the way it has been levered.
                const double by = min2(len(turn), 2.0 * h);
                l.torn += by;
                l.line = unrotate(F.q, normalize(line + (y - line) * min2(1, by / max2(len(turn), 1e-9))));
            }
        }
        ++i;
    }
}

bool World::reached_for(const Grip& g) const {
    for (const auto& e : helps)
        if (e.hand == g.hand && e.thing == g.weapon) return true;
    return false;
}

void World::find_near() {
    near_was_.swap(near_);
    near_.clear();
    int n = static_cast<int>(bodies.size());
    bool any = false;
    for (int i = 0; i < n && !any; ++i) any = !bodies[i].led && (bodies[i].steel || bodies[i].owner != bodies[0].owner);
    if (!any) return;
    size_t k = 0;
    for (int i = 0; i < n; ++i) {
        if (bodies[i].led) continue;     // (What is led is no hindrance to the others, nor they to it.)
        for (int j = i + 1; j < n; ++j) {
            const Body &a = bodies[i], &b = bodies[j];
            if (b.led || (!a.steel && !b.steel && a.owner == b.owner && !on_himself(a, b))) continue;
            V3 d = b.x - a.x;
            double room = 0.05 + (len(a.v - b.v) + len(a.w) + len(b.w)) * params.dt * 1.5;
            // The longest half-extent about each centre of mass.
            auto size = [](const Body& q) {
                double m = 0;
                for (const auto& c : q.shapes) m = max2(m, max2(len(c.a), len(c.b)) + max2(c.r, max2(c.half_a, c.half_b)));
                return m;
            };
            if (len2(d) > 4.0 * 4.0) continue;
            double reach_ab = size(a) + size(b) + room;
            if (len2(d) > reach_ab * reach_ab || !may_touch(i, j)) continue;
            // An open hand about to close on this handle lies along it; it
            // does not knock against it. (Only the hand, only the handle,
            // and only when it is there and not flying past.)
            int round = -1;
            bool takes = false;  // Or reaching for it: then neither cross nor pommel keeps it off.
            if (a.steel != b.steel)
                for (const auto& g : grips) {
                    const Body &W = a.steel ? a : b, &H = a.steel ? b : a;
                    if (g.on || g.weapon != (a.steel ? i : j) || g.hand != (a.steel ? j : i) || g.handle_shape < 0) continue;
                    V3 palm = H.point(g.at_hand), off = unrotate(W.q, palm - W.x) - g.nominal_at;
                    if (len(off) < 0.12 && reached_for(g)) takes = true;
                    if (len(off - g.axis * dot(off, g.axis)) < 0.07 && len(W.velocity_at(palm) - H.velocity_at(palm)) < 1.5) round = g.handle_shape;
                }
            if (takes) continue;
            const bool in_him = a.steel != b.steel && lodged_in(a.steel ? i : j, a.steel ? b.owner : a.owner);
            for (int sa = 0; sa < static_cast<int>(a.shapes.size()); ++sa)
                for (int sb = 0; sb < static_cast<int>(b.shapes.size()); ++sb) {
                    if (round >= 0 && (a.steel ? sa : sb) == round) continue;
                    // A blade in a body goes through it; the cross does not.
                    if (in_him && (a.steel ? a.shapes[sa] : b.shapes[sb]).half_a > 0) continue;
                    Near q{i, j, sa, sb, {}, 1};
                    auto before = [](const Near& x, const Near& y) {
                        if (x.a != y.a) return x.a < y.a;
                        if (x.b != y.b) return x.b < y.b;
                        if (x.sa != y.sa) return x.sa < y.sa;
                        return x.sb < y.sb;
                    };
                    while (k < near_was_.size() && before(near_was_[k], q)) ++k;
                    if (k < near_was_.size() && !before(q, near_was_[k])) { q.side = near_was_[k].side; q.gap = near_was_[k].gap; }
                    near_.push_back(q);
                }
        }
    }
}

World::Meeting World::nearest(const Near& q) const {
    const Body &A = bodies[q.a], &B = bodies[q.b];
    const Capsule &ca = A.shapes[q.sa], &cb = B.shapes[q.sb];
    V3 a0 = A.point(ca.a), a1 = A.point(ca.b), b0 = B.point(cb.a), b1 = B.point(cb.b);
    double s, t;
    closest(a0, a1, b0, b1, s, t);
    V3 pa = vlerp(a0, a1, s), pb = vlerp(b0, b1, t), d = pb - pa;
    double l = len(d);
    // A blade against something round: the nearest point of the strip it
    // is, not of its middle line, so a touch on the flat pushes squarely
    // off the flat. (Two blades crossing meet by their outlines instead.)
    V3 offa{}, offb{};
    bool crossed = s > 0 && s < 1 && t > 0 && t < 1;
    bool strip = (ca.half_a > 0) != (cb.half_a > 0) && !(A.steel && B.steel && crossed);
    if (strip) {
        const Body& S = ca.half_a > 0 ? A : B;
        const Capsule& cs = ca.half_a > 0 ? ca : cb;
        V3& off = ca.half_a > 0 ? offa : offb;
        V3 wide = rotate(S.q, cs.wide);
        for (int k = 0; k < 3; ++k) {
            V3 to = ca.half_a > 0 ? pb - (pa + offa) : pa - (pb + offb);
            double half = lerp(cs.half_a, cs.half_b, ca.half_a > 0 ? s : t);
            off = wide * clamp(dot(off + to, wide), -half, half);
            closest(a0 + offa, a1 + offa, b0 + offb, b1 + offb, s, t);
            pa = vlerp(a0, a1, s);
            pb = vlerp(b0, b1, t);
        }
        d = pb + offb - pa - offa;
        l = len(d);
    }
    V3 n = l > 1e-7 ? d / l : (q.gap < 1 ? q.side : up);
    // Thin things can pass right through one another within a substep.
    // They have if, close as they were, each is now on the other's far
    // side; then the old side still counts.
    bool inner = s > 0 && s < 1 && t > 0 && t < 1;
    if (A.steel && B.steel && q.gap < 0.05 && inner && dot(n, q.side) < -0.2) {
        n = -n;
        l = -l;
    }
    V3 ra, rb;
    double gap;
    if (strip) {
        ra = offa + n * ca.r;
        rb = offb - n * cb.r;
        gap = l - ca.r - cb.r;
    } else {
        gap = l - reach(ca, A.q, s, n, ra) - reach(cb, B.q, t, -n, rb);
    }
    return {s, t, pa, pb, ra, rb, n, gap};
}

namespace {
// The farthest any part of a body is from its centre of mass.
double extent(const Body& q) {
    double m = 0;
    for (const auto& c : q.shapes) m = max2(m, max2(len(c.a), len(c.b)) + max2(c.r, max2(c.half_a, c.half_b)));
    return m;
}
// Two shapes farther apart than this cannot have come to each other: more than a blade is broad, and for
// two swords also more than they may be apart and yet have crossed (nearest).
constexpr double clear_of = 0.03, clear_of_steel = 0.09;
}  // namespace

// The led ones go where they are told, straight and at one speed. Where a blade strikes, its way is looked
// along, so that nothing it passes through in a tick is missed.
void World::carry() {
    for (auto& b : bodies)
        if (b.led) { b.x_prev = b.x; b.q_prev = b.q; }
    auto go = [&](Body& b, double u) {
        b.x = b.x_prev + b.v * (params.dt * u);
        b.q = qnormalize(qexp(b.w * (params.dt * u)) * b.q_prev);
    };
    std::vector<Near> close, swords;     // What may meet in this tick; and every two pieces of two swords.
    std::vector<int> moved;
    auto moves = [&](int i) { for (int k : moved) if (k == i) return; moved.push_back(i); };
    for (const auto& e : sweeps)
        for (int k = e.first; k < e.first + e.count; ++k) {
            const Body &W = bodies[e.blade], &O = bodies[k];
            if (k == e.blade || !W.led || !O.led || !may_touch(e.blade, k)) continue;
            const double size_w = extent(W), size_o = extent(O), far = (len(W.v - O.v) + len(W.w) * size_w + len(O.w) * size_o) * params.dt;
            const double room = size_w + size_o + far + clear_of_steel;
            if (len2(W.x - O.x) > room * room) continue;
            const int i = e.blade < k ? e.blade : k, j = e.blade < k ? k : e.blade;
            const bool steel = O.steel;
            for (int sa = 0; sa < static_cast<int>(bodies[i].shapes.size()); ++sa)
                for (int sb = 0; sb < static_cast<int>(bodies[j].shapes.size()); ++sb) {
                    Near q{i, j, sa, sb, {}, 1};
                    // Which side a blade has come from: of two swords that have crossed it is remembered for as long
                    // as they are near each other, and till they part they count as touching. Else it is as they
                    // lay when the tick began.
                    bool known = false;
                    if (steel)
                        for (const auto& x : crossed_)
                            if (x.a == i && x.b == j && x.sa == sa && x.sb == sb) { q = x; known = true; break; }
                    // (Too far apart to matter, it is enough to know how near they can have come since.)
                    const double least = far + (steel ? clear_of_steel : clear_of);
                    if (!known || (q.gap <= least && len2(q.side) == 0)) {
                        const Meeting m = nearest(q);
                        q.side = m.n;
                        q.gap = m.gap;
                    }
                    if (q.gap > least) {
                        if (steel) { q.gap -= far; q.side = {}; swords.push_back(q); }
                        continue;
                    }
                    moves(i);
                    moves(j);
                    close.push_back(q);
                }
        }
    std::vector<char> noted(close.size(), 0);
    if (!close.empty())
        for (int look = 1; look <= params.looks; ++look) {
            for (int i : moved) go(bodies[i], static_cast<double>(look) / params.looks);
            for (size_t k = 0; k < close.size(); ++k) {
                Near& q = close[k];
                const Meeting m = nearest(q);
                q.side = m.n;
                q.gap = m.gap;
                if (m.gap > 0.001 || noted[k]) continue;
                noted[k] = 1;
                const V3 at = (m.pa + m.ra + m.pb + m.rb) * 0.5;
                touches.push_back({q.a, q.b, q.sa, q.sb, at, m.n, m.s, m.t, 0, {}, bodies[q.b].velocity_at(at) - bodies[q.a].velocity_at(at)});
            }
        }
    for (auto& b : bodies)
        if (b.led) go(b, 1);
    for (const auto& q : close)
        if (bodies[q.a].steel && bodies[q.b].steel) swords.push_back(q);
    crossed_.swap(swords);
}

void World::find_touches(double h) {
    touch_.clear();
    for (auto& q : near_) {
        const Body &A = bodies[q.a], &B = bodies[q.b];
        const Capsule &ca = A.shapes[q.sa], &cb = B.shapes[q.sb];
        const auto [s, t, pa, pb, ra, rb, n, gap] = nearest(q);
        q.side = n;
        q.gap = gap;
        if (gap > 0.001) continue;
        if (A.steel != B.steel && (A.steel ? ca : cb).half_a > 0) {
            // A blade already in him does not touch his skin; and a point that
            // comes fast enough goes in there and then, before it is stopped.
            const int weapon = A.steel ? q.a : q.b, body = A.steel ? q.b : q.a;
            if (lodged_in(weapon, bodies[body].owner)) continue;
            if (goes_in(weapon, body, A.steel ? q.sa : q.sb, A.steel ? s : t, A.steel ? pa + ra : pb + rb, A.steel ? n : -n)) continue;
        }
        Touch c;
        c.a = q.a; c.b = q.b; c.sa = q.sa; c.sb = q.sb;
        c.ta = s; c.tb = t;
        c.n = n;
        c.la = unrotate(A.q, pa + ra - A.x);
        c.lb = unrotate(B.q, pb + rb - B.x);
        c.met = B.velocity_at(pb + rb) - A.velocity_at(pa + ra);
        c.vn = dot(c.met, n);
        // Already parting faster than that, they are left to part.
        c.spare = c.vn > part_speed ? max2(0, -gap) : max2(0, -gap - (max2(0, -c.vn) + part_speed) * h);
        touch_.push_back(c);
    }
}

void World::solve_touches(double h) {
    (void)h;
    for (auto& c : touch_) {
        Body &A = bodies[c.a], &B = bodies[c.b];
        V3 ra = rotate(A.q, c.la), rb = rotate(B.q, c.lb);
        // What they closed by in this substep is stopped. Shapes that were
        // already one inside the other part gently: overlap is not a spring.
        double depth = -dot(B.x + rb - A.x - ra, c.n) - c.spare;
        double w = point_weight(A, ra, c.n) + point_weight(B, rb, c.n);
        if (w <= 0) continue;
        if (depth > 0) {
            double dl = depth / w;
            c.lam_n += dl;
            apply_position(A, ra, c.n * dl, -1);
            apply_position(B, rb, c.n * dl, +1);
        }
        if (c.lam_n <= 0) continue;
        double mu = A.steel && B.steel ? params.steel_on_steel : (A.steel || B.steel ? params.steel_on_flesh : params.flesh_on_flesh);
        V3 slip = (B.x + rotate(B.q, c.lb) - B.x_prev - rotate(B.q_prev, c.lb)) -
                  (A.x + rotate(A.q, c.la) - A.x_prev - rotate(A.q_prev, c.la));
        slip -= c.n * dot(slip, c.n);
        double l = len(slip);
        V3 want = c.lam_t;
        if (l > 1e-12) {
            V3 t = slip / l;
            want -= t * (l / (point_weight(A, ra, t) + point_weight(B, rb, t)));
        }
        want = clamp_len(want, mu * c.lam_n);
        V3 more = want - c.lam_t;
        apply_position(A, ra, more, -1);
        apply_position(B, rb, more, +1);
        c.lam_t = want;
    }
}

void World::touch_velocities(double h) {
    for (auto& c : touch_) {
        Body &A = bodies[c.a], &B = bodies[c.b];
        V3 ra = rotate(A.q, c.la), rb = rotate(B.q, c.lb);
        double push = c.lam_n / h;
        double w = point_weight(A, ra, c.n) + point_weight(B, rb, c.n);
        double depth = -dot(B.x + rb - A.x - ra, c.n) - c.spare;
        if (w <= 0 || (push <= 0 && depth < -1e-6)) continue;
        V3 at = B.x + rb;
        V3 rel = B.velocity_at(at) - A.velocity_at(A.x + ra);
        double vn = dot(rel, c.n);
        // Steel rings back a little from a clash; flesh does not.
        double bounce = A.steel && B.steel && c.vn < -0.5 ? params.steel_bounce : 0;
        double goal = max2(-bounce * c.vn, 0);
        if (c.vn > 0) goal = c.vn;
        double j = 0;
        if (vn < goal && (bounce > 0 || vn < 0)) j = (goal - vn) / w;
        else if (vn > goal && c.lam_n > 0) j = -min2((vn - goal) / w, push);  // More push than was needed goes back.
        apply_impulse(A, ra, c.n * j, -1);
        apply_impulse(B, rb, c.n * j, +1);
        push = max2(push + j, 0);
        // And the rubbing is reckoned again, whole, for the push there
        // really was: never more than mu times it.
        double mu = A.steel && B.steel ? params.steel_on_steel : (A.steel || B.steel ? params.steel_on_flesh : params.flesh_on_flesh);
        V3 had = c.lam_t / h, rub = had;
        rel = B.velocity_at(at) - A.velocity_at(A.x + ra);
        V3 vt = rel - c.n * dot(rel, c.n);
        double st = len(vt);
        if (st > 1e-9) {
            V3 t = vt / st;
            rub -= t * (st / (point_weight(A, ra, t) + point_weight(B, rb, t)));
        }
        rub = clamp_len(rub, mu * push);
        apply_impulse(A, ra, rub - had, -1);
        apply_impulse(B, rb, rub - had, +1);
        if (push <= 0) continue;
        // One event a tick for each pair of shapes.
        TouchEvent* e = nullptr;
        for (auto& x : touches)
            if (x.a == c.a && x.b == c.b && x.sa == c.sa && x.sb == c.sb) e = &x;
        if (!e) {
            touches.push_back({c.a, c.b, c.sa, c.sb, at, c.n, c.ta, c.tb, 0, {}, c.met});
            e = &touches.back();
        }
        e->impulse += push;
        e->rub += rub;
    }
}

// How near a handle is to leaving the hand: 1, and it is out. Spun about its
// own length it is still in the fist; levered out of the fingers it is not.
static double leaving(const Grip& g) {
    const V3 off = g.at_weapon - g.nominal_at;
    const double slid = dot(off, g.axis), out = len(off - g.axis * slid);
    const double turned = dacos(clamp(dot(rotate(g.rest, g.axis), rotate(g.nominal, g.axis)), -1, 1));
    const double fore = g.on_blade ? g.to_cross : max2(g.half_length, g.to_cross), aft = g.to_pommel > 1e8 ? g.half_length : g.to_pommel + 0.03;
    return max2(slid > 0 ? slid / fore : -slid / aft, max2(out / (g.in_fingers ? 0.09 : 0.03), g.slack ? 0 : turned / (65 * deg)));
}

void World::solve_grips(double h) {
    double h2 = h * h;
    for (auto& g : grips) {
        if (!g.on || bodies[g.hand].led) continue;
        Body &H = bodies[g.hand], &W = bodies[g.weapon];
        const double firm = 1 + 9 * smoothstep((g.fast ? leaving(g) : 0) * 2 - 0.8);
        const double pull_ = g.pull * firm, across_ = g.across * firm, twist_ = g.slack ? min2(0.5, g.twist) : g.twist * firm, lever_ = g.slack ? min2(0.5, g.lever) : g.lever * firm;
        // The place first: most of a load's leverage goes with it.
        V3 along = rotate(W.q, g.axis);
        V3 rh = rotate(H.q, g.at_hand), rw = rotate(W.q, g.at_weapon);
        V3 d = H.x + rh - W.x - rw;
        double l = len(d);
        if (l > 1e-9) {
            V3 n = d / l;
            double w = point_weight(H, rh, n) + point_weight(W, rw, n);
            V3 want = g.lam + n * (l / w);
            double tw = dot(g.ang, along), lv = len(g.ang - along * tw);
            double f1 = pull_ * h2 * left(tw, twist_ * h2), f2 = across_ * h2 * left(lv, lever_ * h2);
            // Against the cross, or the pommel, it need not rely on friction.
            double slid = dot(g.at_weapon - g.nominal_at, g.axis);
            double fore = !g.on_blade && slid > g.to_cross - 1e-3 ? max2(f1, bone * h2) : f1;
            double aft = slid < 1e-3 - g.to_pommel ? 2 * f1 : f1;
            double al = clamp(dot(want, along), -aft, fore);
            // Pushed into the palm the handle bears on bone; only drawn out
            // of the hand, or along it, does it hang on the fingers.
            V3 ac = want - along * dot(want, along), palm = palm_of(g, H, along);
            double into = clamp(dot(ac, palm), 0, palm_bears(g, H, W, palm) * h2);
            ac = palm * into + clamp_len(ac - palm * into, f2);
            want = along * al + ac;
            V3 more = want - g.lam;
            apply_position(H, rh, more, -1);
            apply_position(W, rw, more, +1);
            g.lam = want;
        }
        // Then what turning is left.
        along = rotate(W.q, g.axis);
        V3 e = rotate(H.q, qlog(g.rest * conj(conj(H.q) * W.q)));
        double t = len(e);
        if (t > 1e-9) {
            V3 n = e / t;
            double w = angular_weight(H, n) + angular_weight(W, n);
            V3 want = g.ang + n * (t / w);
            double tw = dot(want, along);
            V3 lv = want - along * tw;
            // Skin that already holds the handle from sliding has that much
            // less to hold it from turning; and so for the palm's pressure.
            V3 rest = g.lam - along * dot(g.lam, along), palm = palm_of(g, H, along);
            double al = dot(g.lam, along), ac = len(palm_bears(g, H, W, palm) > 0 ? rest - palm * max2(0, dot(rest, palm)) : rest);
            double t1 = twist_ * h2 * left(al, pull_ * h2), t2 = lever_ * h2 * left(ac, across_ * h2);
            tw = clamp(tw, -t1, t1);
            want = along * tw + clamp_len(lv, t2);
            V3 more = want - g.ang;
            apply_rotation(H, more, -1);
            apply_rotation(W, more, +1);
            g.ang = want;
        }
    }
}

void World::settle_grips(double h) {
    double h2 = h * h;
    for (auto& g : grips) {
        if (!g.on || bodies[g.hand].led) continue;
        Body &H = bodies[g.hand], &W = bodies[g.weapon];
        const double firm = 1 + 9 * smoothstep((g.fast ? leaving(g) : 0) * 2 - 0.8);
        const double pull_ = g.pull * firm, across_ = g.across * firm, twist_ = g.slack ? min2(0.5, g.twist) : g.twist * firm, lever_ = g.slack ? min2(0.5, g.lever) : g.lever * firm;
        V3 along = rotate(W.q, g.axis);
        V3 side = g.lam - along * dot(g.lam, along), palm = palm_of(g, H, along);
        const bool borne = palm_bears(g, H, W, palm) > 0;
        double al = absd(dot(g.lam, along)), ac = len(borne ? side - palm * max2(0, dot(side, palm)) : side);
        double tw = absd(dot(g.ang, along)), lv = len(g.ang - along * dot(g.ang, along));
        double slid0 = dot(g.at_weapon - g.nominal_at, g.axis), push = dot(g.lam, along);
        const double raw = al;
        if (push > 0 && !g.on_blade && slid0 > g.to_cross - 1e-3) al = 0;       // Borne by the cross,
        if (push < 0 && slid0 < 1e-3 - g.to_pommel) al *= 0.5;   // or helped by the pommel.
        double a = pull_ > 0 ? al / (pull_ * h2) : 1, b = across_ > 0 ? ac / (across_ * h2) : 1;
        double c = twist_ > 0 ? tw / (twist_ * h2) : 1, d = lever_ > 0 ? lv / (lever_ * h2) : 1;
        double use = dsqrt(max2(a * a + c * c, b * b + d * d));
        g.strain = max2(g.strain, firm > 1 ? min2(1, use * firm) : use);
        const V3 at_was = g.at_weapon;
        const Q rest_was = g.rest;
        Q now = conj(H.q) * W.q;
        if (use > 0.999) {
            // Slipping: what the hand could not hold back it has let through.
            g.at_weapon = unrotate(W.q, H.x + rotate(H.q, g.at_hand) - W.x);
            g.rest = now;
            double past = dot(g.at_weapon - g.nominal_at, g.axis) - g.to_cross;
            if (past > 0 && !g.on_blade) g.at_weapon -= g.axis * past;  // The cross is as far as it goes.
        }
        // Drawn into the palm by the fingers, if nothing much pulls against it.
        if (g.in_fingers) {
            V3 o = g.at_weapon - g.nominal_at;
            o -= g.axis * dot(o, g.axis);
            double l = len(o);
            if (l < 0.002) g.in_fingers = false;
            else if (max2(a, b) < 0.6) g.at_weapon -= o * min2(1, 0.15 * h / l);
        }
        // Worked back to its place by the fingers, on the same terms. (They have
        // to overcome what presses it on the cross, and its rubbing in the palm.)
        if (g.seating) {
            const double rub = borne ? 0.35 * max2(0, dot(side, palm)) : 0;
            const double along_it = pull_ > 0 ? (raw + rub) / (pull_ * h2) : 1;
            V3 o = g.at_weapon - g.nominal_at;
            const V3 is = rotate(g.rest, g.axis), to = rotate(g.nominal, g.axis);
            const double l = len(o), tilt = dacos(clamp(dot(is, to), -1, 1));
            if (g.on_blade || (l < 0.002 && tilt < 0.03)) g.seating = false;
            else if (max2(max2(along_it, b), d) < 0.6) {
                if (l > 1e-6) g.at_weapon -= o * min2(1, 0.1 * h / l);
                if (tilt > 1e-6) g.rest = qnormalize(qslerp(Q{}, from_to(is, to), min2(1, 1.5 * h / tilt)) * g.rest);
            }
        }
        // Rolled by the fingers, while nothing much resists it.
        // (Pressed into the palm, it rubs there too.)
        double can = (g.finger_torque * min2(1, twist_ / 9 / max2(g.close, 0.05)) -
                      (borne ? 0.35 * 0.014 * max2(0, dot(side, palm)) / h2 : 0)) * h2;
        double to = tw < can && use < 0.5 ? g.roll : 0;
        g.rolling += clamp(to - g.rolling, -40 * h, 40 * h);
        if (g.rolling != 0) g.rest = qnormalize(g.rest * axis_angle(g.axis, g.rolling * h));
        if (leaving(g) > 1) {
            if (g.fast) { g.at_weapon = at_was; g.rest = rest_was; continue; }
            g.on = g.seating = false;
            g.free_for = 0;
        }
    }
}

}  // namespace misura
