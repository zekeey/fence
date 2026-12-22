// The controlled body: standing, holding against pushes, leaning, walking,
// turning, crouching, and the parts of stage 1 not working yet (recorded as TODO, not hidden).
// Writes contact sheets to docs/visual/ for a look by eye.
#include <cstring>

#include "check.hpp"
#include "control.hpp"
#include "sketch.hpp"

using namespace misura;

struct Rig {
    World w;
    Human h;
    Controller c;
    Intent in;
    bool fell = false;
    int max_steps = 0;
    Rig() {
        h = Human::spawn(w, make_body_plan(), {0, 0, 0}, 0, 0);
        h.pose(standing_guard(), {0, 0, 0}, 0);
        c.reset(h);
    }
    void tick() {
        c.update(h, in, w.params.dt);
        w.step();
        h.update_muscles(w.params.dt);
        if (c.mode == Mode::Fall || c.mode == Mode::Down) fell = true;
    }
};

static void quiet_standing() {
    Rig r;
    V3 f0 = r.c.sole(r.h, 0), f1 = r.c.sole(r.h, 1);
    double sway = 0;
    for (int t = 0; t < 240 * 10; ++t) {
        r.tick();
        if (t > 240) sway = max2(sway, len(flat(r.c.com - (f0 + f1) * 0.5) - V3{0, 0, 0}));
    }
    double slide = max2(len(r.c.sole(r.h, 0) - f0), len(r.c.sole(r.h, 1) - f1));
    check::that(!r.fell && r.c.steps == 0, "stands for 10 s without stepping or falling", "%.0f steps", r.c.steps);
    check::that(slide < 0.005, "the feet do not creep on the floor", "%.4f m", slide);
    check::that(sway < 0.06, "the centre of mass stays over the feet", "%.3f m from their middle", sway);
    check::that(r.h.b(Pelvis).x.y > 0.88, "at standing height", "pelvis %.3f m", r.h.b(Pelvis).x.y);
}

static bool push(V3 dir, double newtons, int& steps, sketch::Sheet* sheet = nullptr) {
    Rig r;
    int k = 0;
    for (int t = 0; t < 240 * 5; ++t) {
        r.w.bodies[r.h.first_body + Thorax].force = (t >= 240 && t < 264) ? dir * newtons : V3{};
        r.tick();
        if (sheet && t >= 228 && (t - 228) % 12 == 0 && k < sheet->cols) sheet->panel(k++, r.w, flat(r.c.com));
    }
    steps = r.c.steps;
    return !r.fell && r.c.mode == Mode::Stand;
}

static void pushes() {
    const V3 dirs[4] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}};
    const char* names[4] = {"forward", "backward", "to the right", "to the left"};
    for (int i = 0; i < 4; ++i) {
        int steps = 0;
        char what[120];
        std::snprintf(what, sizeof what, "a 100 N push for 0.1 s %s at the chest is held", names[i]);
        bool ok = push(dirs[i], 100, steps);
        check::that(ok, what, "%.0f steps", steps);
    }
    for (int i = 0; i < 4; ++i) {
        int steps = 0;
        char what[120];
        std::snprintf(what, sizeof what, "a 300 N push %s is caught by stepping", names[i]);
        check::that(push(dirs[i], 300, steps), what, "%.0f steps", steps);
    }
    int steps = 0;
    check::that(!push({0, 0, -1}, 1200, steps), "a 1200 N shove forward knocks him down");
    sketch::Sheet sh(16, 1, 150, 220, 90);
    push({0, 0, -1}, 200, steps, &sh);
    sketch::write_png(sh.im, "docs/visual/push-forward-200N.png");
}

// Kneeling is on the knee, not above it.
static void kneeling() {
    Rig r;
    sketch::Sheet sh(14, 1, 140, 200, 75);
    int first = -1, held = 0, since = 0, p = 0;
    const int up = 240 * 7;
    for (int t = 0; t < 240 * 13; ++t) {
        r.in.kneel = t > 240 && t < up;
        r.tick();
        bool on = r.h.floor_force(ShinL) > 20;
        if (on && first < 0) first = t;
        if (first >= 0 && t < up) { ++since; held += on; }
        if (t >= 240 && (t - 240) % 200 == 0 && p < 14) sh.panel(p++, r.w, flat(r.c.com));
    }
    check::that(first > 0 && held > 0.9 * since, "kneels with the knee on the floor and keeps it there", "down %.1f s after he is told to, %.0f %% of the time",
                (first - 240) / 240.0, since ? 100.0 * held / since : 0);
    check::that(!r.fell && r.c.mode == Mode::Stand, "and stands up again");
    sketch::write_png(sh.im, "docs/visual/kneeling.png");
}

static void getting_up() {
    for (int k = 0; k < 3; ++k) {
        Rig r;
        V3 f = k == 0 ? V3{0, 0, -1300} : (k == 1 ? V3{0, 0, 1300} : V3{1300, 0, 0});
        const char* what[3] = {"shoved over forward, he gets up again", "shoved over backward, he gets up again",
                               "shoved over sideways, he gets up again"};
        sketch::Sheet sh(24, 1, 130, 200, 70);
        int down = -1, up_at = -1, p = 0;
        for (int t = 0; t < 240 * 18 && up_at < 0; ++t) {
            r.w.bodies[r.h.first_body + Thorax].force = t >= 240 && t < 264 ? f : V3{};
            r.tick();
            if (down < 0 && r.c.mode == Mode::Down) down = t;
            if (down >= 0 && t % 96 == 0 && p < 24) sh.panel(p++, r.w, flat(r.c.com), heading(r.h.b(Pelvis).q));
            if (down >= 0 && r.c.mode == Mode::Stand && r.h.b(Pelvis).x.y > 0.88 && len(r.c.com_vel) < 0.1) up_at = t;
        }
        check::that(down >= 0 && up_at > 0, what[k], "%.1f s after going down", (up_at - down) / 240.0);
        if (k == 0) sketch::write_png(sh.im, "docs/visual/getting-up.png");
    }
}

static void leaning() {
    Rig r;
    double lowest_tilt = 0;
    for (int t = 0; t < 240 * 6; ++t) {
        r.in.lean = t > 240 && t < 240 * 3 ? 1 : (t >= 240 * 3 && t < 240 * 5 ? -1 : 0);
        r.tick();
        if (t == 240 * 3 - 1 || t == 240 * 5 - 1) {
            V3 head = r.h.b(Head).x - r.h.b(Pelvis).x;
            lowest_tilt = t < 240 * 4 ? head.x : (lowest_tilt > 0 && head.x < 0 ? min2(lowest_tilt, -head.x) : 0);
        }
    }
    check::that(!r.fell && r.c.steps == 0, "Q and E lean the trunk both ways without a step", "%.0f steps", r.c.steps);
    check::that(lowest_tilt > 0.08, "and the head really goes out to each side", "%.3f m", lowest_tilt);
}

static void act(const char* what, bool hard, void (*set)(Intent&, int)) {
    Rig r;
    for (int t = 0; t < 240 * 10; ++t) {
        set(r.in, t);
        r.tick();
    }
    bool ok = !r.fell && r.c.mode == Mode::Stand;
    if (hard) check::that(ok, what, "%.0f steps", r.c.steps);
    else check::todo(ok, what, "%.0f steps", r.c.steps);
}

// A new round in a used world, with a used controller, is the same round.
static void fresh_start() {
    auto play = [](World& w, Human& h, Controller& c) {
        h.fatigue.fill(0);
        for (int i = 1; i < seg_count; ++i) { h.j(i).drive = Drive{}; h.j(i).rel_w = {}; }
        h.pose(standing_guard(), {}, 0);
        c.reset(h);
        Intent in;
        for (int t = 0; t < 720; ++t) {
            in.move = t > 100 ? V3{0.2, 0, -0.5} : V3{};
            c.update(h, in, w.params.dt);
            w.step();
            h.update_muscles(w.params.dt);
        }
        return w.hash();
    };
    World w;
    Human h = Human::spawn(w, make_body_plan(), {}, 0, 0);
    Controller c;
    uint64_t first = play(w, h, c), again = play(w, h, c);
    check::that(first == again, "a second round in the same world repeats the first, bit for bit");
}

static void slack_moment() {
    Rig r;
    for (int t = 0; t < 240 * 5; ++t) {
        r.h.limp = t >= 480 && t < 492;  // 50 ms.
        r.tick();
    }
    check::that(!r.fell && r.c.mode == Mode::Stand, "a 50 ms loss of all muscle does not put a standing man down");
}

static void arm_firmness() {
    double give[2];
    for (int k = 0; k < 2; ++k) {
        Rig r;
        r.in.arm_stiffness = k ? 1.0 : 0.2;
        V3 at{};
        for (int t = 0; t < 480; ++t) {
            if (t == 240) at = r.h.b(HandR).x - r.h.b(Thorax).x;
            r.h.b(HandR).force = t >= 240 ? V3{0, -30, 0} : V3{};
            r.tick();
        }
        give[k] = len(r.h.b(HandR).x - r.h.b(Thorax).x - at);
    }
    check::that(give[1] < 0.6 * give[0], "a firm arm gives less than a loose one", "%.3f m against %.3f m", give[1], give[0]);
}

static uint64_t controlled_digest() {
    Rig r;
    for (int t = 0; t < 240 * 3; ++t) {
        r.w.bodies[r.h.first_body + Thorax].force = (t >= 240 && t < 264) ? V3{80, 0, -60} : V3{};
        r.tick();
    }
    return r.w.hash();
}

int main() {
    fresh_start();
    slack_moment();
    arm_firmness();
    quiet_standing();
    pushes();
    leaning();
    kneeling();
    getting_up();
    act("walks forward at 0.6 m/s for 4 s and stops", true, [](Intent& in, int t) {
        in.move = t > 240 && t < 240 * 5 ? V3{0, 0, -0.6} : V3{};
    });
    act("walks forward at 1.2 m/s for 4 s and stops", false, [](Intent& in, int t) {
        in.move = t > 240 && t < 240 * 5 ? V3{0, 0, -1.2} : V3{};
    });
    act("turns to face 90 degrees left by stepping round", true, [](Intent& in, int t) { in.face = t > 240 ? 1.5 : 0; });
    act("crouches and stands again", true, [](Intent& in, int t) { in.crouch = t > 240 && t < 240 * 4 ? 1 : 0; });
    act("goes down on one knee and gets up", true, [](Intent& in, int t) { in.kneel = t > 240 && t < 240 * 4; });
    check::that(controlled_digest() == controlled_digest(), "a controlled run is deterministic, bit for bit");
    {
        Rig r;
        sketch::Sheet sh(12, 1, 150, 220, 90);
        for (int t = 0; t < 240 * 6; ++t) {
            r.in.lean = t > 240 && t < 240 * 3 ? 1 : (t >= 240 * 3 && t < 240 * 5 ? -1 : 0);
            r.tick();
            if (t % 120 == 0) sh.panel(t / 120, r.w, flat(r.c.com));
        }
        sketch::write_png(sh.im, "docs/visual/lean.png");
    }
    return check::done();
}
