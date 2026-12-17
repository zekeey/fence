#pragma once
namespace misura {
struct Profile{
 int version=9,hz=240;
 int ready=84, expire=216, rearm=72, heavy_rearm=132, rest=144;
 int wheel_quiet=38, swipe_history=8, plant=74;
 double speeds[3]={1.80,1.45,1.25},regen=18,pressure=6;
 double fine=.4,swipe_rate=3.4,swipe_travel=.094,quiet_rate=1.25;
 double draw=15,reserve=20, costs[5]={0,8,10,24,20};
 int cap[5]={0,20,25,40,60},out[5]={0,28,40,74,51},back[5]={0,38,43,81,92};
 double extension[5]={0,.045,.30,.315,.345},minimum[5]={0,1.22,.72,.72,.72};
 double friction=.48, slide_speed=1.05, close_speed=.085, skin=.00012;
 double motor_step=.024, motor_yaw=.071, motor_pitch=.064;
 // Relative to the ordinary posture controller. Heavy equipment keeps
 // its own mass and damping. Neither scale changes the simulation clock.
 double attack_rate=.78,attack_drive=.61,lunge_speed=2.05,lunge_accel=7.,lunge_push=5.;
 double exit_drag=1600.,exit_force=165.,held_return=.22,pull_return=.62;
 double simultaneous=.00012;
};
inline constexpr Profile tune{};
inline constexpr double dt=1./tune.hz;
enum Action {Idle,Swipe,Quick,Lunge,Prepared};
}
