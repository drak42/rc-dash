// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#include "dash.h"
#include "version.h"
#include <stdio.h>
#include <stdlib.h>
static const float PI_=3.14159265f; static const int N=9; static const float G=120;
static const char*ROWS[N]={"Crawler Rd","Diff Lock Dr","Mud Flat Ln","Low Range Rd","Beadlock Blvd","Servo St","Lipo Lane","Pinion Pl","Rock Garden Rd"};
static const char*COLS[N]={"Portal Ave","Link Arm Way","Shock Tower St","Winch Way","Transfer Case Tce","Brushless Ave","Snorkel St","Skid Plate Pl","Tow Hook Tce"};
struct Song{const char*t,*a;int d;Col c,e;}; static const Song SONGS[]={{"Low Range Love","The Diff Lockers",214,rgb(255,120,60),rgb(150,30,110)},{"Mud on My Tyres","Crawler County",187,rgb(60,190,160),rgb(20,60,120)},{"Full Throttle Heart","Brushless",241,rgb(250,70,110),rgb(70,30,150)}};
struct Alert{float s;int k;const char*t;}; static const Alert AL[]={{230,0,"Checkpoint ahead"},{760,1,"Pothole ahead"},{1290,2,"Mud on road"},{1830,3,"Heavy traffic"},{2350,0,"Marshal ahead"}};
static uint32_t rs=7; static float rnd(){rs=rs*1664525u+1013904223u;return (rs>>8)/16777216.f;}
static float sat(float x){return x<0?0:x>1?1:x;} static float ease(float x){x=sat(x);return x*x*(3-2*x);}
static float wrap(float a){while(a>PI_)a-=2*PI_;while(a<-PI_)a+=2*PI_;return a;}
static void cpy(char*d,const char*s,int n){int k=0;for(;*s&&k<n-1;s++)if((uint8_t)*s>=32&&(uint8_t)*s<127)d[k++]=*s;d[k]=0;}
// the same in every theme: real things (tyres, glass, flags) and warnings. The other colours are in th, see theme.h
const Col INK=rgb(16,20,18),WHITE=rgb(250,248,240),GREY=rgb(190,184,160),AMBER=rgb(255,190,40),STOP=rgb(214,48,40),TYRE=rgb(96,104,98);
static bool light(Col k){return (k>>11)*2*30+((k>>5)&63)*59+(k&31)*2*11>3100;} // 0..6300

static P2 node(int i,int j){uint32_t h=(uint32_t)(i*73856093)^(uint32_t)(j*19349663)^0x5bd1e995u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;return {(i-4)*G+((h&255)/255.f-.5f)*44,(j-4)*G+(((h>>8)&255)/255.f-.5f)*44};}
void Dash::makeCity(){
  static const int8_t R[][2]={{1,1},{1,4},{3,4},{3,6},{6,6},{6,3},{7,3},{7,1},{1,1}}; const int nR=9; uint8_t must[N][N][2]={};
  for(int k=0;k+1<nR;k++){int i=R[k][0],j=R[k][1];while(i!=R[k+1][0]||j!=R[k+1][1]){int di=(R[k+1][0]>i)-(R[k+1][0]<i),dj=(R[k+1][1]>j)-(R[k+1][1]<j);int a=di<0?i-1:i,b=dj<0?j-1:j;must[a][b][dj?1:0]=1;i+=di;j+=dj;}}
  rs=7;nd_=0; for(int i=0;i<N;i++)for(int j=0;j<N;j++)for(int d=0;d<2;d++){int a=i+(d==0),b=j+(d==1);if(a>=N||b>=N)continue;bool big=d==0?(j==4||j==1):(i==3||i==6);if(!must[i][j][d]&&!big&&rnd()<.2f)continue;P2 p=node(i,j),q=node(a,b);demo_[nd_++]={(int16_t)p.x,(int16_t)p.y,(int16_t)q.x,(int16_t)q.y,(uint8_t)(big?2:((i+j)%3?1:0))};}
  // route: every crossing on the way, corners rounded
  P2 w[64];int8_t hv[64];int8_t ix[64];int n=0; for(int k=0;k+1<nR;k++){int i=R[k][0],j=R[k][1];while(i!=R[k+1][0]||j!=R[k+1][1]){int di=(R[k+1][0]>i)-(R[k+1][0]<i),dj=(R[k+1][1]>j)-(R[k+1][1]<j);w[n]=node(i,j);hv[n]=dj?1:0;ix[n]=dj?i:j;n++;i+=di;j+=dj;}} w[n]=w[0];
  nrt_=0;nt2_=0;first_=hv[0]?COLS[ix[0]]:ROWS[ix[0]]; rt_[nrt_++]=w[0];
  for(int k=1;k<n;k++){P2 a=w[k-1],b=w[k],e=w[k+1];float l1=hypotf(b.x-a.x,b.y-a.y),l2=hypotf(e.x-b.x,e.y-b.y);float ux=(b.x-a.x)/l1,uy=(b.y-a.y)/l1,vx=(e.x-b.x)/l2,vy=(e.y-b.y)/l2;float r=20;float cr=ux*vy-uy*vx;
    if(fabsf(cr)>.6f&&nt2_<MAXT)tn_[nt2_++]={(float)(nrt_+4),cr>0?-1:1,hv[k]?COLS[ix[k]]:ROWS[ix[k]]};
    for(int q=0;q<=6;q++){float t=q/6.f,p=(1-t)*(1-t),m=t*t;if(nrt_<MAXR)rt_[nrt_++]={b.x-ux*r*p+vx*r*m,b.y-uy*r*p+vy*r*m};}}
  if(nrt_<MAXR)rt_[nrt_++]=w[0]; rs_[0]=0;for(int i=1;i<nrt_;i++)rs_[i]=rs_[i-1]+hypotf(rt_[i].x-rt_[i-1].x,rt_[i].y-rt_[i-1].y); for(int i=0;i<nt2_;i++)tn_[i].s=rs_[(int)tn_[i].s];
}
P2 Dash::at(float s,float*h)const{int i=1;while(i<nrt_-1&&rs_[i]<s)i++;float l=rs_[i]-rs_[i-1],t=l>0?sat((s-rs_[i-1])/l):0;P2 a=rt_[i-1],b=rt_[i];if(h)*h=atan2f(b.x-a.x,b.y-a.y);return{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}
void Dash::begin(uint16_t*buf,int w,int h){buf_=buf;c.init(buf,w,h);k_=fminf(h/172.f,w/306.f);setTheme(theme_);makeCity();P2 p=at(0,&ch_);cx_=p.x;cy_=p.y;}
void Dash::go(int v){if(v<=V_BOOT||v>=V_COUNT||v==v_||!shown(v))return;v_=v;tview_=now_;} void Dash::next(){snd.play(S_CLICK);int v=v_+1;if(v_==V_BOOT||v>=V_COUNT||!shown(v))v=V_HOME;go(v);} void Dash::home(){snd.play(S_CLICK);go(V_HOME);}
void Dash::say(const char*t,const char*b,int tone){cpy(nt_,t,sizeof nt_);cpy(nb_,b,sizeof nb_);note_=true;tnote_=now_;snd.play(tone);}
void Dash::setLink(bool on){if(on&&!ph.link)say("Phone connected","Live details are on",S_MESSAGE);if(!on){if(!hasGps_)ph.fix=false;ph.title[0]=0;ph.batt=-1;ph.street[0]=0;ph.nav=false;ln_=0;}ph.link=on;}
// ---------------------------------------------------------------- phone protocol, see docs/PROTOCOL.md
void Dash::feed(const char*d,int n){for(int i=0;i<n;i++){char k=d[i];if(k=='\n'){line_[ln_]=0;if(ln_>1)line(line_);ln_=0;}else if(k!='\r'){if(ln_<(int)sizeof(line_)-1)line_[ln_++]=k;else ln_=0;}}}
void Dash::line(char*s){
  if(s[1]!=':')return; char*a=s+2; float f[8];int n=0; auto nums=[&](int m){char*p=a;n=0;while(n<m&&*p){char*e;float v=strtof(p,&e);if(e==p||!isfinite(v))break;f[n++]=v;p=*e==','?e+1:e;if(*e!=',')break;}};
  auto cut=[&](char**o,int m){int k=0;o[k++]=a;for(char*p=a;*p&&k<m;p++)if(*p=='|'){*p=0;o[k++]=p+1;}return k;}; char*q[5]={};
  switch(s[0]){
    case'T':nums(2);if(n==2&&f[0]>=0&&f[0]<24&&f[1]>=0&&f[1]<60){ph.hh=(int)f[0];ph.mm=(int)f[1];ph.tsync=now_;}break;
    case'O':{char*e;double la=strtod(a,&e);if(*e!=',')break;double lo=strtod(e+1,nullptr);if(!(fabs(la)<=90&&fabs(lo)<=180))break;if(!org_||la!=ola_||lo!=olo_){ola_=la;olo_=lo;org_=true;if(hasGps_)ph.fix=false;}}break;
    case'A':nums(1);if(n)volume=f[0]<0?0:f[0]>100?100:(int)f[0];break;
    case'E':nums(1);if(n)engine=f[0]!=0;break;
    case'K':nums(1);if(n)keepRuns=f[0]!=0;break;
    case'C':nums(1);if(n)setTheme(f[0]>=0&&f[0]<=NTHEMES?(int)f[0]:-1);break;
    case'P':{uint32_t q[NCOL];char*p=a;int k=0;for(;k<NCOL;k++){uint32_t v=0;int d=0;for(;d<6;d++,p++){char h=*p|32;int x=*p>='0'&&*p<='9'?*p-'0':h>='a'&&h<='f'?h-'a'+10:-1;if(x<0)break;v=v<<4|x;}if(d<6||*p!=(k<NCOL-1?',':0))break;q[k]=v;p++;}if(k==NCOL)setOwn(q);}break; // all ten colours or nothing
    case'H':nums(1);snd.play(n&&f[0]>0&&f[0]<S_COUNT?(int)f[0]:S_HORN);break;
    case'G':nums(4);if(hasGps_)break;if(n==4&&fabsf(f[0])<30000&&fabsf(f[1])<30000){bool was=ph.fix;ph.x=f[0];ph.y=f[1];ph.kph=f[2]<0?0:f[2]>399?399:f[2];if(f[3]>=0)ph.hdg=fmodf(f[3],360)*PI_/180;ph.fix=true;ph.tfix=now_;if(!was){cx_=ph.x;cy_=ph.y;ch_=ph.hdg;}}break;
    case'B':nums(1);if(n)ph.batt=f[0]<0?0:f[0]>100?100:(int)f[0];break;
    case'L':nums(1);if(n)ph.limit=f[0]<0||f[0]>200?0:(int)f[0];break;
    case'S':cpy(ph.street,a,sizeof ph.street);break;
    case'M':{int k=cut(q,5);cpy(ph.title,q[0],sizeof ph.title);cpy(ph.artist,k>1?q[1]:"",sizeof ph.artist);ph.playing=k>2?atoi(q[2])!=0:true;ph.pos=k>3?(float)atoi(q[3]):0;ph.dur=k>4?(float)atoi(q[4]):0;ph.tmusic=now_;}break;
    case'N':{int k=cut(q,2);say(q[0],k>1?q[1]:"",S_MESSAGE);}break;
    case'D':{if(!*a){ph.nav=false;break;}int k=cut(q,4);char was[48];strcpy(was,ph.ninstr);int wd=ph.ndir;bool wn=ph.nav;ph.ndir=atoi(q[0]);cpy(ph.ndist,k>1?q[1]:"",sizeof ph.ndist);cpy(ph.ninstr,k>2?q[2]:"",sizeof ph.ninstr);cpy(ph.neta,k>3?q[3]:"",sizeof ph.neta);ph.nav=true;ph.tnav=now_;if(!wn||wd!=ph.ndir||strcmp(was,ph.ninstr))snd.play(S_TURN);}break;
    case'V':nums(1);if(n)go((int)f[0]);break;
    case'R':if(*a=='c'){nr_=0;loading_=true;}else if(*a=='e'){loading_=false;useReal_=nr_>0;}else if(loading_){char*p=a;int v[2],pr[2]={0,0};int cl=(int)strtol(p,&p,10);bool have=false;cl=cl<0?0:cl>2?2:cl;
        while(*p==','){bool ok=true;for(int k=0;k<2;k++){if(*p!=','){ok=false;break;}char*e;v[k]=(int)strtol(p+1,&e,10);if(e==p+1){ok=false;break;}p=e;if(v[k]<-30000||v[k]>30000){ok=false;break;}}if(!ok)break;if(have&&nr_<MAXS)real_[nr_++]={(int16_t)pr[0],(int16_t)pr[1],(int16_t)v[0],(int16_t)v[1],(uint8_t)cl};pr[0]=v[0];pr[1]=v[1];have=true;}}break;
  }}
// ---------------------------------------------------------------- sensors on the car
void Dash::setMotion(float p,float r,float x,float y,float peak,float air){pit_=p;rol_=r;gx_=x;gy_=y;if(!hasMot_)maxP_=maxR_=maxG_=0;hasMot_=true;tmot_=now_;maxG_=fmaxf(maxG_,peak);if(air>.25f&&air<9){char b[24];snprintf(b,sizeof b,"%.1f seconds",air);say("Air time",b,S_MESSAGE);}}
void Dash::levelled(){maxP_=maxR_=maxG_=top_=0;say("Trail page reset","Level set, peaks cleared",S_CLICK);}
void Dash::setWheel(float k){wh_=k<0?0:k>399?399:k;hasWh_=true;twh_=now_;}
void Dash::setBattery(float v){if(!(v>2.5f&&v<60))return;volts_=hasBat_?volts_+(v-volts_)*.1f:v;hasBat_=true;tbat_=now_;if(!cell_)cell_=cells>0?cells:v>17.2f?6:v>12.9f?4:v>8.8f?3:v>4.6f?2:1;batt_=100*sat((volts_/cell_-3.3f)/.9f);} // LiPo: 3.3 V a cell is empty, 4.2 V full
void Dash::setGps(double la,double lo,float k,float h){
  const double M=111194.927;double x=0,y=0;if(org_){double d=lo-olo_;d-=d>180?360:d<-180?-360:0;x=d*M*cos(ola_*.017453292519943);y=(la-ola_)*M;}
  if(!org_||fabs(x)>29000||fabs(y)>29000){ola_=la;olo_=lo;org_=true;x=y=0;nr_=0;useReal_=false;ph.fix=false;}
  if(!hasGps_)ph.fix=false;hasGps_=true;tgps_=now_;ph.x=(float)x;ph.y=(float)y;ph.kph=k<1?0:k>399?399:k;if(h>=0)ph.hdg=fmodf(h,360)*PI_/180;ph.tfix=now_;if(!ph.fix){ph.fix=true;cx_=ph.x;cy_=ph.y;ch_=ph.hdg;}}
void Dash::sensors(){
  if(now_-tmot_>600)hasMot_=false;if(now_-twh_>1500)hasWh_=false;if(now_-tbat_>4000){hasBat_=false;cell_=0;low_=false;lowT_=0;}
  if(hasGps_&&now_-tgps_>5000){hasGps_=false;ph.fix=false;}
  float a=dt_>0?(kph_-pk_)/3.6f/9.81f/dt_:0,w=dt_>0?wrap(ch_-ph_)/dt_:0;pk_=kph_;ph_=ch_;odo_+=kph_/3.6f*dt_;if(odo_>90000)odo_=0;
  bool sp=hasWh_||freeDrive();if(sp!=spd_){spd_=sp;top_=0;}top_=fmaxf(top_,kph_);
  if(!hasMot_){if(fitted)pit_=rol_=gx_=gy_=0;else{float k=1-expf(-dt_*4);pit_+=(10*sinf(odo_/19)+6*sinf(odo_/7.3f+1)-pit_)*k;rol_+=(13*sinf(odo_/23+2)+7*sinf(odo_/8.1f)-rol_)*k;gx_+=(fmaxf(-1.5f,fminf(1.5f,a))-gx_)*k;gy_+=(fmaxf(-1.5f,fminf(1.5f,-w*kph_/3.6f/9.81f))-gy_)*k;}}
  maxP_=fmaxf(maxP_,fabsf(pit_));maxR_=fmaxf(maxR_,fabsf(rol_));maxG_=fmaxf(maxG_,hypotf(gx_,gy_));
  bool tip=hasMot_&&(fabsf(rol_)>70||fabsf(pit_)>70);over_=tip?over_+dt_:0;if(over_>.8f&&!rolled_){rolled_=true;say("Rolled over","Ease off the throttle",S_WARN);}if(!hasMot_||(fabsf(rol_)<40&&fabsf(pit_)<40))rolled_=false;
  if(hasBat_){lowT_=volts_/cell_<3.4f?lowT_+dt_:0;if(lowT_>5&&!low_){low_=true;char b[32];snprintf(b,sizeof b,"%.1f V, time to stop",volts_);say("Battery low",b,S_WARN);}}
  bool on=engine&&v_!=V_BOOT&&(hasThr_||hasWh_||hasGps_||demoSound);float t=hasThr_?fabsf(thr_):sat(kph_/70);rpm_+=(750+4300*t-rpm_)*(1-expf(-dt_*(750+4300*t>rpm_?5:2.2f)));
  snd.rpm=on?rpm_:0;snd.load=hasThr_?t:sat(.2f+a*2);snd.vol=volume/100.f;
}
void Dash::volt(char*o,int n)const{if(fitted&&!hasBat_)snprintf(o,n,"-- V");else snprintf(o,n,"%.1f V",hasBat_?volts_:10.2f+2.4f*batt_/100);}
void Dash::kmh(char*o,int n)const{if(speedKnown())snprintf(o,n,"%d",(int)(kph_+.5f));else snprintf(o,n,"--");}
void Dash::setRun(const Run&r){int w=run_.state;run_=r;if(w==r.state)return;if(r.state==R_ON&&w!=R_ON){ntl_=0;tstep_=2;say("Recording","This run is being saved",S_CLICK);}else if(r.state==R_FULL)say("No space for runs","Hold on the Run page",S_WARN);else if(r.state==R_BAD)say("Runs not saved","Storage problem",S_WARN);}
// ---------------------------------------------------------------- colour themes, see theme.h
void Dash::setTheme(int i){if(i<0||i>NTHEMES||(i==NTHEMES&&!hasOwn))return;theme_=i;const uint32_t*q=i==NTHEMES?own:THEMES[i].c;auto k=[&](int n){return rgb(q[n]>>16&255,q[n]>>8&255,q[n]&255);};
  th={k(C_BACK),k(C_BOX),k(C_BAR),k(C_TEXT),k(C_SOFT),k(C_MAIN),k(C_SECOND),k(C_THIRD),k(C_LAND),k(C_ROAD)};}
void Dash::setOwn(const uint32_t*q){memcpy(own,q,sizeof own);hasOwn=true;ownEdits++;setTheme(NTHEMES);}
void Dash::nextTheme(){int i=theme_+1;setTheme(i<NTHEMES||(i==NTHEMES&&hasOwn)?i:0);say("Colours",theme_==NTHEMES?"Your own":THEMES[theme_].name,S_CLICK);}
void Dash::share(const char*n,const char*p,int s,const uint8_t*q,int m){net_=n;pass_=p;step_=s;qr_=q;qn_=q?m:0;v_=V_SHARE;}
// keeps the shape of the run: when the list is full, every second point goes and the steps get longer
void Dash::trace(){bool on=run_.state==R_ON,demo=run_.state==R_NONE&&!fitted;if(!on&&!demo)return;if(on&&!freeDrive())return;float x=on?ph.x:cx_,y=on?ph.y:cy_;
  if(ntl_){float d=hypotf(x-tl_[ntl_-1].x,y-tl_[ntl_-1].y);if(d<tstep_)return;if(demo&&d>150)ntl_=0;}if(ntl_==MAXL){for(int i=0;i<MAXL/2;i++)tl_[i]=tl_[i*2+1];ntl_=MAXL/2;tstep_*=2;}tl_[ntl_++]={x,y};}
// ---------------------------------------------------------------- driving
void Dash::sim(){
  if(ph.nav&&now_-ph.tnav>900000)ph.nav=false;
  if(freeDrive()){ if(now_-ph.tfix>15000)ph.fix=false; float k=1-expf(-dt_*2.5f);cx_+=(ph.x-cx_)*k;cy_+=(ph.y-cy_)*k;ch_=wrap(ch_+wrap(ph.hdg-ch_)*k);kph_+=((hasWh_?wh_:ph.kph)-kph_)*(hasWh_?1-expf(-dt_*8):k); }
  else{ float L=rs_[nrt_-1]; if(hasThr_&&now_-tthr_>600)hasThr_=false; float want=47+5*sinf(now_*.0004f); for(int i=0;i<nt2_;i++){float d=tn_[i].s-s_;if(demoSound&&!ph.nav&&d>0&&d<60&&beep_!=i){beep_=i;snd.play(S_TURN);}if(d>-14&&d<45)want=fminf(want,20+fmaxf(0,d)*.6f);} want=fminf(want,8+(L-s_)*.7f);
    if(hasThr_)want=fmaxf(0,thr_)*90; if(tarr_)want=0; if(hasWh_)want=wh_; kph_+=(want-kph_)*(1-expf(-dt_*(hasWh_?8:want<kph_?2.2f:.9f))); s_+=kph_/3.6f*dt_;
    if(s_>=L-3&&!tarr_)tarr_=now_; if(tarr_&&now_-tarr_>6000){tarr_=0;s_=0;P2 p=at(0,&ch_);cx_=p.x;cy_=p.y;} float h;P2 p=at(s_,&h);cx_=p.x;cy_=p.y;ch_=wrap(ch_+wrap(h-ch_)*(1-expf(-dt_*5))); }
  trace(); if(!ph.title[0]){tpos_+=dt_;if(tpos_>=SONGS[track_].d){tpos_=0;track_=(track_+1)%3;}} if(!hasBat_){batt_-=dt_*(.01f+kph_*.0006f);if(batt_<12)batt_=100;}
}
void Dash::clock(char*o)const{int m=ph.hh>=0?ph.hh*60+ph.mm+(int)((now_-ph.tsync)/60000):10*60+9+(int)(now_/60000);m%=1440;snprintf(o,8,"%d:%02d",m/60,m%60);}
// ---------------------------------------------------------------- map
P2 Dash::cam(float x,float y)const{float dx=x-cx_,dy=y-cy_;return{dx*cs_-dy*sn_,dx*sn_+dy*cs_+62};}
bool Dash::proj(float r,float d,P2&o)const{if(d<6)d=6;o={mx_+r*F_/d,hz_+hc_/d};return true;}
void Dash::ground(const P2*p,int n,Col k){P2 q[12],o[12];int m=0;for(int i=0,j=n-1;i<n;j=i++){P2 a=cam(p[j].x,p[j].y),b=cam(p[i].x,p[i].y);bool ia=a.y>8,ib=b.y>8;if(ia!=ib&&m<12){float t=(8-a.y)/(b.y-a.y);q[m++]={a.x+(b.x-a.x)*t,8};}if(ib&&m<12)q[m++]=b;}if(m<3)return;for(int i=0;i<m;i++)proj(q[i].x,q[i].y,o[i]);c.poly(o,m,k);}
void Dash::road(float ax,float ay,float bx,float by,float w,Col k){
  P2 a=cam(ax,ay),b=cam(bx,by); if((a.y<8&&b.y<8)||(a.y>620&&b.y>620))return; if(a.y<8){float t=(8-a.y)/(b.y-a.y);a={a.x+(b.x-a.x)*t,8};} if(b.y<8){float t=(8-b.y)/(a.y-b.y);b={b.x+(a.x-b.x)*t,8};}
  float dx=b.x-a.x,dy=b.y-a.y,l=sqrtf(dx*dx+dy*dy);if(l<.01f)return;dx*=w/2/l;dy*=w/2/l; float e=.0f; P2 g[4]={{a.x-dy-dx*e,a.y+dx-dy*e},{b.x-dy+dx*e,b.y+dx+dy*e},{b.x+dy+dx*e,b.y-dx+dy*e},{a.x+dy-dx*e,a.y-dx-dy*e}},o[4];for(int i=0;i<4;i++)proj(g[i].x,g[i].y,o[i]);c.poly(o,4,k);
  P2 en[2]={a,b};for(auto&p:en)if(p.y<260&&p.y>9){P2 g2[10],o2[10];for(int i=0;i<10;i++){g2[i]={p.x+cosf(i*.62832f)*w/2,p.y+sinf(i*.62832f)*w/2};proj(g2[i].x,g2[i].y,o2[i]);}c.poly(o2,10,k);}
}
void Dash::map(int x,int w){
  c.clip(x,0,w,c.H); bool nt=night,own=theme_!=0; Col land=nt?rgb(26,34,30):rgb(226,220,194),cas=nt?rgb(14,18,16):rgb(150,134,104),st=nt?rgb(66,76,68):rgb(250,246,232),mainc=nt?rgb(104,98,76):rgb(236,204,140),park=nt?rgb(30,60,38):rgb(150,184,120),wat=nt?rgb(22,58,66):rgb(120,180,184),bld=nt?rgb(36,46,41):rgb(208,200,170),sky=nt?rgb(12,18,26):rgb(176,200,196);
  if(own){ // worked out from the theme's land and road colours; night is the same map, nearly black
    land=nt?mix(INK,th.land,14):th.land;st=nt?mix(land,th.road,46):th.road;cas=nt?INK:mix(land,INK,95);mainc=nt?mix(land,mix(th.road,AMBER,110),88):mix(st,AMBER,110);
    int t=nt?50:light(land)?130:70;park=mix(land,rgb(80,150,50),t);wat=mix(land,rgb(20,130,170),t);bld=light(land)?mix(land,INK,24):mix(land,WHITE,14);sky=nt?rgb(12,18,26):mix(land,rgb(110,175,200),light(land)?110:40);}
  mx_=x+w*.5f;hz_=top()+c.H*.03f;hc_=(c.H-pan()-U(17)-hz_)*62;F_=c.H*1.02f;sn_=sinf(ch_);cs_=cosf(ch_); c.rect(x,0,w,c.H,land);
  if(!useReal_||!freeDrive()){ for(int i=0;i+1<N;i++)for(int j=0;j+1<N;j++){P2 a=node(i,j),b=node(i+1,j),d=node(i+1,j+1),e=node(i,j+1);float mx=(a.x+d.x)/2,my=(a.y+d.y)/2;P2 q=cam(mx,my);if(q.y<-70||q.y>560||fabsf(q.x)>q.y*1.1f+130)continue;int k=(i*7+j*13)%11;
      if(k==3||k==8){P2 p[4]={a,b,d,e};ground(p,4,k==3?park:(i>4?wat:park));}
      else if(q.y<330)for(int u=0;u<4;u++){float s0=(u&1)?.55f:.16f,t0=(u&2)?.55f:.16f,sz=.27f+((i*3+j*5+u*7)%5)*.02f;auto bl=[&](float s,float t){return P2{(a.x*(1-s)+b.x*s)*(1-t)+(e.x*(1-s)+d.x*s)*t,(a.y*(1-s)+b.y*s)*(1-t)+(e.y*(1-s)+d.y*s)*t};};P2 p[4]={bl(s0,t0),bl(s0+sz,t0),bl(s0+sz,t0+sz*.8f),bl(s0,t0+sz*.8f)};ground(p,4,bld);} } }
  bool rl=freeDrive();const Seg*S=rl?real_:demo_;int n=rl?(useReal_?nr_:0):nd_; const float WD[3]={rl?3.f:8.f,rl?9.f:11.f,rl?13.f:15.f};
  for(int k=0;k<2;k++)for(int cl=0;cl<3;cl++)for(int i=0;i<n;i++)if(S[i].cls==cl)road(S[i].x0,S[i].y0,S[i].x1,S[i].y1,WD[cl]+(k?0:cl==0&&rl?1.5f:3.5f),k?(cl==2?mainc:st):cas);
  if(!rl){ for(int k=0;k<2;k++)for(int i=1;i<nrt_;i++){if(rs_[i]<s_||rs_[i-1]>s_+520)continue;P2 a=rs_[i-1]<s_?at(s_):rt_[i-1],b=rt_[i];bool jam=rs_[i]>1750&&rs_[i]<1960;road(a.x,a.y,b.x,b.y,k?7.5f:11,k?(jam?STOP:th.main):(jam?rgb(110,16,16):own?mix(th.main,0,125):rgb(140,48,8)));}
    P2 f;P2 e=cam(rt_[nrt_-1].x,rt_[nrt_-1].y);if(e.y>12&&e.y<420&&s_>rs_[nrt_-1]*.5f){proj(e.x,e.y,f);float z=fmaxf(U(5),U(620)/e.y);c.line(f.x,f.y,f.x,f.y-z*2.2f,fmaxf(1,z*.22f),INK);for(int a=0;a<4;a++)for(int b=0;b<3;b++)c.rect((int)(f.x+a*z*.42f),(int)(f.y-z*2.2f+b*z*.42f),(int)ceilf(z*.42f),(int)ceilf(z*.42f),(a+b)&1?INK:WHITE);}
    for(auto&A:AL){if(A.s<s_-5||A.s>s_+380)continue;P2 w0=at(A.s),q=cam(w0.x,w0.y);if(q.y<20)continue;proj(q.x,q.y,f);float r=U(9)*fminf(1.25f,.45f+60/q.y);icon(20+A.k,f.x,f.y-r*1.5f,r*2);} }
  c.vgrad(x,0,w,(int)hz_,sky,mix(sky,land,150));c.vgrad(x,(int)hz_,w,(int)(c.H*.16f),mix(sky,land,150),land,255,0);
  // the car
  float X=mx_,Y=hz_+hc_/62,z=U(12);for(int i=-1;i<2;i+=2){c.rrect(X+i*z*.66f-z*.2f,Y-z*.95f,z*.4f,z*.62f,z*.12f,INK);c.rrect(X+i*z*.78f-z*.23f,Y+z*.28f,z*.46f,z*.74f,z*.12f,INK);}
  P2 o[4]={{X-z*.56f,Y-z*1.1f},{X+z*.56f,Y-z*1.1f},{X+z*.72f,Y+z*.95f},{X-z*.72f,Y+z*.95f}};c.poly(o,4,th.two);P2 q[4]={{X-z*.44f,Y-z*.42f},{X+z*.44f,Y-z*.42f},{X+z*.52f,Y-z*.08f},{X-z*.52f,Y-z*.08f}};c.poly(q,4,INK);P2 u[4]={{X-z*.52f,Y-z*.02f},{X+z*.52f,Y-z*.02f},{X+z*.56f,Y+z*.5f},{X-z*.56f,Y+z*.5f}};c.poly(u,4,WHITE);
  c.unclip(); }
void Dash::arrow(float x,float y,float s,int d,Col k){float w=s*.17f; if(d==0){c.line(x,y+s*.45f,x,y-s*.2f,w,k);P2 p[3]={{x,y-s*.55f},{x+s*.32f,y-s*.12f},{x-s*.32f,y-s*.12f}};c.poly(p,3,k);return;} if(d==9){c.line(x-s*.25f,y+s*.5f,x-s*.25f,y-s*.45f,w*.7f,k);P2 p[3]={{x-s*.2f,y-s*.5f},{x+s*.45f,y-s*.2f},{x-s*.2f,y+s*.1f}};c.poly(p,3,k);return;}
  float g=(float)d; c.line(x-g*s*.28f,y+s*.48f,x-g*s*.28f,y-s*.12f,w,k);c.line(x-g*s*.28f,y-s*.12f,x+g*s*.12f,y-s*.12f,w,k);P2 p[3]={{x+g*s*.52f,y-s*.12f},{x+g*s*.1f,y-s*.44f},{x+g*s*.1f,y+s*.2f}};c.poly(p,3,k);}
// signs for the phone's directions: 0 on, 1 right, 2 slight, 3 sharp, 4 u-turn, 5 6 7 roundabout on, right, back, 8 off the route, 9 flag; minus = left
void Dash::sign(float x,float y,float s,int d,Col k){int m=abs(d);float g=d<0?-1:1;if(m==9||m==0||m==1){arrow(x,y,s,d,k);return;}if(m>9){icon(0,x,y,s*.8f);return;}if(m==8){icon(21,x,y,s*.8f);return;}float w=s*.17f;
  auto head=[&](float px,float py,float a){float u=sinf(a),v=-cosf(a);P2 q[3]={{px+u*s*.3f,py+v*s*.3f},{px-v*s*.27f,py+u*s*.27f},{px+v*s*.27f,py-u*s*.27f}};c.poly(q,3,k);};
  if(m==4){c.line(x-g*s*.24f,y+s*.48f,x-g*s*.24f,y-s*.14f,w,k);c.ring(x,y-s*.14f,s*.24f+w/2,w,k,-1.5708f,1.5708f);head(x+g*s*.24f,y,PI_);return;}
  if(m>4){float r=s*.24f,a=m==5?0:m==6?g*1.5708f:PI_*.8f;c.line(x,y+s*.5f,x,y+r,w,k);c.ring(x,y,r+w/2,w,k);float u=sinf(a),v=-cosf(a);c.line(x+u*r,y+v*r,x+u*s*.36f,y+v*s*.36f,w,k);head(x+u*s*.34f,y+v*s*.34f,a);return;}
  float a=g*(m==2?.75f:2.35f),X=x-g*s*.12f,Y=m==2?y+s*.05f:y-s*.25f,u=sinf(a),v=-cosf(a);c.line(X,y+s*.48f,X,Y,w,k);c.line(X,Y,X+u*s*.32f,Y+v*s*.32f,w,k);head(X+u*s*.3f,Y+v*s*.3f,a);}
void Dash::nav(){
  char b[48]; bool tn=tiny(),fd=freeDrive(),rn=ph.nav,big=rn&&!(fd&&useReal_); float t0=top(),p=pan(),y=c.H-p,L=rs_[nrt_-1],sb=U(tn?74:56);
  if(!big)map(0,c.W);else{ // no real streets to draw: the next turn, as large as it goes
    c.rect(0,0,c.W,c.H,th.back);float h=y-t0,z=fminf(h*.74f,c.W*.32f);c.rrect(U(8),t0+U(6),c.W*.38f,h-U(12),U(5),th.box);sign(U(8)+c.W*.19f,t0+h/2,z,ph.ndir,th.main);c.text(c.W*.38f+U(20),t0+h*(ph.neta[0]?.40f:.5f),ph.ndist,T(36),th.text,0,c.W*.62f-U(26));if(ph.neta[0]){snprintf(b,sizeof b,"arrive %s",ph.neta);c.text(c.W*.38f+U(20),t0+h*.76f,b,T(12),th.soft,0,c.W*.62f-U(26));}}
  // bottom panel: speed | next turn or street | what is left of the trip
  c.rect(0,(int)y,c.W,c.H-(int)y,th.back);c.rect(0,(int)y,c.W,(int)fmaxf(1,U(2)),th.main);
  bool ns=(rn&&!fd&&!hasThr_&&!hasWh_)||!speedKnown();int lim=fd?ph.limit:rn?0:50;bool over=lim&&kph_>lim+1.5f;c.rect(0,(int)(y+fmaxf(1,U(2))),(int)sb,c.H,over?STOP:th.box);if(ns)strcpy(b,"--");else snprintf(b,sizeof b,"%d",(int)(kph_+.5f));c.text(sb/2,y+p*(tn?.36f:.40f),b,T(22),over?WHITE:th.text,1);
  if(lim)snprintf(b,sizeof b,"max %d",lim);else strcpy(b,"km/h");c.text(sb/2,y+p*.78f,b,T(9),over?WHITE:th.soft,1,sb-2);
  if(big){c.text(sb+U(10),y+p*.52f,ph.ninstr,T(14),th.text,0,c.W-sb-U(16));return;}
  if(rn){float tx=sb+U(42),ew=tn||!ph.neta[0]?U(6):U(62);sign(sb+U(21),y+p*.52f,U(28),ph.ndir,th.main);c.text(tx,y+p*.33f,ph.ndist,T(18),th.text,0,c.W-tx-ew);c.text(tx,y+p*.76f,ph.ninstr,T(12),th.soft,0,c.W-tx-ew);if(ew>U(10)){c.text(c.W-U(7),y+p*.33f,ph.neta,T(13),th.text,2);c.text(c.W-U(7),y+p*.76f,"arrive",T(11),th.soft,2);}return;}
  if(fd){c.text(sb+U(12),y+p*.32f,useReal_?"ON":loading_?"LOADING STREETS":"NO STREET MAP",T(10),th.soft,0,c.W-sb-U(20));c.text(sb+U(12),y+p*.70f,ph.street[0]?ph.street:"Open ground",T(16),th.text,0,c.W-sb-U(20));return;}
  int k=0;while(k<nt2_&&tn_[k].s<s_-2)k++; float d=(k<nt2_?tn_[k].s:L)-s_;if(d<0)d=0;int dir=k<nt2_?tn_[k].dir:9;const char*nm=k<nt2_?tn_[k].name:"Muddy Track"; float ew=tn||tarr_?U(6):U(62),tx=sb+U(42);
  arrow(sb+U(21),y+p*.52f,U(28),tarr_?9:dir,th.main);
  if(tarr_){c.text(tx,y+p*.52f,"You have arrived",T(15),th.text,0,c.W-tx-U(6));return;}
  int r=d>95?(int)(d/50+.5f)*50:(int)(d/10+.5f)*10; if(d<12)strcpy(b,"Now");else if(d>=975)snprintf(b,sizeof b,"%.1f km",d/1000);else snprintf(b,sizeof b,"%d m",r);
  c.text(tx,y+p*.33f,b,T(18),th.text);c.text(tx,y+p*.76f,nm,T(12),th.soft,0,c.W-tx-ew);
  if(!tn){float km=(L-s_)/1000*4;snprintf(b,sizeof b,"%d min",(int)(km/.72f)+1);c.text(c.W-U(7),y+p*.33f,b,T(13),th.text,2);snprintf(b,sizeof b,"%.1f km",km);c.text(c.W-U(7),y+p*.76f,b,T(11),th.soft,2);}
  // caution tape across the top when something is ahead
  for(auto&A:AL){d=A.s-s_;if(d<=0||d>130)continue;float h=U(tn?32:26),e=U(tn?6:26);c.rect(0,(int)t0,c.W,(int)h,AMBER);
    if(!tn){c.clip(0,(int)t0,(int)e,(int)h);for(int i=-1;i<4;i++){float x=i*U(13);P2 q[4]={{x+h*.6f,t0-1},{x+h*.6f+U(6),t0-1},{x+U(6),t0+h+1},{x,t0+h+1}};c.poly(q,4,INK);}c.unclip();}
    snprintf(b,sizeof b,"%d m",(int)(d/10+1)*10);float tw=Canvas::textW(b,Canvas::font(T(13)));c.text(e+U(8),t0+h/2,A.t,T(14),INK,0,c.W-e-tw-U(22));c.text(c.W-U(7),t0+h/2,b,T(13),INK,2);}
}
// ---------------------------------------------------------------- signs: 0 map, 1 music, 2 rig, 3 message, 20+ reports on a diamond
void Dash::icon(int k,float x,float y,float s){float r=s/2; if(k>=20){const Col C[4]={th.two,AMBER,rgb(150,98,58),STOP};float g=r*1.18f;P2 o[4]={{x,y-g},{x+g,y},{x,y+g},{x-g,y}};c.poly(o,4,INK);g*=.86f;P2 n[4]={{x,y-g},{x+g,y},{x,y+g},{x-g,y}};c.poly(n,4,C[k-20]);
    if(k==20){c.line(x-r*.28f,y-r*.5f,x-r*.28f,y+r*.5f,r*.14f,WHITE);P2 p[3]={{x-r*.2f,y-r*.5f},{x+r*.45f,y-r*.22f},{x-r*.2f,y+r*.06f}};c.poly(p,3,WHITE);}
    else if(k==21){c.line(x,y-r*.48f,x,y+r*.1f,r*.26f,INK);c.circle(x,y+r*.5f,r*.16f,INK);}
    else if(k==22){for(int i=-1;i<2;i++)c.line(x-r*.45f,y+i*r*.28f,x+r*.45f,y+i*r*.28f-r*.1f,r*.13f,WHITE);}
    else for(int i=-1;i<2;i+=2)c.line(x+i*r*.24f,y-r*.34f,x+i*r*.24f,y+r*.34f,r*.24f,WHITE);
    return;}
  if(k==0){P2 a[4]={{x,y-r*.9f},{x+r*.3f,y},{x,y+r*.9f},{x-r*.3f,y}};c.ring(x,y,r,r*.16f,th.main);c.poly(a,4,th.text);P2 q[3]={{x,y-r*.9f},{x+r*.3f,y},{x-r*.3f,y}};c.poly(q,3,th.main);}
  else if(k==1){c.circle(x,y,r,th.two);c.ring(x,y,r*.74f,r*.1f,INK);c.circle(x,y,r*.4f,WHITE);c.circle(x,y,r*.13f,INK);}
  else if(k==2){c.ring(x,y+r*.15f,r,r*.24f,th.three,-2,2);c.line(x,y+r*.2f,x+r*.42f,y-r*.4f,r*.2f,th.text);}
  else{c.rect((int)(x-r),(int)(y-r*.7f),(int)s,(int)(s*.7f),th.main);c.line(x-r*.9f,y-r*.6f,x,y+r*.15f,r*.14f,INK,255,false);c.line(x+r*.9f,y-r*.6f,x,y+r*.15f,r*.14f,INK,255,false);} }
void Dash::bar(){int h=(int)top();c.rect(0,0,c.W,h,th.bar);char b[24];clock(b);c.text(U(7),h/2.f,b,T(11),th.text);if(run_.state==R_ON)c.circle(U(7)+Canvas::textW(b,Canvas::font(T(11)))+U(9),h/2.f,fmaxf(2,U(3.6f)),rgb(255,72,56));if(ph.link){if(ph.batt>=0)snprintf(b,sizeof b,"phone %d%%",ph.batt);else strcpy(b,"phone");c.text(c.W/2.f,h/2.f,b,T(10),th.soft,1);}
  float x=c.W-U(7);for(int v=V_COUNT-1;v>=V_HOME;v--){if(!shown(v))continue;float w=U(v==v_?16:7);x-=w;c.rrect(x,h/2.f-U(2.5f),w,U(5),U(2.5f),v==v_?th.main:th.box);x-=U(4);}}
void Dash::homeV(){int t0=(int)top();bool tn=tiny();char b[48];c.rect(0,0,c.W,c.H,th.back);float lw=tn?0:c.W*.36f,g=U(5),H=c.H-t0;
  if(!tn){clock(b);c.text(lw/2,t0+H*.40f,b,T(36),th.text,1);c.text(lw/2,t0+H*.62f,ph.link?"phone linked":"no phone",T(11),th.soft,1,lw-4);for(int i=0;i<3;i++){float z=U(9);P2 q[4]={{lw/2+(i-1)*U(16)-z*.6f,t0+H*.82f},{lw/2+(i-1)*U(16),t0+H*.82f-z*.6f},{lw/2+(i-1)*U(16)+z*.6f,t0+H*.82f},{lw/2+(i-1)*U(16),t0+H*.82f-z*.25f}};c.poly(q,4,i==(int)(now_/400%3)?th.main:th.box);}}
  static const char*N3[3]={"MAP","MUSIC","RIG"};const Col K3[3]={th.main,th.two,th.three};float rh=(H-4*g)/3;
  for(int i=0;i<3;i++){float e=ease(((float)(now_-tview_)-i*60)/260.f),x=lw+g+(1-e)*c.W*.3f,y=t0+g+i*(rh+g),w=c.W-lw-2*g;c.rrect(x,y,w,rh,U(4),th.box);c.rect((int)x,(int)y,(int)U(4),(int)rh,K3[i]);float s=fminf(rh*.62f,U(28));icon(i,x+U(12)+s/2,y+rh/2,s);
    if(i==0){if(ph.nav)snprintf(b,sizeof b,"%s %s",ph.ndist,ph.ninstr);else if(freeDrive())cpy(b,ph.street[0]?ph.street:"Open ground",sizeof b);else snprintf(b,sizeof b,"%d min to go",(int)((rs_[nrt_-1]-s_)/1000*4/.72f)+1);}else if(i==1)cpy(b,ph.title[0]?ph.title:SONGS[track_].t,sizeof b);else{char u[12],w[8];volt(u,sizeof u);kmh(w,sizeof w);snprintf(b,sizeof b,"%s   %s km/h",u,w);}
    float tx=x+U(20)+s,tw=w-U(24)-s;if(tn&&rh<26)c.text(tx,y+rh/2,b,8,th.text,0,tw);else{c.text(tx,y+rh*.28f,N3[i],T(9),th.soft);c.text(tx,y+rh*.68f,b,T(14),th.text,0,tw);}}}
void Dash::music(){int t0=(int)top();float H=c.H-t0;bool tn=tiny();const Song&d=SONGS[track_];bool r=ph.title[0]!=0;Col a=r?th.two:d.c;const char*t=r?ph.title:d.t,*ar=r?ph.artist:d.a;bool pl=r?ph.playing:true;float du=r?ph.dur:d.d,po=r?ph.pos+(pl?(now_-ph.tmusic)/1000.f:0):tpos_;if(du>0&&po>du)po=du;
  // a record that turns while it plays; the ring round it is how far the song has got
  c.rect(0,0,c.W,c.H,th.back);float R=fminf(H*.38f,c.W*.20f),x=R+U(18),y=t0+H*.5f;c.ring(x,y,R+U(8),U(3.5f),th.box);if(du>0)c.ring(x,y,R+U(8),U(3.5f),th.main,0,6.2832f*sat(po/du)+.02f);c.circle(x,y,R,INK);for(int i=0;i<3;i++)c.ring(x,y,R*(.92f-.14f*i),fmaxf(.6f,U(1)),light(th.back)?mix(INK,WHITE,45):th.box);c.circle(x,y,R*.42f,a);
  float g=(now_%3600)/3600.f*6.2832f*(pl?1:0);for(int i=0;i<2;i++){float q=g+i*PI_;c.line(x+cosf(q)*R*.2f,y+sinf(q)*R*.2f,x+cosf(q)*R*.34f,y+sinf(q)*R*.34f,U(2.5f),WHITE);}c.circle(x,y,R*.08f,INK);
  float tx=x+R+U(20),tw=c.W-tx-U(8);if(!tn)c.text(tx,t0+H*.15f,pl?"PLAYING":"PAUSED",T(9),th.main);c.text(tx,t0+H*(tn?.18f:.31f),t,T(17),th.text,0,tw);c.text(tx,t0+H*(tn?.42f:.47f),ar,T(12),th.soft,0,tw);
  if(du>0&&!tn){char b[24];snprintf(b,sizeof b,"%d:%02d / %d:%02d",(int)po/60,(int)po%60,(int)du/60,(int)du%60);c.text(tx,t0+H*.60f,b,T(10),th.soft);}
  float by=t0+H*.93f,mh=H*(tn?.36f:.22f);int n=(int)(tw/U(9));for(int i=0;i<n;i++){float h=pl?mh*(.2f+.8f*fabsf(sinf((now_%600000)*.004f*(1+(i*37%11)*.09f)+i*1.7f))):U(3);int st=(int)fmaxf(2,U(5));for(int q=0;q*st<h;q++)c.rect((int)(tx+i*U(9)),(int)(by-(q+1)*st),(int)U(7),st-1,q*st>mh*.7f?th.main:a);}}
void Dash::car(){int t0=(int)top();float H=c.H-t0;char b[24];c.rect(0,0,c.W,c.H,th.back);float r=fminf(H*.43f,c.W*.25f),x=r+U(14),y=t0+H*.54f,f=sat(kph_/100);
  for(int i=0;i<=20;i++){float g=-2.3f+4.6f*i/20,o=r,n=r-U(i%5?7:12);bool on=i<=f*20+.01f;c.line(x+sinf(g)*n,y-cosf(g)*n,x+sinf(g)*o,y-cosf(g)*o,U(3.2f),on?(i>14?STOP:th.main):th.box,255,false);}
  kmh(b,sizeof b);c.text(x,y-U(3),b,T(36),th.text,1);c.text(x,y+U(22),"km/h",T(10),th.soft,1);
  float lx=x+r+U(18),w=c.W-lx-U(12);static const char*L[3]={"BATTERY","MOTOR","THROTTLE"};float v[3]={batt_/100,sat((28+kph_*.55f)/90),hasThr_?fabsf(thr_):sat(kph_/90)};for(int i=0;i<3;i++){float yy=t0+H*(.2f+.28f*i);if(fitted&&(i==1||(i==0&&!hasBat_)||(i==2&&!hasThr_))){v[i]=0;strcpy(b,"--");}else if(i==0)volt(b,sizeof b);else if(i==1)snprintf(b,sizeof b,"%d C",(int)(28+kph_*.55f));else snprintf(b,sizeof b,"%d%%",(int)(v[2]*100));if(!tiny()&&Canvas::textW(L[i],Canvas::font(T(9)))+Canvas::textW(b,Canvas::font(T(12)))+U(4)>w)c.text(lx,yy-U(13),L[i],T(9),th.soft);else if(!tiny())c.text(lx,yy,L[i],T(9),th.soft);c.text(lx+w,yy,b,T(12),th.text,2);Col k=i==0?(v[0]<.25f?STOP:th.two):i==1?th.three:th.main;float cw=w/10;for(int q=0;q<10;q++)c.rect((int)(lx+q*cw),(int)(yy+U(tiny()?17:10)),(int)fmaxf(2,cw-U(2)),(int)fmaxf(2,U(7)),q<v[i]*10-.05f?k:th.box);}
  if(!tiny()&&!fitted&&!hasThr_)c.text(U(7),t0+U(10),"DEMO",T(9),th.soft);}
// ---------------------------------------------------------------- trail: how far the truck leans, and the g-force
void Dash::num(float x,float y,int v,float s,Col k){char b[12];snprintf(b,sizeof b,"%d",v);float w=Canvas::textW(b,Canvas::font(s));c.text(x,y,b,s,k,1);float r=fmaxf(1.4f,s*.13f);c.ring(x+w/2+r+1,y-s*.28f,r,fmaxf(.8f,s*.045f),k);}
void Dash::truck(float x,float y,float z,float a,bool side){ // z = half the truck's width on the screen, a = degrees clockwise
  float s=sinf(a*PI_/180),q=cosf(a*PI_/180);auto P=[&](float u,float v){return P2{x+(u*q-v*s)*z,y+(u*s+v*q)*z};};auto quad=[&](float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,Col k){P2 p[4]={P(x0,y0),P(x1,y1),P(x2,y2),P(x3,y3)};c.poly(p,4,k);};
  P2 g0=P(-1.25f,1.02f),g1=P(1.25f,1.02f);c.line(g0.x,g0.y,g1.x,g1.y,fmaxf(1.2f,z*.09f),th.main); // the ground under it
  if(side){ // nose to the right
    quad(-1,-.1f,1,-.1f,1,.38f,-1,.38f,th.two);quad(-.42f,-.72f,.2f,-.72f,.48f,-.08f,-.42f,-.08f,th.two);quad(-.3f,-.6f,.13f,-.6f,.34f,-.12f,-.3f,-.12f,INK);quad(-1,-.22f,-.5f,-.22f,-.5f,-.08f,-1,-.08f,WHITE);
    for(int i=-1;i<2;i+=2){P2 w=P(i*.62f,.56f);c.circle(w.x,w.y,z*.42f,TYRE);c.circle(w.x,w.y,z*.19f,th.soft);}
  }else{ // from behind
    for(int i=-1;i<2;i+=2)quad(i*.62f,.1f,i*1.f,.1f,i*1.f,.98f,i*.62f,.98f,TYRE);quad(-.6f,.52f,.6f,.52f,.6f,.64f,-.6f,.64f,th.soft);
    quad(-.8f,-.12f,.8f,-.12f,.8f,.44f,-.8f,.44f,th.two);quad(-.52f,-.8f,.52f,-.8f,.68f,-.1f,-.68f,-.1f,th.two);quad(-.42f,-.68f,.42f,-.68f,.54f,-.2f,-.54f,-.2f,INK);
    for(int i=-1;i<2;i+=2)quad(i*.56f,.02f,i*.72f,.02f,i*.72f,.26f,i*.56f,.26f,STOP);}}
void Dash::trail(){int t0=(int)top();float H=c.H-t0;bool tn=tiny(),tall=H>c.W*.72f,no=fitted&&!hasMot_;char b[64];c.rect(0,0,c.W,c.H,th.back);
  float foot=tn?0:U(24),cw=tall?c.W/2.f:c.W/3.f,ch=tall?(H-foot)/2:H-foot;static const char*L[3]={"ROLL","PITCH","G-FORCE"};
  for(int i=0;i<3;i++){float w=tall&&i==2?c.W:cw,x=tall?(i==2?c.W/2.f:cw*(i+.5f)):cw*(i+.5f),y0=t0+(tall&&i==2?ch:0),ns=T(tn?16:20),lab=tn?0:U(16),y=y0+lab+(ch-lab-ns*1.2f)*.5f,r=fminf((ch-lab-ns*1.2f)*.5f,w*.42f),ny=y0+ch-ns*.62f;
    if(!tn)c.text(x,y0+U(11),L[i],T(9),th.soft,1);
    if(i<2){float v=i?pit_:rol_;bool bad=fabsf(v)>=35;truck(x,y-r*.10f,r*.62f,i?-v:v,i==1);if(no)c.text(x,ny,"--",ns,th.soft,1);else num(x,ny,(int)lroundf(fabsf(v)),ns,bad?(light(th.back)?STOP:rgb(255,96,72)):th.text);}
    else{ if(tall){x=c.W*.36f;} c.circle(x,y,r*.94f,th.bar);c.ring(x,y,r*.94f,fmaxf(1,U(2)),th.box);c.ring(x,y,r*.47f,fmaxf(.8f,U(1)),th.box);c.line(x-r*.9f,y,x+r*.9f,y,1,th.box);c.line(x,y-r*.9f,x,y+r*.9f,1,th.box);
      float dx=gy_,dy=gx_,l=hypotf(dx,dy);if(l>1){dx/=l;dy/=l;}c.circle(x+dx*r*.80f,y+dy*r*.80f,fmaxf(2.5f,U(5)),l>.8f?STOP:th.main); // the dot goes where a loose load would slide, edge = 1 g
      if(no)strcpy(b,"--");else snprintf(b,sizeof b,"%.1f g",hypotf(gx_,gy_));if(tall)c.text(c.W*.72f,y,b,T(26),th.text,1);else c.text(x,ny,b,ns,th.text,1);} }
  if(!tall)for(int i=1;i<3;i++)c.rect((int)(cw*i),t0+(int)U(8),1,(int)(ch-U(12)),th.box);
  if(!tn){float y=c.H-foot;c.rect(0,(int)y,c.W,(int)foot+1,th.box);if(no)strcpy(b,"No motion sensor found");else snprintf(b,sizeof b,"%s   roll %d   pitch %d   %.1f g   %d km/h",fitted||hasMot_?"MAX":"DEMO MAX",(int)lroundf(maxR_),(int)lroundf(maxP_),maxG_,(int)(top_+.5f));c.text(c.W/2.f,y+foot/2,b,T(10),th.text,1,c.W-U(8));}}
// ---------------------------------------------------------------- run: what the car's own GPS has recorded
void Dash::runV(){int t0=(int)top();float H=c.H-t0;bool tn=tiny(),tall=H>c.W*.72f,demo=run_.state==R_NONE;char b[48];c.rect(0,0,c.W,c.H,th.back);
  Run r=run_;if(demo){r.m=odo_;r.secs=now_/1000;r.top=top_;} bool on=r.state==R_ON;float foot=U(tn?30:24),mh=tall?(H-foot)*.5f:H-foot,mw=tall?c.W:c.W*.42f,g=U(6);
  c.rrect(g,t0+g,mw-2*g+(tall?0:g),mh-2*g,U(5),th.bar); // the line driven, north up
  float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;for(int i=0;i<ntl_;i++){x0=fminf(x0,tl_[i].x);x1=fmaxf(x1,tl_[i].x);y0=fminf(y0,tl_[i].y);y1=fmaxf(y1,tl_[i].y);}
  float bx=g,by=t0+g,bw=mw-2*g+(tall?0:g),bh=mh-2*g;if(ntl_>1){float pd=U(11),s=fminf((bw-2*pd)/fmaxf(x1-x0,8),(bh-2*pd)/fmaxf(y1-y0,8)),ox=bx+bw/2-(x0+x1)/2*s,oy=by+bh/2+(y0+y1)/2*s;for(int i=1;i<ntl_;i++)c.line(ox+tl_[i-1].x*s,oy-tl_[i-1].y*s,ox+tl_[i].x*s,oy-tl_[i].y*s,fmaxf(1.4f,U(2.6f)),th.main);
    c.circle(ox+tl_[0].x*s,oy-tl_[0].y*s,fmaxf(1.8f,U(3.4f)),th.two);c.circle(ox+tl_[ntl_-1].x*s,oy-tl_[ntl_-1].y*s,fmaxf(2.2f,U(4.6f)),th.text);}
  else c.text(bx+bw/2,by+bh/2,"no line yet",T(10),th.soft,1,bw-4);
  char d[16],t[16],k[16];if(r.m<999.5f)snprintf(d,sizeof d,"%d m",(int)(r.m+.5f));else snprintf(d,sizeof d,"%.2f km",r.m/1000);if(r.secs<3600)snprintf(t,sizeof t,"%d:%02d",(int)(r.secs/60),(int)(r.secs%60));else snprintf(t,sizeof t,"%d:%02d:%02d",(int)(r.secs/3600),(int)(r.secs/60%60),(int)(r.secs%60));snprintf(k,sizeof k,"%d km/h",(int)(r.top+.5f));
  static const char*L[3]={"DISTANCE","TIME","TOP SPEED"};const char*V[3]={d,t,k};float X=tall?U(12):mw+U(8),Y=tall?t0+mh:t0+U(2),W=c.W-X-U(6),h=(tall?H-foot-mh:H-foot)/3;
  for(int i=0;i<3;i++){float y=Y+h*(i+.5f);if(tn){c.text(X,y,V[i],T(i?13:16),i?th.soft:th.text,0,W);continue;}if(tall){c.text(X,y,L[i],T(10),th.soft);c.text(c.W-U(12),y,V[i],T(18),th.text,2);}else{c.text(X,y-h*.25f,L[i],T(9),th.soft);c.text(X,y+h*.16f,V[i],T(19),th.text,0,W);}}
  float y=c.H-foot;c.rect(0,(int)y,c.W,(int)foot+1,th.box);bool blink=now_/600%2;Col dot=on?(blink?rgb(255,72,56):rgb(120,40,34)):r.state==R_FULL||r.state==R_BAD?AMBER:th.soft;c.circle(U(13),y+foot/2,fmaxf(2,U(4)),dot);
  // what it is doing, taking turns with how to get the files
  const char*s=demo?(tn?"DEMO, needs GPS":"DEMO, recording needs a GPS module"):r.state==R_GPS?"Waiting for GPS":r.state==R_READY?"Ready, starts when you drive":on?"Recording":r.state==R_FULL?"Full, no room for more":r.state==R_OFF?"Recording is off":"Storage problem";
  if(demo||(!r.saved&&!on)||now_/4000%2==0){if(on&&r.lost)s="Paused, waiting for GPS";else if(on&&!tn){snprintf(b,sizeof b,"Recording, storage %d%% used",r.used);s=b;}}else if(tn)s="Hold: get runs";else{snprintf(b,sizeof b,"%d run%s saved, hold to get them",r.saved,r.saved==1?"":"s");s=b;}
  c.text(U(24),y+foot/2,s,T(11),th.text,0,c.W-U(30));}
void Dash::shareV(){c.rect(0,0,c.W,c.H,th.back);bool tn=tiny(),tall=c.H>c.W*.72f;float W=c.W,H=c.H;
  float q=tall?fminf(H*.56f,W):fminf(H,W*.55f),qx=tall?(W-q)/2:W-q,qy=tall?H-q:0,X=U(tn?6:12),w=tall?W-2*X:qx-X-U(4),h=tall?H-q:H;if(!qn_){w=W-2*X;h=H;}
  if(qn_){int z=(int)(q/(qn_+3));if(z<1)z=1;float s=(float)z*qn_;c.rect((int)qx,(int)qy,(int)ceilf(q),(int)ceilf(q),rgb(255,255,255));int ox=(int)(qx+(q-s)/2),oy=(int)(qy+(q-s)/2);for(int y=0;y<qn_;y++)for(int x=0;x<qn_;x++)if(qr_[y*qn_+x])c.rect(ox+x*z,oy+y*z,z,z,0);}
  const char*A[2][5]={{"1  JOIN WI-FI",net_,"password",pass_,"press to stop"},{"2  OPEN PAGE","192.168.4.1","to save your runs","","press when done"}};const char**t=A[step_>0];static const float S[5]={11,15,10,16,10};const Col K[5]={th.main,th.text,th.soft,th.text,th.soft};
  for(int i=0;i<5;i++)c.text(X,h*(.12f+.19f*i),t[i],T(S[i]),K[i],0,w);}
void Dash::boot(){c.rect(0,0,c.W,c.H,0);float t=(now_-tview_)/1000.f,a=ease(t*1.6f),o=ease((t-2.1f)*3);int v=(int)(255*a*(1-o));float x=c.W/2.f,y=c.H*.43f,r=c.H*.17f;for(int i=0;i<8;i++){float g=i*.7854f+t*.9f;c.line(x+cosf(g)*r*.86f,y+sinf(g)*r*.86f,x+cosf(g)*r*1.16f,y+sinf(g)*r*1.16f,r*.3f,WHITE,v,false);}c.ring(x,y,r,r*.34f,WHITE,0,7,v);c.circle(x,y,r*.28f,th.main,v);c.text(x,c.H*.76f,"RC DRIVE",T(15),WHITE,1,0,v);c.text(x,c.H*.90f,"v" DASH_VERSION,T(9),GREY,1,0,v);}
void Dash::toast(){if(!note_)return;uint32_t t=now_-tnote_;if(t>5200){note_=false;return;}float k=ease(t/260.f)*(1-ease(((float)t-4900)/300)),h=U(tiny()?58:44),y=top()-h+h*k;c.rect(0,(int)y,c.W,(int)h,th.box);c.rect(0,(int)(y+h-fmaxf(1,U(3))),c.W,(int)fmaxf(1,U(3)),th.main);icon(3,U(26),y+h*.46f,U(26));c.text(U(50),y+h*.27f,nt_,T(13),th.text,0,c.W-U(58));c.text(U(50),y+h*.66f,nb_,T(11),th.soft,0,c.W-U(58));}
void Dash::tick(uint32_t ms){if(!last_){last_=ms;tview_=ms;pk_=kph_;ph_=ch_;snd.play(S_START);}now_=ms;dt_=(ms-last_)/1000.f;last_=ms;if(dt_>.25f)dt_=.25f;sim();sensors(); if(autoNight){int h=ph.hh>=0?((ph.hh*60+ph.mm+(int)((now_-ph.tsync)/60000))/60)%24:12;night=h>=19||h<6;}
  if(v_==V_HOME&&prev_!=-1&&now_-tview_>2600){prev_=-1;go(V_NAV);} // first start: straight on to the map
  if(v_==V_BOOT&&now_-tview_>2500){v_=V_HOME;tview_=now_;} }
void Dash::draw(uint16_t*buf,int y0,int y1){
  c.strip(buf,y0,y1);switch(v_){case V_BOOT:boot();return;case V_HOME:homeV();break;case V_NAV:nav();break;case V_MUSIC:music();break;case V_CAR:car();break;case V_TRAIL:trail();break;case V_RUN:runV();break;case V_SHARE:shareV();return;}toast();bar();}
