#pragma once
// A small software renderer for checks: draws the bodies' capsules in an
// orthographic view into an image, many frames to a contact sheet, and
// writes a PNG (stored, uncompressed deflate; no libraries needed).
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "physics.hpp"

namespace sketch {
using namespace misura;

struct Image {
    int w, h;
    std::vector<uint8_t> rgb;
    std::vector<float> depth;
    Image(int w_, int h_) : w(w_), h(h_), rgb(w_ * h_ * 3, 235), depth(w_ * h_, 1e30f) {}
    void set(int x, int y, float d, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        int i = y * w + x;
        if (d >= depth[i]) return;
        depth[i] = d;
        rgb[i * 3] = r; rgb[i * 3 + 1] = g; rgb[i * 3 + 2] = b;
    }
};

struct View {
    V3 right, upv, toward;  // Screen axes and the viewing direction (into the screen).
    V3 centre;
    double scale;           // Pixels per metre.
    int ox, oy, w, h;       // Panel in the image.
};

inline View side_view(V3 centre, double scale, int ox, int oy, int w, int h) {
    return {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}, centre, scale, ox, oy, w, h};  // From the fighter's left... looking +X.
}
inline View front_view(V3 centre, double scale, int ox, int oy, int w, int h) {
    return {{-1, 0, 0}, {0, 1, 0}, {0, 0, 1}, centre, scale, ox, oy, w, h};  // Facing the fighter.
}
inline View yaw_view(double yaw, V3 centre, double scale, int ox, int oy, int w, int h) {
    V3 r{dcos(yaw), 0, -dsin(yaw)};
    return {r, {0, 1, 0}, cross(r, {0, 1, 0}) * -1.0, centre, scale, ox, oy, w, h};
}

inline void capsule(Image& im, const View& v, V3 a, V3 b, double r, uint8_t cr, uint8_t cg, uint8_t cb) {
    auto proj = [&](V3 p, double& x, double& y, double& d) {
        V3 q = p - v.centre;
        x = v.ox + v.w / 2.0 + dot(q, v.right) * v.scale;
        y = v.oy + v.h * 0.85 - dot(q, v.upv) * v.scale;
        d = dot(q, v.toward);
    };
    double ax, ay, ad, bx, by, bd;
    proj(a, ax, ay, ad);
    proj(b, bx, by, bd);
    double rp = r * v.scale;
    int x0 = static_cast<int>(min2(ax, bx) - rp - 1), x1 = static_cast<int>(max2(ax, bx) + rp + 1);
    int y0 = static_cast<int>(min2(ay, by) - rp - 1), y1 = static_cast<int>(max2(ay, by) + rp + 1);
    x0 = x0 < v.ox ? v.ox : x0; y0 = y0 < v.oy ? v.oy : y0;
    x1 = x1 >= v.ox + v.w ? v.ox + v.w - 1 : x1; y1 = y1 >= v.oy + v.h ? v.oy + v.h - 1 : y1;
    double dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            double t = L2 > 1e-9 ? clamp(((x - ax) * dx + (y - ay) * dy) / L2, 0, 1) : 0;
            double px = ax + dx * t - x, py = ay + dy * t - y;
            double d2 = px * px + py * py;
            if (d2 > rp * rp) continue;
            double shade = 0.55 + 0.45 * std::sqrt(max2(0, 1 - d2 / (rp * rp)));
            float depth = static_cast<float>(ad + (bd - ad) * t - std::sqrt(max2(0, rp * rp - d2)) / v.scale);
            im.set(x, y, depth, static_cast<uint8_t>(cr * shade), static_cast<uint8_t>(cg * shade),
                   static_cast<uint8_t>(cb * shade));
        }
}

inline void floor_line(Image& im, const View& v) {
    int y = static_cast<int>(v.oy + v.h * 0.85 + dot(v.centre, v.upv) * v.scale);
    for (int x = v.ox; x < v.ox + v.w; ++x)
        for (int k = 0; k < 2; ++k) im.set(x, y + k, 1e29f, 120, 110, 100);
}
inline void frame_box(Image& im, const View& v) {
    for (int x = v.ox; x < v.ox + v.w; ++x) { im.set(x, v.oy, -1e30f, 180, 180, 180); }
    for (int y = v.oy; y < v.oy + v.h; ++y) { im.set(v.ox, y, -1e30f, 180, 180, 180); }
}
inline void mark(Image& im, const View& v, V3 p, uint8_t r, uint8_t g, uint8_t b) {
    V3 q = p - v.centre;
    int x = static_cast<int>(v.ox + v.w / 2.0 + dot(q, v.right) * v.scale);
    int y = static_cast<int>(v.oy + v.h * 0.85 - dot(q, v.upv) * v.scale);
    for (int dy = -3; dy <= 3; ++dy)
        for (int dx = -3; dx <= 3; ++dx)
            if (dx == 0 || dy == 0) im.set(x + dx, y + dy, -1e30f, r, g, b);
}

// Draw every body of the world; colour by owner.
inline void bodies(Image& im, const View& v, const World& w) {
    static const uint8_t pal[3][3] = {{70, 150, 160}, {200, 150, 60}, {150, 150, 150}};
    for (const auto& b : w.bodies) {
        if (b.inv_mass <= 0) continue;
        const uint8_t* c = pal[b.owner >= 0 && b.owner < 2 ? b.owner : 2];
        for (const auto& s : b.shapes) {
            if (s.half_a <= 0) {
                capsule(im, v, b.point(s.a), b.point(s.b), s.r, c[0], c[1], c[2]);
                continue;
            }
            // A blade: a few lines side by side across its width, the true edge dark.
            for (int k = -2; k <= 2; ++k)
                capsule(im, v, b.point(s.a + s.wide * (s.half_a * k / 2)), b.point(s.b + s.wide * (s.half_b * k / 2)), 0.006,
                        k == 2 ? 170 : 90, k == 2 ? 30 : 95, k == 2 ? 30 : 110);
        }
    }
    floor_line(im, v);
    frame_box(im, v);
}

inline uint32_t crc32(const uint8_t* d, size_t n, uint32_t c = 0) {
    static uint32_t table[256];
    static bool made = false;
    if (!made) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t k = i;
            for (int j = 0; j < 8; ++j) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1;
            table[i] = k;
        }
        made = true;
    }
    c ^= 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) c = table[(c ^ d[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

inline bool write_png(const Image& im, const std::string& path) {
    std::vector<uint8_t> raw;
    for (int y = 0; y < im.h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), im.rgb.begin() + y * im.w * 3, im.rgb.begin() + (y + 1) * im.w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t n = raw.size() - pos > 65535 ? 65535 : raw.size() - pos;
        z.push_back(pos + n == raw.size() ? 1 : 0);
        z.push_back(n & 0xff); z.push_back(n >> 8);
        z.push_back(~n & 0xff); z.push_back((~n >> 8) & 0xff);
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    uint32_t adler = (b << 16) | a;
    for (int i = 3; i >= 0; --i) z.push_back((adler >> (8 * i)) & 0xff);
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    auto u32 = [&](uint32_t v) { uint8_t q[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; std::fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
        u32(static_cast<uint32_t>(data.size()));
        std::vector<uint8_t> td(type, type + 4);
        td.insert(td.end(), data.begin(), data.end());
        std::fwrite(td.data(), 1, td.size(), f);
        u32(crc32(td.data(), td.size()));
    };
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    std::vector<uint8_t> ihdr = {uint8_t(im.w >> 24), uint8_t(im.w >> 16), uint8_t(im.w >> 8), uint8_t(im.w),
                                 uint8_t(im.h >> 24), uint8_t(im.h >> 16), uint8_t(im.h >> 8), uint8_t(im.h),
                                 8, 2, 0, 0, 0};
    chunk("IHDR", ihdr);
    chunk("IDAT", z);
    chunk("IEND", {});
    std::fclose(f);
    return true;
}

// A contact sheet: cols x rows panels, each a side view above a front view.
struct Sheet {
    Image im;
    int cols, rows, pw, ph;
    double scale;
    Sheet(int cols_, int rows_, int pw_ = 200, int ph_ = 240, double scale_ = 100)
        : im(cols_ * pw_, rows_ * ph_ * 2), cols(cols_), rows(rows_), pw(pw_), ph(ph_), scale(scale_) {}
    void panel(int k, const World& w, V3 centre, double yaw = 0) {
        int cx = (k % cols) * pw, cy = (k / cols) * ph * 2;
        V3 c{centre.x, 0, centre.z};
        View s = yaw_view(yaw + half_pi, c, scale, cx, cy, pw, ph);
        View f = yaw_view(yaw, c, scale, cx, cy + ph, pw, ph);
        bodies(im, s, w);
        bodies(im, f, w);
    }
};

}  // namespace sketch
