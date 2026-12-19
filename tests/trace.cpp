#include "../native/bridge/session.hpp"
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace misura;

static void round_trip(Settings cfg, int length, bool manual = false) {
    Session live, loaded;
    live.tape = Tape(cfg);
    for (int t = 1; t <= length; ++t) {
        live.tape.advance(manual ? finish(t) : Commands{});
    }
    std::string trace = live.run("T");
    auto meta = loaded.run(("L" + trace).c_str());
    assert(meta.find("error") == std::string::npos);
    assert(loaded.tape.state.cfg.continuous == cfg.continuous);
    assert(loaded.tape.state.cfg.target == cfg.target);
    assert(loaded.tape.duration() == length);
    for (int tick : {0, 1, 47, 48, 49, 138, 518, 843, 844, length, 47, length - 1}) {
        std::string cmd = "S " + std::to_string(tick);
        assert(live.run(cmd.c_str()) == loaded.run(cmd.c_str()));
    }
    if (manual) {
        assert(loaded.tape.marks.size() == 1 && loaded.tape.marks.front().tick > 154);
    } else {
        assert(live.tape.state.finish > 0);
        assert(!live.tape.marks.empty());
    }
}

static void mixed_match(int player) {
    Settings cfg = blank(3.25);
    cfg.levels[1 - player] = 2;
    Session live, loaded;
    live.tape = Tape(cfg);
    for (int t = 1; t <= 2600; ++t) {
        Trace row{t};
        if (t == 1) row.key(player, Forward);
        if (t == 120) row.key(player, Forward, 0);
        if (t % 23 == 0) row.aim(player, .06, -.005);
        live.tape.advance(row.cmds);
    }
    const auto text = "L" + live.run("T");
    assert(loaded.run(text.c_str()).find("error") == std::string::npos);
    for (int tick : {1, 3, 23, 120, 119, 648, 1500, 2600, 69, 0}) {
        auto cmd = "S " + std::to_string(tick);
        assert(live.run(cmd.c_str()) == loaded.run(cmd.c_str()));
    }
}

int main() {
    mixed_match(0);
    mixed_match(1);
    std::puts("PASS mixed player and bot recordings from both sides");
    round_trip(blank(1.93), 1370, true);
    Settings match;
    match.levels[0] = match.levels[1] = 2;
    match.seed = 1001;
    round_trip(match, 12000);
    match.continuous = true;
    match.armour = match.style = 1;
    match.seed = 34009;
    round_trip(match, 36000);
    std::puts("PASS trace reconstruction, AI, continuous rules, contacts, results and reverse seeks");

    Session session;
    session.run("A 67 0");
    auto before = session.run("T");
    std::string header = "LMISURA 1 15 123 40 3.92 0 0 3 0 0 0 0\n";
    for (auto& bad : std::vector<std::string>{
        "L", "Lother", "LMISURA 1 9 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 8 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 7 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 6 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 5 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 4 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 1 3 123 40 3.92 0 0 3 0 0 0 0", "LMISURA 2 3 1 4 5.0 0 0 3 0 0 0 0", "LMISURA 1 99 1 4 5.0 0 0 3 0 0 0 0",
        "LMISURA 1 15 1 99999999 5.0 0 0 3 0 0 0 0", "LMISURA 1 15 1 4 nan 0 0 3 0 0 0 0",
        "LMISURA 1 15 1 4 5.0 0 0 3 0 4 0 0", header + "3 0 0",
        header + "1 2 0 1 1 1 0 0", header + "1 0 0 1 11 1 0 0",
        header + "1 0 0 1 1 1 0 0 extra", header + "41 0 0 1 1 1 0 0",
        header + "2 0 0 1 1 1 0 0\n1 0 1 2 1 0 0 0",
        header + "3 0 0 1 0 nan 0 0", header + "3 0 0 1 0 1e500 0 0"}) {
        assert(session.run(bad.c_str()).find("error") != std::string::npos);
        assert(session.run("T") == before);
    }
    std::puts("PASS invalid and incompatible recordings leave the session intact");
}
