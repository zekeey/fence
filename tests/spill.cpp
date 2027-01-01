// Blood on the floor (bridge/spill.hpp): none is lost, it finds the channels, and it costs little.
#include "../bridge/spill.hpp"

#include <chrono>

#include "check.hpp"

using namespace misura;

static double lies(const Spill& s, bool channels, double* all = nullptr) {
    double in = 0, sum = 0;
    for (size_t c = 0; c < s.depth.size(); ++c) {
        const double v = (s.depth[c] + s.perch[c]) * blood::area * 1e3;      // ml
        sum += v;
        if (blood::ground_of().ease[c] > 0.7f) in += v;
    }
    if (all) *all = sum;
    return channels ? in : sum;
}

int main() {
    const auto s0 = std::chrono::steady_clock::now();
    blood::ground_of();
    const auto s1 = std::chrono::steady_clock::now();
    Spill s;
    // A pool of 300 ml on open stone, beside a ring of the engraving, in ten seconds.
    double given = 0;
    for (int k = 0; k < 300; ++k) {
        char line[96];
        std::snprintf(line, sizeof line, " 1 %.3f %.3f 1.0 3.0", 1.35 + 0.02 * (k % 5), 0.3 + 0.015 * (k % 7));
        s.run(line);
        given += 1;
    }
    double all = 0;
    const double early = lies(s, true, &all) / all;
    check::that(std::fabs(all - given) < 0.02 * given, "what falls on the floor is there", "%.0f of %.0f ml", all, given);
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < 900; ++k) s.run(" 1");
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 900;
    const double late = lies(s, true, &all) / all;
    check::that(std::fabs(all - given) < 0.02 * given, "and thirty seconds later it still is", "%.0f ml", all);
    check::that(late > early + 0.10 && late > 0.35, "it runs off into the joints and the channels", "%.0f %% of it in the channels, then %.0f %%", 100 * early, 100 * late);
    double level = 0;
    for (size_t c = 0; c < s.depth.size(); ++c) level = std::fmax(level, s.depth[c]);
    check::that(level < 14, "and nowhere stands deeper than a channel is", "%.1f mm", level);
    // Left alone it comes to rest, and then nothing more is told: a pool of 300 ml within three minutes.
    size_t told = 0;
    for (int k = 0; k < 4500; ++k) { const size_t n = s.run(" 1").size(); if (k >= 3900 && n > 2) told += n; }
    check::that(told / 600 < 1000, "left alone it comes nearly to rest, and hardly anything more is told", "%.0f bytes at a time after two and a half minutes", static_cast<double>(told) / 600);
    check::that(s.run(" 1 99 99 5 1 -99 0 5 1") .size() < 200000 && s.run(" 1 nan 0 1 1 0 inf 1 1") .size() < 200000, "what falls outside the court, or nowhere, does no harm");
    std::printf("      (%.2f ms for a thirtieth of a second; the stone once, %.0f ms)\n", ms, std::chrono::duration<double, std::milli>(s1 - s0).count());
    return check::done();
}
