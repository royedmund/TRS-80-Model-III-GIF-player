// GIFMUSIC v0.1 — original light piano soundtrack for Yamaha EMT-10.
// Classic Nano: D10 input from MAX3232, D1 MIDI OUT, D11 unused.
// Dedicated firmware: F4 = begin/resume next phrase, F5 = silence.
// Never sends these private commands to MIDI. No MIDI input passthrough.
#include <SoftwareSerial.h>
#include <avr/pgmspace.h>
SoftwareSerial trs(10,11);
constexpr uint32_t STEP_MS=417; // eighth note, approx 72 BPM
constexpr uint32_t WATCHDOG_MS=50000;
// Eight-bar original composition: Cmaj7, Em7, Am7, Fmaj7, Dm7, G6, Fmaj7, C6.
const uint8_t score[8][9] PROGMEM={
 {48,60,64,67,71,76,74,72,67},
 {52,59,64,67,74,76,79,76,71},
 {45,57,60,64,67,72,76,74,69},
 {53,60,65,69,72,77,76,72,69},
 {50,57,62,65,69,74,72,69,65},
 {43,59,62,67,69,71,74,76,74},
 {53,60,65,69,72,76,77,76,72},
 {48,60,64,67,69,72,76,74,72}
};
const uint8_t velocity[8]={49,41,45,44,51,42,46,40};
bool active=false;
uint8_t bar=0,step=0,bass=255,treble=255;
uint32_t nextStep=0,started=0;
void msg(uint8_t status,uint8_t a,uint8_t b){Serial.write(status);Serial.write(a);Serial.write(b);}
void off(uint8_t &n){if(n!=255){msg(0x80,n,0);n=255;}}
void stopMusic(){
 off(treble);off(bass);msg(0xb0,64,0);msg(0xb0,123,0);
 if(active && step)bar=(bar+1)%8;
 active=false;step=0;digitalWrite(LED_BUILTIN,LOW);
}
void startMusic(uint32_t now){
 stopMusic();Serial.write((uint8_t)0xc0);Serial.write((uint8_t)0); // native Piano 1
 active=true;started=now;nextStep=now;digitalWrite(LED_BUILTIN,HIGH);
}
void playStep(){
 off(treble);
 if(step==0){off(bass);bass=pgm_read_byte(&score[bar][0]);msg(0x90,bass,43);}
 treble=pgm_read_byte(&score[bar][step+1]);msg(0x90,treble,velocity[step]);
 if(++step==8){step=0;bar=(bar+1)%8;}
}
void setup(){pinMode(LED_BUILTIN,OUTPUT);digitalWrite(LED_BUILTIN,LOW);Serial.begin(31250,SERIAL_8N1);trs.begin(9600);}
void loop(){
 if(trs.overflow())stopMusic();
 while(trs.available()){int b=trs.read();if(b==0xf4)startMusic(millis());else if(b==0xf5)stopMusic();}
 uint32_t now=millis();
 if(active && (uint32_t)(now-started)>=WATCHDOG_MS)stopMusic();
 if(active && (int32_t)(now-nextStep)>=0){playStep();nextStep+=STEP_MS; if((int32_t)(now-nextStep)>=0)nextStep=now+STEP_MS;}
}
