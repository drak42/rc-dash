// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Checks the optional sensors and the sound with made-up readings.
#include "../src/dash.h"
#include "../src/motion.h"
#include "../src/gps.h"
#include <stdio.h>
#include <initializer_list>
static int fails=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);fails++;}}while(0)
static bool near(double a,double b,double e){if(fabs(a-b)<=e)return true;printf("  %.3f, wanted %.3f\n",a,b);return false;}
static uint16_t B[240*135];
static void nmea(Gps&g,const char*s,int&got,bool spoil=false){uint8_t x=0;for(const char*p=s+1;*p;p++)x^=(uint8_t)*p;char b[140];snprintf(b,sizeof b,"%s*%02X\r\n",s,(unsigned)(spoil?x^1:x));for(char*p=b;*p;p++)got+=g.feed(*p);}
int main(){
  const float D=.0174533f; auto rest=[](Motion&m,float x,float y,float z,float s,float wx=0,float wy=0,float wz=0){for(int i=0;i<s*200;i++)m.add(x,y,z,wx,wy,wz,.005f);};
  {Motion m;rest(m,sinf(20*D),0,cosf(20*D),2);CHECK(near(m.pitch,20,.3));CHECK(near(m.roll,0,.3));CHECK(near(m.gx,0,.02));}          // nose up
  {Motion m;rest(m,0,sinf(30*D),cosf(30*D),2);CHECK(near(m.roll,30,.3));rest(m,0,0,-1,6);CHECK(near(fabsf(m.roll),180,2));}               // right side down, then on its roof
  {Motion m;rest(m,0,0,1,8,4,-6,3);CHECK(near(m.pitch,0,.5)&&near(m.roll,0,.5));float mx=0;for(int i=0;i<200;i++){m.add(0,sinf(45*D*i/200),cosf(45*D*i/200),4+45,-6,3,.005f);mx=fmaxf(mx,fabsf(m.pitch));}CHECK(near(m.roll,45,1.5));CHECK(mx<1);} // gyro with an error, then a real roll
  {Motion m;rest(m,0,0,1,3);rest(m,.5f,0,1,1);CHECK(near(m.gx,.5,.08));CHECK(fabsf(m.pitch)<6);rest(m,0,.4f,1,.5f);CHECK(m.gy>.25f);}        // hard push must read as g, not as a hill
  {Motion m;rest(m,0,0,1,2);m.takePeak();rest(m,0,0,.02f,.6f);rest(m,0,0,4,.03f);CHECK(near(m.takeAir(),.6,.05));CHECK(m.takePeak()>2.5f);CHECK(m.takeAir()==0);} // a jump
  {Motion m;float u[3];m.mount(0,0,1,90);rest(m,0,-sinf(20*D),cosf(20*D),2);CHECK(near(m.pitch,20,.4));m.mount(0,0,1,0);rest(m,.17f,.05f,.98f,2);m.level(u);rest(m,.17f,.05f,.98f,2);CHECK(near(m.pitch,0,.3)&&near(m.roll,0,.3));
   m.mount(0,0,-1,0);rest(m,sinf(15*D),0,-cosf(15*D),2);CHECK(near(m.pitch,15,.4));rest(m,0,-sinf(15*D),-cosf(15*D),4);CHECK(near(m.roll,15,.6));m.add(NAN,0,0,0,0,0,.005f);CHECK(isfinite(m.roll));} // turned, tilted and upside-down mounting
  Gps g;int got=0;nmea(g,"$GNRMC,013005.00,A,3650.9100,S,17445.8000,E,10.0,090.0,291226,,,A",got);CHECK(got==1&&near(g.lat,-36.8485,1e-5)&&near(g.lon,174.763333,1e-5)&&near(g.kph,18.52,.01)&&g.hdg==90);CHECK(g.utc==1798507805);
  nmea(g,"$GPGGA,013005.00,3650.91,S,17445.80,E,1,11,0.9,20.0,M,,M,,",got);CHECK(g.sats==11);nmea(g,"$GPRMC,013006,A,0000.0,N,00000.0,W,1,,291226,,",got,true);CHECK(got==1);nmea(g,"$GPRMC,013006,V,,,,,,,291226,,",got);CHECK(got==1&&!g.fix);
  srand(5);for(int i=0;i<300000;i++)g.feed("$GPRMCA*,.0123456789\n"[rand()%21]);for(int i=0;i<300000;i++)g.feed((char)rand());
  {Dash*d=new Dash;d->begin(B,240,135);uint32_t t=1000;d->fitted=true;auto run=[&](int ms){for(int i=0;i<ms;i+=40)d->frame(t+=40);};auto feed=[&](const char*x){d->feed(x,(int)strlen(x));};run(6000);
   CHECK(d->snd.rpm==0);d->setGps(-36.8485,174.7633,20,90);run(80);CHECK(d->ph.fix&&near(d->ph.x,0,.01));d->setGps(-36.8475,174.7633,20,0);CHECK(near(d->ph.y,111.2,.3));CHECK(d->snd.rpm>0);
   feed("O:-36.8495,174.7633\nG:5000,5000,99,0\n");d->setGps(-36.8475,174.7633,20,0);CHECK(near(d->ph.y,222.4,.5));CHECK(near(d->ph.kph,20,.01));d->setLink(true);d->setLink(false);CHECK(d->ph.fix);run(6000);CHECK(!d->ph.fix); // the car's own GPS wins over the phone's, and is dropped when it goes quiet
   feed("A:35\nE:0\n");CHECK(d->volume==35&&!d->engine);for(int i=0;i<400;i++){d->setBattery(9.7f);d->setWheel(12);d->setMotion(0,95,0,0,1.2f);run(40);}CHECK(near(d->snd.vol,.35,.001)&&d->snd.rpm==0);d->go(V_CAR);run(80);d->go(V_TRAIL);run(80);}
  {Sound s;static int16_t o[16000];auto rms=[&]{double q=0;int m=0;for(int16_t v:o){q+=(double)v*v;m=abs(v)>m?abs(v):m;}CHECK(m<32001);return sqrt(q/16000);};s.render(o,16000);CHECK(rms()==0);s.vol=1;for(float r:{750.f,2500.f,5000.f}){s.rpm=r;s.load=r/5000;s.render(o,16000);s.render(o,16000);double q=rms();printf("engine %4.0f rpm loudness %.0f\n",r,q);CHECK(q>1200);}s.rpm=0;s.render(o,16000);s.render(o,16000);CHECK(rms()<30);for(int k=1;k<S_COUNT;k++){s.play(k);s.render(o,16000);CHECK(rms()>200);s.render(o,16000);}s.play(99);s.render(o,16000);}
  printf(fails?"%d sensor checks failed\n":"sensor and sound checks passed\n",fails);return fails!=0;}
