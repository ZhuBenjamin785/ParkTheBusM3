#include <Arduino.h>
#include <SPI.h>
#include <EEPROM.h>
#include "LineProtocol.h"
#include "Lidar.h"
Lidar lidar;
uint8_t lidarBuffer[1024],frontBuffer[256];
uint8_t frontWire[9]{},frontUsed=0;
uint32_t frontAt=0;bool haveFront=false;
uint32_t lidarBytes=0;

struct Calibration {
  uint32_t magic;
  int16_t green[64], white[64];
  uint16_t checksum;
};
Calibration cal{};
constexpr uint32_t signature=0x4c473634;
bool saved=false;
uint8_t state=0, sequence=0, badCount[8]{};
int16_t sample[64];
uint8_t railCount[64]={};uint64_t stuck=0;
linebus::Frame report;
uint8_t visionCrc(const uint8_t *p){
 uint8_t c=0;for(int i=0;i<8;i++){c^=p[i];for(int j=0;j<8;j++)c=(c<<1)^((c&128)?7:0);}return c;
}
void frontPoll(){
 for(int i=0;i<96 && Serial4.available();i++){
  frontWire[frontUsed++]=Serial4.read();if(frontUsed<9)continue;
  uint16_t x=uint16_t(frontWire[2])<<8|frontWire[3],y=uint16_t(frontWire[4])<<8|frontWire[5],pixels=uint16_t(frontWire[6])<<8|frontWire[7];
  if(frontWire[0]>=0xb6&&frontWire[0]<=0xb8&&visionCrc(frontWire)==frontWire[8]&&
    (pixels?(x<320&&y<240):(x==65535&&y==65535))){
    int slot=frontWire[0]-0xb6;
    // Only new ball-frame sequences establish whole-frame freshness.
    static uint8_t seq=0;
    if(slot==0 && (!haveFront||frontWire[1]!=seq)){
      memset(report.front,0,sizeof report.front);
      seq=frontWire[1];frontAt=millis();haveFront=true;
    }
    if(slot==0 || (haveFront&&frontWire[1]==seq))memcpy(report.front+slot*9,frontWire,9);
    frontUsed=0;
  }else{memmove(frontWire,frontWire+1,8);frontUsed=8;}
 }
 report.frontAge=haveFront?min(255,int(millis()-frontAt)):255;
}


linebus::Commands commands;
constexpr int strobe[2]={14,15};

int readAdc(int bank,int channel) {
  digitalWrite(2+bank,LOW);
  SPI.transfer(1);
  int high=SPI.transfer((8+channel)<<4) & 3;
  int low=SPI.transfer(0);
  digitalWrite(2+bank,HIGH);
  return (high<<8)|low;
}
void readHalf(int half,int *values) {
  for (int i=0;i<32;++i) {
    int bank=4*half+i/8;
    readAdc(bank,i%8); // Allow the sample capacitor to settle after channel switching.
    values[i]=readAdc(bank,i%8);
  }
}
void scan() {
  int dark[32], lit[32];report.badBanks=0;
  SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
  for (int half=0;half<2;++half) {
    delayMicroseconds(100);readHalf(half,dark);
    digitalWrite(strobe[half],HIGH);delayMicroseconds(100);readHalf(half,lit);
    digitalWrite(strobe[half],LOW);
    for (int b=0;b<4;++b) {
      bool allLow=true,allHigh=true;
      for(int j=0;j<8;++j){
        int i=8*b+j;
        int k=half*32+i;
        sample[k]=dark[i]-lit[i];
        bool rail=(dark[i]<=1 && lit[i]<=1)||(dark[i]>=1022 && lit[i]>=1022);
        railCount[k]=rail?min(4,int(railCount[k])+1):0;
        uint64_t mask=uint64_t(1)<<k;
        if(railCount[k]>=4)stuck|=mask;else stuck&=~mask;
        allLow &= dark[i]<=1 && lit[i]<=1;
        allHigh &= dark[i]>=1022 && lit[i]>=1022;
      }
      int bank=4*half+b;
      badCount[bank]=allLow||allHigh ? min(4,int(badCount[bank])+1) : 0;
      if (badCount[bank]>=4) report.badBanks |= 1<<bank;
    }
  }
  SPI.endTransaction();
}
void sendFrame() {
  uint64_t previousHits=report.hits;
  report.sequence=sequence++;report.status=state | (saved?4:0);report.hits=0;report.weak=stuck;
  for(int i=0;i<64;++i){
    int span=cal.white[i]-cal.green[i];
    if(state!=3 || span<16) report.weak |= uint64_t(1)<<i;
    else {
      uint64_t bit=uint64_t(1)<<i;
      int threshold=(previousHits & bit) ? 40 : 55;
      if(100*(sample[i]-cal.green[i]) >= threshold*span)report.hits |= bit;
    }
  }
  uint32_t now=millis();
  for(int i=0;i<384 && Serial5.available();++i){lidar.accept(Serial5.read(),now);++lidarBytes;}
  lidar.snapshot(report.range,now);
  uint8_t packet[linebus::size];linebus::encode(report,packet);Serial1.write(packet,sizeof(packet));
}
void calibrate(bool white) {
  if(white && state!=1){Serial.println("Capture green first");return;}
  if(saved){uint32_t invalid=0;EEPROM.put(0,invalid);}
  int32_t total[64]={};saved=false;state=white?1:0;
  bool failed=false;
  for(int n=0;n<32;++n){ scan();sendFrame();failed |= stuck!=0 || report.badBanks!=0;for(int i=0;i<64;++i)total[i]+=sample[i]; }
  if(failed){state=0;Serial.println("Rail fault - restart green");return;}
  for(int i=0;i<64;++i)(white?cal.white:cal.green)[i]=total[i]/32;
  state |= white?2:1;
}
void setup(){
  Serial.begin(115200);Serial1.begin(500000);
  for(int i=2;i<=10;++i){digitalWrite(i,HIGH);pinMode(i,OUTPUT);}
  for(int pin:strobe){digitalWrite(pin,LOW);pinMode(pin,OUTPUT);}
  pinMode(18,INPUT_PULLUP);pinMode(22,OUTPUT);digitalWrite(22,LOW);
  Serial4.addMemoryForRead(frontBuffer,sizeof frontBuffer);Serial4.begin(115200);Serial5.addMemoryForRead(lidarBuffer,sizeof lidarBuffer);Serial5.begin(230400);SPI.begin();EEPROM.get(0,cal);
  if(cal.magic==signature && cal.checksum==linebus::crc((uint8_t*)&cal,offsetof(Calibration,checksum))){state=3;saved=true;}
}
void loop(){
  static uint32_t auxBytes=0;

  frontPoll();
  int cmd=Serial.read();
  for(int i=0;i<24 && Serial1.available();++i){
    int action=commands.accept(Serial1.read());
    if(action>=0){cmd=action;break;}
  }
  if(cmd=='p'){
    SPI.beginTransaction(SPISettings(500000,MSBFIRST,SPI_MODE3));
    digitalWrite(10,LOW);delayMicroseconds(2);SPI.transfer(0);delayMicroseconds(180);
    int product=SPI.transfer(0);digitalWrite(10,HIGH);SPI.endTransaction();
    Serial.printf("flow_register_00=%02x motion_pin=%d lidar_bytes=%lu aux4_bytes=%lu\n",product,digitalRead(18),lidarBytes,auxBytes);
  }
  if(cmd=='g'||cmd=='w')calibrate(cmd=='w');
  scan();sendFrame();
  if(cmd=='h')Serial.printf("hits=%08lx%08lx stuck=%08lx%08lx\n",(unsigned long)(report.hits>>32),(unsigned long)report.hits,(unsigned long)(stuck>>32),(unsigned long)stuck);
  if(cmd=='r') {for(int i=0;i<64;++i)Serial.printf("%d%c",sample[i],i==63?'\n':',');}
  if(cmd=='s' && state==3 && !report.weak && !report.badBanks){
    cal.magic=signature;cal.checksum=linebus::crc((uint8_t*)&cal,offsetof(Calibration,checksum));EEPROM.put(0,cal);saved=true;Serial.println("calibration saved");
  }
  report.lastCommand=commands.acknowledged;
  if(cmd=='?')Serial.printf("cal=%u weak=%08lx%08lx bad_banks=%02x\n",state,(unsigned long)(report.weak>>32),(unsigned long)report.weak,report.badBanks);
}
