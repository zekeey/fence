#pragma once
namespace misura {
// What a fighter holds. Every blade is a straight line to the contact solver,
// with the grip and the guard at the same share of its length. One that bends
// has its point moved off the line of the hilt.
struct Weapon{
 double length,point,tail,guard,cross,slide; // Metres, measured from the hand.
 double mass[4];            // Pommel, point, then the two ends of the guard.
 double pace,drive,turn;    // How quickly the arm moves it and the wrist turns it.
 double recover,cost;       // Time to strike and recover, and breath it takes.
 double cut,thrust,skin;    // Harm of a cut, harm of a thrust, effort to pierce.
 double drag;               // Resistance of a body to the blade on its way in.
 double closer;             // How much nearer its owner has to stand.
 double stretch[5];         // Reach of the arm in each action, against the usual.
 double step;               // Pace of the feet.
 double slice;              // Slowest swing that goes clean through a limb, or 0.
 bool cleaves;              // Goes on through one part into the next.
 double flat,edge;          // Newtons a metre to bend the point, or 0 for stiff.
 double buckle;             // Push along the blade it stands before it bows.
 int riposte;               // Ticks after a parry in which an answer comes faster.
};
enum ArmId{Longsword,Rapier,Greatsword,arm_count};
inline constexpr Weapon armoury[arm_count]={
 {1.265,1.13,.135,.104,.143,.08,{.92,.66,.26,.26},1.1,1.08,1.,1.,1.,1.5,1.1,1.,1.,0.,
  {1.,1.,1.,1.,1.},1.04,3.0,false,0.,0.,0.,0},
 {1.10,.9826,.1174,.0904,.095,.05,{.50,.10,.17,.17},1.50,1.75,1.8,.70,.72,.30,.82,.55,.55,.10,
  {1.,.8,1.22,1.08,1.15},1.14,0.,false,60.,380.,240.,110},
 {1.45,1.2953,.1547,.1193,.17,.08,{1.55,1.45,.65,.65},.82,.46,.75,4.2,4.,1.8,1.15,1.7,1.5,-.07,
  {1.,1.3,1.,1.,1.},.72,2.7,true,0.,0.,0.,0}};
}
