#pragma once
#include <Arduino.h>
#include "LineProtocol.h"

// Local perception owns all motion. A peer can only ask this robot to yield pursuit.
class TeamLink {
  uint8_t rx[8]{}, used=0, sequence=0, lastSequence=0, flags=0;
  uint32_t sent=0, received=0;
  bool seen=false;
public:
  bool active=false;
  bool fresh(uint32_t now) const {return active && seen && now-received<180;}
  bool yieldBall(uint32_t now,bool support) const {
    return fresh(now) && (flags&2) && ((flags&4) || (support && (flags&8)));
  }
  void poll(uint32_t now,bool support,bool playing,bool held,bool visible){
    if(!active)return;
    if(now-sent>=40){
      sent=now;
      uint8_t out[8]={0xA9,1,sequence++,uint8_t(support | playing<<1 | held<<2 | visible<<3),0,0,0,0};
      uint16_t sum=linebus::crc(out,6);out[6]=sum>>8;out[7]=sum;
      Serial7.write(out,sizeof out);
    }
    for(int i=0;i<32 && Serial7.available();++i){
      rx[used++]=Serial7.read();
      if(used<sizeof rx)continue;
      if(rx[0]!=0xA9 || rx[1]!=1 || rx[3]>15 || rx[4] || rx[5] ||
         linebus::crc(rx,6)!=(uint16_t(rx[6])<<8 | rx[7])){
        memmove(rx,rx+1,sizeof rx-1);--used;continue;
      }
      used=0;
      if((rx[3]&1)==support || (seen && lastSequence==rx[2]))continue;
      lastSequence=rx[2];flags=rx[3];received=now;seen=true;
    }
  }
};
