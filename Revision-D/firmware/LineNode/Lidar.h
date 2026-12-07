#pragma once
#include <stdint.h>
#include <string.h>

// LD19 mounted with its zero-degree ray forward. Sensor angles increase clockwise.
// Retain the nearest credible point during each sweep through a 45-degree sector.
class Lidar {
  uint8_t data[47]{}, used=0;
  int lastSector=-1;
  uint16_t nearest[8]{};
  uint32_t seenAt[8]{};
  uint16_t word(int i) const { return data[i] | (uint16_t(data[i+1])<<8); }
  bool valid() const {
    if(data[0]!=0x54 || data[1]!=0x2c || word(4)>=36000 || word(42)>=36000)return false;
    uint8_t crc=0;
    for(int i=0;i<46;++i){
      crc^=data[i];
      for(int b=0;b<8;++b)crc=(crc<<1)^((crc&128)?0x4d:0);
    }
    return crc==data[46];
  }
public:
  void accept(uint8_t byte,uint32_t now){
    if(!used && byte!=0x54)return;
    data[used++]=byte;
    if(used<sizeof data)return;
    if(!valid()){
      memmove(data,data+1,--used);
      return;
    }
    used=0;
    int start=word(4),span=(36000+word(42)-start)%36000;
    if(span<=0 || span>3000)return;
    for(int i=0;i<12;++i){
      int sector=((start+span*i/11+2250)/4500)%8;
      if(lastSector!=sector || now-seenAt[sector]>=170)nearest[sector]=0;
      lastSector=sector;
      uint16_t distance=word(6+3*i);
      if(distance<30 || distance>12000 || data[8+3*i]<20)continue;
      if(!nearest[sector] || distance<nearest[sector])nearest[sector]=distance;
      seenAt[sector]=now;
    }
  }
  void snapshot(uint16_t *out,uint32_t now) const {
    for(int i=0;i<8;++i)out[i]=now-seenAt[i]<170 ? nearest[i] : 0;
  }
};
