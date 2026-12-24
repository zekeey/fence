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
//     cuts short what he was about;
//   where it lands counts: near the middle of what is there it is clean, and best of all
//     where he is open just then (Combatant::opening), which is wherever his own sword is farthest from;
//   a steady man hits harder than one who is running, and one caught in mid skip is hurt more;
//   there is a beat (Beat), which their blows set going and quicken. A stroke let go so that it
//     lands about on it is brought exactly onto it: it is worth more and costs less, and a few
//     in a row quicken him (`flow`), till one of them has all he can put into it; out of time,
//     or the same thing again and again, and he loses it;
//   a man whose stroke has been parried can parry again before he can strike, so an exchange goes
//     to and fro; after a perfect parry he cannot;
//   a stroke at nothing leaves him open longer than one that lands;
//   a skip takes him out of reach, aside or in, but he can neither strike nor ward while
//     he is off the ground, comes down unsteady, and pays for it in breath, twice over for two at once;
//   and there are the things no gentleman does (Foul): they wound little or not at all, but each
//     wins a moment. No parry is any use against them, nor do they undo one; they want him near,
//     whoever tries one can ward nothing while he is at it, and a stroke he was drawn back for is put
//     down. The moment is never long enough to make the next stroke sure, and he who has had
//     one done to him is the readier for it when it comes again.
//
// Whether a stroke arrives at all is for the blades and bodies to say: it
// has to reach him. There is no die rolled anywhere but in the computer's
// own choices (Mind), which sees the other man as he was a reaction time ago.
#include <string>

#include "flesh.hpp"
#include "motion.hpp"

namespace misura {

// What is done with the hand that has no sword, a foot, or the hilt.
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
    Act act = Act::None;           // Begun when it is given: see `press`.
    Cut cut = Cut::Down;           // Which cut to make, or to parry.
    bool hold = false;             // Kept raised, or kept in the parry, while it is held.
    int press = 0;                 // A number that changes with each new act.
    bool strong = false;           // Drawn farther back and put all he has into.
    int skip = 0;                  // A number that changes with each skip he is to make,
    double skip_x = 0, skip_y = 0; // and the way: to his right, and ahead; none is back.
    int foul = 0;                  // A number that changes with each foul he is to try,
    Foul which = Foul::None;       // and which. (A shove meant for the face is the hilt; a kick near his fallen sword is for that.)
    bool keep = false;             // The other man's sword, once seized, is held as long as this is.
};

// What he is doing with his sword.
enum class Doing { Guarding, Raising, Raised, Striking, Recovering, Parrying, Lunging, Beaten, Hurt, TakingUp, Unarmed, Down, Skipping, Held };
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
constexpr double perfect = 0.13;        // A parry no older than this when the stroke lands.
constexpr double wards_again = 0.30;     // Parried, but not perfectly, he can parry again after so long.
constexpr double beaten = 0.80, beaten_perfect = 1.05, blocked = 0.28, broken = 0.95;
constexpr double hurt = 0.30, hurt_strong = 0.44;
constexpr double to_lunge = 0.40;       // A thrust kept back till so much of that is gathered goes out as a lunge.
constexpr double charge = 0.60;         // Kept drawn back so long, a cut or a lunge has all he can put into it.
constexpr double riposte = 0.80;        // After a parry he raises in 0.6 of the time, for so long.
constexpr double loaded = 0.30;         // The last of the raising he is drawn back and still: the sign of what is coming.
constexpr double shaken = 1.0;          // After a stroke on his guard no breath comes back for so long.
constexpr double skip = 0.24, landing = 0.16;    // Off the ground, and coming to himself after.
constexpr double skip_again = 1.2;      // A second skip sooner than this costs twice as much and goes less far.
constexpr double tired = 0.7;           // No breath comes back for so long after one.
constexpr double raise_running = 0.28;  // A lunge or thrust out of a skip forward.
constexpr double keep = 0.44, keep_parry = 0.60;   // An order come too soon is remembered so long.
}

// The time the two of them keep. It goes slowly while they only look at each other. Every meeting
// of blades and every hit is a stroke of it: the more there are, and the better they are in time,
// the hotter it gets and the quicker it goes; and the time between them pulls it their way. When
// they leave off it cools. A blow that comes between two beats is where it goes on from.
struct Beat {
    double slowest = 0.62, quickest = 0.42;     // How long a beat is, s: longer with slow weapons.
    static constexpr double early = 0.090, late = 0.050;         // A stroke that would land so long before or after the beat is brought onto it.
    double phase = 0;              // How much of this beat has gone, 0..1,
    double period = 0.62;          // and how long it is, s.
    double heat = 0;               // 0..1.
    long count = 0;                // Beats so far.
    long last = -9999;             // The tick of the last blow,
    int blows = 0;                 // and how many there have been in this exchange.
    void step(long tick, double dt);
    void blow(long tick, bool timed);
    // How far from the beat nearest to it (but not one gone by) the moment is that comes `in` s from now: - before it, + after.
    double off(double in) const;
    bool takes(double off) const { return off >= -early && off <= late; }
    // How long till the first beat no sooner than `least` s from now.
    double next(double least) const;
};

struct Combatant {
    Human h;
    Performer p;
    Flesh flesh;
    int weapon = -1;
    Sword sword = Sword::Sabre;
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
    int flow = 0;                  // How many times running he has struck in time, 0..4.
    bool in_time = false;          // The stroke under way lands on the beat.
    bool full = false;             // It has all he can put into it, for having been so long in time.
    double lands = 0.2;            // How long after he lets it go the stroke he is at would meet the other, s.
    double progress = 0;           // How far through the stroke itself he is, 0..1.
    int times = 0;                 // How many strokes he has let go in time, for the eye.
    int same = 0;                  // How often running he has done this very thing.
    bool running = false;          // It comes out of a skip forward.
    double skipped = 9;            // Since his last skip, s.
    int skips = 0;                 // How many he has made, for the ear.
    V3 opening;                    // Where he is open just now, world.
    int opening_at = 0;            // Which of the places it is (Duel).
    double opening_for = 0;        // How long it has been there, s.
    double tempo = 1;              // How much longer than others he takes to raise a stroke: a beginner shows his.
    double wind = 1;               // Breath: what is left for quick work, 0..1.
    // The foul he is at, how long he has been, and how long it takes him; and whether it has met him or missed.
    Foul foul = Foul::None;
    double foul_t = 0, foul_lasts = 0;
    bool foul_done = false, foul_missed = false;
    int fouled[foul_count] = {};   // How many of each he has tried.
    int knows[foul_count] = {};    // How often each has been done to him: he is the readier for it next time.
    double wary(Foul f) const;     // So much of it still tells.
    double gets_free = 0;          // Held, so long till he can pull free, s.
    int unarmed_hits = 0;          // How often he has struck a man who had no sword.
    int dust = 1;                  // Handfuls of it. Kneeling he takes up another.
    double blind = 0, hobbled = 0; // Dust in his eyes, and a leg kicked from under him: for so long still, s.
    double wrests = 0;             // After a perfect parry, for so long, a sword he seizes comes away in his hand.
    bool holds = false;            // He has the other man's sword by the blade.
    double hold_t = 0;
    bool in_him = false;           // His point is in the other man.
    double in_deep = 0;

    bool armed() const { return has_; }
    bool on_feet() const { return !flesh.out; }
    // How far through the stroke he is, 0..1; -1 if in none.
    double through() const { return doing == Doing::Striking || doing == Doing::Lunging ? progress : -1; }
    // Whether he is in the part of it that tells.
    bool strikes() const { return through() >= swing.meets - 0.30 && through() <= swing.meets + 0.26; }
    // How long after letting it go the stroke under way is meant to meet him, s.
    double should() const { return wait_ + lands * run_ / runs(); }
    // How long from now the stroke would take to land, let go now; on guard, a thrust told now, s.
    double would_land() const;
    // The attack he is at, or none if it is a thrust, a lunge or nothing.
    const Technique* technique() const { return act == Act::Cut ? &school(sword).line[static_cast<int>(cut)] : nullptr; }
    bool with_point() const { return act != Act::Cut || technique()->point; }
    V3 middle() const { return p.root + up; }
    void enter(World& w, int id, V3 at, double yaw, Sword s);
    void think(World& w, const Order& o, const Combatant& him, const Beat& beat);
    void lose_time() { flow = 0; }
    void wards_from(double s) { wards_ = s; }
    bool reels() const { return doing == Doing::Beaten || owed_ > 0; }
    void after(World& w);
    // What the rules do to him.
    void stop(double seconds, const V3& push);      // His stroke is stopped, his sword thrown back.
    void wounded(double seconds, const V3& push);   // He is hit.
    void gather_again();                            // Through his guard, he is quickly ready to go on.
    void disarm(World& w, const V3& push);
    void mend();                                    // Whole, rested and knowing nothing yet, for practice.
    void shove(const V3& v) { shoved_ = v; shoved_for_ = 0.24; }
    void seized(World& w);                          // The other has his sword by the blade,
    void freed();                                   // and lets it go, or has to.
    void lets_go() { holds = false; }
    bool strikes_unarmed() const { return at_unarmed_; }
    void misses_foul();
    void puts_down();                               // He was drawn back for a stroke: no more.
    bool tugs() const { return doing == Doing::Held && tugs_; }
    int fouls() const { int n = unarmed_hits; for (int k : fouled) n += k; return n; }
    // What a foul comes to, as things stand; and whether he could.
    Foul foul_for(const World& w, const Combatant& him, Foul f, const V3& at) const;
    bool may_foul(Foul f) const;
    // The place on his blade a hand could take it by, and how far that is from this man's free shoulder, m.
    V3 blade_for(const World& w, const Combatant& him, double* far = nullptr) const;
    double fresh() const;          // 1 while he has breath, less as the last of it goes.
    double pace() const;           // How long he takes over things: 1 for a sound man.

private:
    bool has_ = true;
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
    double exposed_ = 0;           // He comes back from a stroke that met nothing: how much of it he must see through.
    double owed_ = 0;              // Beaten back, and parrying already: so long till he can do anything else, s.
    double wards_ = 9;             // Beaten back, he can parry again after so long, s.
    double wait_ = 0, run_ = 0.3;  // A stroke begins to move his arm after so long, and then takes so long, s.
    Swing up_;                     // The way his sword goes up for it.
    double away_ = 9;              // How far off the other is, m.
    double runs() const;           // How long the stroke he is drawn back for takes, s.
    void aim(const World& w, const Order& o, const Human& him);
    void begin(World& w, const Order& o, bool again, const Beat& beat, const Human& him);
    void settle();
    V3 shoved_;                    // Pushed, he goes that way, m/s, for so long, s.
    double shoved_for_ = 0;
    int fouls_told_ = 0;           // The last foul he was told of, how long he will still remember it, s, and since the last, s.
    double foul_for_ = 0, fouled_ago_ = 9;
    double scoops_ = 0;            // How long he has been down on his knee, s.
    bool tugs_ = false;            // Held, he has pulled.
    double reels_for_ = 0;         // Beaten back when his sword was seized, he had so long of it still before him, s.
    bool takes_up_ = false;        // Free again, he takes up the parry he is still told to hold.
    bool at_unarmed_ = false;      // The other had no sword when this stroke was let go.
    void try_foul(World& w, const Order& o, const Combatant& him);
    void body_for_foul(const World& w, const Combatant& him, struct Wish& in);
    double dear() const;           // What a stroke costs him now, over what it usually does.
    bool skip(World& w, const Order& o, const Beat& beat);
    void go(Doing d, double seconds);
};

// The computer's judgement: what to order, from what it can see.
struct Mind {
    int level = 1;                 // 0 apprentice, 1 rival, 2 master.
    Rng rng{1};
    Order order;
    Order think(const World& w, const Combatant& me, const Combatant& him, long tick, const Beat& beat);

private:
    // He fights fair for as long as the other does. After that he does not.
    void answer_in_kind(const World& w, const Combatant& me, const Combatant& him, long tick);
    long foul_at_ = 0;             // Not before this,
    bool spares_ = false;          // He is letting him take up his sword,
    int spared_ = 0;               // and how often he has.
    long felt_ = -1;               // and since when his sword has been held.
    struct Seen { V3 at, v; Doing doing; Cut cut; Act act; Guard guard; bool strong, armed; int pressed; double t, takes; } seen_[96];
    long parry_at_ = -1;           // When the parry he has decided on is made.
    Cut parry_ = Cut::Down;
    long next_ = 0;                // When he next makes up his mind.
    long parry_till_ = 0;
    int answered_ = 0;             // The attack of his he has already answered,
    int twice_ = -1;               // and the one, kept raised, he has thought over again.
    double want_ = 1.9, round_ = 0;
    long until_ = 0;
    bool means_ = false;           // He has made up his mind to attack,
    Act plan_ = Act::None;         // like this,
    long given_up_ = 0;            // and gives it up if he has not come near enough by then.
    bool feints_ = false, gathers_ = false;
    int shown_ = -1, empty_ = 0;   // The stroke he last saw drawn back, and how many running came to nothing.
    int stopped_ = 0;              // How often of late a standing guard has stopped him: then he strikes through it.
    Doing was_ = Doing::Guarding;
    int aims_ = Thorax;            // Where on him he means to thrust,
    V3 wide_;                      // and how far beside it he will be.
    long strike_at_ = 0;
    double slip_ = 0;              // How far from the beat his hand will be this time, s.
    long skip_at_ = -1;            // When he skips, and the way.
    double skip_x_ = 0, skip_y_ = 0;
    bool at_opening_ = true;       // He goes for where the other is open,
    int spot_ = 2;                 // which was there when he set out.
};

// Things that happened, for the eye and the ear.
struct Event {
    enum Kind { Clash, Hit, Dropped, TookUp, Fell, Out, Died, Parried, Perfect, Blocked, Broken, InTime, Skip, Full, Foul, Freed } kind;
    long tick;
    int who;                       // Whose sword, or who it befell; who parried or blocked.
    V3 at;
    double strength;               // Of a clash.
    Wound wound;                   // Of a hit.
    // What there was to it.
    enum { Clean = 1, Open = 2, Timed = 4, Caught = 8, Glancing = 16, Running = 32 };
    int how = 0;
};

class Duel {
public:
    static constexpr double yard = 5.78;  // From the middle to each of the four sides, m.
    World w;
    Combatant man[2];
    Mind mind[2];
    bool minded[2] = {false, true};
    Order order[2];
    Beat beat;
    bool practice = false;         // Nobody dies of it.
    long over = -1;                // The tick it ended, or -1.
    int winner = -1;               // 0 or 1; -1 for both dead, should the other follow him.
    std::vector<Event> events;     // Since they were last taken.

    void start(Sword a, Sword b, int level, uint64_t seed);
    void step();

private:
    bool had_[2] = {true, true};
    void meet();                   // What the strokes under way have met.
    void fouls();                  // What the fouls under way come to.
    void openings();               // Where each is open to the other.
};

// Does a parry against `p` stop the stroke `c`? And does standing in guard `g`?
bool parry_covers(Cut p, Cut c);
// Where on him now one of the places is that he can be open at.
V3 place_on(const Human& h, int which);
bool guard_covers(Guard g, Cut c);
// Where on him an attack goes that is pointed there, or past him: the nearest place it can well strike.
V3 on_him(const Human& h, const V3& at, bool point);
// The guard he is in with his point there, and the place that stands for each guard.
Guard guard_at(double x, double y);
V3 place_of(Guard g);

}  // namespace misura
