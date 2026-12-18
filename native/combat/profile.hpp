#pragma once
namespace misura {
struct Profile{
 int version=10,hz=240;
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
 double pierce_speed=.55,pierce_slope=1.3,pierce_angle=.30;
 // Soft tissue. Dry and speed-dependent resistance along the blade, in
 // newtons and newton seconds per metre, then the grip across it.
 double enter_force=18.,enter_drag=11.,leave_force=105.,leave_drag=70.;
 double across_rate=700.,across_force=950.;
 // Furthest a loaded hand and blade may run ahead of where they are.
 double lead=.055,lead_turn=.15;
 // Share of muscle strength lost per second towards a wounded limb's limit.
 double fade=15.;
 double simultaneous=.00012;
};
inline constexpr Profile tune{};
inline constexpr double dt=1./tune.hz;
enum Action {Idle,Swipe,Quick,Lunge,Prepared};
}
