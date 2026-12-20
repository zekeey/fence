#pragma once
namespace misura {
// What a fighter holds. Every blade is a straight line to the solver, with
// the grip and the guard at the same share of its length.
struct Weapon{
 double length,point,tail,guard,cross,slide; // Metres, measured from the hand.
 double mass[4];            // Pommel, point, then the two ends of the guard.
 double pace,drive,turn;    // How quickly the arm moves it and the wrist turns it.
 double recover;            // Share of the usual time to strike and recover.
 double cut,thrust,skin;    // Harm of a cut, harm of a thrust, effort to pierce.
 double closer;             // How much nearer its owner has to stand.
 double stretch[5];         // Reach of the arm in each action, against the usual.
 double bite,step;          // Depth of a hard cut, and pace of the feet.
 double slice;              // Slowest swing that goes clean through a limb, or 0.
 bool sabre;                // One curved edge, which has to lead the stroke.
 double hang;               // Where the hand holds the edge at rest, as an angle across the blade.
};
enum ArmId{Longsword,Scimitar};
inline constexpr Weapon armoury[2]={
 {1.265,1.13,.135,.104,.143,.08,{.92,.66,.26,.26},1.,1.,1.,1.,1.,1.,1.,0.,{1.,1.,1.,1.,1.},0.,1.,0.,false,1.1345},
 {.90,.804,.096,.074,.075,.082,{.40,.36,.12,.12},1.32,2.0,2.4,.72,1.70,.72,1.5,.60,{1.,5.2,1.05,.7,1.05},.088,1.17,4.2,true,-1.65}};
}
