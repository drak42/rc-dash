// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// The optional sensors and the speaker on the ESP32. Pins come from board.h; without a pin nothing here runs.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <driver/i2s.h>
#include "dash.h"
#include "motion.h"
#include "gps.h"
#include "share.h"
#ifndef IMU_TURN      // degrees the sensor's X arrow is turned from straight ahead, anticlockwise seen from above: 0, 90, 180 or 270
#define IMU_TURN 0
#endif
#ifndef BAT_RATIO     // (R1+R2)/R2, 100k and 10k give 11. Fine-tune it with a multimeter
#define BAT_RATIO 11.0f
#endif
#ifndef BAT_CELLS     // 0 = work it out from the voltage at switch-on
#define BAT_CELLS 0
#endif
#ifndef WHEEL_MM      // how far the car rolls between two pulses
#define WHEEL_MM 314
#endif
namespace ex{
static Preferences store; static volatile bool wantLevel=false,found=false;
struct Move{float p,r,x,y,peak,air;uint32_t t;}; static Move mv; static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
// ---- motion: LSM6DS3, LSM6DS3TR-C, LSM6DSO, LSM6DSOX, MPU6050, MPU6500 or MPU9250, found by itself
static int adr=0;static bool lsm=false;
static bool wr(int r,int v){Wire.beginTransmission(adr);Wire.write(r);Wire.write(v);return Wire.endTransmission()==0;}
static bool rd(int r,uint8_t*d,int n){Wire.beginTransmission(adr);Wire.write(r);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom(adr,n)!=n)return false;for(int i=0;i<n;i++)d[i]=Wire.read();return true;}
static bool find(){ uint8_t id;
  for(int a:{0x6A,0x6B}){adr=a;if(rd(0x0F,&id,1)&&(id==0x69||id==0x6A||id==0x6C)){lsm=true;return wr(0x12,0x44)&&wr(0x10,0x54)&&wr(0x11,0x5C);}}   // 208 Hz, 16 g, 2000 degrees a second
  for(int a:{0x68,0x69}){adr=a;if(rd(0x75,&id,1)&&(id==0x68||id==0x70||id==0x71)){lsm=false;if(!wr(0x6B,1))return false;delay(50);if(id!=0x68)wr(0x1D,3);return wr(0x1A,3)&&wr(0x19,4)&&wr(0x1B,0x18)&&wr(0x1C,0x18);}}
  return false;}
static void moveTask(void*){ static Motion m;float u[3]={0,0,1};if(store.getBytesLength("level")==sizeof u)store.getBytes("level",u,sizeof u);m.mount(u[0],u[1],u[2],IMU_TURN);
  Wire.begin(PIN_IMU_SDA,PIN_IMU_SCL,400000);Wire.setTimeOut(20);int bad=0;uint32_t last=micros();
  for(;;){ if(!found){if(find()){found=true;bad=0;last=micros();Serial.printf("motion sensor at 0x%02X\n",adr);}else{vTaskDelay(pdMS_TO_TICKS(2000));continue;}}
    uint8_t d[14];int16_t v[6];if(rd(lsm?0x22:0x3B,d,lsm?12:14)){bad=0;uint32_t n=micros();float dt=(n-last)*1e-6f;last=n;
      if(lsm){for(int i=0;i<6;i++)v[i]=(int16_t)(d[i*2]|d[i*2+1]<<8);const float A=.000488f,G=.07f;m.add(v[3]*A,v[4]*A,v[5]*A,v[0]*G,v[1]*G,v[2]*G,dt);}
      else{for(int i=0;i<6;i++){int k=i<3?i*2:i*2+2;v[i]=(int16_t)(d[k]<<8|d[k+1]);}const float A=1/2048.f,G=1/16.4f;m.add(v[0]*A,v[1]*A,v[2]*A,v[3]*G,v[4]*G,v[5]*G,dt);}
      if(wantLevel){wantLevel=false;m.level(u);m.takePeak();store.putBytes("level",u,sizeof u);}
      float pk=m.takePeak(),ar=m.takeAir();taskENTER_CRITICAL(&mux);mv={m.pitch,m.roll,m.gx,m.gy,fmaxf(mv.peak,pk),fmaxf(mv.air,ar),millis()};taskEXIT_CRITICAL(&mux);
    }else if(++bad>20){found=false;Serial.println("motion sensor lost");} vTaskDelay(pdMS_TO_TICKS(5)); } }
// ---- speaker: one pin into an analogue amplifier (PAM8302), or three into an I2S amplifier (MAX98357A)
static Sound*snd;
static void soundTask(void*){ static int16_t mono[128],st[256];for(;;){snd->render(mono,128);for(int i=0;i<128;i++)st[i*2]=st[i*2+1]=mono[i];size_t w;i2s_write(I2S_NUM_0,st,sizeof st,&w,portMAX_DELAY);} }
static void soundBegin(){ const bool pdm=PIN_SPK_BCLK<0; i2s_config_t c={};c.mode=(i2s_mode_t)(I2S_MODE_MASTER|I2S_MODE_TX|(pdm?I2S_MODE_PDM:0));c.sample_rate=Sound::RATE;c.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT;c.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;c.communication_format=I2S_COMM_FORMAT_STAND_I2S;c.dma_buf_count=HAS_RUNS?8:4;c.dma_buf_len=128;c.tx_desc_auto_clear=true;
  if(i2s_driver_install(I2S_NUM_0,&c,0,nullptr)!=ESP_OK){Serial.println("no sound: driver");return;} i2s_pin_config_t p={};p.mck_io_num=I2S_PIN_NO_CHANGE;p.bck_io_num=pdm?I2S_PIN_NO_CHANGE:PIN_SPK_BCLK;p.ws_io_num=pdm?I2S_PIN_NO_CHANGE:PIN_SPK_LRC;p.data_out_num=PIN_SPK;p.data_in_num=I2S_PIN_NO_CHANGE;
  if(i2s_set_pin(I2S_NUM_0,&p)!=ESP_OK){Serial.println("no sound: pins");return;} xTaskCreate(soundTask,"sound",3072,nullptr,3,nullptr); }
// ---- wheel
static volatile uint32_t wLast=0,wGap=0;
static void IRAM_ATTR wheelIsr(){uint32_t t=micros(),g=t-wLast;if(g>1000){wGap=g;wLast=t;}}
static Gps gps;
static void colours(Dash&d){store.begin("extras");if(store.getBytesLength("own")==sizeof d.own&&store.getBytes("own",d.own,sizeof d.own)==sizeof d.own)d.hasOwn=true;d.setTheme(store.getInt("theme",0));} // before the first picture
static void begin(Dash&d){ snd=&d.snd;d.cells=BAT_CELLS;d.volume=store.getInt("vol",70);d.engine=store.getBool("engine",true);d.keepRuns=store.getBool("runs",true);
#if HAS_RUNS
  if(!runs::begin())Serial.println("runs: storage problem");else Serial.printf("runs: %d saved\n",runs::saved);
#endif

  d.fitted=PIN_IMU_SDA>=0||PIN_GPS>=0||PIN_BAT>=0||PIN_WHEEL>=0;
  if(PIN_IMU_SDA>=0)xTaskCreate(moveTask,"motion",4096,nullptr,4,nullptr); if(PIN_SPK>=0)soundBegin();
  if(PIN_GPS>=0){Serial1.setRxBufferSize(1024);Serial1.begin(38400,SERIAL_8N1,PIN_GPS,-1);} if(PIN_BAT>=0)analogReadMilliVolts(PIN_BAT); if(PIN_WHEEL>=0){pinMode(PIN_WHEEL,INPUT_PULLUP);attachInterrupt(digitalPinToInterrupt(PIN_WHEEL),wheelIsr,FALLING);} }
static void poll(Dash&d,uint32_t now){
  if(PIN_IMU_SDA>=0){taskENTER_CRITICAL(&mux);Move m=mv;mv.peak=mv.air=0;taskEXIT_CRITICAL(&mux);if(found&&m.t&&millis()-m.t<200)d.setMotion(m.p,m.r,m.x,m.y,m.peak,m.air);}
  if(PIN_GPS>=0){ static const uint32_t BD[]={38400,9600,115200};static int bi=0;static uint32_t seen=0,tb=0;if(gps.good!=seen){if(!seen)Serial.printf("GPS talks at %u\n",(unsigned)BD[bi]);seen=gps.good;tb=now;}
    if(now-tb>(seen?15000u:2500u)){tb=now;bi=(bi+1)%3;Serial1.updateBaudRate(BD[bi]);} // modules differ, so try the usual speeds
    for(int i=0;i<600&&Serial1.available();i++)if(gps.feed((char)Serial1.read())){d.setGps(gps.lat,gps.lon,gps.kph,gps.hdg);
#if HAS_RUNS
      runs::fix(d,gps.utc,gps.lat,gps.lon,gps.kph,gps.ele,gps.sats);
#endif
#ifdef GPS_TZ  // clock from the satellites, for example '-DGPS_TZ="NZST-12NZDT,M9.5.0,M4.1.0/3"'
      if(!d.ph.link&&gps.utc){setenv("TZ",GPS_TZ,1);tzset();time_t t=(time_t)gps.utc;struct tm l;localtime_r(&t,&l);d.ph.hh=l.tm_hour;d.ph.mm=l.tm_min;d.ph.tsync=now-l.tm_sec*1000;}
#endif
    } }
#if HAS_RUNS
  runs::poll(d,now);
#endif
  if(PIN_BAT>=0){static uint32_t t=0;if(now-t>200){t=now;uint32_t s=0;for(int i=0;i<8;i++)s+=analogReadMilliVolts(PIN_BAT);d.setBattery(s/8000.f*BAT_RATIO);}}
  if(PIN_WHEEL>=0){noInterrupts();uint32_t g=wGap,l=wLast;interrupts();uint32_t q=micros()-l;if(q>g)g=q;d.setWheel(!l||g>1500000?0:WHEEL_MM*3600.f/g);}
  static int vol=-1;static bool en=true,kr=true;static uint32_t tv=0;if(vol<0){vol=d.volume;en=d.engine;kr=d.keepRuns;}if((vol!=d.volume||en!=d.engine||kr!=d.keepRuns)&&now-tv>2000){tv=now;vol=d.volume;en=d.engine;kr=d.keepRuns;store.putInt("vol",vol);store.putBool("engine",en);store.putBool("runs",kr);}
  static int col=-1,ed=0;static uint32_t tc=0;if(col<0){col=d.theme();ed=d.ownEdits;tc=now;}if((col!=d.theme()||ed!=d.ownEdits)&&now-tc>2000){tc=now;if(ed!=d.ownEdits){ed=d.ownEdits;store.putBytes("own",d.own,sizeof d.own);}col=d.theme();store.putInt("theme",col);} }
}
