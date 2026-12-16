#pragma once
#include "Arduino.h"
struct I2C{
 int reg=0,idx=0,count=0,address=0;bool ready=true,live=true;
 uint16_t limits[5][2]={{}},temps[5]={6400,6400,6400,6400,6400};
 bool bnoPresent=false,otosPresent=false;int bnoHeading=90*16,bnoField=40*16,bnoCal=255;uint8_t bnoMode=0,bnoUnits=0;
 uint8_t otosStatus=0,otosCalibration=0,otosLinear=0,otosAngular=0,otosReset=0;
 bool specialAbsent(int a){return a==0x28&&!bnoPresent||a==0x17&&!otosPresent;}
 int absent=-1;uint8_t direction=255,latch=0,gpio=0;
 void begin(){}void setClock(int){}
 void beginTransmission(int a){address=a;count=0;}
 void write(int v){
   if(count++==0){reg=v;return;}
  if(address>=0x48&&address<=0x4c&&reg>=2&&reg<=3){
     auto &x=limits[address-0x48][reg-2];if(count==2)x=v<<8;else x|=v;
   }
   if(address==0x28){if(reg==0x3d)bnoMode=v;if(reg==0x3b)bnoUnits=v;}
   if(address==0x17){if(reg==6)otosCalibration=v;if(reg==4)otosLinear=v;if(reg==5)otosAngular=v;if(reg==7)otosReset=v;}
   if(address==0x20){if(reg==0)direction=v;if(reg==0xa)latch=v;}
 }
 int endTransmission(bool=true){return live&&address!=absent&&!specialAbsent(address)?0:1;}
 int requestFrom(int a,int n){address=a;idx=0;return live&&address!=absent&&!specialAbsent(address)?n:0;}
 int read(){
  int i=idx++;
   if(address==0x28){
   if(reg==0)return 0xa0;
   if(reg==0x39){uint8_t d[]={5,0,bnoUnits,0,bnoMode};return d[i];}
   if(reg==0x35)return bnoCal;
   int v=reg==0x1a?(i<2?bnoHeading:0):reg==0xe?(i<2?bnoField:0):0;
   return i%2?v>>8:v&255;
  }
  if(address==0x17){
   if(reg==0)return 0x5f;if(reg==6)return otosCalibration;
   if(reg==0x1f){if(i==0)return otosStatus;int j=i-1;int16_t pose[]={3277,-1638,16384};int v=pose[j/2];return j%2?(v>>8)&255:v&255;}
  }
  if(address>=0x48&&address<=0x4c){
   uint16_t v=reg==0xf?0x7500:reg==0?temps[address-0x48]:reg>=2&&reg<=3?limits[address-0x48][reg-2]:0;
   return i==0?v>>8:v&255;
  }
  if(address==0x20)return reg==0?direction:reg==0xa?latch:reg==9?gpio:0;
  return reg==0xf?0x6c:(reg==0x1e&&ready?2:0);
 }
};
extern I2C Wire;
