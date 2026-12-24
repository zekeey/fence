// The sabre of Giuseppe Radaelli's school. Its cut is a molinello, a wheel of the whole blade
// turned at the elbow, that gains speed from its first motion till it lands; the body is drawn
// back with the blade and thrown forward with it, and the foot goes last, as the steel arrives.
// The left hand stays at the hip.
//
// The books. Del Frate: Settimo Del Frate, Istruzione per maneggio e scherma della sciabola, 1868.
// Masiello: Ferdinando Masiello, La scherma italiana di spada e di sciabola, 1887. Hutton: Alfred
// Hutton, Cold Steel, 1889. (They stop the blade dead at the end of a blow; here it is let run on
// a little after it has met him, so that the weight of it is seen.)
//
// (He bows as he strikes, and what is drawn goes with his chest: so where a cut meets him the blade
// is drawn about 0.4 rad higher than it is seen.)
#include "school.hpp"

namespace misura {

const School& sabre_school() {
    static const School s = {
        "sabre",
        {
            // Heels in line and the feet square to each other, the weight even, the trunk upright.
            {{0.06, 0, -0.25}, {-0.06, 0, 0.27}}, {-0.05, 1.25}, 0.085,
            0.0, 0.55,
            // The left fist at the hip, its elbow back.
            {{0, 0, 0}, {-0.55, 0.35, 0.55}, {1.65, 0.6, 0}, {0, 0, -0.1}, {0, 0, -1.25}, {0, 0, -1.35}, {0.3, 0, -0.6}, {0, 0, -0.6}},
            // The hand at the height of the breast and well forward, and it stays there when the point drops.
            {0.14, -0.02, -0.52}, 0.24, 0.26, -0.24, 0.08, -0.24, 0.28, {0.7, -0.7, 0},
            1,
            {0.9, -0.45, 0}, {0.02, 0.22, 0.02},
        },
        {
            // The great wheel: the blade hangs outside his left flank, goes back past the hip, up behind
            // him and over, and falls on the crown.
            {"Molinello di testa", "Wheeling cut to the head", "Del Frate, Istruzione per maneggio e scherma della sciabola, 1868, pp. 24-27, figs. 18-20", false, 7,
             {
                 {0.00, {{-0.10, 0.36, -0.28}, {-0.30, -0.94, 0.05}, {-0.75, 0.25, 0.60}, 0.85}, 0.00, -0.16, -0.04, 0.03},
                 {0.20, {{-0.10, 0.40, -0.24}, {-0.38, -0.45, 0.80}, {-0.30, 0.85, 0.35}, 0.80}, 0.00, -0.18, -0.04, 0.04},
                 {0.34, {{-0.05, 0.43, -0.24}, {-0.20, 0.55, 0.81}, {0.00, 0.83, -0.56}, 0.70}, 0.15, -0.08, -0.02, 0.04},
                 {0.48, {{0.02, 0.40, -0.46}, {-0.08, 0.99, 0.02}, {0.00, 0.02, -1.00}, 0.75}, 0.55, 0.08, 0.00, 0.03},
                 {0.58, {{0.05, 0.28, -0.69}, {-0.02, 0.52, -0.85}, {0.00, -0.85, -0.52}, 0.85}, 0.95, 0.20, 0.00, 0.03},
                 {0.68, {{0.04, 0.10, -0.71}, {-0.02, -0.06, -1.00}, {0.00, -1.00, 0.06}, 0.88}, 1.00, 0.28, 0.00, 0.05},
                 {1.00, {{0.04, 0.03, -0.67}, {-0.03, -0.18, -0.98}, {0.00, -0.98, 0.18}, 0.85}, 1.00, 0.30, 0.00, 0.06},
             },
             false, {}, 4, 0.52, 0.35, 0.36, 1.75, 0.10, 74, true},
            // The coupé: no wheel, but the point lifted back over the shoulder and thrown, as a hammer is.
            {"Coupé di figura", "Hammer cut to the cheek", "Del Frate, Istruzione per maneggio e scherma della sciabola, 1868, pp. 44-45, fig. 36; its slant after Hutton, Cold Steel, 1889, cut 1, p. 31", false, 6,
             {
                 {0.00, {{0.24, 0.40, -0.18}, {0.30, 0.28, 0.91}, {0.10, 0.94, -0.32}, 0.25}, 0.00, -0.18, 0.05, 0.02},
                 {0.14, {{0.24, 0.42, -0.18}, {0.36, 0.50, 0.79}, {0.05, 0.84, -0.54}, 0.30}, 0.05, -0.15, 0.04, 0.02},
                 {0.42, {{0.20, 0.36, -0.44}, {0.42, 0.88, -0.20}, {-0.35, -0.04, -0.94}, 0.55}, 0.40, 0.04, 0.00, 0.02},
                 {0.56, {{0.08, 0.20, -0.69}, {0.10, 0.46, -0.88}, {-0.70, -0.66, -0.42}, 0.85}, 0.75, 0.14, -0.04, 0.02},
                 {0.69, {{-0.06, 0.12, -0.68}, {-0.45, 0.10, -0.89}, {-0.70, -0.64, 0.28}, 0.95}, 0.80, 0.18, -0.07, 0.03},
                 {1.00, {{-0.15, 0.06, -0.60}, {-0.66, -0.06, -0.75}, {-0.55, -0.55, 0.53}, 1.00}, 0.80, 0.18, -0.08, 0.04},
             },
             false, {}, 3, 0.45, 0.28, 0.25, 1.65, 0.08, 54, true},
            // The blade upright over the left temple, thrown backhand down to his sword side and on past him.
            {"Cut 2", "Slanting backhand to the cheek", "Hutton, Cold Steel, 1889, pp. 27 and 31; drawn back as in Del Frate, 1868, fig. 23", false, 6,
             {
                 {0.00, {{-0.16, 0.32, -0.24}, {-0.16, 0.97, 0.16}, {-0.20, 0.13, 0.97}, 0.95}, 0.00, -0.12, -0.06, 0.02},
                 {0.20, {{-0.18, 0.33, -0.22}, {-0.55, 0.66, 0.50}, {-0.20, 0.45, -0.87}, 1.00}, 0.00, -0.12, -0.06, 0.03},
                 {0.42, {{-0.10, 0.36, -0.42}, {-0.42, 0.88, -0.22}, {0.30, -0.10, -0.95}, 0.95}, 0.40, 0.02, -0.02, 0.03},
                 {0.56, {{0.08, 0.20, -0.70}, {-0.10, 0.44, -0.89}, {0.55, -0.72, -0.42}, 0.80}, 0.85, 0.12, 0.03, 0.03},
                 {0.68, {{0.20, 0.02, -0.64}, {0.28, -0.12, -0.95}, {0.60, -0.76, 0.27}, 0.55}, 0.90, 0.16, 0.08, 0.04},
                 {1.00, {{0.35, 0.00, -0.50}, {0.82, -0.28, -0.50}, {0.35, -0.30, 0.75}, 0.35}, 0.90, 0.12, 0.10, 0.04},
             },
             false, {}, 3, 0.48, 0.33, 0.28, 1.70, 0.08, 60, true},
            // The sabre laid flat behind the head, flung round level with the ground, the left shoulder going back.
            {"Traversone", "Level sweep to the belly", "Masiello, La scherma italiana di spada e di sciabola, 1887, secs. 26 and 28, pp. 401-402, and glossary, p. 582", false, 7,
             {
                 {0.00, {{0.28, 0.28, 0.02}, {-0.88, 0.06, 0.46}, {0.46, 0.00, 0.88}, -0.20}, 0.00, -0.14, 0.02, 0.03},
                 {0.18, {{0.32, 0.27, 0.02}, {-0.20, 0.02, 0.98}, {0.98, 0.00, 0.20}, -0.30}, 0.00, -0.16, 0.04, 0.04},
                 {0.34, {{0.36, 0.20, -0.08}, {0.80, 0.05, 0.60}, {0.60, 0.00, -0.80}, -0.10}, 0.20, -0.06, 0.04, 0.05},
                 {0.48, {{0.30, 0.14, -0.42}, {0.86, 0.18, -0.48}, {-0.48, 0.00, -0.86}, 0.40}, 0.60, 0.08, 0.00, 0.06},
                 {0.58, {{0.10, 0.06, -0.69}, {0.20, 0.20, -0.92}, {-0.97, 0.00, -0.21}, 0.90}, 0.95, 0.18, -0.04, 0.07},
                 {0.70, {{-0.06, 0.05, -0.66}, {-0.48, 0.18, -0.84}, {-0.87, 0.00, 0.50}, 1.05}, 1.00, 0.18, -0.08, 0.08},
                 {1.00, {{-0.16, 0.06, -0.54}, {-0.84, 0.14, -0.52}, {-0.52, 0.00, 0.85}, 1.15}, 1.00, 0.18, -0.10, 0.08},
             },
             false, {}, 4, 0.56, 0.36, 0.40, 1.65, 0.10, 86, true},
            // Forearm and blade in one line across the face, opened by the elbow like a door; it goes in under the arm.
            {"Molinello di fianco a sinistra", "Backhand cut to the flank", "Masiello, La scherma italiana di spada e di sciabola, 1887, secs. 25, 27 and 45, pp. 400-402 and 414", false, 6,
             {
                 {0.00, {{-0.06, 0.20, -0.32}, {-0.92, 0.02, 0.38}, {-0.38, 0.00, -0.92}, 0.90}, 0.00, -0.08, 0.00, 0.02},
                 {0.11, {{-0.08, 0.20, -0.30}, {-0.86, 0.06, 0.52}, {-0.50, 0.00, -0.86}, 0.95}, 0.00, -0.08, 0.00, 0.03},
                 {0.42, {{0.03, 0.00, -0.48}, {-0.98, -0.14, -0.13}, {-0.06, -0.13, -0.99}, 0.90}, 0.50, 0.04, 0.00, 0.03},
                 {0.56, {{0.15, 0.00, -0.67}, {-0.39, 0.13, -0.91}, {0.83, 0.36, -0.42}, 0.80}, 0.95, 0.12, 0.02, 0.04},
                 {0.69, {{0.28, 0.05, -0.62}, {0.29, -0.08, -0.95}, {0.89, -0.43, -0.16}, 0.60}, 1.00, 0.14, 0.05, 0.05},
                 {1.00, {{0.37, 0.04, -0.60}, {0.62, -0.08, -0.78}, {0.72, -0.40, 0.56}, 0.50}, 1.00, 0.14, 0.05, 0.05},
             },
             false, {}, 3, 0.45, 0.29, 0.26, 1.70, 0.12, 56, true},
            // The point let fall behind his right hip, brought through close to the ground and up,
            // the arm straight from half way on, the hand ending at the height of the chin and the point a little under it.
            {"Montante interno", "Rising cut from below", "Del Frate, Istruzione per maneggio e scherma della sciabola, 1868, pp. 35-37, figs. 24, 26 and 34", false, 7,
             {
                 {0.00, {{0.36, 0.22, 0.00}, {0.16, -0.72, 0.68}, {0.60, -0.48, -0.64}, -0.25}, 0.00, -0.10, 0.10, 0.03},
                 {0.15, {{0.39, 0.04, 0.04}, {0.16, -0.80, 0.58}, {0.10, -0.58, -0.81}, -0.30}, 0.00, -0.08, 0.12, 0.05},
                 {0.34, {{0.42, -0.09, -0.40}, {0.34, -0.91, 0.25}, {-0.22, -0.33, -0.92}, 0.00}, 0.25, 0.00, 0.10, 0.07},
                 {0.46, {{0.22, 0.04, -0.72}, {0.55, -0.74, -0.38}, {0.13, 0.53, -0.84}, 0.45}, 0.65, 0.08, 0.05, 0.08},
                 {0.60, {{0.00, 0.18, -0.79}, {0.33, 0.00, -0.95}, {-0.77, 0.57, -0.27}, 0.80}, 0.95, 0.12, 0.00, 0.08},
                 {0.69, {{0.00, 0.28, -0.72}, {-0.10, 0.06, -0.99}, {-0.70, 0.70, 0.10}, 0.95}, 1.00, 0.06, -0.04, 0.03},
                 {1.00, {{-0.02, 0.34, -0.66}, {-0.22, 0.00, -0.97}, {-0.68, 0.68, 0.20}, 1.00}, 1.00, 0.00, -0.07, 0.01},
             },
             false, {}, 4, 0.55, 0.34, 0.38, 1.85, 0.10, 69, true},
        },
        "Puntata", "Thrust with the hand in second", "Masiello, La scherma italiana di spada e di sciabola, 1887, secs. 32-33",
        "Spaccata", "Lunge", "Del Frate, Istruzione per maneggio e scherma della sciabola, 1868, pp. 37-39, fig. 16",
        0.09, 0.13,
        {
            // Fifth: over the brow, the point to his left. (Del Frate, pp. 21-22, fig. 9.)
            {{0.24, 0.34, -0.36}, {-0.95, 0.12, -0.28}, {0.10, 0.99, 0.05}, 0.35},
            // Fourth: a little to the left, the point up. (Del Frate, p. 21, fig. 30.)
            {{-0.16, 0.06, -0.42}, {-0.02, 0.90, -0.43}, {-0.98, -0.05, -0.10}, 0.65},
            // Third drawn in: the least of them. (Del Frate, p. 21, fig. 29.)
            {{0.30, 0.02, -0.36}, {0.04, 0.90, -0.43}, {0.98, -0.05, -0.10}, 0.10},
            // First: the hand up on the left, the blade hanging. (Del Frate, p. 30, figs. 11 and 27.)
            {{-0.16, 0.36, -0.38}, {-0.10, -0.97, -0.22}, {-0.98, 0.08, 0.05}, 0.75},
            // Second: arm and blade one line sloping down on the right. (Del Frate, pp. 28-29, figs. 12 and 28.)
            {{0.34, 0.02, -0.42}, {-0.02, -0.80, -0.60}, {0.98, -0.05, 0.05}, 0.30},
            // Low fourth: the hand low before the hip, the blade across the belly and the point no higher than the
            // shoulder. (Del Frate, pp. 29-30, fig. 14; the point as in Masiello, pp. 392-393.)
            {{0.14, -0.36, -0.40}, {-0.72, 0.42, -0.55}, {-0.45, -0.88, -0.10}, 0.30},
            // First again, but the hand only about as high as the shoulder and the blade hanging before the middle of him,
            // against the point. (Masiello, p. 392.)
            {{-0.06, 0.20, -0.44}, {0.10, -0.80, -0.59}, {-0.98, -0.05, -0.10}, 0.75},
        },
        {"Quinta", "Quarta", "Terza", "Prima", "Seconda", "Quarta bassa", "Prima, hand low"},
        "Guardia di seconda", "Masiello, La scherma italiana di spada e di sciabola, 1887, pp. 384-385",
        1,
    };
    return s;
}

}  // namespace misura
