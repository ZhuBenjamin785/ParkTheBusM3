#pragma once
#include "Arduino.h"
struct I2C{
 int reg=0,idx=0,count=0,address=0;bool ready=true,live=true;
 uint16_t limits[5][2]={{}},temps[5]={6400,6400,6400,6400,6400};
 int absent=-1;uint8_t direction=255,latch=0;
 void begin(){}void setClock(int){}
 void beginTransmission(int a){address=a;count=0;}
 void write(int v){
   if(count++==0){reg=v;return;}
   if(address>=0x48&&address<=0x4c&&reg>=2&&reg<=3){
     auto &x=limits[address-0x48][reg-2];if(count==2)x=v<<8;else x|=v;
   }
   if(address==0x20){if(reg==0)direction=v;if(reg==0xa)latch=v;}
 }
 int endTransmission(bool=true){return live&&address!=absent?0:1;}
 int requestFrom(int a,int n){address=a;idx=0;return live&&address!=absent?n:0;}
 int read(){
  int i=idx++;
  if(address>=0x48&&address<=0x4c){
   uint16_t v=reg==0xf?0x7500:reg==0?temps[address-0x48]:reg>=2&&reg<=3?limits[address-0x48][reg-2]:0;
   return i==0?v>>8:v&255;
  }
  if(address==0x20)return reg==0?direction:reg==0xa?latch:0;
  return reg==0xf?0x6c:(reg==0x1e&&ready?2:0);
 }
};
extern I2C Wire;
