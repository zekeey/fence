// Pictures of a moment in one of the duels `score --where` tells of, drawn with no window: both men as the sums have them.
//
//   look --seed N --duel N --tick N [--every N] [--mover 1] [--out FILE.bmp]
//
// Twelve moments, `every` ticks apart, the tick asked for the seventh; above from the side, below from behind the first man.
#include "duel.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
using namespace misura;

namespace {
constexpr int wide = 300, high = 260, cols = 6, rows = 4;
constexpr double scale = 105;
struct Sheet {
    std::vector<uint8_t> px = std::vector<uint8_t>(size_t(wide) * cols * high * rows * 3, 225);
    std::vector<double> z = std::vector<double>(size_t(wide) * cols * high * rows, -1e9);
    V3 right, away, mid;
    int at = 0;
    V3 place(const V3& v) const { const V3 d = v - mid; return {dot(d, right) * scale + wide * 0.5, high - 26 - v.y * scale, dot(d, away)}; }
    void capsule(const V3& a, const V3& b, double r, const double (&c)[3]) {
        const V3 A = place(a), C = place(b), d{C.x - A.x, C.y - A.y, 0};
        const double R = max2(r * scale, 1.2), L = d.x * d.x + d.y * d.y;
        for (int y = static_cast<int>(max2(0, min2(A.y, C.y) - R - 1)); y <= min2(high - 1, max2(A.y, C.y) + R + 1); ++y)
            for (int x = static_cast<int>(max2(0, min2(A.x, C.x) - R - 1)); x <= min2(wide - 1, max2(A.x, C.x) + R + 1); ++x) {
                const double t = L > 1e-9 ? clamp(((x - A.x) * d.x + (y - A.y) * d.y) / L, 0, 1) : 0, cx = A.x + d.x * t, cy = A.y + d.y * t;
                const double q = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (q > R * R) continue;
                const double h = dsqrt(R * R - q), near_ = -(A.z + (C.z - A.z) * t) * scale + h;
                const size_t i = size_t((at / cols) * high + y) * wide * cols + size_t((at % cols) * wide + x);
                if (near_ <= z[i]) continue;
                z[i] = near_;
                const double light = 0.55 + 0.45 * h / R - 0.12 * (y - cy) / R;
                for (int k = 0; k < 3; ++k) px[i * 3 + size_t(k)] = static_cast<uint8_t>(clamp(c[k] * light, 0, 255));
            }
    }
    void man(const Duel& d, int m) {
        const Combatant& M = d.man[m];
        for (int i = 0; i < seg_count; ++i) {
            double c[3] = {m ? 190.0 : 70.0, m ? 70.0 : 90.0, m ? 60.0 : 190.0};
            const double k = i >= ThighR ? 0.7 : i == ClavR || (i >= UpperArmR && i <= ForearmR) ? 1.25 : 1;      // (The sword arm is light.)
            for (double& x : c) x = min2(255, x * k);
            if (i == Head || i == HandL || i == HandR) { c[0] = 235; c[1] = 190; c[2] = 150; }
            for (const auto& s : M.h.b(i).shapes) capsule(M.h.b(i).point(s.a), M.h.b(i).point(s.b), s.r, c);
        }
        const SwordDef& D = sword_def(M.sword);
        const Body& W = d.w.bodies[M.weapon];
        capsule(W.point(V3{0, -D.grip_len, 0} - D.com), W.point(V3{0, D.blade, D.curve} - D.com), 0.008, {40, 40, 50});
    }
    void floor() {
        for (int y = high - 26; y < high; ++y)
            for (int x = 0; x < wide; ++x) {
                const size_t i = size_t((at / cols) * high + y) * wide * cols + size_t((at % cols) * wide + x);
                if (z[i] < -1e8) { px[i * 3] = 165; px[i * 3 + 1] = 155; px[i * 3 + 2] = 140; }
            }
    }
    void save(const char* name) const {
        FILE* f = std::fopen(name, "wb");
        if (!f) { std::printf("cannot write %s\n", name); return; }
        const uint32_t w = wide * cols, h = high * rows, line = (w * 3 + 3) & ~3u;
        uint8_t head[54] = {'B', 'M'};
        auto put = [&](int a, uint32_t v) { for (int i = 0; i < 4; ++i) head[a + i] = static_cast<uint8_t>(v >> (8 * i)); };
        put(2, 54 + line * h); put(10, 54); put(14, 40); put(18, w); put(22, h);
        head[26] = 1; head[28] = 24;
        std::fwrite(head, 1, 54, f);
        std::vector<uint8_t> row(line);
        for (int y = static_cast<int>(h) - 1; y >= 0; --y) {
            for (uint32_t x = 0; x < w; ++x) for (size_t k = 0; k < 3; ++k) row[x * 3 + k] = px[(size_t(y) * w + x) * 3 + 2 - k];
            std::fwrite(row.data(), 1, line, f);
        }
        std::fclose(f);
    }
};
}  // namespace

int main(int argc, char** argv) {
    int seed = 1, duel = 0, tick = 240, every = 4;
    const char* out = "build/look.bmp";
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--mover")) mover_from_now = std::atoi(argv[i + 1]) != 0;
        else if (!std::strcmp(argv[i], "--seed")) seed = std::atoi(argv[i + 1]);
        else if (!std::strcmp(argv[i], "--duel")) duel = std::atoi(argv[i + 1]);
        else if (!std::strcmp(argv[i], "--tick")) tick = std::atoi(argv[i + 1]);
        else if (!std::strcmp(argv[i], "--every")) every = max2(1, std::atoi(argv[i + 1]));
        else if (!std::strcmp(argv[i], "--out")) out = argv[i + 1];
    }
    drawn(Sword::Sabre);
    auto d = std::make_unique<Duel>();
    d->start(carried[duel % 3], carried[duel / 3 % 3], 2, seed * 1000 + duel);      // (As in score.cpp.)
    d->minded[0] = true;
    Sheet s;
    for (int t = 0, k = 0; k < 12; ++t) {
        d->step();
        d->events.clear();
        if (t != tick + (k - 6) * every) { if (t > tick + 12 * every) break; continue; }
        const V3 a = flat(d->man[0].h.b(Pelvis).x), b = flat(d->man[1].h.b(Pelvis).x), to = normalize(b - a), side{-to.z, 0, to.x};
        for (int view = 0; view < 2; ++view) {
            s.at = (k / cols) * cols * 1 + k % cols + view * 2 * cols;
            s.mid = (a + b) * 0.5;
            s.right = view ? side : to;
            s.away = view ? to : side * -1;
            s.man(*d, 0);
            s.man(*d, 1);
            s.floor();
        }
        std::printf("%d: tick %d, %s and %s\n", k + 1, t, doing_name(d->man[0].doing), doing_name(d->man[1].doing));
        ++k;
    }
    s.save(out);
}
