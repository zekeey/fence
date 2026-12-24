// The rapier, as it was taught in Italy about 1600: a long blade, the hand in terza, his weight
// kept back, and most of what he does done with the body, that goes under, beside or behind the point.
//
// The hand has four ways to lie. Prima: the true edge up. Seconda: to his right, palm down.
// Terza: to the floor. Quarta: to his left, palm up.
#include "school.hpp"

namespace misura {

const School& rapier_school() {
    static const School s = {
        "rapier",
        {
            // Heels in line, the front foot toward him, the back one out to the left, and the weight on it.
            {{0.05, 0, -0.30}, {-0.05, 0, 0.20}}, {-0.02, 1.15}, 0.10, -0.16, 0.62,
            // The left hand open before the breast, ready to put a blade aside.
            {{0, -0.06, 0}, {0.52, 0.25, 0.45}, {2.10, 0.25, 0}, {0.25, 0, 0.25}, {0, 0, -0.25}, {0, 0, -0.20}, {0.1, 0, -0.2}, {0, 0, -0.1}},
            {0.13, -0.20, -0.45}, 0.36, 0.34, -0.46, 0.12, -0.26, 0.34, {0.1, -1, 0}, 0.88, {-0.85, -0.50, 0}, {0, 0.02, 0},
         // In the long blow it is flung back, in line with the sword.
         true, {{0, 0, 0}, {-1.05, 0, 0.45}, {0.10, 0, 0}, {0, 0, 0}},
        },
        {
            // The hand goes up and back over the shoulder, the point hanging at his eyes; then hand, shoulder
            // and right foot go together. The hand sinks all the way and is still above his face as the point
            // goes in. It does not turn. (It is drawn a little short of a full prima, which this arm does not reach.)
            {"Imbroccata", "Overhand thrust", "Angelo Viggiani, Lo Schermo, 1575, third part; Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 31 and 73", true, 5,
             {{0, {{0.35, 0.45, -0.15}, {-0.16, -0.24, -0.96}, {0.80, 0.60, 0}, -0.10}, 0, 0.02, 0, -0.04},
              {0.34, {{0.36, 0.45, -0.24}, {-0.14, 0, -0.98}, {0.80, 0.60, 0}, 0.1}, 0.06, -0.04, 0, -0.06},
              {0.6, {{0.36, 0.46, -0.47}, {-0.22, 0.05, -0.98}, {0.80, 0.60, 0}, 0.66}, 0.38, 0.12, -0.01, -0.06},
              {0.77, {{0.35, 0.36, -0.62}, {-0.18, 0.1, -0.98}, {0.80, 0.60, 0}, 0.8}, 0.62, 0.2, -0.06, -0.04},
              {1, {{0.31, 0.27, -0.6}, {-0.18, 0.08, -0.98}, {0.80, 0.60, 0}, 0.8}, 0.64, 0.17, -0.03, 0.02}},
             true, {{0.32, 0.18, -0.36}, {-0.10, 0.04, -0.99}, {0.90, -0.10, 0}, 0.20}, 2, 0.50, 0.32, 0.36, 1.85, 0.32, 0.133, true},

            // The arm goes out and stays there: the wrist turns the sword like a wheel, outside the forearm
            // and over, and the end of the blade falls, is drawn through, and stops in front of him.
            {"Stramazzone", "Wheel cut from the wrist", "Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 29, 30 and 36", false, 5,
             {{0, {{0.24, 0.17, -0.46}, {0.42, 0.78, 0.46}, {-0.35, 0.62, -0.70}, 0.25}, 0.05, -0.04, 0.01, 0.03},
              {0.38, {{0.21, 0.21, -0.52}, {0.36, 0.82, 0.42}, {-0.30, 0.40, -0.86}, 0.32}, 0.20, 0, 0, 0.03},
              {0.60, {{0.14, 0.18, -0.59}, {0.08, 0.42, -0.91}, {-0.55, -0.8, -0.28}, 0.45}, 0.28, 0.07, 0.01, 0.04},
              {0.69, {{0.09, 0.1, -0.58}, {-0.25, -0.1, -0.96}, {-0.65, -0.7, 0.3}, 0.52}, 0.28, 0.09, 0, 0.05},
              {1, {{0.07, 0.05, -0.54}, {-0.38, -0.25, -0.89}, {-0.6, -0.6, 0.5}, 0.55}, 0.24, 0.06, 0, 0.04}},
             true, {{0.30, 0.00, -0.42}, {0.45, -0.30, -0.84}, {-0.10, -0.95, 0.25}, 0.30}, 2, 0.46, 0.27, 0.24, 1.65, 0.04, 61, false},

            // Two blows in one breath: down to the left upon his sword, round by the left shoulder without a
            // stop, and the back of the hand across his face, while he carries himself away again. (The book
            // does not say that the second blow falls, and once it has it rise: the falling line is ours.)
            {"Mezzo mandritto, riverso", "Beat, then backhand to the face", "Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 47 and 72", false, 5,
             {{0, {{-0.13, 0.28, -0.28}, {-0.42, 0.72, 0.55}, {0.20, 0.68, -0.70}, 0.95}, 0.15, -0.02, 0.03, 0.03},
              {0.31, {{-0.05, 0.26, -0.47}, {-0.45, 0.92, 0.37}, {0.30, 0.52, -0.80}, 0.89}, 0.47, 0.06, 0, 0.05},
              {0.6, {{0.04, 0.12, -0.55}, {-0.05, 0.29, -1.02}, {0.72, -0.66, -0.25}, 0.47}, 0.53, 0.1, 0.06, 0.02},
              {0.72, {{0.26, -0.05, -0.48}, {0.45, -0.40, -0.75}, {0.62, -0.60, 0.50}, 0.08}, 0.28, 0.01, 0.03, 0.1},
              {1, {{0.37, -0.20, -0.36}, {0.76, -0.44, -0.48}, {0.45, -0.50, 0.74}, -0.18}, 0.02, -0.12, -0.02, 0.04}},
             true, {{-0.10, -0.14, -0.48}, {-0.56, -0.08, -0.82}, {-0.55, -0.80, 0.30}, 0.75}, 2, 0.54, 0.31, 0.30, 1.70, 0.08, 78, true},

            // The point goes under his hilt to the inside, and the body slips off the line to the right,
            // away from behind the sword, the hand turning palm up. (In the book the left foot goes across
            // behind the right as well. The feet here do not cross: the trunk does it, over a short step.)
            {"Inquartata", "Thrust, slipping the body aside", "Nicoletto Giganti, Scola overo Teatro, 1606, 43 and 44; Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 47", true, 5,
             {{0, {{0.37, 0.05, -0.39}, {0.22, -0.01, -0.98}, {0.12, -1.00, 0.10}, 0.15}, 0.12, 0.02, -0.04, 0.02},
              {0.37, {{0.26, 0, -0.40}, {0.04, -0.11, -1.02}, {-0.36, -0.91, 0.08}, 0.44}, 0.2, -0.28, 0.29, 0.05},
              {0.61, {{0.02, 0.11, -0.54}, {-0.04, 0, -1.03}, {-0.89, -0.45, -0.02}, 0.87}, 0.35, -0.16, 0.68, 0.03},
              {0.76, {{-0.10, 0.21, -0.66}, {-0.10, 0.09, -0.98}, {-0.86, -0.49, -0.09}, 1.16}, 0.45, 0.05, 0.7, 0.04},
              {1, {{-0.06, 0.13, -0.58}, {-0.03, 0.03, -1.00}, {-0.80, -0.60, -0.07}, 1.0}, 0.38, -0.07, 0.52, 0.05}},
             false, {}, 2, 0.46, 0.30, 0.32, 1.65, 0.12, 0.111, false},

            // Both arms gathered at the left shoulder and his back half turned; then hips, shoulders and
            // arm come round one after the other, over feet that stay where they are.
            {"Rovescio tondo", "Level backhand", "Angelo Viggiani, Lo Schermo, 1575, third part; Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 29", false, 5,
             {{0, {{-0.20, 0.08, -0.24}, {-0.76, 0, 0.65}, {-0.65, 0, -0.76}, 1.20}, 0, 0.01, 0.03, 0.03},
              {0.34, {{-0.15, 0.07, -0.36}, {-0.94, 0, 0.34}, {-0.34, 0, -0.94}, 0.98}, 0.05, 0.06, 0.02, 0.05},
              {0.58, {{0.07, 0.04, -0.58}, {-0.18, 0, -0.98}, {0.90, -0.40, -0.18}, 0.45}, 0.08, 0.12, 0.03, 0.06},
              {0.73, {{0.33, 0.02, -0.52}, {0.70, 0, -0.71}, {0.50, -0.70, 0.50}, 0}, 0.08, 0.02, 0.06, 0.05},
              {1, {{0.47, 0.02, -0.30}, {0.99, 0.02, -0.12}, {0.10, -0.70, 0.70}, -0.48}, 0.05, -0.07, -0.04, 0.04}},
             false, {}, 2, 0.56, 0.35, 0.40, 1.50, 0, 100, false},

            // He folds down under the line of his own arm, the other's blade going over his back, and the
            // point goes in beneath it, the hilt before his face. This is the shorter way of it, on the right foot.
            // (The edge is turned from seconda some way toward prima, where the arm so high can hold it.)
            {"Ferire sotto la spada", "Ducking thrust under his sword", "Salvator Fabris, Scienza d'arme, 1606, book 1, part 1, 25; Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 42 and plate 14", true, 5,
             {{0, {{0.27, -0.08, -0.18}, {-0.06, 0.28, -0.96}, {0.74, -0.67, -0.07}, 0.35}, 0.1, 0.34, 0, 0.2},
              {0.4, {{0.26, 0.16, -0.29}, {-0.14, 0.62, -0.7}, {0.86, -0.42, -0.2}, 0.42}, 0.45, 0.49, 0.04, 0.25},
              {0.58, {{0.15, 0.4, -0.42}, {-0.14, 0.52, -0.56}, {0.5, -0.3, -0.75}, 0.55}, 0.82, 0.69, -0.02, 0.36},
              {0.78, {{0.14, 0.53, -0.49}, {-0.08, 0.52, -0.57}, {0.35, -0.35, -0.85}, 0.56}, 0.93, 0.63, 0.02, 0.34},
              {1, {{0.12, 0.26, -0.45}, {-0.11, 0.36, -0.8}, {0.35, -0.35, -0.85}, 0.56}, 0.76, 0.45, 0.02, 0.25}},
             false, {}, 2, 0.52, 0.34, 0.42, 1.90, 0.18, 0.145, true},
        },
        "Stoccata", "Thrust", "Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 31",
        "Botta lunga", "Long thrust", "Ridolfo Capo Ferro, Gran Simulacro, 1610, The Use, 13 and plate 5; Nicoletto Giganti, Scola overo Teatro, 1606, 9 to 11",
        0.10, 0.14,
        // Against a blow from above the hand goes up long and high, the hilt before the head (Giganti 1606, 34 to 36).
        // Against one falling on his left, the common parry as Viggiani has it, edge to edge; on his right, prima
        // (Fabris, book 1, part 1, 53). Level from the left, quarta (22), and from the right, seconda (45). From below,
        // seconda with the point low (Capo Ferro, The Use, 72). A thrust is beaten off (Giganti 1606, 46 to 48).
        {
            {{0.18, 0.28, -0.44}, {-0.62, 0.02, -0.78}, {0.10, 0.99, -0.05}, 0.30},
            {{-0.12, 0.00, -0.48}, {0.02, 0.76, -0.65}, {-0.92, -0.25, -0.30}, 0.45},
            {{0.28, 0.36, -0.38}, {-0.10, -0.42, -0.90}, {0.85, 0.50, -0.20}, 0.10},
            {{-0.21, -0.10, -0.45}, {0.14, 0.30, -0.94}, {-0.98, 0.05, -0.15}, 0.50},
            {{0.36, -0.04, -0.40}, {-0.12, 0.42, -0.90}, {0.98, 0.10, -0.10}, -0.10},
            {{0.20, -0.06, -0.46}, {-0.30, -0.68, -0.67}, {0.70, -0.60, 0.30}, 0.20},
            {{-0.08, -0.12, -0.48}, {-0.02, 0.42, -0.91}, {-0.90, -0.40, -0.15}, 0.45},
        },
        {"Prima, the hand high", "Half mandritto", "Prima, the hilt over the head", "Quarta", "Seconda", "Seconda, the point low", "Beat with the strong of the blade"},
        "Terza", "Ridolfo Capo Ferro, Gran Simulacro, 1610, The Art, 62 to 64 and 98", 1.03,
    };
    return s;
}

}  // namespace misura
