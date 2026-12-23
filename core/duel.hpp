#pragma once
// A duel: two fighters, what each is told to do, how it is carried out, and
// what comes of it.
//
// A fighter is told the same few things whether a player or the computer
// tells them: where to walk and turn, which guard to hold, and to cut, thrust,
// lunge, parry or take up his sword. Each takes a set time and looks one way
// (motion.hpp). What beats what is a matter of rules, not of chance:
//
//   a parry on the side of the stroke stops it, always, and leaves the striker open;
//   one begun just before the stroke lands (`perfect`) leaves him open longer,
//     and strikes the sword from his hand if he put all he had into it;
//   having the sword on that side stops a plain stroke, but it costs breath, more than
//     standing there gives back,
//     and is broken by a strong one, or by any once he is out of breath;
//   whatever is not stopped wounds, where the blade meets him, and
//     cuts short what he was about.
//
// Whether a stroke arrives at all is for the blades and bodies to say: it
// has to reach him. There is no die rolled anywhere but in the computer's
// own choices (Mind), which sees the other man as he was a reaction time ago.
#include <string>

#include "flesh.hpp"
#include "motion.hpp"

namespace misura {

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
    // The place in the world a thrust or a lunge is meant for, settled as it is sent off.
    bool marked = false;
    V3 mark;
    double dip = 0;                // A cut made high (+) or low (-), -1..1.
    Act act = Act::None;           // Begun when it is given: see `press`.
    Cut cut = Cut::Down;           // Which cut to make, or to parry.
    bool hold = false;             // Kept raised, or kept in the parry, while it is held.
    int press = 0;                 // A number that changes with each new act.
    bool strong = false;           // Drawn farther back and put all he has into.
};

// What he is doing with his sword.
enum class Doing { Guarding, Raising, Raised, Striking, Recovering, Parrying, Lunging, Beaten, Hurt, TakingUp, Unarmed, Down };
const char* doing_name(Doing d);

// Why he did not do what he was told, for the player to see.
enum class Refused { No, NoSword, Down, Busy, Spent };
const char* refused_name(Refused r);

// How long things take, in seconds; for a longsword and a sound man.
namespace timing {
constexpr double raise = 0.50, raise_strong = 0.84, raise_thrust = 0.48, raise_lunge = 0.48;
constexpr double strike = 0.27, strike_lunge = 0.32;
constexpr double recover = 0.30, recover_strong = 0.42, recover_lunge = 0.40;
constexpr double parry = 0.09, parry_least = 0.22, parry_after = 0.14;
constexpr double perfect = 0.13;        // A parry no older than this when the stroke lands.
constexpr double beaten = 0.70, beaten_perfect = 0.96, blocked = 0.28, broken = 0.95;
constexpr double hurt = 0.30, hurt_strong = 0.44;
constexpr double charge = 0.60;         // Kept drawn back so long, a cut or a lunge has all he can put into it.
constexpr double riposte = 0.80;        // After a parry he raises in 0.6 of the time, for so long.
constexpr double loaded = 0.30;         // The last of the raising he is drawn back and still: the sign of what is coming.
constexpr double shaken = 1.0;          // After a stroke on his guard no breath comes back for so long.
constexpr double keep = 0.30;           // An order come too soon is remembered so long.
}

struct Combatant {
    Human h;
    Performer p;
    Flesh flesh;
    int weapon = -1;
    Sword sword = Sword::Long;
    double faces = 0;              // The way he means to face, world yaw.
    Doing doing = Doing::Guarding;
    double t = 0;                  // How long he has been at it, s.
    double takes = 0;              // How long it takes, s.
    ArmPose from, via;             // His arm when it began, and on the way back.
    Swing swing;
    Act act = Act::None;
    Cut cut = Cut::Down;
    bool strong = false;
    double charge = 0;             // What he has gathered by keeping it drawn back, 0..1.
    V3 mark;                       // Where the thrust under way is going.
    double dip = 0;
    bool spent = false;            // This stroke has met something: it is over.
    Guard guard = Guard::Middle;
    int pressed = 0;
    Refused refused = Refused::No;
    long refused_at = -999;
    double open_for = 0;           // How long he may still riposte, s.
    double numb = 0;               // How long his hands still smart from having the sword struck out of them, s.
    double shaken = 0;             // Since his guard was last struck: for so long he gets no breath back, s.
    double tempo = 1;              // How much longer than others he takes to raise a stroke: a beginner shows his.
    double wind = 1;               // Breath: what is left for quick work, 0..1.
    bool in_him = false;           // His point is in the other man.
    double in_deep = 0;

    bool armed() const { return has_; }
    bool on_feet() const { return !flesh.out; }
    // How far through the stroke he is, 0..1; -1 if in none.
    double through() const { return doing == Doing::Striking || doing == Doing::Lunging ? t / takes : -1; }
    V3 middle() const { return p.root + up; }
    void enter(World& w, int id, V3 at, double yaw, Sword s);
    void think(World& w, const Order& o, const Combatant& him);
    void after(World& w);
    // What the rules do to him.
    void stop(double seconds, const V3& push);      // His stroke is stopped, his sword thrown back.
    void wounded(double seconds, const V3& push);   // He is hit.
    void gather_again();                            // Through his guard, he is quickly ready to go on.
    void disarm(World& w, const V3& push);
    double pace() const;           // How long he takes over things: 1 for a sound man with a longsword.

private:
    bool has_ = true;
    ArmPose rest_;                 // Where the sword is when it does nothing else: at the point, below.
    V3 point_, point_v_;           // Where his point is being held, as Order::x and y; it lags behind what he is told.
    V3 stray_;                     // The same for a thrust on its way: to the right and up, rad.
    V3 astray_;                    // What has to be added for it really to be there, however he leans.
    int told_ = 0;                 // The order he is keeping for when he can,
    double told_for_ = 0;          // and how long he has kept it, s.
    void begin(World& w, const Order& o, bool again);
    void go(Doing d, double seconds);
};

// The computer's judgement: what to order, from what it can see.
struct Mind {
    int level = 1;                 // 0 apprentice, 1 rival, 2 master.
    Rng rng{1};
    Order order;
    Order think(const Combatant& me, const Combatant& him, long tick);

private:
    struct Seen { V3 at, v; Doing doing; Cut cut; Act act; Guard guard; bool strong, armed; int pressed; double t, takes; } seen_[96];
    long parry_at_ = -1;           // When the parry he has decided on is made.
    Cut parry_ = Cut::Down;
    long next_ = 0;                // When he next makes up his mind.
    long parry_till_ = 0;
    int answered_ = 0;             // The attack of his he has already answered.
    double want_ = 1.9, round_ = 0;
    long until_ = 0;
    bool means_ = false;           // He has made up his mind to attack,
    Act plan_ = Act::None;         // like this,
    long given_up_ = 0;            // and gives it up if he has not come near enough by then.
    bool feints_ = false, gathers_ = false;
    int stopped_ = 0;              // How often of late a standing guard has stopped him: then he strikes through it.
    Doing was_ = Doing::Guarding;
    int aims_ = Thorax;            // Where on him he means to thrust,
    V3 wide_;                      // and how far beside it he will be.
    long strike_at_ = 0;
};

// Things that happened, for the eye and the ear.
struct Event {
    enum Kind { Clash, Hit, Dropped, TookUp, Fell, Out, Died, Parried, Perfect, Blocked, Broken } kind;
    long tick;
    int who;                       // Whose sword, or who it befell; who parried or blocked.
    V3 at;
    double strength;               // Of a clash.
    Wound wound;                   // Of a hit.
};

class Duel {
public:
    static constexpr double yard = 5.78;  // From the middle to each of the four sides, m.
    World w;
    Combatant man[2];
    Mind mind[2];
    bool minded[2] = {false, true};
    Order order[2];
    long over = -1;                // The tick it ended, or -1.
    int winner = -1;               // 0 or 1; -1 for both dead, should the other follow him.
    std::vector<Event> events;     // Since they were last taken.

    void start(Sword a, Sword b, int level, uint64_t seed);
    void step();

private:
    bool had_[2] = {true, true};
    void meet();                   // What the strokes under way have met.
};

// Does a parry against `p` stop the stroke `c`? And does standing in guard `g`?
bool parry_covers(Cut p, Cut c);
bool guard_covers(Guard g, Cut c);
// The guard he is in with his point there, and the place that stands for each guard.
Guard guard_at(double x, double y);
V3 place_of(Guard g);

}  // namespace misura
