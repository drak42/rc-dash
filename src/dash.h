// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// RC dash: an instrument panel for a small car, with a map, music and gauges. Portable, no Arduino code.
#pragma once
#include "gfx.h"
#include "sound.h"
#include "theme.h"
enum View{V_BOOT,V_HOME,V_NAV,V_MUSIC,V_CAR,V_TRAIL,V_RUN,V_COUNT,V_SHARE};
struct Seg{int16_t x0,y0,x1,y1;uint8_t cls;};               // metres, y = north. cls 0 lane, 1 street, 2 main road
struct Phone{ bool link=false,fix=false; int hh=-1,mm=0; uint32_t tsync=0; int batt=-1; float x=0,y=0,kph=0,hdg=0; uint32_t tfix=0;
  char title[48]="",artist[40]="",street[40]=""; bool playing=false; float pos=0,dur=0; uint32_t tmusic=0; int limit=0;
  bool nav=false; int ndir=0; char ndist[12]="",ninstr[48]="",neta[12]=""; uint32_t tnav=0; }; // real directions from the phone
enum RunState{R_NONE,R_GPS,R_READY,R_ON,R_FULL,R_OFF,R_BAD};   // no recorder, waiting for GPS, waiting for the car to move, recording, storage full, switched off, storage broken
struct Run{ int state=R_NONE; float m=0,top=0; uint32_t secs=0; int saved=0,used=0; bool lost=false; }; // metres, km/h, runs kept, percent of the space used
struct Pal{Col back,box,bar,text,soft,main,two,three,land,road;}; // the theme in use, as screen colours
class Dash{
public:
  void begin(uint16_t*buf,int w,int h);
  void frame(uint32_t ms){tick(ms);draw(buf_,0,c.H);} // move on and draw everything
  void tick(uint32_t ms);                  // move on without drawing
  void draw(uint16_t*buf,int y0,int y1);   // draw rows y0..y1 only, for boards short of memory
  void next(); void home(); void go(int v);// buttons
  int view()const{return v_;}
  void feed(const char*data,int n);        // bytes from the phone, lines end with \n
  void setLink(bool on);
  void setThrottle(float t){thr_=t;hasThr_=true;tthr_=now_;} // -1..1 from the receiver, optional
  // extras on the car, all optional. A value that stops coming is dropped again.
  void setMotion(float pitch,float roll,float gx,float gy,float peak=0,float air=0); // degrees and g, see motion.h
  void setGps(double lat,double lon,float kph,float hdg);  // hdg -1 = unknown
  void setWheel(float kph); void setBattery(float volts); void levelled();
  void setRun(const Run&r); // the recorder in the car, see track.h
  void share(const char*net,const char*pass,int step,const uint8_t*qr,int n); // the get-your-runs screen. qr = n x n bytes, 1 = dark
  float volts()const{return hasBat_?volts_:0;} bool tilt(float&p,float&r)const{p=pit_;r=rol_;return hasMot_;} bool hasRun()const{return run_.state!=R_NONE;} const Run&run()const{return run_;}
  void setTheme(int i); void setOwn(const uint32_t*c); void nextTheme(); int theme()const{return theme_;} // colours, see theme.h
  uint32_t own[NCOL]={}; bool hasOwn=false; int ownEdits=0; // the owner's colours, message P:
  bool keepRuns=true;      // record runs, message K:
  bool fitted=false;       // real sensors: never invent a reading, show -- instead
  bool demoSound=false;    // engine and turn tones for the made-up drive, for the simulator
  int cells=0,volume=70; bool engine=true; Sound snd;
  bool night=false,autoNight=true;
  Phone ph;
private:
  Pal th={}; int theme_=0; Canvas c; uint32_t now_=0,last_=0,tview_=0,tnote_=0; int v_=V_BOOT,prev_=V_NAV; float dt_=0;
  char line_[256]; int ln_=0; char nt_[32]="",nb_[64]=""; bool note_=false;
  static const int MAXS=420,MAXR=160,MAXT=16;
  Seg demo_[220],real_[MAXS]; int nd_=0,nr_=0; bool useReal_=false,loading_=false;
  P2 rt_[MAXR]; float rs_[MAXR]; int nrt_=0; struct Turn{float s;int dir;const char*name;}; Turn tn_[MAXT]; int nt2_=0; const char*first_="";
  float s_=0,kph_=0,thr_=0; bool hasThr_=false; uint32_t tthr_=0,tarr_=0; float cx_=0,cy_=0,ch_=0; // car
  float pit_=0,rol_=0,gx_=0,gy_=0,maxP_=0,maxR_=0,maxG_=0,top_=0,odo_=0,wh_=0,volts_=0,rpm_=750,pk_=0,ph_=0,over_=0,lowT_=0; int cell_=0,beep_=-1; double ola_=0,olo_=0;
  bool hasMot_=false,hasWh_=false,hasBat_=false,hasGps_=false,org_=false,rolled_=false,low_=false,spd_=false; uint32_t tmot_=0,twh_=0,tbat_=0,tgps_=0;
  void say(const char*t,const char*b,int tone); void sensors(); bool speedKnown()const{return !fitted||hasWh_||hasThr_||freeDrive();} void volt(char*o,int n)const; void kmh(char*o,int n)const;
  Run run_; static const int MAXL=96; P2 tl_[MAXL]; int ntl_=0; float tstep_=2; const char*net_="",*pass_=""; int step_=0,qn_=0; const uint8_t*qr_=nullptr; // the line driven so far
  bool shown(int v)const{return v!=V_RUN||run_.state!=R_NONE||!fitted;} void trace(); void runV(); void shareV();
  void trail(); void num(float x,float y,int v,float s,Col k); void truck(float x,float y,float z,float a,bool side);
  float sn_=0,cs_=1,hz_=0,F_=0,hc_=0,mx_=0; int track_=0; float tpos_=0; float batt_=100;
  uint16_t*buf_=nullptr; float k_=1; float U(float v)const{return v*k_;} float T(float v)const{float t=v*k_;return t<8?8:t;}
  bool tiny()const{return c.W<200;} float top()const{return fmaxf(10,floorf(U(20)));} float pan()const{return floorf(U(tiny()?50:46));}
  void line(char*s); void makeCity(); bool freeDrive()const{return ph.fix&&(ph.link||hasGps_);}
  void sim(); void clock(char*o)const; P2 cam(float x,float y)const; bool proj(float r,float d,P2&o)const;
  void road(float ax,float ay,float bx,float by,float w,Col k); void ground(const P2*p,int n,Col k); P2 at(float s,float*h=nullptr)const;
  void nav(); void map(int x,int w); void homeV(); void music(); void car(); void boot(); void bar(); void toast();
  void icon(int k,float x,float y,float s); void arrow(float x,float y,float s,int dir,Col k); void sign(float x,float y,float s,int dir,Col k);
};
