#pragma once
namespace misura {
struct Profile{
 int version=16,hz=240;
 int ready=84, expire=216, rearm=72, heavy_rearm=132, rest=144;
 int wheel_quiet=38, swipe_history=8, plant=74;
 double speeds[3]={1.80,1.45,1.25},regen=18,pressure=6;
 double fine=.4,swipe_rate=3.4,swipe_travel=.094,quiet_rate=1.25;
 double draw=15,reserve=20, costs[5]={0,8,10,24,20};
 int cap[5]={0,13,11,16,20},out[5]={0,28,40,74,51},back[5]={0,38,43,81,92};
 double extension[5]={0,.045,.30,.315,.345},minimum[5]={0,1.22,.72,.72,.72};
 double friction=.48, slide_speed=1.05, close_speed=.085, skin=.00012;
 double motor_step=.024, motor_yaw=.071, motor_pitch=.064;
 // Relative to the ordinary posture controller. Heavy equipment keeps
 // its own mass and damping. Neither scale changes the simulation clock.
 double attack_rate=.78,attack_drive=.61,lunge_speed=2.05,lunge_accel=7.,lunge_push=5.;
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
 double brace_rate=.014,drive_speed=.46,drive_cost=8.5,set_cost=1.5,resist_cost=6.,resist_force=380.;
 double counter_cost=16.,counter_break=.45,counter_throw=.58,surge=12.;
 double draw_force=210.,draw_speed=.45;int draw_wait=300;
 double across_rate=700.,across_force=950.;
 // The channel around a blade: free play at each end in metres, how far it
 // gives before it holds in radians, then the newtons it takes to cut sideways with the edge
 // and to force the flat through.
 double seat_play=.0012,seat_bend=.045,seat_edge=2000.,seat_flat=3600.;
 // Furthest a loaded hand and blade may run ahead of where they are.
 double lead=.055,lead_turn=.15;
 // A gripped sword. Largest bend at the wrist and furthest turn the hand
 // asks for at once, in radians, and how fast it corrects a twist.
 double whip=.10;
 double wrist=1.22,swing=.62,twist=70.;
 // Share of muscle strength lost per second towards a wounded limb's limit.
 double fade=15.;
 double simultaneous=.00012;
};
inline constexpr Profile tune{};
inline constexpr double dt=1./tune.hz;
enum Action {Idle,Swipe,Quick,Lunge,Prepared};
}
