#include <cassert>
#include "MainControl.ino"
uint32_t us=0;int pins[64],pwms[64],adc[64];
Port Serial,Serial1,Serial4,Serial5,Serial7,Serial8;I2C Wire;Memory EEPROM;
uint8_t camCounter=0,ringCounter=0;
void ticks(int ms,bool link=true,bool cam=true,uint64_t hits=0){
 for(int i=0;i<ms;i++){
  us+=1000;
  if(cam&&i%12==0){uint8_t d[]={0xb6,camCounter++,0,240,0,120,0,92,0};d[8]=frameCrc(d,8);Serial1.in.insert(Serial1.in.end(),d,d+9);}
  if(link&&i%8==0){linebus::Frame f;f.weak=0;f.status=7;f.hits=hits;f.sequence=ringCounter++;uint8_t p[linebus::size];linebus::encode(f,p);Serial8.in.insert(Serial8.in.end(),p,p+linebus::size);}
  loop();
 }
}
int main(){
 pins[39]=pins[40]=pins[41]=1; adc[38]=1942;
 for(int i=0;i<4;i++){ assert(motorAmps(i,0)==0); assert(fabs(motorAmps(i,1390)-1.f)<0.002f); }
 assert(fabs(motorAmps(4,1351)-2.f)<0.003f);
 setup();handleCommand((char*)"roller sign 1 1");ticks(1800);
 assert(boardHealth.healthy(millis()));
 handleCommand((char*)"fan 40");indicate(millis());assert(pwms[13]==153);
 Wire.temps[0]=56*256;ticks(120);indicate(millis());assert(pwms[13]==0);
 Wire.temps[0]=25*256;ticks(120);handleCommand((char*)"fan 100");indicate(millis());assert(pwms[13]==0);
 assert(Wire.direction==0xfc && Wire.latch==0);
 Wire.temps[2]=71*256;ticks(120);assert(!boardHealth.healthy(millis()));
 Wire.temps[2]=25*256;ticks(120);assert(boardHealth.healthy(millis()));
 Wire.absent=0x4b;ticks(120);assert(!boardHealth.healthy(millis()));
 Wire.absent=-1;ticks(120);assert(boardHealth.healthy(millis()));
 Wire.limits[4][1]=80*256;ticks(120);assert(!boardHealth.healthy(millis()));
 Wire.limits[4][1]=70*256;ticks(120);assert(boardHealth.healthy(millis()));
assert(heading.healthy(millis()));assert(!enabled);
 handleCommand((char*)"bno");assert(!enabled && !matchArmed);
 indicate(0);assert(!pins[13]);indicate(100);assert(!pins[13]);
 handleCommand((char*)"center 160 120");handleCommand((char*)"front");cameraX=160;cameraY=200;handleCommand((char*)"right");
 for(int i=1;i<5;++i){char cmd[20];snprintf(cmd,sizeof(cmd),"sign %d 1 1",i);handleCommand(cmd);}
 handleCommand((char*)"save");assert(commissioned);
 if(!motionReleased){
   assert(batteryOK && fabsf(batteryV-12.f)<.05f);
   handleCommand((char*)"match");assert(!matchArmed);
   pins[32]=1;ticks(30);assert(!enabled&&!pins[33]);
   pins[32]=0;ticks(8);handleCommand((char*)"jog 5");pins[32]=1;ticks(95);
   assert(pwms[6]==28);ticks(9);assert(!pwms[6]&&!pins[33]);
   pins[32]=0;ticks(3);handleCommand((char*)"jog 1");assert(jogMotor==-1);
   ticks(10010);handleCommand((char*)"jog 1");pins[32]=1;ticks(4);
   adc[15]=1200;ticks(15);assert(trip&&!enabled&&!pwms[2]);
   pins[32]=0;ticks(5);assert(trip);
   // Brownout, bad sense and STOP must all inhibit a pending jog.
   for(int bad:{0,4095}){trip=false;pins[32]=0;adc[38]=bad;ticks(200);handleCommand((char*)"jog 4");assert(jogMotor==-1&&!enabled);}
   adc[38]=1942;ticks(250);trip=false;
   ticks(10010);handleCommand((char*)"jog 4");pins[32]=1;ticks(3);pins[41]=0;ticks(1);assert(!enabled&&!pins[33]);
   pins[41]=1;pins[32]=0;ticks(3);handleCommand((char*)"bench");
   // Oversize terminal input cannot truncate into an arming command.
   matchArmed=true;for(int k=0;k<120;k++)Serial.in.push_back('x');Serial.in.push_back(10);
   for(int k=0;k<6;k++)terminal();assert(!matchArmed&&!pins[33]);
   return 0;
 }
 assert(!matchArmed);pins[32]=1;ticks(12);assert(!enabled && !pins[33]);
 handleCommand((char*)"match");assert(!matchArmed);
 pins[32]=0;ticks(10);handleCommand((char*)"match");assert(matchArmed);
 pins[32]=1;ticks(33);assert(enabled&&pwms[2]>0&&!pins[7]);assert(pwms[6]==0);
 pins[40]=0;ticks(12);assert(pwms[6]>0 && !pwms[2]);
 pins[40]=1;ticks(12);assert(pwms[2]>0);

 ticks(24,true,true,0x8000000000000001ULL);assert(enabled&&pwms[2]>0&&pins[7]&&pwms[6]==0);
 ticks(110,false,true);assert(!enabled&&!pins[33]&&!pwms[2]);
 ticks(12);assert(!enabled);
 pins[32]=0;ticks(3);pins[32]=1;ticks(22);assert(enabled);
 ticks(210,true,false);assert(!enabled&&!pwms[2]);
 pins[32]=0;ticks(10);pins[32]=1;ticks(22);assert(enabled);
 pins[41]=0;ticks(2);assert(!enabled&&!pwms[2]);pins[41]=1;ticks(15);assert(!enabled);
 pins[32]=0;ticks(5);pins[32]=1;ticks(22);assert(enabled);
 pins[32]=0;ticks(10);handleCommand((char*)"goal blue");
 pins[32]=1;pins[40]=0;
 auto observation=[](uint8_t kind,uint8_t seq,uint16_t x,uint16_t y,uint16_t area){
   uint8_t msg[]={kind,seq,uint8_t(x>>8),uint8_t(x),uint8_t(y>>8),uint8_t(y),uint8_t(area>>8),uint8_t(area),0};
   msg[8]=frameCrc(msg,8);Serial1.in.insert(Serial1.in.end(),msg,msg+9);
 };
 observation(0xb6,camCounter,65535,65535,0);
 observation(0xb8,camCounter,240,120,70);
 ticks(14,true,false);assert(!pwms[2] && pwms[6]);
 observation(0xb7,camCounter++,160,40,50);
 ticks(14,true,false);assert(pwms[2] && pwms[5] && !pins[7] && !pins[10]);
 observation(0xb6,camCounter,65535,65535,0);
 observation(0xb7,camCounter++,240,120,50);
 ticks(14,true,false);assert(pwms[2] && pins[10] && !pins[7] && pwms[6]);
 ticks(128,true,false);assert(!pwms[2] && pwms[6]);
 pins[40]=1;pins[32]=0;ticks(10);handleCommand((char*)"range on");
 pins[32]=1;ticks(20);assert(enabled && !pwms[2]);
 pins[32]=0;ticks(5);handleCommand((char*)"range off");pins[32]=1;ticks(22);assert(pwms[2]);
 Wire.ready=false;ticks(65);assert(!enabled&&!pins[33]);
 Wire.ready=true;Wire.live=false;ticks(22);assert(!enabled);
 Wire.live=true;assert(boardHealth.begin());ticks(120);

 pins[32]=0;pins[41]=1;ticks(5);char jog[]="jog 2";handleCommand(jog);ticks(3);
 pins[32]=1;ticks(25);assert(pwms[3]==28 && !pwms[2] && !pwms[6]);ticks(82);
 assert(!pins[33] && !pwms[3]);ticks(30);assert(!pins[33]);pins[32]=0;ticks(3);
 assert(!matchArmed);
 handleCommand((char*)"jog 1");assert(jogMotor==-1);ticks(10010);
 handleCommand((char*)"jog 1bad");assert(jogMotor==-1);
 handleCommand((char*)"jog 1");ticks(5010);assert(jogMotor==-1);
 pins[32]=1;ticks(20);assert(!enabled && !pins[33]);pins[32]=0;ticks(5);
 handleCommand((char*)"jog 3");ticks(3);pins[32]=1;ticks(10);assert(pwms[4]==28);
 handleCommand((char*)"bench");assert(!enabled && !pins[33] && !pwms[4] && jogMotor==-1);
 pins[32]=0;ticks(5);handleCommand((char*)"match");assert(matchArmed);handleCommand((char*)"bench");ticks(10010);
 handleCommand((char*)"jog 2");assert(jogMotor==1);handleCommand((char*)"match");assert(jogMotor==-1&&!matchArmed);
 adc[38]=4095;ticks(3);assert(!batteryOK);adc[38]=1942;ticks(150);assert(batteryOK);
 matchArmed=true;Serial.in={'m','a','t','c','h',0,'x',10};terminal();assert(!matchArmed);
 matchArmed=true;char calibrate[]="line green";handleCommand(calibrate); assert(!matchArmed && Serial8.out.size()>=6);
 linebus::Commands parser;int action=-1;
 for(size_t i=Serial8.out.size()-6;i<Serial8.out.size();++i)action=parser.accept(Serial8.out[i]);
 assert(action=='g');
 TeamLink peer,local;
 peer.active=local.active=true;
 Serial7.out.clear();peer.poll(100,false,true,false,true);
 Serial7.in.insert(Serial7.in.end(),Serial7.out.begin(),Serial7.out.end());
 local.poll(102,true,true,false,true);
 assert(local.yieldBall(103,true) && !local.yieldBall(283,true));
 auto first=Serial7.out.begin();
 Serial7.in.insert(Serial7.in.end(),first,first+8);
 local.poll(284,true,true,false,true);assert(!local.fresh(284));
 Serial7.out.clear();peer.poll(300,false,true,false,true);Serial7.out[3]^=1;
 Serial7.in.insert(Serial7.in.end(),Serial7.out.begin(),Serial7.out.end());
 local.poll(300,true,true,false,true);assert(!local.fresh(300));

 // Loss of service must demand an observed STOP, even with fresh data.
 pins[32]=0;gate.service(millis(),true);pins[32]=1;pins[41]=0;assert(!gate.service(millis(),true));
 assert(!pwms[2]);us+=2000;assert(!gate.service(millis(),true)&&!pwms[2]);
 pins[41]=1;us+=1000;assert(gate.service(millis(),true));
 us+=7000;assert(!gate.service(millis(),true) && !pins[33]);assert(!gate.service(millis(),true));
 pins[32]=0;gate.service(millis(),true);
 // Exercise each DRV8874 current-feedback trip independently.
 for(int i=0;i<5;i++){
  trip=false;enabled=true;
  for(int j=0;j<5;j++){adc[currentPins[j]]=0;excess[j]=0;}
  adc[currentPins[i]]=2000;
  for(int j=0;j<10;j++)powerCheck(lastPower+1);
  assert(!trip);powerCheck(lastPower+1);assert(trip);
 }
}
