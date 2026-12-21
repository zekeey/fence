#pragma once
namespace misura {
struct Profile{
 int version=22,hz=240; // 21 was 0.17.0, 20 was 0.16.0, 19 was 0.14.1 and 0.15.0, 18 was 0.14.0, 17 was 0.12.0 to 0.13.5, 16 was 0.11.0.
 int ready=84, expire=216, rearm=72, heavy_rearm=132, rest=144;
 int wheel_quiet=38, swipe_history=8, plant=74;
 double speeds[3]={1.80,1.45,1.25},regen=18,pressure=6;
 double fine=.4,swipe_rate=3.4,swipe_travel=.094,quiet_rate=1.25;
 double draw=15,reserve=20, costs[5]={0,8,10,24,20};
 int cap[5]={0,13,11,16,20},out[5]={0,28,40,74,51},back[5]={0,38,43,81,92};
 double extension[5]={0,.045,.30,.315,.345},minimum[5]={0,1.22,.72,.72,.72};
 double friction=.48, slide_speed=1.05, close_speed=.085, skin=.00012;
 // Ticks a stroke made by hand still counts after the aim stops moving.
 int carry=48;
 // The wrist turns the edge into a stroke once the hand moves the point
 // this fast, in aim units a second, and at most this far from rest, in
 // radians, either way. It changes edges only when the other is nearer by
 // this much, and in a stroke made by hand turns at most this far a tick.
 double edge_flow=1.5,roll=1.92,swap=.6,wrist_turn=.12;
 // Stamina a second for the square of the point's speed above the slide
 // speed, in a stroke made by hand, and the speed from which the arm works
 // too hard for him to get his breath back.
 double arm_cost=.7,arm_rest=3.;
 // Coulomb friction between steel and steel, and steel or a body on a body.
 double steel_friction=.35,body_friction=.42;
 // A player turns by carrying the aim out to the side: from this far out,
 // up to this fast in rad/s at the very edge.
 double turn_from=.8,turn_rate=3.2;
 double motor_step=.024, motor_yaw=.071, motor_pitch=.064;
 // Relative to the ordinary posture controller. Heavy equipment keeps
 // its own mass and damping. Neither scale changes the simulation clock.
 double attack_rate=.78,attack_drive=.61,lunge_speed=2.05,lunge_accel=7.,lunge_push=5.;
 // A strong cut, swung out of a drawn-back sword: how much faster and
 // harder the arm drives the blade, and its extra stamina.
 double hew_rate=1.3,hew_drive=1.8,hew_cost=12.,hew_reach=.22;
 int hold_limit=600,follow=44;
 double held_return=.22,pull_return=.62;
 // A point only enters along its own axis, with enough closing speed.
 // Without a thrust, only someone running onto the point is run through.
 double pierce_speed=.80,rush_speed=3.4,rush_share=1.7,pierce_slope=1.3,pierce_angle=.30;
 // Soft tissue. Dry and speed-dependent resistance along the blade, in
 // newtons and newton seconds per metre, then the grip across it.
 // The skin resists first, then gives way. Below it the force builds up
 // with the length of blade inside.
 double skin_force=340.,skin_depth=.022,enter_force=100.,enter_grip=520.,enter_drag=44.;
 double leave_force=115.,leave_drag=70.;
 // A sword its owner has lost is drawn out by whoever it is stuck in.
 // The two-handed drive. Ticks a press must last, how fast the second hand
 // joins, walking speed behind the blade, stamina per second, and the most a
 // hand on the blade can hold back, in newtons.
 int hold_press=34,brace_rest=230,counter_rest=260;
 double brace_rate=.014,drive_speed=.46,drive_cost=8.5,set_cost=1.5,resist_cost=6.,resist_force=500.;
 double counter_cost=16.,counter_break=.45,counter_throw=.58,surge=12.;
 double draw_force=210.,draw_speed=.45;int draw_wait=300;
 double across_rate=700.,across_force=950.;
 // Furthest a loaded hand and blade may run ahead of where they are.
 double lead=.055,lead_turn=.15;
 // A lodged blade: play before the flesh holds it, how much it bends
 // outside the wound, and how hard the wound holds it against the edge and
 // against the flat.
 double seat_play=.0012,seat_bend=.045,seat_edge=2000.,seat_flat=3600.,seat_pull=.3;
 // A gripped sword. Largest bend at the wrist and furthest turn the hand
 // asks for at once, in radians, and how fast it corrects a twist.
 double wrist=1.22,swing=.62,twist=70.;
 // Share of muscle strength lost per second towards a wounded limb's limit.
 double fade=15.;
 double simultaneous=.00012;
};
inline constexpr Profile tune{};
inline constexpr double dt=1./tune.hz;
enum Action {Idle,Swipe,Quick,Lunge,Prepared};
}
