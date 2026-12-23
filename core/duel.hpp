#pragma once
// A duel: two fighters, what each is told to do, and how it is carried out.
//
// A fighter is told the same few things whether a player or the computer
// tells them: where to walk and turn, which guard to hold, and to cut, thrust,
// lunge, parry or take up his sword. Those become wishes for his arms and
// feet; his muscles, his grip and what the blades meet decide the rest.
// Nothing here looks at the other man but the computer's own judgement
// (Mind), which sees him as he was a reaction time ago.
#include <string>

#include "flesh.hpp"
#include "weapon.hpp"

namespace misura {

enum class Act { None, Cut, Thrust, Lunge, Parry, TakeUp };

struct Order {
    double fwd = 0, side = 0;      // Walking, in his own frame: ahead, and to his right, -1..1.
    double turn = 0;               // Turning, + to the left, -1..1.
    double lean = 0;               // - left .. + right.
    bool crouch = false, kneel = false;
    Guard guard = Guard::Middle;
    Act act = Act::None;           // Begun when it is given: see `press`.
    Cut cut = Cut::Down;           // Which cut to make, or to parry.
    bool hold = false;             // Kept raised, or kept in the parry, while it is held.
    int press = 0;                 // A number that changes with each new act.
    bool strong = false;           // Drawn farther back and put all he has into.
};

// What he is doing with his sword.
enum class Doing { Guarding, Raising, Raised, Striking, Recovering, Parrying, Lunging, TakingUp, Unarmed, Down };
const char* doing_name(Doing d);

// Why he did not do what he was told, for the player to see.
enum class Refused { No, NoSword, Down, Busy, Spent, NoHand, NoStep };
const char* refused_name(Refused r);

struct Combatant {
    Human h;
    Controller c;
    Intent in;
    Swordsman m;
    Flesh flesh;
    Sword sword = Sword::Long;
    double faces = 0;              // The way he means to face, world yaw.
    SwordPose now, from;           // The sword as it is asked to be; and as it was when this began.
    Doing doing = Doing::Guarding;
    double t = 0;                  // How long he has been at it, s.
    double takes = 0;              // How long raising or going back takes, s.
    Stroke stroke;
    Act act = Act::None;
    Cut cut = Cut::Down;
    bool strong = false, fresh = false;
    Guard guard = Guard::Middle;
    int pressed = 0;
    bool waits = false;            // Told while still at the last act, and still told: he begins when he can.
    Refused refused = Refused::No;
    long refused_at = -999;
    bool out_there = false;        // In a lunge, the foot is on its way.
    double jarred = 0;             // The turn a blow on the blade has just given the handle in his hands, N m s.
    double numb = 0;               // How long his hands still smart from having it struck out of them, s.
    double wind = 1;               // Breath: what is left for quick work, 0..1.

    bool armed() const { return h.holds(0) == m.weapon || h.holds(1) == m.weapon; }
    bool on_feet() const { return c.mode == Mode::Stand || c.mode == Mode::Step; }
    void enter(World& w, int id, V3 at, double yaw, Sword s);
    void think(World& w, const Order& o);
    void after(World& w, bool parried);  // parried: the other man is in a parry.

private:
    void jar(World& w, bool parried);
    void begin(World& w, const Order& o, bool again);
    void go(Doing d, double seconds);
};

// The computer's judgement: what to order, from what it can see.
struct Mind {
    int level = 1;                 // 0 apprentice, 1 rival, 2 master.
    Rng rng{1};
    Order order;
    Order think(const World& w, const Combatant& me, const Combatant& him, long tick);

private:
    struct Seen { V3 at, v; double faces; Doing doing; Cut cut; Act act; bool armed, down; int pressed; } seen_[96];
    long next_ = 0;                // When he decides again.
    int answered_ = 0;             // The attack of his he has already answered.
    double want_ = 1.6, round_ = 0;
    long until_ = 0;
    bool means_ = false;           // He has made up his mind to attack,
    Act plan_ = Act::None;         // like this,
    long given_up_ = 0;            // and gives it up if he has not come near enough by then.
};

// Things that happened, for the eye and the ear.
struct Event {
    enum Kind { Clash, Hit, Dropped, TookUp, Fell, Out, Died } kind;
    long tick;
    int who;                       // Whose sword, or who it befell.
    V3 at;
    double strength;               // Of a clash, N s.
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
    bool had_[2] = {true, true}, down_[2] = {false, false};
    long clash_ = -99;
};

}  // namespace misura
