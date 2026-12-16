#include <Arduino.h>
#include <Encoder.h>
#include <EEPROM.h>
#include <Wire.h>
#include "DriveSupervisor.h"
#include "LineProtocol.h"
#include "Motion.h"
#include "Dribbler.h"
Dribbler dribbler;
#include "TeamLink.h"
TeamLink team;
#include "Heading.h"
#include "BoardHealth.h"
BoardHealth boardHealth;
#include "NavigationSensors.h"
NavigationSensors navigation;

Encoder e1(22,23), e2(24,25), e3(26,27), e4(14,37), roller(30,31);
Encoder *const encoders[]={&e1,&e2,&e3,&e4,&roller};
const int currentPins[]={15,16,17,20,21};
linebus::Receiver ring;
DriveSupervisor gate;
Boundary boundary;
Heading heading;
uint8_t frame[9],used=0,lastSequence=0;
uint16_t cameraX,cameraY,orangePixels;
uint32_t lastFrame;
bool haveFrame=false;
struct GoalObservation {
  uint16_t x=0, y=0, pixels=0;
  uint8_t sequence=0;
  uint32_t received=0;
  bool seen=false;
};
GoalObservation goals[2];
int attackGoal=-1;
bool rangeAssist=false;
uint8_t ringBuffer[256];

uint8_t frameCrc(const uint8_t *data, size_t count) {
  uint8_t crc = 0;
  for (size_t i = 0; i < count; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit)
      crc = crc & 0x80 ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}

void readCamera() {
  // Bound the work per loop even if the link is noisy.
  for (int i = 0; i < 48 && Serial1.available(); ++i) {
    frame[used++] = Serial1.read();
    if (used < sizeof(frame)) continue;
    uint16_t x=uint16_t(frame[2])<<8 | frame[3], y=uint16_t(frame[4])<<8 | frame[5];
    uint16_t pixels=uint16_t(frame[6])<<8 | frame[7];
    bool validPoint=pixels ? (x<320 && y<240) : (x==65535 && y==65535);
    if (frame[0]>=0xB6 && frame[0]<=0xB8 && frameCrc(frame,8)==frame[8] && validPoint) {
      if(frame[0]==0xB6){
        if(!haveFrame || frame[1]!=lastSequence){
          cameraX=x;cameraY=y;orangePixels=pixels;lastSequence=frame[1];lastFrame=millis();haveFrame=true;
        }
      } else {
        auto &g=goals[frame[0]-0xB7];
        if(!g.seen || frame[1]!=g.sequence)g={x,y,pixels,frame[1],millis(),true};
      }
      used=0;
    } else {
      memmove(frame, frame + 1, 8);
      used = 8;
    }
  }
}

struct Settings {
  uint32_t id; float centerX,centerY,front,hand;
  int8_t driveSign[4],encoderSign[4];uint8_t optics; uint16_t checksum;
};
Settings cfg{};
uint8_t commandId=0;
bool commissioned=false, trip=false, enabled=false;
// Never restore motion permission from EEPROM. A jog returns to bench mode.
int fanPercent=100;
bool matchArmed=false;
int jogMotor=-1;
// The supplied image is limited to isolated, lifted-wheel commissioning.
#ifndef THEBUS_VALIDATED_DRIVE
#define THEBUS_VALIDATED_DRIVE 0
#endif
constexpr bool motionReleased=THEBUS_VALIDATED_DRIVE==1;
bool hadJog=false;
uint32_t jogRequest=0,jogStart=0;
bool jogRunning=false,jogFinished=false;
uint32_t lastWheel, stallSince[4]={};
float batteryV=0; bool batteryOK=false;
uint32_t lastPower=0; uint16_t excess[5]={}; bool rollerOn=false;
// Nominal DRV8874 IPROPI gain. Verify on a current-limited bench supply.
float motorAmps(int i,int sample) {
  return (sample*(3.3f/4095.f))/(0.000450f*(i==4?1210.f:2490.f));
}
void powerCheck(uint32_t now){
  uint32_t elapsed=now-lastPower;
  if(elapsed<1)return;
  lastPower=now;
  float reading=analogRead(38)*(3.3f/4095)*(207.f/27);
  if(!batteryV)batteryV=reading;
  batteryV+=(reading-batteryV)*min(1.f,elapsed/100.f);
  // Reject a floating/saturated sense input and packs outside the 3S envelope.
  if(reading>13.2f || reading<8.f || batteryV<10.2f || batteryV>13.f)batteryOK=false;
  else if(!digitalRead(32) && batteryV>10.65f && reading>=10.65f && reading<=12.95f)batteryOK=true;
  for(int i=0;i<5;++i){
    // IPROPI samples depend on PWM phase. Accumulate elevated samples; decay during brake.
    float amps=motorAmps(i,analogRead(currentPins[i]));
    if(enabled && amps>(i==4?1.55f:.75f))excess[i]=min(1000,int(excess[i])+3);
    else if(excess[i])--excess[i];
    if(excess[i]>30)trip=true;
  }
}
int duty[4]={}; long countOld[4]={}; float filtered[4]={},integral[4]={};
bool badCommand=false;char command[90];size_t usedCommand=0;
const float tangentX[]={.7071068f,.7071068f,-.7071068f,-.7071068f};
const float tangentY[]={-.7071068f,.7071068f,.7071068f,-.7071068f};

bool cameraLive(uint32_t now){return haveFrame && now-lastFrame<200;}
void zeroWheels(){
  for(int i=0;i<4;++i){analogWrite(2+i,0);countOld[i]=encoders[i]->read();duty[i]=0;integral[i]=filtered[i]=0;stallSince[i]=0;}
  DriveSupervisor::coastRoller();rollerOn=false;dribbler.stop(int32_t(roller.read()),millis());lastWheel=micros();
}
void handleCommand(char *cmd){
  if(!strcmp(cmd,"bench")){
    matchArmed=false;jogMotor=-1;jogRunning=jogFinished=false;
    gate.service(millis(),false);enabled=false;zeroWheels();boundary.reset();
    Serial.println("BENCH - autonomous motion inhibited");return;
  }
  if(!strcmp(cmd,"roller")){
    Serial.printf("roller_configured=%d rpm=%.1f target=%.0f duty=%d fault=%d\n",dribbler.configured,dribbler.rpm,dribbler.targetRPM,dribbler.duty,dribbler.fault);return;
  }
  if(!strncmp(cmd,"roller ",7)){
    if(digitalRead(32)){Serial.println("STOP required");return;}
    int d,e;float rpm;char extra;bool ok=false;
    if(sscanf(cmd,"roller sign %d %d %c",&d,&e,&extra)==2)ok=dribbler.signs(d,e);
    else if(sscanf(cmd,"roller rpm %f %c",&rpm,&extra)==1)ok=dribbler.target(rpm);
    Serial.println(ok?"ok":"Invalid roller setting");return;
  }
  if(!strcmp(cmd,"compass")){
    Serial.printf("compass=%d heading=%.2f field_uT=%.2f cal=%02x sign=%d fuse=%d\n",navigation.compassHealthy(millis()),navigation.headingDegrees,navigation.fieldMicrotesla,navigation.calibration,navigation.compassSign,navigation.fuse);return;
  }
  if(!strcmp(cmd,"flow")){
    Serial.printf("flow=%d x_m=%.4f y_m=%.4f heading_deg=%.2f status=%02x\n",navigation.flowHealthy(millis()),navigation.xMetres,navigation.yMetres,navigation.flowDegrees,navigation.flowStatus);return;
  }
  if(!strncmp(cmd,"compass ",8)||!strncmp(cmd,"flow ",5)||!strcmp(cmd,"radio state")||!strcmp(cmd,"kicker ready")){
    if(digitalRead(32)){Serial.println("STOP required");return;}
    bool ok=true;
    if(!strcmp(cmd,"compass on"))navigation.startCompass();
    else if(!strcmp(cmd,"compass off"))navigation.stopCompass();
    else if(!strcmp(cmd,"compass fuse on"))ok=navigation.setFusion(true);
    else if(!strcmp(cmd,"compass fuse off"))navigation.setFusion(false);
    else if(!strcmp(cmd,"compass sign 1"))navigation.compassSign=1;
    else if(!strcmp(cmd,"compass sign -1"))navigation.compassSign=-1;
    else if(!strcmp(cmd,"flow on"))navigation.startFlow();
    else if(!strcmp(cmd,"flow off"))navigation.stopFlow();
    else if(!strcmp(cmd,"flow calibrate"))ok=navigation.calibrateFlow();
    else if(!strcmp(cmd,"flow zero"))ok=navigation.zeroFlow();
    else if(!strncmp(cmd,"flow scale ",11)){float a,b;char extra;ok=sscanf(cmd+11,"%f %f %c",&a,&b,&extra)==2&&navigation.scaleFlow(a,b);}
    else if(!strcmp(cmd,"kicker ready")){bool state=false;ok=boardHealth.inputPin(2,state);if(ok)Serial.printf("external_kicker_ready=%d\n",state);bool ready=false,fault=false;if(boardHealth.inputPin(3,ready)&&boardHealth.inputPin(4,fault))Serial.printf("onboard_kicker_ready=%d fault_n=%d\n",ready,fault);}
    else if(!strcmp(cmd,"radio state")){bool state=false;ok=boardHealth.radioState(state);if(ok)Serial.printf("radio_state=%d\n",state);}
    else ok=false;
    Serial.println(ok?"Navigation command accepted":"Navigation command rejected");return;
  }
  if(!strcmp(cmd,"yaw")){
    Serial.printf("imu=%d yaw_deg=%.2f rate_dps=%.2f\n",heading.healthy(millis()),heading.yawDegrees(),heading.dps());return;
  }
  if(!strcmp(cmd,"frontcam")){
    Serial.printf("front_fresh=%d age_ms=%u",ring.seen&&millis()-ring.received<100&&ring.frame.frontAge<200,ring.frame.frontAge);
    for(int i=0;i<3;i++){const uint8_t *p=ring.frame.front+i*9;Serial.printf(" kind=%02x xy=%u,%u px=%u",p[0],uint16_t(p[2])<<8|p[3],uint16_t(p[4])<<8|p[5],uint16_t(p[6])<<8|p[7]);}Serial.println();return;
  }
  if(!strcmp(cmd,"temps")){
    Serial.printf("board_health=%d C",boardHealth.healthy(millis()));
    for(float t:boardHealth.celsius)Serial.printf(" %.2f",t);
    Serial.println();return;
  }
  if(!strcmp(cmd,"check")){
    Serial.printf("R1 match_build=%d jog_remaining_ms=%lu\n",motionReleased,(unsigned long)(hadJog && millis()-jogStart<10000?10000-(millis()-jogStart):0));
    uint32_t now=millis();
    Serial.printf("mode=%s stop=%d battery=%.2fV batt_ok=%d fault_n=%d imu=%d camera=%d line=%d config=%d trip=%d jog=%d enabled=%d\n",
      matchArmed?"MATCH":"BENCH",!digitalRead(32),batteryV,batteryOK,digitalRead(41),heading.healthy(now),cameraLive(now),ring.healthy(now),commissioned,trip,jogMotor+1,enabled);
    return;
  }
  if(!strcmp(cmd,"status")){
    Serial.printf("permit=%d role=%d ball=%d ring_age_ms=%lu cal=%u weak=%08lx%08lx adc_fault=%u camera=%d candidate=%d trip=%d saved=%d\n",
      digitalRead(32),!digitalRead(39),!digitalRead(40),millis()-ring.received,ring.frame.status,
      (unsigned long)(ring.frame.weak>>32),(unsigned long)ring.frame.weak,ring.frame.badBanks,cameraLive(millis()),orangePixels>0,trip,commissioned);
    return;
  }
  if(!strcmp(cmd,"team")){
    Serial.printf("team=%d peer_fresh=%d yield=%d\n",team.active,team.fresh(millis()),team.yieldBall(millis(),!digitalRead(39)));
    return;
  }
  if(!strcmp(cmd,"range")){
    Serial.printf("assist=%d fresh=%d mm_clockwise",rangeAssist,ring.healthy(millis()));
    for(auto mm:ring.frame.range)Serial.printf(" %u",mm);
    Serial.println();return;
  }
  if(!strcmp(cmd,"vision")){
    Serial.printf("attack=%s ball_px=%u blue_px=%u yellow_px=%u beam=%d frame_age_ms=%lu\n",
      attackGoal<0?"off":(attackGoal==0?"blue":"yellow"),orangePixels,goals[0].pixels,goals[1].pixels,
      !digitalRead(40),millis()-lastFrame);
    return;
  }
  if(!strcmp(cmd,"line status")){
    Serial.printf("green=%d white=%d saved=%d bad_adc=%02x weak=%08lx%08lx command_ack=%u\n",
      !!(ring.frame.status&1),!!(ring.frame.status&2),!!(ring.frame.status&4),ring.frame.badBanks,
      (unsigned long)(ring.frame.weak>>32),(unsigned long)ring.frame.weak,ring.frame.lastCommand);return;
  }
  if(!strcmp(cmd,"sensors")){
    Serial.printf("battery=%.2fV counts",analogRead(38)*(3.3f/4095)*(207.f/27));
    for(auto e:encoders)Serial.printf(" %ld",(long)e->read());
    Serial.print(" current_adc");for(int pin:currentPins)Serial.printf(" %d",analogRead(pin));
    Serial.printf(" camera_xy=%u,%u fan_tach_level=%d\n",cameraX,cameraY,digitalRead(36));return;
  }
  if(digitalRead(32)){Serial.println("Open local RUN for setup");return;}
  if(!strcmp(cmd,"match")){
    if(jogMotor>=0){jogMotor=-1;jogRunning=jogFinished=matchArmed=false;Serial.println("Pending jog cancelled. Repeat match.");return;}
    uint32_t now=millis();
    if(!motionReleased){matchArmed=false;Serial.println("R1 commissioning build - MATCH locked");return;}
    matchArmed=commissioned && dribbler.configured && batteryOK && !trip && digitalRead(41) && heading.healthy(now) && boardHealth.healthy(now) && cameraLive(now) && ring.healthy(now) && jogMotor<0;
    Serial.println(matchArmed?"MATCH ready - requires PLAY":"BENCH - run check");return;
  }
  // Any setup command cancels a pending pulse. Read-only queries above are safe.
  jogMotor=-1;jogRunning=jogFinished=false;
  if(!strcmp(cmd,"team on") || !strcmp(cmd,"team off")){
    team=TeamLink{};
    team.active=!strcmp(cmd,"team on");return;
  }
  if(!strcmp(cmd,"range on") || !strcmp(cmd,"range off")){
    rangeAssist=!strcmp(cmd,"range on");
    return;
  }
  if(!strcmp(cmd,"goal blue") || !strcmp(cmd,"goal yellow") || !strcmp(cmd,"goal off")){
    attackGoal=!strcmp(cmd,"goal blue")?0:(!strcmp(cmd,"goal yellow")?1:-1);
    Serial.println("attacking goal updated");return;
  }
  if(!strncmp(cmd,"line ",5)){
    int action=!strcmp(cmd+5,"green")?'g':!strcmp(cmd+5,"white")?'w':!strcmp(cmd+5,"save")?'s':0;
    if(!action)return;
    matchArmed=false;
    if(ring.frame.lastCommand==commandId || !commandId)commandId=ring.frame.lastCommand;
    if(++commandId==0)++commandId;
    uint8_t wire[6];linebus::command(commandId,action,wire);Serial8.write(wire,6);
    Serial.printf("line command %u sent\n",commandId);return;
  }
  if(!strcmp(cmd,"aux") && !team.active){
    Serial.printf("fan_tach_level=%d queued=%d\n",digitalRead(36),Serial7.available());
    for(int i=0;i<64 && Serial7.available();++i)Serial.printf("%02x ",Serial7.read());
    Serial7.write(0x55);Serial.println();return;
  }
  if(!strcmp(cmd,"bno")){
    // Read only. Do not change the legacy module mode, page, units or offsets.
    for(int a:{0x28,0x29}){
      Wire.beginTransmission(a);Wire.write(0x00);
      if(Wire.endTransmission(false) || Wire.requestFrom((uint8_t)a,(uint8_t)1)!=1 || Wire.read()!=0xa0)continue;
      Wire.beginTransmission(a);Wire.write(0x35);
      if(Wire.endTransmission(false) || Wire.requestFrom((uint8_t)a,(uint8_t)1)!=1)continue;
      Serial.printf("BNO055 addr=%02x cal_stat=%02x (diagnostic only)\n",a,Wire.read());return;
    }
    Serial.println("No page-0 BNO055 response");return;
  }
  if(!strcmp(cmd,"imu")){
    Serial.printf("heading_ready=%d yaw_deg=%.2f rate_dps=%.2f\n",heading.healthy(millis()),heading.yawDegrees(),heading.dps());
    for(int addr:{0x1c,0x1e,0x28,0x29,0x6a,0x6b}){Wire.beginTransmission(addr);Serial.printf("%02x %s\n",addr,Wire.endTransmission()?"absent":"present");}return;
  }
  int x,y,ds,es;
  if(sscanf(cmd,"fan %d",&x)==1){
    if(x<40 || x>100){Serial.println("Fan range 40..100");return;}
    fanPercent=x;Serial.println("Fan updated");return;
  }
  if(!strncmp(cmd,"jog",3)){
    matchArmed=false;jogMotor=-1;jogRunning=jogFinished=false;
    if(strlen(cmd)!=5 || cmd[3]!=' ' || cmd[4]<'1' || cmd[4]>'5' || !batteryOK || !digitalRead(41) || trip){
      Serial.println("Jog rejected - check supply, fault and channel");return;
    }
    if(hadJog && millis()-jogStart<10000){Serial.println("Wait 10 seconds between jog starts");return;}
    x=cmd[4]-'0';
    jogMotor=x-1;jogRequest=millis();jogRunning=false;jogFinished=false;return;
  }
  if(!strncmp(cmd,"center ",7)||!strcmp(cmd,"front")||!strcmp(cmd,"right")||!strncmp(cmd,"sign ",5))matchArmed=false;
  if(sscanf(cmd,"center %d %d",&x,&y)==2 && x>=0 && x<320 && y>=0 && y<240){
    cfg.centerX=x;cfg.centerY=y;cfg.optics=0;commissioned=false;
  } else if(!strcmp(cmd,"front")||!strcmp(cmd,"right")){
    if(!cameraLive(millis())||!orangePixels||hypotf(cameraX-cfg.centerX,cameraY-cfg.centerY)<8)return;
    float a=atan2f(cameraY-cfg.centerY,cameraX-cfg.centerX);
    if(!strcmp(cmd,"front")){cfg.front=a;cfg.optics=1;}
    else if(cfg.optics&1){
      float s=sinf(a-cfg.front);if(fabsf(s)<.7f)return;
      cfg.hand=s>0?-1:1;cfg.optics|=2;
    }commissioned=false;
  } else if(sscanf(cmd,"sign %d %d %d",&x,&ds,&es)==3 && x>=1 && x<=4 && abs(ds)==1 && abs(es)==1){
    cfg.driveSign[x-1]=ds;cfg.encoderSign[x-1]=es;commissioned=false;
  } else if(!strcmp(cmd,"save") && cfg.optics==3){
    for(int i=0;i<4;++i)if(abs(cfg.encoderSign[i])!=1||abs(cfg.driveSign[i])!=1){Serial.println("Set four sign pairs first");return;}
    cfg.id=0x52434a49;cfg.checksum=linebus::crc((uint8_t*)&cfg,offsetof(Settings,checksum));EEPROM.put(0,cfg);commissioned=true;
  } else return;
  Serial.println("ok");
}
void terminal(){
  for(int j=0;j<24 && Serial.available();++j){
    char c=Serial.read();
    if(c=='\n'||c=='\r'){if(badCommand){handleCommand((char*)"bench");Serial.println("Invalid input - BENCH");}
      else if(usedCommand){command[usedCommand]=0;handleCommand(command);}
      usedCommand=0;badCommand=false;}
    else if(c<32 || c>126 || usedCommand>=sizeof(command)-1)badCommand=true;
    else command[usedCommand++]=c;
  }
}
void setup(){
  gate.begin();pinMode(13,OUTPUT);digitalWrite(13,LOW);analogWriteFrequency(13,25000);Serial.begin(115200);Serial1.begin(115200);Serial8.addMemoryForRead(ringBuffer,sizeof ringBuffer);Serial8.begin(500000);Serial7.begin(115200);Wire.begin();Wire.setClock(100000);boardHealth.begin();
  for(int p:{39,40,36})pinMode(p,INPUT);
  for(int i=0;i<5;++i){digitalWrite(7+i,LOW);pinMode(7+i,OUTPUT);}
  analogWriteResolution(8);analogWriteFrequency(6,20000);analogWriteFrequency(11,20000);analogReadResolution(12);EEPROM.get(0,cfg);
  commissioned=cfg.id==0x52434a49 && cfg.optics==3 && cfg.checksum==linebus::crc((uint8_t*)&cfg,offsetof(Settings,checksum));
  if(!commissioned){cfg={};cfg.centerX=160;cfg.centerY=120;}
  zeroWheels();
}
void wheels(Motion target){
  uint32_t t=micros(),elapsed=t-lastWheel;if(elapsed<10000)return;
  lastWheel=t;float dt=elapsed*1e-6f;
  for(int i=0;i<4;++i){
    long count=encoders[i]->read();int32_t dc=int32_t(uint32_t(count)-uint32_t(countOld[i]));countOld[i]=count;
    float speed=dc*cfg.encoderSign[i]*(0.000238761f/dt);
    filtered[i]+=(dt/(.035f+dt))*(speed-filtered[i]);
    float yaw=target.aim ? target.turn : ((fabsf(target.x)+fabsf(target.y)>.02f)?heading.correction():0);
    float goal=tangentX[i]*target.x+tangentY[i]*target.y+.0732f*yaw;float err=goal-filtered[i];
    if(fabsf(goal)<.008f){integral[i]=0;duty[i]=0;}
    else{
      float next=constrain(integral[i]+err*dt*100,-18.f,18.f);
      float pwm=185*goal+60*err+next;
      if(fabsf(pwm)<60||pwm*err<0)integral[i]=next;
      duty[i]=int(constrain(185*goal+60*err+integral[i],-60.f,60.f));
    }
    uint32_t now=millis();
    if(abs(duty[i])>26 && fabsf(goal)>.07f && filtered[i]*goal<.015f*fabsf(goal)){
      if(!stallSince[i])stallSince[i]=now;
      if(now-stallSince[i]>300){trip=true;zeroWheels();return;}
    }else stallSince[i]=0;
    int signedDuty=duty[i]*cfg.driveSign[i];
    digitalWrite(7+i,signedDuty<0);analogWrite(2+i,abs(signedDuty));
  }
  // Encoder feedback is used only after explicit roller sign commissioning.
  rollerOn=target.capture;
  int rollerDuty=dribbler.update(rollerOn,int32_t(roller.read()),millis(),batteryV);
  if(dribbler.fault){trip=true;zeroWheels();return;}
  if(rollerDuty>0){DriveSupervisor::lowRollerPin(11);analogWrite(6,rollerDuty);}
  else if(rollerDuty<0){DriveSupervisor::lowRollerPin(6);analogWrite(11,-rollerDuty);}
  else DriveSupervisor::coastRoller();
}
// Pin 13 now drives the fan open-collector transistor.
// LOW leaves the fan's PWM input open, its fail-safe full-speed state.
// Kicker GP0 and charger GP1 remain LOW in this commissioning firmware.
void indicate(uint32_t now){
  bool hot=!boardHealth.healthy(now);for(float t:boardHealth.celsius)hot|=t>=55;
  analogWrite(13,hot?0:(100-fanPercent)*255/100);
}
void loop(){
  indicate(millis());
  readCamera();
  uint32_t now=millis();
  for(int i=0;i<96 && Serial8.available();++i)ring.accept(Serial8.read(),now);
  // A current or stall trip requires a power cycle and inspection on bench builds.
  if(motionReleased && !digitalRead(32))trip=false;
  heading.update(now,!digitalRead(32));
  bool healthDue=boardHealth.due(now);
  boardHealth.update(now);
  navigation.update(now,!digitalRead(32),!healthDue);
  float compassYaw;if(heading.healthy(now)&&navigation.correction(compassYaw))heading.fuseMagnetic(compassYaw);
  powerCheck(now);
  // Raised-wheel test. A new STOP is required after each jog before autonomous motion.
  if(jogMotor>=0){
    bool play=digitalRead(32);
    if(!play && (jogRunning || jogFinished || now-jogRequest>5000)){
      jogMotor=-1;jogRunning=jogFinished=false;
    }else{
      if(!jogRunning && now-jogRequest>5000)jogFinished=true;
      if(jogRunning && now-jogStart>=100)jogFinished=true;
      enabled=gate.service(now,batteryOK && boardHealth.healthy(now) && !trip && !jogFinished);
      if(enabled && play){
        if(!jogRunning){zeroWheels();hadJog=true;jogRunning=true;jogStart=now;}
        digitalWrite(7+jogMotor,LOW);analogWrite(2+jogMotor,28);
      }else{
        zeroWheels();
        if(play && jogRunning)jogFinished=true;
      }
      boundary.reset();terminal();return;
    }
  }
  bool healthy=motionReleased && matchArmed && boardHealth.healthy(now) && heading.healthy(now) && batteryOK && commissioned && ring.healthy(now) && cameraLive(now) && !trip;
  enabled=gate.service(now,healthy);
  team.poll(now,!digitalRead(39),enabled,!digitalRead(40),cameraLive(now) && orangePixels);
  if(!enabled){zeroWheels();boundary.reset();}
  else{
    Motion want{};
    if(!digitalRead(40)){
      want.capture=true;
      if(attackGoal>=0){
        const auto &g=goals[attackGoal];
        if(g.seen && uint8_t(lastSequence-g.sequence)<=1 && now-g.received<120 && g.pixels && hypotf(g.x-cfg.centerX,g.y-cfg.centerY)>=8){
          float bearing=remainderf(cfg.hand*(atan2f(g.y-cfg.centerY,g.x-cfg.centerX)-cfg.front),6.2831853f);
          want.aim=true;
          want.turn=constrain(bearing*1.6f,-1.0f,1.0f);
          if(fabsf(bearing)<.35f)want.x=.10f*cosf(bearing);
        }
      }
    } else if(!team.yieldBall(now,!digitalRead(39)) && orangePixels && hypotf(cameraX-cfg.centerX,cameraY-cfg.centerY)>=8){
      float a=cfg.hand*(atan2f(cameraY-cfg.centerY,cameraX-cfg.centerX)-cfg.front);
      float speed=digitalRead(39)?.24f:.14f;
      want.x=speed*cosf(a);want.y=speed*sinf(a);
    }
    // Scale only ordinary translation. Returning from a boundary always has priority.
    if(rangeAssist && (want.x!=0 || want.y!=0)){
      int sector=(8-int(lroundf(atan2f(want.y,want.x)*4.f/3.14159265f)))%8;
      float factor=constrain((float(ring.frame.range[sector])-135.f)/120.f,0.f,1.f);
      want.x*=factor;want.y*=factor;
    }
    Motion target=boundary.update(want,ring.frame.hits,now);
    if(target.aim){heading.holdHere();navigation.holdCompassReference();}
    wheels(target);
    if(trip){gate.service(now,false);enabled=false;}
  }
  terminal();
}
