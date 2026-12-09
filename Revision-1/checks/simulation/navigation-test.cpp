#include <cassert>
#include <cmath>
#include "NavigationSensors.h"
#include "Heading.h"
uint32_t us=0;int pins[64],pwms[64],adc[64];Port Serial,Serial1,Serial4,Serial5,Serial7,Serial8;I2C Wire;
void step(NavigationSensors &n,int ms,bool stopped=true){for(int i=0;i<ms;i++){us+=1000;n.update(millis(),stopped,true);}}
int main(){
 Heading gyro;assert(gyro.fuseMagnetic(.1f));assert(fabs(gyro.yawDegrees()-.1145916)<.0001);assert(!gyro.fuseMagnetic(1));assert(!gyro.fuseMagnetic(NAN));
 NavigationSensors n;assert(!n.compassHealthy(0)&&!n.flowHealthy(0));
 step(n,1000);assert(Wire.address==0); // Optional hardware causes no bus activity at boot.
 Wire.bnoPresent=true;Wire.otosPresent=true;
 n.startCompass();step(n,400);assert(n.compassHealthy(millis()));assert(fabs(n.headingDegrees-90)<.01&&n.fieldMicrotesla==40);
 assert(n.setFusion(true));float yaw;n.holdCompassReference();Wire.bnoHeading=96*16;
 step(n,120,false);assert(n.correction(yaw)&&fabs(yaw-6*.017453293)<.0001);
 Wire.bnoCal=0;step(n,120);assert(!n.compassHealthy(millis()));
 Wire.bnoCal=255;step(n,120);assert(n.compassHealthy(millis()));
 Wire.bnoField=200*16;step(n,120);assert(!n.compassHealthy(millis()));
 Wire.bnoField=40*16;step(n,120);assert(n.compassHealthy(millis()));
 Wire.bnoPresent=false;step(n,120);assert(!n.compassHealthy(millis())&&!n.fuse);
 n.startFlow();step(n,60);assert(n.flowHealthy(millis()));assert(fabs(n.xMetres-1)<.001&&fabs(n.yMetres+.5)<.001&&fabs(n.flowDegrees-90)<.001);
 Wire.otosStatus=2;step(n,30);assert(!n.flowHealthy(millis()));Wire.otosStatus=0;step(n,30);assert(n.flowHealthy(millis()));
 assert(!n.scaleFlow(NAN,1)&&!n.scaleFlow(.5,1));assert(n.scaleFlow(1.01,.99));assert(int8_t(Wire.otosLinear)==10&&int8_t(Wire.otosAngular)==-10);
 assert(n.calibrateFlow());step(n,100);assert(!n.flowHealthy(millis()));Wire.otosCalibration=0;step(n,80);assert(n.flowHealthy(millis()));
 assert(n.zeroFlow()&&Wire.otosReset==1);step(n,30);assert(n.flowHealthy(millis()));
 auto stamp=n.flowAt;us+=260000;assert(!n.flowHealthy(millis())&&n.flowAt==stamp);
 n.startCompass();step(n,25,false);assert(!n.compassHealthy(millis()));
 Wire.otosPresent=false;step(n,50);assert(!n.flowHealthy(millis()));
 return 0;
}
