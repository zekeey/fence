// What the window, or another machine, may ask of a duel between two players (bridge/session.hpp).
#include "../bridge/session.hpp"

#include <algorithm>

#include "check.hpp"

using namespace misura;

static const std::string idle = " 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0";
// Goes forward, and strikes from the upper right.
static const std::string comes = " 1 0 0 0 0 0 0 1 1 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0";
static bool wrong(const std::string& s) { return s.find("\"error\"") != std::string::npos; }

int main() {
    Session s;
    check::that(!wrong(s.run("start 0 0 0 7 3")) && s.now().man[1].tempo == 1 && !s.now().minded[1], "two players: neither is the computer, nor slowed as it is");
    check::that(wrong(s.run(("step 4" + idle).c_str())) && wrong(s.run(("both 4" + idle).c_str())), "with orders for one of them alone it does not go on");
    const V3 was[2] = {s.now().man[0].p.root, s.now().man[1].p.root};
    s.run(("both 60" + comes + idle).c_str());
    const double first = len(s.now().man[0].p.root - was[0]), second = len(s.now().man[1].p.root - was[1]);
    s.run("start 0 0 0 7 3");
    s.run(("both 60" + idle + comes).c_str());
    const double changed = len(s.now().man[1].p.root - was[1]);
    check::that(first > 0.1 && second < 0.02 && absd(first - changed) < 1e-9 && s.now().man[1].doing != Doing::Guarding, "each does what he is told, and the second as well as the first", "%.2f m and %.2f m", first, changed);
    // The same orders in other helpings: the same duel.
    Session a, b;
    a.run("start 0 1 0 7 3 1");
    b.run("start 0 1 0 7 3 1");
    for (int k = 0; k < 60; ++k) a.run(("both 8" + comes + comes).c_str());
    for (int k = 0; k < 160; ++k) b.run(("both 3" + comes + comes).c_str());
    check::that(a.now().hash() == b.now().hash() && a.now().steps == 480 && a.now().w.tick < 480, "however many ticks each screen takes at a time, they have the same duel, held still where the other is", "%.0f ticks of 480", static_cast<double>(a.now().w.tick));
    // What no hand could send does no harm.
    Session c;
    c.run("start 0 0 0 7 3");
    c.run(("both 200 nan inf -inf 1e300 9 9 99 99 -7 1 -5 1 nan 1e99 1 inf nan -1e30 -3 5 5 -1 77 0" + comes).c_str());
    const Combatant& m = c.now().man[0];
    bool sound = true;
    for (const auto& x : c.now().w.bodies) sound = sound && len(x.x) < 12 && len2(x.v) == len2(x.v);
    check::that(sound && c.now().order[0].foul >= 0 && c.now().order[0].fwd == 0 && absd(m.p.root.x) < Duel::yard, "orders no hand could give are made sound");
    // One player and the computer, as before.
    Session d;
    d.run("start 0 0 0 7 0");
    check::that(!wrong(d.run(("step 4" + idle).c_str())) && wrong(d.run(("both 4" + idle + idle).c_str())) && d.now().man[1].tempo > 1.4, "against the computer all is as it was");
    return check::done();
}
