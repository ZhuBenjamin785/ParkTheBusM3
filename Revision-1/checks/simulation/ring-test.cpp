#include <cassert>
#include "LineNode.ino"
uint32_t us=0;int pins[64],pwms[64],adc[64],contrast[64],failedBank=-1;
Port Serial,Serial1,Serial4,Serial5,Serial7,Serial8;Bus SPI;Memory EEPROM;
int main(){
 // CRC rejects every single-bit corruption in a healthy frame.
 linebus::Frame healthyFrame;healthyFrame.status=7;healthyFrame.weak=0;
 uint8_t golden[linebus::size];linebus::encode(healthyFrame,golden);
 for(unsigned bit=0;bit<linebus::size*8;bit++){
   linebus::Receiver bad;auto slot=bit/8;golden[slot]^=1<<(bit%8);
   for(auto c:golden)bad.accept(c,10);
   assert(!bad.healthy(11));golden[slot]^=1<<(bit%8);
 }

 setup();assert(!state);
 uint8_t v[]={0xb6,8,0,160,0,80,0,70,0};v[8]=visionCrc(v);
 Serial4.in.insert(Serial4.in.end(),v,v+9);frontPoll();assert(report.frontAge==0&&report.front[7]==70);
 linebus::Frame vf=report;uint8_t vb[linebus::size];linebus::encode(vf,vb);linebus::Receiver vr;
 for(auto c:vb)vr.accept(c,1);assert(vr.frame.front[7]==70&&vr.frame.frontAge==0);
 us+=300000;Serial4.in.insert(Serial4.in.end(),v,v+9);frontPoll();assert(report.frontAge==255);
 v[1]++;v[8]=visionCrc(v);Serial4.in.insert(Serial4.in.end(),v,v+9);frontPoll();assert(report.frontAge==0);

 uint8_t goal[]={0xb7,8,0,160,0,80,0,70,0};goal[8]=visionCrc(goal);
 Serial4.in.insert(Serial4.in.end(),goal,goal+9);frontPoll();assert(report.front[9]==0);
 goal[1]=v[1];goal[8]=visionCrc(goal);Serial4.in.insert(Serial4.in.end(),goal,goal+9);frontPoll();assert(report.front[9]==0xb7);
 v[1]++;v[8]=visionCrc(v);Serial4.in.insert(Serial4.in.end(),v,v+9);frontPoll();assert(report.front[9]==0);
 for(int i=0;i<64;++i)contrast[i]=80+i;
 scan();for(int i=0;i<64;++i)assert(sample[i]==80+i);
 calibrate(false);assert(state==1);
 for(int i=0;i<64;++i)contrast[i]=320+i;
 calibrate(true);
 for(int i=0;i<64;++i)contrast[i]=80+i;
 contrast[0]=320;contrast[63]=383;
 scan();sendFrame();assert(state==3&&!report.weak&&report.hits==0x8000000000000001ULL);
 contrast[0]=196;scan();sendFrame();assert(report.hits&1);
 contrast[0]=170;scan();sendFrame();assert(!(report.hits&1));
 contrast[0]=196;scan();sendFrame();assert(!(report.hits&1));
 contrast[0]=320;scan();sendFrame();assert(report.hits&1);
 Serial.in.push_back('s');loop();state=0;setup();assert(state==3);
 calibrate(false);assert(state==1&&!saved);
 uint32_t marker;EEPROM.get(0,marker);assert(!marker);
 calibrate(true);assert(state==3);
 failedBank=4;for(int i=0;i<5;++i)scan();assert(report.badBanks==16 && stuck==(0xffULL<<32));
 failedBank=-1;scan();assert(!report.badBanks && !stuck);
 for(int k=0;k<64;k++)cal.white[k]=cal.green[k]+100;cal.white[8]=cal.green[8]+1;sendFrame();assert(report.weak==(1ULL<<8));
 assert(!pins[14]&&!pins[15]);

 calibrate(false);uint8_t cmd[6];linebus::command(93,'w',cmd);
 Serial1.in.insert(Serial1.in.end(),cmd,cmd+6);loop();
 assert(report.lastCommand==93 || commands.acknowledged==93);assert(cal.white[63]==383);
 linebus::Receiver rx;linebus::Frame f;f.sequence=255;f.status=7;f.weak=0;f.hits=1ULL<<63;
 uint8_t bytes[linebus::size];linebus::encode(f,bytes);rx.accept(84,0);
 for(auto c:bytes)rx.accept(c,4);assert(rx.healthy(8)&&rx.frame.hits==f.hits);
 for(auto c:bytes)rx.accept(c,54);assert(!rx.healthy(105));
 f.sequence=0;linebus::encode(f,bytes);bytes[11]^=32;for(auto c:bytes)rx.accept(c,110);
 assert(!rx.healthy(110));linebus::encode(f,bytes);for(auto c:bytes)rx.accept(c,120);assert(rx.healthy(124));

 // Golden packet from the team's BallAlgo/docs/LD19.md section 3.3.
 uint8_t raw[]={84,44,104,8,171,126,224,0,228,220,0,226,217,0,229,213,0,227,211,0,228,208,0,233,205,0,228,202,0,226,199,0,233,197,0,229,194,0,229,192,0,229,190,130,58,26,80};
 Lidar sensor;
 uint16_t ranges[8]{};
 raw[12]^=1;
 for(auto c:raw)sensor.accept(c,10);
 sensor.snapshot(ranges,11);assert(ranges[7]==0);
 raw[12]^=1;
 for(auto c:raw)sensor.accept(c,14);
 sensor.snapshot(ranges,15);assert(ranges[7]==192);
 sensor.snapshot(ranges,184);assert(ranges[7]==0);
 f.range[7]=192;f.sequence++;f.status=3;linebus::encode(f,bytes);
 for(auto c:bytes)rx.accept(c,185);
 assert(rx.frame.range[7]==192 && !rx.healthy(186));
}
