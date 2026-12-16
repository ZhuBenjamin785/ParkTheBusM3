#include <Arduino.h>
#include <Wire.h>
#include "../MainControl/DriveSupervisor.h"
#include "../MainControl/BoardHealth.h"
// First-article fixture firmware only. Disconnect all five motor A/B pairs.
// The five original VM branches must be powered for the common driver-fault interlock.
DriveSupervisor gate;BoardHealth health;
enum Phase{IDLE,QUEUED,POWERUP,FIRING,HOLD};Phase phase=IDLE;
uint32_t requested=0,phaseAt=0,lastTest=0,pollAt=0;bool hadTest=false,ready=false,faultN=false;
char line[32];uint8_t used=0;bool invalid=false;uint8_t latch=0;
bool outputs(uint8_t value){
  value&=3;if(value==latch)return true;
  Wire.beginTransmission(0x20);Wire.write(0x0a);Wire.write(value);if(Wire.endTransmission()!=0)return false;
  Wire.beginTransmission(0x20);Wire.write(0x0a);if(Wire.endTransmission(false)!=0||Wire.requestFrom(0x20,1)!=1||Wire.read()!=value)return false;
  latch=value;return true;
}
void stop(const char*why){phase=IDLE;gate.service(millis(),false);outputs(0);Serial.println(why);}
void command(){
  for(int i=0;i<24&&Serial.available();i++){
    char c=Serial.read();
    if(c=='\r'||c=='\n'){
      if(invalid){stop("Invalid input - OFF");}
      else if(used){line[used]=0;
        if(!strcmp(line,"off"))stop("OFF");
        else if(!strcmp(line,"status"))Serial.printf("phase=%u arm_ready=%d fault_n=%d board_ok=%d pack=%.2fV\n",unsigned(phase),ready,faultN,health.healthy(millis()),analogRead(38)*(3.3f/4095)*(207.f/27));
        else if(!strcmp(line,"test")&&!digitalRead(32)&&phase==IDLE&&(!hadTest||millis()-lastTest>=10000)){
          phase=QUEUED;requested=millis();Serial.println("ONE TEST queued for 5s: close physical ARM then PLAY; motors must be disconnected");
        }else stop("Rejected - OFF");
      }
      used=0;invalid=false;
    }else if(c<32||c>126||used>=sizeof(line)-1)invalid=true;else line[used++]=c;
  }
}
void setup(){
  gate.begin();pinMode(13,OUTPUT);digitalWrite(13,LOW); // fan full speed
  for(int p=7;p<=11;p++){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  analogReadResolution(12);Serial.begin(115200);Wire.begin();Wire.setClock(100000);
  if(!health.begin())Serial.println("Health initialization failed - OFF");
  Serial.println("KICKER BENCH ONLY. No drive or roller PWM. Commands: status, test, off.");
}
void loop(){
  uint32_t now=millis();health.update(now);
  if(now-pollAt>=5){pollAt=now;bool a=false,b=false;bool ok=health.inputPin(3,a)&&health.inputPin(4,b);ready=ok&&a;faultN=ok&&b;}
  float pack=analogRead(38)*(3.3f/4095)*(207.f/27);
  bool okay=health.healthy(now)&&pack>=10.65f&&pack<=12.95f;
  if(phase==IDLE){gate.service(now,false);outputs(0);}
  else if(!digitalRead(32)){
    gate.service(now,false);outputs(0);
    if(phase!=QUEUED)stop("STOP - OFF");
    else if(now-requested>=5000)stop("Queue expired - OFF");
  }else{
    if(!okay){stop("Health/power fault - OFF");}
    else if(phase==QUEUED&&now-requested>=5000){stop("Queue expired - OFF");}
    else if(gate.service(now,okay)){
      if(phase==QUEUED){hadTest=true;lastTest=now;phase=POWERUP;phaseAt=now;if(!outputs(2))stop("I2C write fault - OFF");}
      else if(phase==POWERUP){
        if(now-phaseAt>=500)stop("Rail/ARM timeout - OFF");
        else if(ready&&faultN&&now-phaseAt>=30){if(outputs(3)){phase=FIRING;phaseAt=now;}else stop("I2C write fault - OFF");}
      }else if(!ready||!faultN){stop("Kicker fault - OFF");}
      else if(phase==FIRING&&now-phaseAt>=3){if(outputs(2)){phase=HOLD;phaseAt=now;}else stop("I2C write fault - OFF");}
      else if(phase==HOLD&&now-phaseAt>=80)stop("Test complete - OFF; open ARM and observe STOP");
    }else if(phase!=QUEUED)stop("Drive-permission fault - OFF");
  }
  command();
}
