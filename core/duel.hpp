#pragma once
// A duel: two fighters, what each is told to do, how it is carried out, and
// what comes of it.
//
// A fighter is told the same few things whether a player or the computer
// tells them: where to walk and turn, which guard to hold, and to cut, thrust,
// lunge, parry or take up his sword. Each takes a set time and looks one way
// (motion.hpp). What beats what is a matter of rules, not of chance:
//
//   a parry aimed at the incoming stroke stops it and leaves the striker open;
//   one begun just before the stroke lands (`perfect`) leaves him open longer,
//     and strikes the sword from his hand if he put all he had into it;
//   having the sword on that side stops a plain stroke, but it costs breath, more than
//     standing there gives back,
//     and is broken by a strong one, or by any once he is out of breath;
//   whatever is not stopped wounds, where the blade meets him, and
//     cuts short what he was about;
//   where it lands counts: near the middle of what is there it is clean, and best of all
//     where he is open just then (Combatant::opening), which is wherever his own sword is farthest from;
//   a steady man hits harder than one who is running, and one caught in mid skip is hurt more;
//   blow upon blow with no pause between makes an exchange (Exchange). Nobody has to keep time: the longer it
//     goes on, the quicker both of them get and the more each stroke tells, till one is late or gives ground.
//     The same stroke again and again costs more each time, and the other sees it coming;
//   a man whose stroke has been parried can parry again before he can strike, so an exchange goes
//     to and fro; after a perfect parry he cannot;
//   a stroke at nothing leaves him open longer than one that lands;
//   a skip takes him out of reach, aside or in, but he can neither strike nor ward while
//     he is off the ground, comes down unsteady, and pays for it in breath, twice over for two at once;
//   and there are the things no gentleman does (Foul): they wound little or not at all, but each
//     wins a moment: a shove sends him staggering back and out of whatever he was at, a kick in the belly takes his breath. No parry is any use against them, nor do they undo one; they want him near,
//     whoever tries one can ward nothing while he is at it, and a stroke he was drawn back for is put
//     down. The moment is never long enough to make the next stroke sure, and he who has had
//     one done to him is the readier for it when it comes again;
//   a wound is not only blood (Where, hurting): it takes something from him that he had, by the place it is
//     in, till he has held his hand to it; and each attack goes for its own place.
//
// Whether a stroke arrives at all is for the blades and bodies to say: it
// has to reach him. There is no die rolled anywhere but in the computer's
// own choices (Mind), which sees the other man as he was a reaction time ago.
#include <string>

#include "bowel.hpp"
#include "flesh.hpp"
#include "motion.hpp"
#include "trauma.hpp"

namespace misura {

// What is done with the hand that has no sword, a foot, or the hilt.
// Grab is the sword torn from his hand after a perfect parry.
enum class Foul { None, Shove, Kick, Dust, Hilt, Grab, Spurn };
constexpr int foul_count = 7;
struct FoulDef {
    const char* name;
    double touches, lasts;         // When it meets him, and when it is over, s.
    double reach;                  // How near he has to be as it does, root to root, m,
    double from;                   // and from how far off it can be begun: he steps in with it.
    double costs;                  // Breath; twice as much for two on each other's heels.
};
const FoulDef& foul_def(Foul f);

// Where he is hurt, and what it takes from him. Each place is whole (0), hurt (1) or badly hurt (2). A hit makes
// it one worse; where he stands open, or with all the other's strength behind it, two.
//   Brow: the blood runs into the eye on that side. What comes from there is seen late and badly.
//   SwordArm: his strokes take longer to raise. Badly hurt he can put no great strength into one.
//             (His parries are as quick as ever.)
//   LeftArm: what he does with that hand, holding it to a wound too, is slow and weak. Badly hurt it does nothing.
//   Chest: his breath comes back slowly.
//   Belly: it bleeds, and goes on bleeding.
//   (A cut that leaves belly or chest badly hurt, deeper than the wall of it, lays it open. That is for the eye:
//    the rules ask no more of him for it than for any bad wound there.)
//   Legs: he steps, skips and lunges less far.
// Which it is can be chosen: a thrust goes where it is pointed, and each of the six attacks goes for a place of its own (goes_for).
// Of himself his free hand goes to the worst of his wounds, an artery before all else, whenever it has nothing better
// to do (press_wound). It keeps some of the blood in, and no more: in a duel to the death nothing is bound.
// In one to first blood the wounds are bound between the bouts, by others, and are a little the better for it (dress).
// Blood in the eye dries by and by.
enum class Where { Brow, SwordArm, LeftArm, Chest, Belly, Legs };
constexpr int where_count = 6;
Where where_of(int seg);
Where goes_for(Sword s, Cut c);
// The place on him that is seen nearest to `at` by one who stands at `from`.
Where place_near(const Human& h, const V3& at, const V3& from);
namespace hurting {
// Whole, hurt, badly hurt, and so badly that it is hardly of use to him: four of each.
constexpr double raises[4] = {1, 1.06, 1.13, 1.22};     // Sword arm: a stroke takes so many times as long to raise,
constexpr double gathers[4] = {1, 1, 0.7, 0};           // and so much of his strength can be gathered in it.
constexpr double steps[4] = {1, 0.86, 0.70, 0.52};      // Legs: his pace,
constexpr double bears[4] = {1, 0.74, 0.48, 0.24};    // what an arm or a leg still bears,
constexpr double cut_cord = 0.62;                    // and how much less with a tendon of it cut;
constexpr double springs[4] = {1, 0.76, 0.48, 0.15};    // and how far a lunge or a skip takes him.
constexpr double breathes[4] = {1, 0.88, 0.76, 0.62};   // Chest: how fast breath comes back.
constexpr double pours[4] = {0, 0.0022, 0.0048, 0.0060};    // Belly: what such a hit bleeds over the rest, a share of all his blood a second.
constexpr double feeble[4] = {1, 0.65, 0.35, 0};        // and what is left of a shove or a throw.
constexpr double sees_late[4] = {0, 0.03, 0.06, 0.11};  // Brow: so much later the computer sees what comes from that side, s,
constexpr double misreads[4] = {0, 0.09, 0.18, 0.32};   // and so much oftener takes it for something else. (The player's eye is darkened.)
// Whatever is hurt, all of him is the slower for it: his parry comes up so much later, s, by the place (as in Where),
constexpr double dulls[6][4] = {{0, 0.006, 0.016, 0.040}, {0, 0.007, 0.018, 0.044}, {0, 0, 0.004, 0.012}, {0, 0.005, 0.012, 0.032}, {0, 0.006, 0.016, 0.040}, {0, 0.002, 0.007, 0.020}};
constexpr double dullest = 0.12;                        // but all together never more than this,
constexpr double burdens[6][4] = {{0, 0, 0.02, 0.05}, {0, 0, 0, 0}, {0, 0, 0.01, 0.03}, {0, 0.01, 0.03, 0.08}, {0, 0.01, 0.04, 0.11}, {0, 0.01, 0.02, 0.07}};
inline double much(int level) { return level == 0 ? 0 : level == 1 ? 0.34 : level == 2 ? 0.68 : 1; }     // How much of it is to be seen on him.
constexpr double slowest = 1.35;                        // and his strokes never take longer than this to raise. So he can always put up a fight.
constexpr double leaks = 0.55;                     // With his hand on it so much of the blood of a wound still comes.
constexpr double dries = 14;                       // Blood in the eye is the less by one after so long, s.
constexpr double dressed = 0.12;                   // Bound between two bouts, so much of it still comes,
constexpr double restores = 0.04;                  // while he has back this share of all his blood;
constexpr double mortal = 10;                      // but one who would be dead in so long, s, is past binding, and is dead in so long.
constexpr double dies = 4.5;
}

enum class Act { None, Cut, Thrust, Lunge, Parry, TakeUp };

struct Order {
    double fwd = 0, side = 0;      // Walking, in his own frame: ahead, and to his right, -1..1.
    double turn = 0;               // Turning, + to the left, -1..1.
    double lean = 0;               // - left .. + right.
    bool crouch = false, kneel = false;
    // Where his point is to be: x to his right and y above the middle of his chest, on a
    // plane before him, m. It follows, quickly but not at once. Told no such place, he
    // takes the guard he is told.
    bool points = false;
    double x = 0, y = 0;
    Guard guard = Guard::Middle;
    // The place in the world his stroke is meant for, settled as it is sent off.
    bool marked = false;
    V3 mark;
    // The player's cursor measured from the opponent's chest in ring radii, right and up.
    // A scripted order or a computer fighter gives the technique directly.
    bool cursor = false;
    V3 ring;
    // How far the cursor is from where it would be for a stroke from that way, or for the parry of it.
    V3 offset(Cut line, double way, bool defending) const;
    bool covers(Cut incoming, double way) const;
    Act act = Act::None;           // Begun when it is given: see `press`.
    Cut cut = Cut::Down;           // Which cut to make, or to parry,
    double way = -1;               // and from just which way (way_of), or below 0: as that one of the six is drawn.
    double from() const { return way < 0 ? way_of(cut) : turn_whole(way); }
    bool hold = false;             // Kept raised, or kept in the parry, while it is held.
    int press = 0;                 // A number that changes with each new act.
    bool strong = false;           // Drawn farther back and put all he has into.
    bool winds = false;            // He winds himself back, for whatever comes next: see Combatant::coil.
    int skip = 0;                  // A number that changes with each skip he is to make,
    double skip_x = 0, skip_y = 0; // and the way: to his right, and ahead; none is back.
    int foul = 0;                  // A number that changes with each foul he is to try,
    Foul which = Foul::None;       // and which. (A shove meant for the face is the hilt; a kick near his fallen sword is for that.)
};

// What he is doing with his sword.
enum class Doing { Guarding, Raising, Raised, Striking, Recovering, Parrying, Lunging, Beaten, Hurt, TakingUp, Unarmed, Down, Skipping, Floored };
const char* doing_name(Doing d);

// Why he did not do what he was told, for the player to see.
enum class Refused { No, NoSword, Down, Busy, Spent, NoDust, CutHand };
const char* refused_name(Refused r);

// How long things take, in seconds, for a sound man. (The six attacks have their own: school.hpp.)
namespace timing {
constexpr double raise_thrust = 0.46, raise_lunge = 0.48;
constexpr double raise_strong = 1.6;     // A strong one takes so many times as long to raise.
constexpr double strike_thrust = 0.27, strike_lunge = 0.32;
constexpr double change = 0.29;          // Drawn back already, he goes over to another in so long: a feint.
constexpr double recover = 0.30, recover_strong = 1.4, recover_lunge = 0.40;
constexpr double missed = 1.5;           // A stroke that has met nothing takes so much longer to come back from.
constexpr double exposed = 0.5, exposed_running = 0.9;   // Of that, the part in which he can neither parry nor skip.
constexpr double parry = 0.09, parry_least = 0.22, parry_after = 0.14;
constexpr double parry_sets = 0.03;     // Before this it is no parry yet, s.
constexpr double perfect = 0.14;        // A parry no older than this when the stroke lands.
// Out of his hand it is struck only by all of this together (Duel::wrenched): he had put all he has into the stroke; the parry is
// later still than a perfect one, so late that it may well be too late; it is aimed at the very dot; and the strong of the one blade
// takes the weak of the other, by more than his hand holds.
constexpr double wrench = 0.10, wrench_aim = 0.12, wrench_lever = 0.34;
constexpr double seizes = 0.55, seizes_at = 1.30;      // And by hand after a perfect parry, for so long, s, and from no farther than this, m.
// After a parry the turn goes to him who parried: he answers, and the other parries that and answers, and so on till one of
// them is wrong, or late, or lets his turn go by. From parry to parry it takes a beat, each a little shorter than the last;
// nobody has to keep it: an answer told sooner lands with it, one told late lands later.
constexpr double beat = 0.80, quickens = 0.96, beat_least = 0.46;
constexpr double early = 0.66;           // After a perfect parry the answer comes in so much of it:
constexpr double shows = 0.13;           // one gone over from another side, so much later, s.
constexpr double raise_least = 0.38;     // It is seen coming for so much of a beat at the least, before it is let go.
// In so much of the beat he who was parried can parry again; later if he had put all he had into it. After a perfect
// parry he has to guess the side.
constexpr double wards_again = 0.38, wards_heavy = 0.48, wards_late = 0.46;
constexpr double dances = 0.35;          // What an answer costs of the breath a stroke does.
constexpr double parrying_costs = 0.07, parried_costs = 0.02;   // What the first stroke parried takes out of the one and the other.
constexpr double blocked = 0.28, broken = 0.95;
constexpr double hurt = 0.30, hurt_strong = 0.44;
constexpr double charge = 0.38;         // Kept drawn back so long, a cut or a lunge has all he can put into it.
// Winding himself back he gathers a lunge: after so long it is one, after longer a strong one, and last it has all of him in it,
// and goes through a guard. The more there is in it the slower it sets out, and all that time he is seen at it. Any other thing
// he does is the stronger for it, too, from a little before the first of these on.
constexpr double ripe = 0.40, second = 0.95, third = 1.60, loads = 0.06;
constexpr double sets_off[4] = {0.20, 0.20, 0.25, 0.31};     // Let go, a lunge of that strength takes so long to set out, s,
constexpr double heaves_by[4] = {0, 0, 0.45, 1};             // and has so much of all he could put into it.
constexpr double unhurried = 1.12;       // So many times as long as they were drawn for the strokes take to come: two blades have to have time to meet.
constexpr double quick = 0.19, quick_strike = 0.24, quick_force = 0.66;     // The thrust that waits for nothing.
constexpr double shown_quick = 0.46;    // (From the computer it is seen coming for so long.)
constexpr double coils_most = 2.8;      // Longer than this nobody stays wound up,
constexpr double uncoils = 0.15;        // and let go, it lasts so long yet.
constexpr double riposte = 0.80;        // For so long after a parry he can answer quicker.
constexpr double loaded = 0.40;         // The last of the raising he is drawn back and still: the sign of what is coming.
constexpr double loaded_over = 0.18;    // Gone over to another, less of it: the way is longer, and the time shorter.
constexpr double shaken = 1.0;          // After a stroke on his guard no breath comes back for so long.
constexpr double skip = 0.28, landing = 0.16;    // Off the ground, and coming to himself after.
constexpr double skip_again = 1.2;      // A second skip sooner than this costs twice as much and goes less far.
constexpr double tired = 0.7;           // No breath comes back for so long after one.
constexpr double raise_running = 0.28;  // A lunge or thrust out of a skip forward.
constexpr double keep = 0.44, keep_parry = 0.60;   // An order come too soon is remembered so long.
}

// What goes on between them while blow follows blow: every meeting of blades and every hit is one more.
// It is over when nothing has met for a while.
struct Exchange {
    static constexpr double lasts = 1.7;       // So long after a blow the next still belongs to it, s.
    static constexpr int most = 5;             // More blows than this make neither of them quicker.
    int blows = 0;                 // How many there have been.
    long last = -9999;             // The tick of the last,
    double gap = 0.6;              // and how long after the one before it that was, s.
    int longest = 0;               // The blows of the one that has just ended, for a moment, for the eye.
    void step(long tick);
    void blow(long tick);
    int turns = 0;                 // How often in it the one has parried the other's answer, one after the other.
    // How long the next answer takes from the parry before it, s.
    double beat() const { double b = timing::beat; for (int k = 1; k < turns; ++k) b *= timing::quickens; return b > timing::beat_least ? b : timing::beat_least; }
    double heat() const { return (blows - 1 < most ? blows > 1 ? blows - 1 : 0 : most) / static_cast<double>(most); }
};

// Where the other's blade will be as it comes near him: from cross to point, the place on it that comes first, the way it goes,
// and how soon that is, s. (crossed.cpp)
struct Comes {
    bool on = false;
    V3 a, b, way;
    double at = 1, in = 9;
    V3 body[2];                    // And his trunk then, from the hips to the head: no place for a sword that wards.
};

// What a man goes by as he looks at the other: how he stood as the tick began. Both are looked at before either
// does anything, so that neither is a tick ahead for being the first or the second of the two.
struct Sight {
    V3 root, vel;
    Doing doing = Doing::Guarding;
    double due = 9;                // How soon a stroke of his would land, s.
    double open_for = 0;
    bool answering = false, answer_comes = false;   // His answer is on its way, or he has not kept it back too long.
    bool armed = true, just_disarmed = false, floored = false;
    Cut cut = Cut::Down;           // What he strikes with, and from where.
    double way = 0;
    Comes comes;
};

// His blade in the other man, from the moment it has met him till it is out again: see caught.cpp.
struct Caught {
    bool on = false, point = false, met = false;
    int seg = 0;
    V3 was;                        // The wound, a tick ago, world.
    bool wedged = false;           // In the bone of his head: however shallow, it does not slip off.
    V3 joint[4];                   // How fast each joint of the arm that holds it goes, rad/s.
    V3 entry, in, held;            // Where it went in, the way, and where the hand was: in the frame of the part it is in.
    Q lies;                        // And how the sword lay to it.
    double deep = 0, depth = 0;    // How far it has gone in, and is now, m.
    double grip = 0, t = 0;        // What holds it, N; for how long it has been there, s.
    V3 x, v, w;                    // The sword, from the hand on it: where it is, how it goes,
    Q q;
    V3 pull;                       // and what it does to him, N.
    double eases = 0;              // Free again: how far his arm is still from what he is at, 1..0.
    // (Of a point that has gone in, which has a way of its own: the line it goes on, in the world; what was left of its speed across that line, and of its turning;)
    V3 line, across, turns;
    V3 from, beside, beside_v;     // where the hand was; how far the wound has gone to the side since, and how fast it goes, as he follows it.
    double on_u = 0, rate = 0;     // How far through the stroke he was, 0..1, and how fast, 1/s.
    V3 hole;                       // Where the blade goes through his skin, as the line has it.
    bool back = false;             // He draws it out,
    double turned_at = 0;          // since then,
    ArmPose out;                   // from so.
};

struct Combatant {
    bool held_off = false;         // Something was in the way of his sword, and his arm is not yet back at what he is at;
    V3 held_v[4];                  // and how fast each joint goes meanwhile, rad/s (solid.cpp).
    double barred = 0;             // For how long it has kept him from where he would go, s,
    double drawn_back = 0;         // and how far he has drawn his sword back along itself to get round it, m.
    double leans = 0;              // His blade has been on the other man's body for so long, s.
    V3 thrusts_along;              // The way his point goes, once it is let go; nothing if it does not.
    V3 tip_was, tip_goes;          // Where his point was, and how far it went in the last tick.
    V3 asked[4];                   // Where he would have had it in the last tick,
    bool asks = false;             // if that is known.
    V3 off_line[4], off_goes[4];   // How far the arm was from the stroke as that began, and how fast it comes to it;
    bool led = false;              // it was kept to its line in the last tick.
    bool in_him = false;           // His stroke, and so his blade, may be in the other man: till it is out nothing of him turns it aside.
    double in_him_for = 0;         // And for how long it has been since the stroke was over, s.
    void lets_be() { held_off = false; barred = drawn_back = leans = 0; led = asks = false; for (V3& v : held_v) v = {}; }
    Human h;
    Performer p;
    Flesh flesh;
    Trauma trauma;                 // What all of it together has made of him, and what that leaves him (trauma.hpp).
    bool collapsed = false;        // His legs have gone, and he will not be up again.
    Bowel bowel;                   // What hangs out of him, if his belly is open.
    int weapon = -1;
    Sword sword = Sword::Sabre;
    double faces = 0;              // The way he means to face, world yaw.
    Doing doing = Doing::Guarding;
    double t = 0;                  // How long he has been at it, s.
    double takes = 0;              // How long it takes, s.
    ArmPose from, via;             // His arm when it began, and on the way back.
    Swing swing;
    Act act = Act::None;
    Cut cut = Cut::Down;           // The nearest of the six to the way it comes from,
    double way = 0;                // and that way, as he who strikes it sees it (way_of); in a parry, that which he wards.
    bool strong = false;
    double charge = 0;             // What he has gathered by keeping it drawn back, 0..1.
    double coil = -1;              // How long he has been winding himself back, s; -1 if he is not.
    int gathered() const { return coil >= timing::third ? 3 : coil >= timing::second ? 2 : coil >= timing::ripe ? 1 : 0; }
    int power = 0;                 // How strong his last lunge was, 1..3; 0 for a quick thrust.
    int thrusts = 0;               // How many he has begun.
    bool rich = false;             // He was wound up for what he is at; gone over to another side it still counts.
    bool braced = false;           // He was wound up for this parry: it costs the other the more.
    bool heaves = false;           // And for this foul: there is more behind it.
    bool loaded() const { return coil >= timing::ripe - timing::loads; }
    V3 mark;                       // Where the stroke under way is going.
    double cut_error = 0;          // Distance from the chosen arc in ring radii when the cut starts.
    bool spent = false;            // This stroke has met something: it is over.
    Guard guard = Guard::Middle;
    int pressed = 0;
    Refused refused = Refused::No;
    long refused_at = -999;
    bool no_skip = false;          // (It was a skip that was refused, not a stroke.)
    double open_for = 0;           // How long he may still riposte, s.
    double numb = 0;               // How long his hands still smart from having the sword struck out of them, s.
    double shaken = 0;             // Since his guard was last struck: for so long he gets no breath back, s.
    double steady = 1;             // How steadily he stands, 0..1: less the faster he goes, least after a skip.
    double heat = 0;               // How far an exchange has quickened him, 0..1.
    double lands = 0.2;            // How long after he lets it go the stroke he is at would meet the other, s.
    double progress = 0;           // How far through the stroke itself he is, 0..1.
    int same = 0;                  // How often running he has done this very thing.
    bool running = false;          // It comes out of a skip forward.
    double skipped = 9;            // Since his last skip, s.
    int skips = 0;                 // How many he has made, for the ear.
    V3 opening;                    // Where he is open just now, world.
    int opening_at = 0;            // Which of the places it is (Duel).
    double opening_for = 0;        // How long it has been there, s.
    double turns_in = 0;           // Gone over to another side, his stroke lands no sooner than so long after, s: the computer shows its feints.
    double tempo = 1;              // How much longer than others he takes to raise a stroke: a beginner shows his.
    double wind = 1;               // Breath: what is left for quick work, 0..1.
    // The foul he is at, how long he has been, and how long it takes him; and whether it has met him or missed.
    Foul foul = Foul::None;
    double foul_t = 0, foul_lasts = 0;
    bool foul_done = false, foul_missed = false;
    int fouled[foul_count] = {};   // How many of each he has tried.
    int knows[foul_count] = {};    // How often each has been done to him: he is the readier for it next time.
    double wary(Foul f) const;     // So much of it still tells.
    int unarmed_hits = 0;          // How often he has struck a man who had no sword.
    int dust = 1;                  // Handfuls of it. Kneeling he takes up another.
    double blind = 0, hobbled = 0; // Dust in his eyes, and kicked in the belly, bent over it and hardly able to step: for so long still, s.
    bool sharp = false;            // It was a perfect one.
    int flurry = 0;                // How many strokes he has made one on the heels of the other, with no parry of his between,
    double hasty = 0;              // and how much this one suffers for it, 0..1.
    bool answering = false;        // The stroke he is at is his answer.
    bool guesses = false;          // His last was perfectly parried.
    double step_to = 0;            // How far from the other his answer is meant for, m.
    double wrests = 0;             // After a perfect parry, for so long, a sword he seizes comes away in his hand, if he is near enough.
    // How each place on him is hurt, 0..2, and whether it is bound; which eye and which leg (0 the right, 1 the left).
    int hurt[where_count] = {};
    bool bound[where_count] = {};
    int leg_hurt[2] = {0, 0};      // Of his legs each by itself, the right, the left,
    unsigned cords[limb_count] = {};      // and which Cords of each limb are cut (Limb).
    Limbs limbs(double least_worn = 0) const;      // What each of them is still good for, and so what he stands on.
    int eye = 0, lame = 0;
    int presses = -1;              // The wound (Flesh::wounds) his free hand is at or on its way to, or -1,
    bool on_it = false;            // and whether it is there;
    double off_it = 0;             // if not, for how long he has been trying, s.
    double dries_in = 0;           // Till the blood in his eye is the less, s.
    int aims = -1;                 // Drawn back, the place the stroke is meant for, or -1.
    void hears(const Order& o) { pressed = o.press; skipped_ = o.skip; if (o.foul >= 0) fouls_told_ = o.foul; }   // What he is told, and does not do.
    void dress();                                  // Bound between two bouts.
    // For the next bout: in his place again, his sword in his hand, rested; his wounds he keeps.
    void again(World& w, V3 at, double yaw);
    void hurts(int seg, const V3& at, int much, bool grazed = false);   // Hit there (the segment's frame).
    V3 press_at(const Wound& q) const;             // Where his hand goes for it, world.
    double dulled() const;         // How much later his parries come up, s,
    double slowed_by() const;      // and how many times as long his strokes take, for all his wounds together.
    void bears(Wish& in, double dt);      // How he stands with them.
    int is_hurt(Where p) const { return hurt[static_cast<int>(p)]; }
    Caught caught;
    // His blade has met that part, and is in it so deep.
    void catches(const World& w, const Combatant& him, int seg, const V3& at, const V3& in, double deep, bool bone, bool with_the_point);
    ArmPose drags(const World& w, const Combatant& him, const ArmPose& wants);
    ArmPose runs_through(const World& w, const Combatant& him, const ArmPose& wants);
    void comes_out();
    void dragged(World& w, const Combatant& by);

    bool armed() const { return has_; }
    V3 flow_goes(int joint) const { return flow_.goes(joint); }      // How fast that joint of his arm went, rad/s.
    // So far that pose would have his sword in the other man, m; and the same pose with the sword drawn back along itself so far.
    double reaches_into(const ArmPose& a, const Combatant& him) const;
    ArmPose back_from(const ArmPose& a, double much) const;
    double close = 0;              // How much he holds his guard back for that, m.
    bool wards_now() const { return doing == Doing::Parrying || (doing == Doing::Guarding && finds_ > 0); }
    bool on_feet() const { return !flesh.out; }
    // ---- Thrown to the floor, and how he gets up again (rise.cpp). ----
    //   1 he lies as he fell; 2 he finds out where he is, on an elbow; 3 on hands and knees; 4 a foot under him, his hands off the
    //   floor; 5 on both feet, bent; and at 6 he stands. 0: he has not been down.
    // From 3 on he goes where he is told meanwhile; from 4 on he can parry, and from 5 on strike.
    double rise = 0;
    bool floored() const { return rise > 0 && rise < 4; }
    bool lies() const { return rise > 0 && rise < 2; }
    void fells(World& w, const V3& push);
    // Back off the point that is in him. (Taken to the millimetre a second: what is left of it stays, and the same duel from the other end is to be the same.)
    void slides(const V3& way, double seconds) { auto r = [](double x) { return static_cast<double>(static_cast<long long>(x * 1e3 + (x < 0 ? -0.5 : 0.5))) * 1e-3; }; slides_ = {r(way.x), 0, r(way.z)}; slides_for_ = slides_all_ = seconds; }
    void sinks_back(const V3& push);      // Struck as he gets up.
    void gets_up(World& w, const Order& o, const Combatant& him);      // One tick of 1 to 3.
    int faced = 0;                 // How many thrusts have gone into his face.
    int fallen_hits = 0;           // How often he has struck a man who was on the floor.
    // How far through the stroke he is, 0..1; -1 if in none.
    double through() const { return doing == Doing::Striking || doing == Doing::Lunging ? progress : -1; }
    // Whether he is in the part of it that tells.
    bool strikes() const { return through() >= swing.meets - 0.30 && through() <= swing.meets + 0.26; }
    // And has met nothing yet: only then is it looked for what his blade comes to.
    bool tells() const { return !spent && armed() && strikes(); }
    // His blade is on its way, and may meet the other's, sooner than it can meet him.
    bool swings() const { return !spent && armed() && through() >= 0.25 * swing.meets && through() <= swing.meets + 0.26; }
    // How long after letting it go the stroke under way is meant to meet him, s.
    double should() const { return lands * run_ / runs(); }
    // How long from now the stroke would take to land, let go now; on guard, a thrust told now, s.
    double would_land() const;
    // The attack he is at, or none if it is a thrust, a lunge or nothing.
    const Technique* technique() const { return act == Act::Cut ? &stroke_from(sword, way) : nullptr; }
    bool with_point() const { return act != Act::Cut || technique()->point; }
    V3 middle() const { return p.root + up; }
    void enter(World& w, int id, V3 at, double yaw, Sword s);
    Sight seen() const;
    // `him` is for where his body and his sword are, which nothing moves before World::step; the rest of what he is about is in `was`.
    void think(World& w, const Order& o, const Combatant& him, const Sight& was, const Exchange& ex);
    void withdraw(World& w, const Combatant& him);
    void wards_from(double s) { wards_ = s; }
    void beaten_down();
    void takes_blow(double beat, double how);
    void reels_for(double s) { owed_ = max2(owed_, s); }    // So long he can parry, and nothing else.
    // How far he is on the way to being able to parry again, 0..1; -1 if he has not been beaten back.
    double wards_part() const { return doing != Doing::Beaten || wards_ > 8 ? -1 : clamp(t / wards_, 0, 1); }
    bool reels() const { return doing == Doing::Beaten || owed_ > 0; }
    void after(World& w);
    // What the rules do to him.
    void stop(double seconds, const V3& push);      // His stroke is stopped, his sword thrown back.
    void wounded(double seconds, const V3& push);   // He is hit.
    void gather_again();                            // Through his guard, he is quickly ready to go on.
    Comes comes(const Combatant& him) const;      // Where his blade will be as it comes to the other man.
    void disarm(World& w, const V3& push);
    void mend();                                    // Whole, rested and knowing nothing yet, for practice.
    // Sent that way, m/s at first and less and less, for so long, s.
    void shove(const V3& v, double seconds) { shoved_ = v; shoved_for_ = shoved_all_ = seconds; }
    // How it is seen on him: thrown open by a shove, bent over a kick, his hand before his eyes for dust; so much of it, 0..1.
    void shows(Foul f, double much) { shows_ = f; shows_t_ = 0; shows_much_ = much; himself_ = false; }
    bool strikes_unarmed() const { return at_unarmed_; }
    bool strikes_fallen() const { return at_fallen_; }
    void misses_foul();
    void puts_down();                               // He was drawn back for a stroke: no more.
    int fouls() const { int n = unarmed_hits + fallen_hits; for (int k : fouled) n += k; return n; }
    // What a foul comes to, as things stand; and whether he could.
    Foul foul_for(const World& w, const Combatant& him, const Sight& was, Foul f, const V3& at) const;
    bool may_foul(Foul f) const;
    // The place on his blade a hand could take it by, and how far that is from this man's free shoulder, m.
    V3 blade_for(const World& w, const Combatant& him, double* far = nullptr) const;
    void digest(Digest& mix) const;                 // All that the rules go by.
    double fresh() const;          // 1 while he has breath, less as the last of it goes.
    double pace() const;           // How long he takes over things: 1 for a sound man.
    void shocks(const V3& push) { shock_ += push; }      // A blow has met him, or his blade.

private:
    bool has_ = true;
    V3 ring_;                      // Where his cursor was on the ring as the button came up,
    bool held_ = false;            // and whether it is still down.
    Order told(Order o) const { o.ring = ring_; return o; }
    double parry_drift_ = 0;       // How far a misplaced hand lets the blade fall back towards guard.
    ArmPose rest_;                 // Where the sword is when it does nothing else: at the point, below.
    V3 point_, point_v_;           // Where his point is being held, as Order::x and y; it lags behind what he is told.
    V3 stray_;                     // The same for a thrust on its way: to the right and up, rad.
    V3 astray_;                    // What has to be added for it really to be there, however he leans.
    int told_ = 0;                 // The order he is keeping for when he can,
    double told_for_ = 0;          // and how long he has kept it, s.
    bool told_to_ward_ = false;    // It is a parry: that he does not forget though he is struck or stopped meanwhile.
    int skipped_ = 0;              // The last skip he was told of.
    V3 skips_to_;                  // The way he is skipping, world, and how fast.
    double skip_for_ = 0;          // How long he will still remember it, s,
    int skip_press_ = 0;           // and the last order he had when he was told.
    int last_sort_ = -1;           // What he struck last, how many times running, and how long ago.
    int again_ = 0;
    double since_ = 9;
    double coiled_ = 0;            // How far wound up he is to be seen, 0..1,
    double ails_[where_count] = {};    // and how much of each wound,
    double masters_ = 1;           // and how little he masters himself just now.
    double breath_ = 0;            // How far he is in a breath, rad.
    bool wound_ = false;           // He was told to wind himself back already,
    bool winds_ = false;           // and has not come to it yet;
    double uncoils_ = 0;           // and since he was told no longer to, s.
    void winds(const Order& o, long tick, double dt);
    ArmPose warding() const;
    Comes comes_;                  // The blade that comes at him, as he sees it this tick.
    V3 lets_[5];                   // How his arm was going as he went from the parry into his answer, or was stopped (and then the turn of chest and blade): it does not stop dead.
    bool carries_on_ = false;
    double finds_ = 0;             // How far he goes by the blade that comes, and no longer by the parry as it is drawn, 0..1.
    ArmPose found_;                // His arm as he found it last,
    bool founds_ = false;          // if he did.
    ArmPose crosses(const Comes& c, const ArmPose& like, const ArmPose& near) const;
    ArmPose wards(const Comes& c, const Combatant& him, bool right, double dt);
    void holds_on(const World& w, const Combatant& him, struct Wish& in);
    double idle_ = 9;              // How long since his last stroke was over, s.
    double exposed_ = 0;           // He comes back from a stroke that met nothing: how much of it he must see through.
    double owed_ = 0;              // Beaten back, and parrying already: so long till he can do anything else, s.
    double wards_ = 9;             // Beaten back, he can parry again after so long, s.
    double run_ = 0.3;             // The stroke under way takes so long, s.
    Swing up_;                     // The way his sword goes up for it.
    double away_ = 9;              // How far off the other is, m.
    double due_ = 9;               // And how soon a stroke of his would land, s.
    bool over_ = false;            // It goes over from another side, that he was drawn back for.
    Carriage carried_, carried_from_;   // How his body goes with it, and how it did as this began.
    double beat_ = timing::beat;   // The beat his answer has to keep, s,
    bool beaten_down_ = false;
    double give_ = 0, give_v_ = 0; // and how his blade gives as it takes a blow.
    V3 shock_;                     // What of a blow has not yet gone through his trunk, m/s.
    ArmFlow flow_;                 // His arm on its way into a parry, from one to another, and back on guard.
    double runs() const;           // How long the stroke he is drawn back for takes, s.
    void aim(const World& w, const Order& o, const Human& him);
    void begin(World& w, const Order& o, bool again, const Exchange& ex, const Human& him);
    void settle();
    V3 shoved_;                    // Pushed, he goes that way, m/s, for so long, s.
    V3 slides_;                    // The same for who is pushed back by a point.
    double slides_for_ = 0, slides_all_ = 1;
    double shoved_for_ = 0, shoved_all_ = 0.24;
    Foul shows_ = Foul::None;      // What was last done to him, how long ago, s, and how much of it told.
    double shows_t_ = 9, shows_much_ = 0;
    bool himself_ = false;         // He has used his sword since.
    int fouls_told_ = 0;           // The last foul he was told of, how long he will still remember it, s, and since the last, s.
    double foul_for_ = 0, fouled_ago_ = 9;
    double scoops_ = 0;            // How long he has been down on his knee, s.
    bool takes_up_ = false;        // Free again, he takes up the parry he is still told to hold.
    bool at_unarmed_ = false;      // The other had no sword when this stroke was let go,
    bool at_fallen_ = false;       // or was on the floor.
    void rises(const Order& o, double dt);
    double lain_ = 0;              // How long he has lain there, s.
    void press_wound(World& w, struct Wish& in);
    void try_foul(World& w, const Order& o, const Combatant& him, const Sight& was);
    void body_for_foul(const World& w, const Combatant& him, const Sight& was, struct Wish& in);
    double shown(double* sword = nullptr) const;     // How much of what was done to him is to be seen just now, 0..1; and on his sword.
    void body_fouled(double dt, struct Wish& in);    // His body as it is done to him,
    void sword_for_foul(struct Wish& in) const;      // and his sword, out of the way of what he does or thrown aside by what is done.
    double dear() const;           // What a stroke costs him now, over what it usually does.
    bool skip(World& w, const Order& o);
    void go(Doing d, double seconds);
};

// How far apart their two blades are, m.
// `on`: where on B's blade they are nearest, 0 at the cross, 1 at the point.
// His blade lies on the other's sword arm, and that runs onto it.
bool bars_arm(const World& w, const Combatant& his, const Combatant& other);
double blades_apart(const World& w, const Combatant& A, const Combatant& B, double* on = nullptr);

// The computer's judgement: what to order, from what it can see.
struct Mind {
    int level = 1;                 // 0 apprentice, 1 rival, 2 master.
    Rng rng{1};
    Order order;
    Order think(const World& w, const Combatant& me, const Combatant& him, long tick, const Exchange& ex);
    bool waited() const { return spared_ > 0; }    // Has let him take up his sword in peace, once.
    void again(const Combatant& him, long tick);   // Another bout: he begins afresh, but what he has learned he knows.

private:
    // He fights fair for as long as the other does. After that he does not.
    void answer_in_kind(const World& w, const Combatant& me, const Combatant& him, long tick);
    long foul_at_ = 0;             // Not before this,
    bool spares_ = false;          // He is letting him take up his sword,
    int spared_ = 0;               // and how often he has.
    struct Seen { V3 at, v; Doing doing; Cut cut; double way; Act act; Guard guard; bool strong, armed; int pressed; double t, takes; } seen_[96];
    long parry_at_ = -1;           // When the parry he has decided on is made.
    Cut parry_ = Cut::Down;
    int told_ = 0;                 // The last order he was given a way for.
    long next_ = 0;                // When he next makes up his mind.
    long parry_till_ = 0;
    int answered_ = 0;             // The attack of his he has already answered,
    int twice_ = -1;               // and the one, kept raised, he has thought over again.
    double want_ = 1.9, round_ = 0;
    long until_ = 0;
    bool means_ = false;           // He has made up his mind to attack,
    Act plan_ = Act::None;         // like this,
    long meant_at_ = 0;            // since then,
    long given_up_ = 0;            // and gives it up if he has not come near enough by then.
    bool feints_ = false;
    long winds_at_ = 0;            // When he began to wind himself back.
    double waits_ = 0;             // So long he means to gather his lunge, s.
    int shown_ = -1, empty_ = 0;   // The stroke he last saw drawn back, and how many running came to nothing.
    bool hurt_him_ = false;
    int warded_ = 0, told_him_ = 0;         // How many of his own strokes were parried, and how many went in.
    double wards_much() const;              // Whether the other parries nearly everything, 0..1.
    int known_[7] = {}, known_all_ = 0;     // What he has seen the other strike with, and how often.
    int stopped_ = 0;              // How often of late a standing guard has stopped him: then he strikes through it.
    Doing was_ = Doing::Guarding;
    int aims_ = Thorax;            // Where on him he means to thrust,
    V3 wide_;                      // and how far beside it he will be.
    double bides_ = 0;             // So long he keeps a stroke drawn back once it is up, s.
    long strike_at_ = 0;
    long skip_at_ = -1;            // When he skips, and the way.
    double skip_x_ = 0, skip_y_ = 0;
    bool at_opening_ = true;       // He goes for where the other is open,
    int spot_ = 2;                 // which was there when he set out.
};

// Things that happened, for the eye and the ear.
struct Event {
    enum Kind { Clash, Hit, Dropped, TookUp, Fell, Out, Died, Parried, Perfect, Blocked, Broken, Skip, Foul, FirstBlood, Opened, Bout, Collapse } kind;
    long tick;
    int who;                       // Whose sword, or who it befell; who parried or blocked.
    V3 at;
    double strength;               // Of a clash; for a foul, which it is; for a bout, its number.
    Wound wound;                   // Of a hit.
    // What there was to it.
    enum { Clean = 1, Open = 2, Caught = 8, Glancing = 16, Running = 32 };
    int how = 0;
};

// What they fight for: to the death; or to first blood, the best of six bouts. Then whoever is hit, the bout is over and
// goes to the other; both at once, and it is fought again. Their wounds are bound, and they go on with them. It ends as soon as one has more
// than half, or after six, which may be even; or with the death of one of them, for a wound may be fatal all the same.
enum class Terms { Death, FirstBlood };
constexpr int bouts = 6;

// Who fights: a player against the computer, who shows what he is about for longer than a player does (Combatant::tempo);
// or two players, on the same terms in everything.
enum class Against { Computer, Player };

// All there is to a duel at one moment. Copied, it is the same duel over again: see Duel.
struct DuelState {
    static constexpr double yard = 5.78;  // From the middle to each of the four sides, m.
    World w;
    Combatant man[2];
    Mind mind[2];
    bool minded[2] = {false, true};
    Order order[2];
    Exchange exchange;
    bool practice = false;         // Nobody dies of it.
    bool plain = false;            // No parry is perfect, so that an exchange can go on (for one lesson).
    long over = -1;                // The tick it ended, or -1.
    int winner = -1;               // 0 or 1; -1 for both dead, should the other follow him; -2, even, after six bouts.
    Terms terms = Terms::Death;
    int bout = 1, won[2] = {0, 0};
    long halted = -1;              // The tick a bout was decided, till the next begins; or -1.
    bool mortal = false;           // One of them will die of it: there is no other bout.
    int drew = -1;                 // Who drew blood then, or -1: both.
    static constexpr double rests = 2.6;  // From the one to the other, s.
    bool fights() const { return over < 0 && halted < 0; }
    std::vector<Event> events;     // Since they were last taken.
    // A blow that tells holds everything still for a moment, and the last one is seen slowly. The duel itself does it, so
    // that it is the same for both, however quick each one's screen is. Only if it is asked for: `dwells`.
    bool dwells = false;
    long steps = 0;                // How often it has been told to step: ticks of the clock on the wall, not of the fight (w.tick).
    int still = 0, slowed = 0;     // So many more of them it stands still, and then goes slowly.
    double pace() const { return still > 0 ? 0 : slowed > 0 ? 0.3 : 1; }
    // A screen shows more moments than there are ticks, or other ones. How far it is from the tick before to this one, `part` of
    // a step after the last: 0..1.
    double shown(double part) const { return still > 0 ? 1 : slowed > 0 ? min2(1, (behind_ + 3 * part) / 10) : part; }

protected:
    bool had_[2] = {true, true};
    double ebbs_[2] = {0, 0};      // What one who is past help loses besides, a tick.
    int behind_ = 0;               // Tenths of a tick gone by in the slow part.
};

// It can be copied at any moment and gone back to: with the same orders the same comes of it again, bit for bit. That is
// what playing over a network asks for (go back, put in the order that came late, and go on to now).
class Duel : public DuelState {
public:
    Duel() = default;
    Duel(const Duel& o) : DuelState(o) { settle(); }
    Duel& operator=(const Duel& o) { DuelState::operator=(o); settle(); return *this; }

    void start(Sword a, Sword b, int level, uint64_t seed, Terms t = Terms::Death, Against who = Against::Computer);
    void step();
    // The whole of it, bodies and rules: whether two players still have the same duel before them.
    uint64_t hash() const;

private:
    void settle() { for (auto& m : man) m.h.world = &w; }     // (They stand in this one's world, not in the one they were copied from.)
    bool waits();                  // Held still, or not yet at the next tick of a slow part.
    void dwell(size_t from);       // Whether anything has happened, from that event on, to dwell upon.
    bool wrenched(const Combatant& A, const Combatant& B, const Order& b) const;      // B's parry takes the sword out of A's hand.
    void solid(const ArmPose (&was)[2]);      // Their arms give where a blade would go through something (solid.cpp).
    void meet();                   // What the strokes under way have met.
    void fouls();                  // What the fouls under way come to.
    void openings();               // Where each is open to the other.
    void halt(bool first, bool second);    // One of them has drawn blood, or both,
    void next_bout();              // and they begin again.
    void clear_blades();
    void withdraw();
    void stands_down(int i);       // Till then he does nothing.
};

// Does a parry against `p` stop the stroke `c`? And does standing in guard `g`?
bool parry_covers(const Combatant& he, const Combatant& the_other);
// Where on him now one of the places is that he can be open at.
V3 place_on(const Human& h, int which);
bool guard_covers(Guard g, Cut c);
// Where on him that attack goes, pointed there or past him by a man who stands at `from`: in the place it goes for, as near
// to where it is pointed as can well be struck.
V3 on_him(const Human& h, const V3& at, Sword s, Cut c, const V3& from);
V3 on_him(const Human& h, const V3& at, Sword s, double way, const V3& from);     // (From any way: between what it is for the two beside.)
// The guard he is in with his point there, and the place that stands for each guard.
Guard guard_at(double x, double y);
V3 place_of(Guard g);

}  // namespace misura
