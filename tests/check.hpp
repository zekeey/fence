#pragma once
// A very small test harness: CHECK prints a line per claim and the process
// exits non-zero if any failed.
#include <cstdio>
#include <cstdlib>

#include "physics.hpp"

namespace check {
// MOVER=1 tools/test.sh: the same tests with the new movement.
inline const bool mover = [] { const char* m = std::getenv("MOVER"); return misura::mover_from_now = m && *m == '1'; }();
inline int& failures() { static int f = 0; return f; }
inline bool that(bool ok, const char* what, const char* fmt = nullptr, double a = 0, double b = 0) {
    std::printf("%s  %s", ok ? "PASS" : "FAIL", what);
    if (fmt) { std::printf("  ("); std::printf(fmt, a, b); std::printf(")"); }
    std::printf("\n");
    if (!ok) ++failures();
    return ok;
}
// A claim the design makes that does not hold yet: printed, counted, and
// not a failure of the suite. Each one is a known gap, listed in the status.
inline int& todos() { static int t = 0; return t; }
inline bool todo(bool ok, const char* what, const char* fmt = nullptr, double a = 0, double b = 0) {
    std::printf("%s  %s", ok ? "PASS" : "TODO", what);
    if (fmt) { std::printf("  ("); std::printf(fmt, a, b); std::printf(")"); }
    std::printf("\n");
    if (!ok) ++todos();
    return ok;
}
inline int done() {
    if (todos()) std::printf("%d known gaps (TODO)\n", todos());
    std::printf(failures() ? "%d FAILED\n" : "all passed\n", failures());
    return failures() ? 1 : 0;
}
}  // namespace check
