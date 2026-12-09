#pragma once
#include <Arduino.h>
#include <Wire.h>
// TMP1075 at 0x48..0x4c and MCP23008 at 0x20. Missing devices inhibit motion.
// ALERT is wired to the shared active-low driver fault. Temperatures are PCB
// temperatures, not junction readings. Limits must be qualified on the first article.
class BoardHealth {
  bool configured=false,good[5]={};
  uint32_t measured[5]={},pollAt=0;
  uint8_t next=0;
  bool select(uint8_t a,uint8_t r) {
    Wire.beginTransmission(a);Wire.write(r);return Wire.endTransmission(false)==0;
  }
  bool rd(uint8_t a,uint8_t r,uint8_t *p,uint8_t n) {
    if(!select(a,r)||Wire.requestFrom(a,n)!=n)return false;
    for(int i=0;i<n;i++)p[i]=Wire.read();return true;
  }
  bool wr(uint8_t a,uint8_t r,uint16_t v,bool word) {
    Wire.beginTransmission(a);Wire.write(r);
    if(word)Wire.write(uint8_t(v>>8));Wire.write(uint8_t(v));
    return Wire.endTransmission()==0;
  }
  bool wordEquals(uint8_t a,uint8_t r,uint16_t v){
    uint8_t p[2];return rd(a,r,p,2)&&((uint16_t(p[0])<<8)|p[1])==v;
  }
 public:
  float celsius[5]={};
  bool begin() {
    configured=false;
    for(int i=0;i<5;i++){
      good[i]=false;uint8_t a=0x48+i;
      if(!wordEquals(a,0x0f,0x7500) || !wr(a,1,0,false) ||
         !wr(a,2,65*256,true) || !wr(a,3,70*256,true) ||
         !wordEquals(a,2,65*256) || !wordEquals(a,3,70*256))return false;
    }
    // Clear output latch before driving GP0/1. All spare GPIO remain inputs.
    if(!wr(0x20,0x0a,0,false)||!wr(0x20,0x00,0xfc,false))return false;
    uint8_t direction,latch;
    if(!rd(0x20,0,&direction,1)||direction!=0xfc ||
       !rd(0x20,0x0a,&latch,1)||latch!=0)return false;
    configured=true;return true;
  }
  void update(uint32_t now) {
    if(!configured||now-pollAt<20)return;
    pollAt=now;uint8_t p[2];int i=next;next=(next+1)%5;
    good[i]=rd(0x48+i,0,p,2);
    // Check identity and programmed thresholds, rejecting flat/stale bus data
    // and a sensor reset that silently restores the higher default limit.
    if(good[i])good[i]=wordEquals(0x48+i,0x0f,0x7500) &&
      wordEquals(0x48+i,2,65*256) && wordEquals(0x48+i,3,70*256);
    uint8_t dir=0;
    if(!rd(0x20,0,&dir,1)||dir!=0xfc){configured=false;return;}
    if(good[i]){
      celsius[i]=int16_t((uint16_t(p[0])<<8)|p[1])/256.f;
      good[i]=celsius[i]>=-10 && celsius[i]<70;measured[i]=now;
    }
  }
  bool due(uint32_t now) const {return configured && now-pollAt>=20;}
  bool inputPin(uint8_t pin,bool &state){if(pin>7)return false;uint8_t gpio;if(!rd(0x20,9,&gpio,1))return false;state=(gpio&(1u<<pin))!=0;return true;}
  bool radioState(bool &state){return inputPin(7,state);}
  bool healthy(uint32_t now) const {
    if(!configured)return false;
    for(int i=0;i<5;i++)if(!good[i]||now-measured[i]>=250)return false;
    return true;
  }
};
