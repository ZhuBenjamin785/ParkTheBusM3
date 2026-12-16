#include <cassert>
#include <cstdlib>
#include "Dribbler.h"
int main(){
 Dribbler d;d.stop(0,0);assert(d.update(true,0,10,12)==0);assert(!d.configured);
 assert(!d.signs(0,1)&&!d.target(NAN)&&!d.target(0)&&!d.target(1001));
 assert(d.signs(1,1)&&d.target(600));d.stop(0,0);int count=0;
 for(int i=1;i<=200;i++){count+=16;int pwm=d.update(true,count,i*10,12);assert(pwm>=0&&pwm<=96);}
 assert(d.rpm>400&&d.rpm<500&&!d.fault); // 16 counts/10ms = 454.5 rpm, not 113.6 rpm.
 assert(d.update(false,count,2010,12)==0&&d.duty==0);
 d.stop(0,0);for(int i=1;i<=100&&!d.fault;i++)d.update(true,0,i*10,12);assert(d.fault&&d.duty==0);
 d.stop(0,2000);assert(d.fault&&d.update(true,100,2010,12)==0); // A stop never clears a jam.
 Dribbler reverse;assert(reverse.signs(-1,-1));reverse.stop(0,0);
 assert(reverse.update(true,0,10,12)<0);reverse.update(true,-1,20,12);assert(!reverse.fault);
 Dribbler bad;bad.signs(1,1);bad.stop(0,0);assert(bad.update(true,-10,10,12)==0&&bad.fault);
 Dribbler delayed;delayed.signs(1,1);delayed.stop(0,0);assert(delayed.update(true,1,51,12)==0&&delayed.fault);
 Dribbler wrap;wrap.signs(1,1);wrap.stop(INT32_MAX-4,0);wrap.update(true,INT32_MIN+5,10,12);assert(wrap.rpm>0&&!wrap.fault);
 Dribbler partial;partial.signs(1,1);partial.stop(0,0);int slow=0;for(int i=1;i<=150&&!partial.fault;i++){slow+=2;partial.update(true,slow,i*10,12);}assert(partial.fault); // Pulses continue but speed stays below half target.
 Dribbler low;low.signs(1,1);low.stop(0,0);assert(low.update(true,0,10,9)==0&&low.fault);
}
