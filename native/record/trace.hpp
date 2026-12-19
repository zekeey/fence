#pragma once
#include "tape.hpp"
#include <locale>
#include <sstream>
#include <string>

namespace misura {

// Reconstruct the recorded command streams. Both human and generated commands
// are already present. Running the bots again would replace half of the trace.
inline const char* load_trace(const char* text, Tape& destination) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    std::string line, magic;
    const auto fields = [&](auto&... values) {
        if (!std::getline(input, line) || line.size() > 256) return false;
        std::istringstream row(line);
        row.imbue(std::locale::classic());
        if (!(row >> ... >> values)) return false;
        row >> std::ws;
        return row.eof();
    };

    Settings cfg;
    int version, profile, duration, continuous;
    long long seed;
    // Recordings from before there was a choice of weapon end one field sooner.
    if (!std::getline(input, line) || line.size() > 250) return "header";
    std::istringstream head(line + " 0");
    head.imbue(std::locale::classic());
    std::string rest;
    if (!(head >> magic >> version >> profile >> seed >> duration >> cfg.gap >> cfg.levels[0] >> cfg.levels[1] >>
          cfg.target >> continuous >> cfg.scenario >> cfg.armour >> cfg.style >> cfg.arms) ||
        (head >> rest && (rest != "0" || head >> rest)) || magic != "MISURA") return "header";
    if (version != Tape::version || profile != tune.version) return "version";
    if (duration < 1 || duration > 30 * 60 * tune.hz || seed < 0 || seed > UINT32_MAX ||
        !std::isfinite(cfg.gap) || cfg.gap < 1.4 || cfg.gap > 8 ||
        cfg.levels[0] < 0 || cfg.levels[0] > 6 || cfg.levels[1] < 0 || cfg.levels[1] > 6 ||
        cfg.target < 1 || cfg.target > 9 || cfg.scenario < 0 || cfg.scenario > 2 ||
        continuous < 0 || continuous > 1 || cfg.armour < 0 || cfg.armour > 1 ||
        cfg.style < 0 || cfg.style > 1 || cfg.arms < 0 || cfg.arms > 3) return "settings";

    cfg.seed = static_cast<unsigned>(seed);
    cfg.continuous = continuous != 0;
    // The computer's moves are in the recording, but whether it turned
    // to face the other of its own accord is not.
    for (int i : {0, 1}) cfg.faces[i] = cfg.levels[i] > 0;
    cfg.levels[0] = cfg.levels[1] = 0;
    Tape replay(cfg);
    int tick = 1;
    Commands commands;
    const auto advance_to = [&](int next) {
        while (tick < next) {
            replay.advance(std::move(commands));
            commands.clear();
            ++tick;
        }
    };
    while (input.peek() != std::char_traits<char>::eof()) {
        Command c;
        if (!fields(c.tick, c.slot, c.order, c.seq, c.key, c.x, c.y, c.device) ||
            c.tick < tick || c.tick > duration || c.slot < 0 || c.slot > 1 ||
            c.key < Motion || c.key > Release || c.order < 0 || c.seq < 0 ||
            !std::isfinite(c.x) || !std::isfinite(c.y) ||
            std::abs(c.x) > 100000 || std::abs(c.y) > 100000 ||
            c.device < 0 || c.device > 1) return "command";
        advance_to(c.tick);
        // One entire input batch and a small allowance for generated events.
        if (commands.size() >= 4096 + 32) return "density";
        commands.push_back(c);
    }
    advance_to(duration + 1);
    destination = std::move(replay);
    return nullptr;
}

}
