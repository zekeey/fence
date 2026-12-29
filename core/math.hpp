#pragma once
// Deterministic maths for the simulation.
//
// Only IEEE-754 operations that are correctly rounded everywhere (+ - * / and
// sqrt) are used. sin, cos, atan2 and exp are written here rather than taken
// from the platform's libm, whose results differ between macOS and Linux in
// the last bits. Build with -ffp-contract=off and without -ffast-math so the
// compiler cannot fuse or reorder.
#include <cstring>
#include <cmath>
#include <cstdint>

namespace misura {

constexpr double pi = 3.14159265358979323846;
constexpr double two_pi = 2 * pi;
constexpr double half_pi = pi / 2;
constexpr double deg = pi / 180;

inline double clamp(double x, double lo, double hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline double min2(double a, double b) { return a < b ? a : b; }
inline double max2(double a, double b) { return a > b ? a : b; }
inline double absd(double a) { return a < 0 ? -a : a; }
inline double sqr(double a) { return a * a; }
inline double dsqrt(double a) { return std::sqrt(a); }  // IEEE: correctly rounded.
inline double sign(double a) { return a < 0 ? -1.0 : 1.0; }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double move_to(double x, double target, double step) {
    return x < target ? min2(target, x + step) : max2(target, x - step);
}
inline double smoothstep(double t) { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); }

namespace detail {
// sin and cos on [-pi/4, pi/4] by Taylor series; the error is below 1e-16.
inline double sin_core(double x) {
    double x2 = x * x;
    return x * (1 + x2 * (-1.0 / 6 + x2 * (1.0 / 120 + x2 * (-1.0 / 5040 + x2 * (1.0 / 362880 +
           x2 * (-1.0 / 39916800 + x2 * (1.0 / 6227020800.0 + x2 * (-1.0 / 1307674368000.0))))))));
}
inline double cos_core(double x) {
    double x2 = x * x;
    return 1 + x2 * (-0.5 + x2 * (1.0 / 24 + x2 * (-1.0 / 720 + x2 * (1.0 / 40320 + x2 * (-1.0 / 3628800 +
           x2 * (1.0 / 479001600 + x2 * (-1.0 / 87178291200.0)))))));
}
}  // namespace detail

inline void dsincos(double x, double& s, double& c) {
    // Reduce to [-pi/4, pi/4] and a quadrant. Two-part pi/2 keeps the
    // reduction accurate for the angles a body produces.
    constexpr double p1 = 1.5707963267341256;       // pi/2, high part
    constexpr double p2 = 6.077100506506192e-11;    // pi/2 - p1
    double k = std::floor(x / half_pi + 0.5);
    double r = (x - k * p1) - k * p2;
    long q = static_cast<long>(k) & 3;
    double sr = detail::sin_core(r), cr = detail::cos_core(r);
    switch (q) {
        case 0: s = sr; c = cr; break;
        case 1: s = cr; c = -sr; break;
        case 2: s = -sr; c = -cr; break;
        default: s = -cr; c = sr; break;
    }
}
inline double dsin(double x) { double s, c; dsincos(x, s, c); return s; }
inline double dcos(double x) { double s, c; dsincos(x, s, c); return c; }

inline double datan(double x) {
    // Reduce to |x| <= tan(pi/12) and sum the series.
    bool neg = x < 0;
    if (neg) x = -x;
    bool inv = x > 1;
    if (inv) x = 1 / x;
    constexpr double t12 = 0.2679491924311227;  // tan(pi/12)
    constexpr double r3 = 1.7320508075688772;   // sqrt(3)
    bool shifted = x > t12;
    if (shifted) x = (x * r3 - 1) / (x + r3);
    double x2 = x * x, term = x, sum = x;
    for (int k = 1; k < 14; ++k) {
        term *= -x2;
        sum += term / (2 * k + 1);
    }
    if (shifted) sum += pi / 6;
    if (inv) sum = half_pi - sum;
    return neg ? -sum : sum;
}
inline double datan2(double y, double x) {
    if (x > 0) return datan(y / x);
    if (x < 0) return y >= 0 ? datan(y / x) + pi : datan(y / x) - pi;
    if (y > 0) return half_pi;
    if (y < 0) return -half_pi;
    return 0;
}
inline double dasin(double x) { x = clamp(x, -1, 1); return datan2(x, dsqrt(1 - x * x)); }
inline double dacos(double x) { x = clamp(x, -1, 1); return datan2(dsqrt(1 - x * x), x); }
inline double dexp(double x) {
    if (x < -700) return 0;
    constexpr double ln2 = 0.6931471805599453;
    double k = std::floor(x / ln2 + 0.5);
    double r = x - k * ln2;
    double term = 1, sum = 1;
    for (int i = 1; i < 20; ++i) { term *= r / i; sum += term; }
    return std::ldexp(sum, static_cast<int>(k));
}
inline double wrap_angle(double a) {
    a = a - two_pi * std::floor((a + pi) / two_pi);
    return a;
}

struct V3 {
    double x = 0, y = 0, z = 0;
    constexpr V3() = default;
    constexpr V3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
    V3 operator+(const V3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    V3 operator-(const V3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    V3 operator-() const { return {-x, -y, -z}; }
    V3 operator*(double s) const { return {x * s, y * s, z * s}; }
    V3 operator/(double s) const { return {x / s, y / s, z / s}; }
    V3& operator+=(const V3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    V3& operator-=(const V3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    V3& operator*=(double s) { x *= s; y *= s; z *= s; return *this; }
    double operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    double& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }
};
inline V3 operator*(double s, const V3& v) { return v * s; }
inline double dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(const V3& a, const V3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double len2(const V3& a) { return dot(a, a); }
inline double len(const V3& a) { return dsqrt(dot(a, a)); }
inline V3 normalize(const V3& a, const V3& fallback = {0, 1, 0}) {
    double l = len(a);
    return l > 1e-12 ? a / l : fallback;
}
inline V3 mul(const V3& a, const V3& b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 flat(const V3& a) { return {a.x, 0, a.z}; }  // Horizontal part.
inline V3 vlerp(const V3& a, const V3& b, double t) { return a + (b - a) * t; }

constexpr V3 up{0, 1, 0};
constexpr V3 axis_x{1, 0, 0};
constexpr V3 axis_y{0, 1, 0};
constexpr V3 axis_z{0, 0, 1};

// Unit quaternion, w + (x, y, z).
struct Q {
    double w = 1, x = 0, y = 0, z = 0;
    constexpr Q() = default;
    constexpr Q(double w_, double x_, double y_, double z_) : w(w_), x(x_), y(y_), z(z_) {}
    V3 v() const { return {x, y, z}; }
};
inline Q operator*(const Q& a, const Q& b) {
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline Q conj(const Q& q) { return {q.w, -q.x, -q.y, -q.z}; }
inline Q qnormalize(const Q& q) {
    double l = dsqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    if (l < 1e-15) return {};
    return {q.w / l, q.x / l, q.y / l, q.z / l};
}
inline V3 rotate(const Q& q, const V3& v) {
    V3 u = q.v();
    V3 t = cross(u, v) * 2;
    return v + t * q.w + cross(u, t);
}
inline V3 unrotate(const Q& q, const V3& v) { return rotate(conj(q), v); }
inline Q axis_angle(const V3& axis, double angle) {
    double s, c;
    dsincos(angle / 2, s, c);
    V3 a = normalize(axis);
    return {c, a.x * s, a.y * s, a.z * s};
}
// Rotation vector (axis times angle) to quaternion and back.
inline Q qexp(const V3& r) {
    double a = len(r);
    if (a < 1e-12) return qnormalize({1, r.x / 2, r.y / 2, r.z / 2});
    return axis_angle(r / a, a);
}
inline V3 qlog(Q q) {
    if (q.w < 0) q = {-q.w, -q.x, -q.y, -q.z};  // Shortest arc.
    double s = len(q.v());
    if (s < 1e-12) return q.v() * 2;
    double angle = 2 * datan2(s, q.w);
    return q.v() * (angle / s);
}
inline Q qslerp(const Q& a, Q b, double t) {
    double d = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    if (d < 0) b = {-b.w, -b.x, -b.y, -b.z};
    return qnormalize(a * qexp(qlog(conj(a) * b) * t));
}
inline Q yaw_q(double yaw) { return axis_angle(axis_y, yaw); }
// Heading of a rotation: the yaw that turns -Z (forward) to its forward.
inline double heading(const Q& q) {
    V3 f = rotate(q, {0, 0, -1});
    return datan2(-f.x, -f.z);
}
// Smallest rotation taking unit vector a to unit vector b.
inline Q from_to(const V3& a, const V3& b) {
    V3 c = cross(a, b);
    double d = dot(a, b);
    if (d < -0.999999) {
        V3 p = absd(a.x) < 0.9 ? cross(a, axis_x) : cross(a, axis_y);
        return axis_angle(p, pi);
    }
    return qnormalize({1 + d, c.x, c.y, c.z});
}
// Rotation whose columns are the given orthonormal axes.
inline Q from_axes(const V3& X, const V3& Y, const V3& Z) {
    double m00 = X.x, m11 = Y.y, m22 = Z.z, tr = m00 + m11 + m22;
    Q q;
    if (tr > 0) {
        double s = dsqrt(tr + 1) * 2;
        q = {s / 4, (Y.z - Z.y) / s, (Z.x - X.z) / s, (X.y - Y.x) / s};
    } else if (m00 > m11 && m00 > m22) {
        double s = dsqrt(1 + m00 - m11 - m22) * 2;
        q = {(Y.z - Z.y) / s, s / 4, (Y.x + X.y) / s, (Z.x + X.z) / s};
    } else if (m11 > m22) {
        double s = dsqrt(1 + m11 - m00 - m22) * 2;
        q = {(Z.x - X.z) / s, (Y.x + X.y) / s, s / 4, (Z.y + Y.z) / s};
    } else {
        double s = dsqrt(1 + m22 - m00 - m11) * 2;
        q = {(X.y - Y.x) / s, (Z.x + X.z) / s, (Z.y + Y.z) / s, s / 4};
    }
    return qnormalize(q);
}

// Swing-twist about the local Y axis. Every joint in the body plan uses the
// same parameterisation: twist about Y, then the swing as a rotation vector
// in the XZ plane. Angles are (swing x, twist y, swing z).
inline V3 joint_angles_of(Q r) {
    if (r.w < 0) r = {-r.w, -r.x, -r.y, -r.z};
    double tw = 2 * datan2(r.y, r.w);
    Q twist = axis_angle(axis_y, tw);
    Q swing = r * conj(twist);
    V3 s = qlog(swing);
    return {s.x, wrap_angle(tw), s.z};
}
inline Q joint_rotation(const V3& a) {
    return qexp({a.x, 0, a.z}) * axis_angle(axis_y, a.y);
}
// The same with the twist about any local axis (0 X, 1 Y, 2 Z): a hinge
// such as the knee twists about X, so its large bend is never near the
// swing's half-turn singularity. Angles stay indexed by axis.
inline V3 joint_angles_of(const Q& r, int twist) {
    if (twist == 1) return joint_angles_of(r);
    if (twist == 0) {
        // Cyclic relabelling (x, y, z) -> (z, x, y) puts X on Y.
        V3 a = joint_angles_of(Q{r.w, r.z, r.x, r.y});
        return {a.y, a.z, a.x};
    }
    V3 a = joint_angles_of(Q{r.w, r.y, r.z, r.x});  // (x, y, z) -> (y, z, x) puts Z on Y.
    return {a.z, a.x, a.y};
}
inline Q joint_rotation(const V3& a, int twist) {
    if (twist == 1) return joint_rotation(a);
    if (twist == 0) {
        Q p = joint_rotation({a.z, a.x, a.y});
        return {p.w, p.y, p.z, p.x};
    }
    Q p = joint_rotation({a.y, a.z, a.x});
    return {p.w, p.z, p.x, p.y};
}

// Deterministic pseudo-random numbers (SplitMix64).
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(seed) {}
    uint64_t next() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double uniform() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }
    double range(double a, double b) { return a + (b - a) * uniform(); }
};

// A digest of a state, bit for bit: two that have it alike are alike.
struct Digest {
    uint64_t h = 1469598103934665603ull;
    void operator()(double d) {
        uint64_t u;
        std::memcpy(&u, &d, 8);
        for (int i = 0; i < 8; ++i) { h ^= (u >> (8 * i)) & 0xff; h *= 1099511628211ull; }
    }
    void operator()(const V3& v) { (*this)(v.x); (*this)(v.y); (*this)(v.z); }
};

inline V3 clamp_len(const V3& v, double m) {
    double l = len(v);
    return l > m ? v * (m / l) : v;
}

}  // namespace misura
