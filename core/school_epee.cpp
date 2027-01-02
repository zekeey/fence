// The épée and its six attacks: see school.hpp.
#include "school.hpp"

namespace misura {

// The French duelling sword of about 1900: no edge at all, a deep bell, a long arm behind it. All six
// attacks strike with the point; what tells them apart is the way the point takes to get there.
//
// The strokes are out of the Brussels Règlement of 1895, a book of foil and sabre whose foil thrusts are
// the épée's as well; the long arm, the bell and the nearer targets are out of the Encyclopædia Britannica
// (1911) and Breckinridge (1941). Which stroke belongs to which side, how far the sword is shown to that
// side before it goes, and all the measures, are the game's; so are the nails turned down in the glide,
// and the depth of the lunge to the leg, which the books would think rash.
//
// (The edge has nothing to cut with: it tells how the hand is turned. Down is thumb up, to the left is
// nails up, to the right is nails down.)
//
// In all of them the arm is out before the foot is down, as the Règlement has it ("Déploiement du bras"
// before "Développement"). The parries were settled by trying them: each is where its name puts the hand,
// moved and leaned by some centimetres till it stopped the épée's, the sabre's and the rapier's attack on steel.
const School& epee_school() {
    static const School s = {
        "épée",
        // In profile, the heels on one line and the back foot square to it; the left arm raised behind.
        {{{0.05, 0, -0.25}, {-0.03, 0, 0.28}}, {0.0, 1.35}, 0.085, 0.02, 0.70,
         {{0, 0, 0}, {-0.4, -1.3, 1.4}, {1.7, 0, 0}, {-0.3, 0, 0}, {0, 0, -0.35}, {0, 0, -0.40}, {0.1, 0, -0.2}, {0, 0, -0.2}},
         {0.12, 0.00, -0.72}, 0.30, 0.34, -0.42, 0.14, -0.22, 0.32, {-0.35, -1, 0}, 1.08, {-0.5, -1, 0}, {-0.03, -0.02, -0.10}, true},
        {
            // The hand lifted over his head and the point up; it falls over the other's blade as the arm goes out.
            {"Coupé", "The cut-over", "Règlement d'escrime, Brussels, 1895, p. 26; Breckinridge, Sword Play, 1941, ch. II", true, 6,
             {{0.00, {{0.12, 0.44, -0.30}, {0.00, 0.90, -0.43}, {0, -0.43, -0.90}, 0.52}, 0.00, -0.12, 0, 0.00},
              {0.18, {{0.11, 0.40, -0.40}, {0.00, 0.72, -0.69}, {0, -0.69, -0.72}, 0.60}, 0.00, -0.08, 0, 0.01},
              {0.40, {{0.10, 0.16, -0.69}, {0.00, 0.05, -1.00}, {0, -1.00, -0.05}, 0.80}, 0.10, 0.00, 0, 0.00},
              {0.56, {{0.09, 0.21, -0.75}, {0.00, -0.16, -0.99}, {0, -0.99, 0.16}, 0.86}, 0.42, 0.02, 0, 0.00},
              {0.72, {{0.08, 0.21, -0.78}, {0.00, -0.17, -0.98}, {0, -0.98, 0.17}, 0.88}, 0.62, 0.04, 0, 0.01},
              {1.00, {{0.08, 0.21, -0.78}, {0.00, -0.17, -0.98}, {0, -0.98, 0.17}, 0.88}, 0.62, 0.04, 0, 0.01}},
             false, {}, 3, 0.49, 0.30, 0.26, 1.85, 0.08, 0.084, true},
            // His blade is caught high on the inside and carried round and down, the hand crossing to octave; the point goes in below his arm.
            {"Liement de quarte, au flanc", "Bind over his hand to the flank", "Règlement d'escrime, Brussels, 1895, pp. 29-30", true, 7,
             {{0.00, {{0.40, 0.30, -0.30}, {0.62, 0.62, -0.48}, {-0.60, 0.05, -0.75}, 0.35}, 0.00, -0.06, 0.09, 0.02},
              {0.14, {{0.35, 0.25, -0.36}, {0.48, 0.52, -0.71}, {-0.75, -0.05, -0.55}, 0.42}, 0.01, -0.04, 0.07, 0.02},
              {0.28, {{0.25, 0.08, -0.50}, {0.12, 0.32, -0.94}, {-0.90, -0.25, -0.20}, 0.58}, 0.05, 0.00, 0.03, 0.02},
              {0.42, {{0.15, -0.08, -0.65}, {-0.25, 0.10, -0.96}, {-0.90, -0.40, 0.15}, 0.76}, 0.18, 0.02, 0, 0.03},
              {0.57, {{0.16, -0.08, -0.73}, {-0.28, -0.02, -0.96}, {-0.90, -0.42, 0.10}, 0.84}, 0.66, 0.05, 0, 0.05},
              {0.75, {{0.16, 0.02, -0.76}, {-0.28, -0.02, -0.96}, {-0.90, -0.42, 0.10}, 0.88}, 0.95, 0.07, 0, 0.04},
              {1.00, {{0.16, 0.02, -0.76}, {-0.28, -0.02, -0.96}, {-0.90, -0.42, 0.10}, 0.88}, 0.95, 0.07, 0, 0.04}},
             false, {}, 4, 0.56, 0.36, 0.40, 2.00, 0.12, 0.12, true},
            // The hand high before his left shoulder; then along his blade over the top of the arm, the nails turned down: one push, that the arm makes and the leg brings home.
            {"Froissement et coup droit, main en tierce", "Grinding glide over the arm", "Règlement d'escrime, Brussels, 1895, pp. 19, 25, 29", true, 6,
             {{0.00, {{-0.18, 0.28, -0.38}, {-0.66, 0.60, -0.45}, {0.70, -0.70, 0.00}, 0.95}, 0.00, -0.06, -0.09, 0.02},
              {0.20, {{-0.10, 0.26, -0.46}, {-0.48, 0.38, -0.79}, {0.70, -0.70, 0.00}, 0.92}, 0.00, -0.03, -0.06, 0.02},
              {0.40, {{0.10, 0.18, -0.70}, {-0.20, 0.02, -0.98}, {0.70, -0.70, 0.00}, 0.90}, 0.12, 0.02, 0, 0.02},
              {0.57, {{0.19, 0.16, -0.75}, {-0.13, -0.12, -0.98}, {0.70, -0.70, 0.00}, 0.90}, 0.58, 0.05, 0, 0.02},
              {0.75, {{0.19, 0.18, -0.76}, {-0.12, -0.14, -0.98}, {0.70, -0.70, 0.00}, 0.92}, 0.85, 0.07, 0, 0.03},
              {1.00, {{0.19, 0.18, -0.76}, {-0.12, -0.14, -0.98}, {0.70, -0.70, 0.00}, 0.92}, 0.85, 0.07, 0, 0.03}},
             false, {}, 3, 0.52, 0.34, 0.36, 1.98, 0.10, 0.102, true},
            // The arm out wide on his sword side; from there a dry knock across with the fingers, and straight down the line it has opened.
            {"Battement de quarte et coup droit", "Beat and straight thrust", "Règlement d'escrime, Brussels, 1895, pp. 25, 28-29", true, 7,
             {{0.00, {{0.46, 0.06, -0.28}, {0.82, 0.08, -0.56}, {-0.10, -0.95, -0.25}, 0.30}, 0.00, -0.03, 0.07, 0.03},
              {0.19, {{0.37, 0.05, -0.38}, {0.46, 0.06, -0.88}, {-0.10, -0.99, 0.00}, 0.44}, 0.00, 0.00, 0.05, 0.03},
              {0.26, {{0.30, 0.05, -0.46}, {0.28, 0.05, -0.96}, {-0.20, -0.98, 0.00}, 0.53}, 0.02, 0.00, 0.03, 0.02},
              {0.42, {{0.10, 0.07, -0.70}, {0.03, 0.02, -1.00}, {-0.50, -0.85, 0.00}, 0.82}, 0.10, 0.01, 0, 0.01},
              {0.57, {{0.07, 0.10, -0.77}, {0.02, -0.01, -1.00}, {-0.60, -0.75, 0.00}, 0.88}, 0.55, 0.03, 0, 0.02},
              {0.73, {{0.05, 0.11, -0.79}, {0.02, -0.02, -1.00}, {-0.65, -0.70, 0.00}, 0.90}, 0.78, 0.05, 0, 0.03},
              {1.00, {{0.05, 0.11, -0.79}, {0.02, -0.02, -1.00}, {-0.65, -0.70, 0.00}, 0.90}, 0.78, 0.05, 0, 0.03}},
             false, {}, 4, 0.50, 0.33, 0.30, 1.95, 0.08, 0.093, true},
            // The hand across him and the point well out on his left; from that outside line it goes in, the hand closing that side.
            {"Dégagement dans la ligne du dehors", "Disengage to the outside", "Règlement d'escrime, Brussels, 1895, pp. 25-26", true, 6,
             {{0.00, {{-0.18, 0.02, -0.40}, {-0.86, -0.02, -0.51}, {-0.20, -0.95, 0.30}, 0.98}, 0.00, -0.03, -0.08, 0.03},
              {0.18, {{0.12, 0.06, -0.52}, {-0.22, -0.02, -0.98}, {-0.30, -0.90, 0.20}, 0.76}, 0.00, 0.00, -0.03, 0.02},
              {0.40, {{0.19, 0.08, -0.72}, {-0.14, 0.00, -0.99}, {-0.50, -0.85, 0.10}, 0.85}, 0.08, 0.00, 0, 0.00},
              {0.58, {{0.20, 0.10, -0.77}, {-0.13, 0.00, -0.99}, {-0.60, -0.80, 0.08}, 0.89}, 0.28, 0.01, 0, 0.00},
              {0.73, {{0.20, 0.10, -0.77}, {-0.12, 0.00, -0.99}, {-0.60, -0.80, 0.08}, 0.90}, 0.42, 0.02, 0, 0.00},
              {1.00, {{0.20, 0.10, -0.77}, {-0.12, 0.00, -0.99}, {-0.60, -0.80, 0.08}, 0.90}, 0.42, 0.02, 0, 0.00}},
             false, {}, 3, 0.53, 0.26, 0.24, 1.82, 0.05, 0.065, false},
            // He crouches with the point near the ground, and a long lunge from there to the leg he has in front.
            {"Dégagement en ligne basse", "Under the hand to the thigh", "Règlement d'escrime, Brussels, 1895, pp. 25-26; thigh: Encyclopædia Britannica, 11th ed., 1911, vol. 9", true, 6,
             {{0.00, {{0.06, -0.30, -0.32}, {-0.18, -0.72, -0.67}, {0.60, -0.60, 0.50}, 0.50}, 0.00, 0.14, 0.00, 0.20},
              {0.20, {{0.09, -0.24, -0.44}, {-0.10, -0.64, -0.76}, {0.70, -0.50, 0.50}, 0.58}, 0.05, 0.10, 0.00, 0.18},
              {0.40, {{0.12, -0.06, -0.69}, {-0.01, -0.45, -0.89}, {0.80, -0.50, 0.30}, 0.80}, 0.28, 0.01, 0, 0.09},
              {0.57, {{0.10, -0.05, -0.75}, {-0.01, -0.40, -0.92}, {0.85, -0.50, 0.20}, 0.90}, 0.78, 0.02, 0, 0.09},
              {0.75, {{0.10, 0.00, -0.76}, {-0.01, -0.40, -0.92}, {0.85, -0.50, 0.20}, 0.92}, 1.00, 0.04, 0, 0.09},
              {1.00, {{0.10, 0.00, -0.76}, {-0.01, -0.40, -0.92}, {0.85, -0.50, 0.20}, 0.92}, 1.00, 0.04, 0, 0.09}},
             false, {}, 3, 0.54, 0.35, 0.42, 2.00, 0.14, 0.112, true},
        },
        "Coup droit", "Straight thrust", "Règlement d'escrime, Brussels, 1895, p. 25",
        "Développement", "Lunge", "Règlement d'escrime, Brussels, 1895, pp. 16-17", 0.095, 0.135,
        {
            {{0.20, 0.12, -0.50}, {-0.65, 0.40, -0.65}, {-0.60, -0.70, -0.40}, 0.62},
            {{-0.07, -0.14, -0.47}, {0.05, 0.80, -0.60}, {-0.90, -0.10, -0.30}, 0.45},
            {{0.13, -0.10, -0.46}, {-0.34, 0.65, -0.68}, {0.90, 0.20, 0.10}, 0.60},
            {{-0.07, -0.13, -0.48}, {0.02, 0.58, -0.81}, {-0.85, -0.45, -0.30}, 0.46},
            {{0.12, -0.14, -0.49}, {-0.46, 0.40, -0.79}, {-0.60, -0.70, -0.35}, 0.62},
            {{0.04, -0.22, -0.46}, {-0.38, -0.56, -0.73}, {0.85, -0.40, 0.20}, 0.62},
            {{0.08, -0.07, -0.52}, {-0.51, 0.22, -0.83}, {-0.60, -0.78, -0.10}, 0.68},
        },
        {"Contre de sixte", "Contre de quarte", "Tierce", "Quarte", "Sixte", "Seconde", "Sixte, par opposition"},
        "Arm almost fully extended", "Newton Robinson, Épée-de-Combat, Encyclopædia Britannica, 11th ed., 1911, vol. 9, pp. 667-668", 1.00,
    };
    return s;
}

}  // namespace misura
