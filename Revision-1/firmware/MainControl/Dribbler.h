#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
// Pololu #4841: 48 quadrature counts per motor rev * 4.4 gearbox = 211.2/output rev.
// Signs are deliberately volatile: confirm intake direction and encoder polarity at each commissioning boot.
class Dribbler {
  int32_t last=0;uint32_t at=0,lastMotion=0;float sum=0,ramp=0,output=0;
  int driveSign=1,encoderSign=1;
  static float clip(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
 public:
  bool configured=false,fault=false;float rpm=0,targetRPM=600;
  int duty=0;static constexpr float countsPerRev=211.2f;
  bool signs(int drive,int encoder){if((drive!=1&&drive!=-1)||(encoder!=1&&encoder!=-1))return false;driveSign=drive;encoderSign=encoder;configured=true;return true;}
  bool target(float value){if(!isfinite(value)||value<150||value>1000)return false;targetRPM=value;return true;}
  void stop(int32_t count,uint32_t now){last=count;at=lastMotion=now;sum=ramp=output=rpm=0;duty=0;}
  int update(bool request,int32_t count,uint32_t now,float battery){
    if(!request||!configured||fault){stop(count,now);return 0;}
    uint32_t elapsed=now-at;if(elapsed<10)return duty;
    int32_t delta=int32_t(uint32_t(count)-uint32_t(last));last=count;at=now;
    if(elapsed>50||!isfinite(battery)||battery<10.2f||battery>13.f){fault=true;stop(count,now);return 0;}
    float dt=elapsed*.001f;float instantaneous=delta*encoderSign*60000.f/(elapsed*countsPerRev);
    if(instantaneous < -200.f || fabsf(instantaneous)>3300.f){fault=true;stop(count,now);return 0;}
    rpm+=(dt/(.045f+dt))*(instantaneous-rpm);

    ramp=fminf(targetRPM,ramp+1200.f*dt);
    float error=ramp-rpm,next=clip(sum+error*.08f*dt,-25.f,25.f);
    float feed=255.f*ramp/2200.f*12.f/battery;
    float raw=feed+.035f*error+next;
    if(raw<96.f||error<0)sum=next;
    float desired=clip(feed+.035f*error+sum,0,96);
    output+=clip(desired-output,-600.f*dt,300.f*dt);
    duty=int(output+.5f)*driveSign;
    if(ramp<=100||rpm>=.5f*ramp)lastMotion=now;
    if(ramp>100&&now-lastMotion>=400){fault=true;stop(count,now);return 0;}
    return duty;
  }
};
