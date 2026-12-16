#include <cassert>
#include "../../firmware/KickerBench/KickerBench.ino"
uint32_t us=0;int pins[64],pwms[64],adc[64];Port Serial,Serial1,Serial4,Serial5,Serial7,Serial8;I2C Wire;
void ticks(int n){for(int i=0;i<n;i++){us+=1000;loop();for(int p=2;p<=11;p++)assert(pwms[p]==0);}}
void cmd(const char*s){for(;*s;s++)Serial.in.push_back(*s);Serial.in.push_back('\n');ticks(2);}
void stopAndWait(){pins[32]=0;cmd("off");ticks(10010);}
int main(){
 pins[41]=1;adc[38]=1942;setup();ticks(160);assert(health.healthy(millis()));assert(latch==0&&!pins[33]);
 cmd("test");assert(phase==QUEUED);pins[32]=1;ticks(4);assert(phase==POWERUP&&Wire.latch==2);
 Wire.gpio=(1<<3)|(1<<4);bool fired=false;
 for(int i=0;i<150;i++){ticks(1);fired|=Wire.latch==3;}
 assert(fired&&phase==IDLE&&Wire.latch==0&&!pins[33]);
 pins[32]=0;cmd("test");assert(phase==IDLE); // Ten-second software cooldown.
 stopAndWait();cmd("test");pins[32]=1;ticks(8);Wire.gpio=0;ticks(510);assert(phase==IDLE&&Wire.latch==0&&!pins[33]);
 stopAndWait();Wire.gpio=24;cmd("test");pins[32]=1;ticks(40);assert(phase==FIRING||phase==HOLD);
 pins[32]=0;ticks(1);assert(phase==IDLE&&Wire.latch==0&&!pins[33]);
 stopAndWait();cmd("test");pins[32]=1;ticks(40);us+=6000;loop();assert(phase==IDLE&&!pins[33]);
 stopAndWait();cmd("test");pins[32]=1;ticks(40);Wire.live=false;ticks(7);assert(phase==IDLE&&!pins[33]);Wire.live=true;
 stopAndWait();assert(health.begin());ticks(150);cmd("test");pins[32]=1;ticks(40);Wire.gpio=8;ticks(6);assert(phase==IDLE&&!pins[33]);
 stopAndWait();Wire.gpio=24;cmd("test");pins[32]=1;ticks(40);adc[38]=0;ticks(1);assert(phase==IDLE&&!pins[33]);adc[38]=1942;
 stopAndWait();cmd("test");ticks(5010);assert(phase==IDLE&&!pins[33]);
 stopAndWait();cmd("test");pins[32]=1;ticks(40);for(int i=0;i<80;i++)Serial.in.push_back('x');Serial.in.push_back('\n');ticks(5);assert(phase==IDLE&&!pins[33]);
}
