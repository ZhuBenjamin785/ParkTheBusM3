#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
// Optional BNO055 (0x28) and SparkFun OTOS (0x17). One bounded I2C operation
// per scheduled step. Disabled at boot; they never supply drive permission.
class NavigationSensors {
 uint8_t cs=0,fs=0;uint16_t compassWait=20;uint32_t ct=0,ft=0,calStarted=0;
 uint8_t headingRaw[6]={},fieldRaw[6]={};bool compassGood=false,flowGood=false;
 bool sample=false,anchored=false;float reference=0;
 bool rd(uint8_t a,uint8_t reg,uint8_t *p,uint8_t n){
  Wire.beginTransmission(a);Wire.write(reg);
  if(Wire.endTransmission(false)||Wire.requestFrom(a,n)!=n)return false;
  for(uint8_t i=0;i<n;i++)p[i]=Wire.read();return true;
 }
 bool wr(uint8_t a,uint8_t reg,uint8_t v){Wire.beginTransmission(a);Wire.write(reg);Wire.write(v);return Wire.endTransmission()==0;}
 static int16_t le(const uint8_t *p){return int16_t(uint16_t(p[0])|(uint16_t(p[1])<<8));}
 public:
 float headingDegrees=0,fieldMicrotesla=0,xMetres=0,yMetres=0,flowDegrees=0;
 uint8_t calibration=0,flowStatus=255;int compassSign=1;bool fuse=false;
 uint32_t compassAt=0,flowAt=0;
 void startCompass(){cs=1;ct=millis();compassGood=sample=anchored=fuse=false;}
 void stopCompass(){cs=0;compassGood=sample=anchored=fuse=false;}
 void startFlow(){fs=1;ft=millis();flowGood=false;}
 void stopFlow(){fs=0;flowGood=false;}
 bool compassHealthy(uint32_t now)const{return compassGood&&now-compassAt<350;}
 bool flowHealthy(uint32_t now)const{return flowGood&&now-flowAt<250;}
 void holdCompassReference(){if(compassHealthy(millis())){reference=compassSign*headingDegrees;anchored=true;}}
 bool setFusion(bool on){if(on&&!compassHealthy(millis()))return false;fuse=on;holdCompassReference();return true;}
 bool correction(float &radians){
  if(!sample)return false;sample=false;
  if(!fuse||!anchored||!compassHealthy(millis()))return false;
  radians=remainderf((compassSign*headingDegrees-reference)*.017453293f,6.2831853f);return true;
 }
 bool calibrateFlow(){if(fs!=2)return false;if(!wr(0x17,6,255)){stopFlow();return false;}fs=3;calStarted=millis();flowGood=false;return true;}
 bool zeroFlow(){if(fs!=2)return false;flowGood=false;return wr(0x17,7,1);}
 bool scaleFlow(float linear,float angular){
  if(fs!=2||!isfinite(linear)||!isfinite(angular)||linear<.872f||linear>1.127f||angular<.872f||angular>1.127f)return false;
  int a=lroundf((linear-1)*1000),b=lroundf((angular-1)*1000);
  return wr(0x17,4,uint8_t(int8_t(a)))&&wr(0x17,5,uint8_t(int8_t(b)));
 }
 void update(uint32_t now,bool stopped,bool busAvailable){
  if(stopped)holdCompassReference();
  if(!busAvailable)return;
  uint8_t p[8];
  // Initialisation/calibration cannot continue after PLAY. Existing gyro motion
  // remains authoritative; a new STOP and explicit start are needed after failure.
  if((cs>0&&cs<7||fs==3)&&!stopped){stopCompass();if(fs==3)stopFlow();return;}
  if(cs&&now-ct>=compassWait){
   ct=now;compassWait=20;bool ok=true;
   switch(cs){
    case 1:ok=rd(0x28,0,p,1)&&p[0]==0xa0;if(ok)cs=2;break;
    case 2:ok=wr(0x28,7,0);if(ok)cs=3;break;
    case 3:ok=wr(0x28,0x3d,0);if(ok){cs=4;compassWait=30;}break; // 30 ms in CONFIG
    case 4:ok=wr(0x28,0x3e,0);if(ok)cs=5;break;
    case 5:ok=wr(0x28,0x3b,0);if(ok)cs=6;break;
    case 6:ok=wr(0x28,0x3d,0x0c);if(ok)cs=7;break;
    case 7:ok=rd(0x28,0x39,p,5)&&p[0]==5&&p[1]==0&&p[2]==0&&p[4]==0x0c;if(ok)cs=8;break;
    case 8:ok=rd(0x28,0x1a,headingRaw,6);if(ok)cs=9;break;
    case 9:ok=rd(0x28,0x0e,fieldRaw,6);if(ok)cs=10;break;
    case 10:
     ok=rd(0x28,0x35,p,1);
     if(ok){
      calibration=p[0];headingDegrees=uint16_t(le(headingRaw))/16.f;
      float mx=le(fieldRaw)/16.f,my=le(fieldRaw+2)/16.f,mz=le(fieldRaw+4)/16.f;
      fieldMicrotesla=sqrtf(mx*mx+my*my+mz*mz);
      compassGood=headingDegrees<360 && abs(le(headingRaw+2))<30*16 && abs(le(headingRaw+4))<30*16 &&
       (calibration>>6)>=2 && ((calibration>>4)&3)>=2 && ((calibration>>2)&3)>=2 && (calibration&3)==3 && fieldMicrotesla>=15&&fieldMicrotesla<=85;
      compassAt=now;sample=compassGood;cs=7;
      if(stopped)holdCompassReference();
     }break;
   }
   if(!ok)stopCompass();return;
  }
  if(fs&&now-ft>=20){
   ft=now;bool ok=true;
   if(fs==1){ok=rd(0x17,0,p,1)&&p[0]==0x5f;if(ok)fs=2;}
   else if(fs==3){ok=rd(0x17,6,p,1);if(ok&&p[0]==0)fs=2;else if(now-calStarted>2000)ok=false;}
   else{
    ok=rd(0x17,0x1f,p,7);
    if(ok){flowStatus=p[0];flowGood=(flowStatus&0xc3)==0;xMetres=le(p+1)*(10.f/32768);yMetres=le(p+3)*(10.f/32768);flowDegrees=le(p+5)*(180.f/32768);flowAt=now;}
   }
   if(!ok)stopFlow();
  }
 }
};
