// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Records the car's own GPS as small fixed-size points and turns them into a standard GPX 1.1 file. Portable, tested on the PC.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
struct TrackPt{ uint32_t t;int32_t la,lo;int16_t ele,roll,pitch;uint16_t kph,volt;uint8_t sats,flags; }; // seconds since 1970 UTC, 1e-7 degrees, quarter metres, tenths of a degree, hundredths of km/h, hundredths of a volt
enum{TP_NEW=1,TP_ELE=2,TP_TILT=4,TP_VOLT=8}; // NEW = the line starts again here, after a gap
static_assert(sizeof(TrackPt)==24,"saved runs depend on this size");
static const char TRACK_MAGIC[8]={'R','C','T','R','K','1',24,0}; // first 8 bytes of every saved run
static inline double trackDist(const TrackPt&a,const TrackPt&b){double d=((double)b.lo-a.lo);d-=d>1.8e9?3.6e9:d<-1.8e9?-3.6e9:0;return hypot((b.la-a.la)*.0111194927,d*.0111194927*cos(a.la*1.7453292519943e-9));} // metres
static inline bool trackOk(const TrackPt&p){return p.t>1704067200u&&p.la>=-900000000&&p.la<=900000000&&p.lo>=-1800000000&&p.lo<=1800000000;} // a real place, and a date after 2023
// Distance, time and top speed of a run. Gaps count for neither distance nor time.
struct TrackSum{ double m=0;uint32_t secs=0,n=0,t0=0,t1=0;float top=0;TrackPt last={};
  void add(const TrackPt&p){if(!n)t0=p.t;else if(!(p.flags&TP_NEW)){m+=trackDist(last,p);if(p.t>last.t)secs+=p.t-last.t;}t1=p.t;top=fmaxf(top,p.kph/100.f);last=p;n++;} };
// Decides which positions are worth keeping. A run begins when the car really moves, so switching on at the bench saves nothing.
class Track{
  TrackPt wait_={},keep_={};bool have_=false,on_=false;
public:
  TrackSum sum;
  void reset(){*this=Track();} bool started()const{return on_;}
  // up to 2 points to save go into out; returns how many. ele, roll, pitch: NAN = unknown, volt 0 = unknown
  int add(int64_t utc,double lat,double lon,float kph,float ele,int sats,float roll,float pitch,float volt,TrackPt out[2]){
    if(utc<=1704067200||utc>4294967295LL||!(fabs(lat)<=90&&fabs(lon)<=180))return 0;auto lim=[](float v,float m){return v<-m?-m:v>m?m:v;};
    TrackPt p={};p.t=(uint32_t)utc;p.la=(int32_t)lround(lat*1e7);p.lo=(int32_t)lround(lon*1e7);p.kph=(uint16_t)lroundf(kph>0?lim(kph,650)*100:0);p.sats=(uint8_t)(sats<0?0:sats>99?99:sats);
    if(isfinite(ele)){p.ele=(int16_t)lroundf(lim(ele,8000)*4);p.flags|=TP_ELE;} if(isfinite(roll)&&isfinite(pitch)){p.roll=(int16_t)lroundf(lim(roll,180)*10);p.pitch=(int16_t)lroundf(lim(pitch,180)*10);p.flags|=TP_TILT;} if(volt>0){p.volt=(uint16_t)lroundf(lim(volt,99)*100);p.flags|=TP_VOLT;}
    if(!on_){ if(!have_||p.t<wait_.t||p.t-wait_.t>300){wait_=p;have_=true;return 0;} double d=trackDist(wait_,p);if(d>200){wait_=p;return 0;} if(p.t==wait_.t)return 0;
      if(d<5||(kph<2&&d<15)){if(kph<1)wait_.t=p.t;return 0;} // standing still wanders a few metres
      on_=true;wait_.flags|=TP_NEW;out[0]=wait_;out[1]=p;sum.add(wait_);sum.add(p);keep_=p;return 2; }
    int64_t dt=(int64_t)p.t-keep_.t;if(dt<=0&&dt>-10)return 0;double d=trackDist(keep_,p);
    if(dt<0||dt>60||d>50+dt*90.)p.flags|=TP_NEW;                          // lost the satellites, or an impossible jump
    else if(!(d>=5||(d>=1&&kph>=1)||dt>=15))return 0;                           // a point a second on the move, four a minute standing
    if(!(p.flags&TP_NEW)&&d<5&&kph<1){p.la=keep_.la;p.lo=keep_.lo;}               // standing: don't collect the wander as distance
    out[0]=p;sum.add(p);keep_=p;return 1; }
};
// GPX text, piece by piece into a buffer of at least Gpx::BUF bytes. Each call returns the length.
struct Gpx{ enum{BUF=640}; bool seg=false;
  static void when(uint32_t t,char*o,bool file=false){ uint32_t s=t%86400,z=t/86400+719468,e=z/146097,d=z-e*146097,y=(d-d/1460+d/36524-d/146096)/365,q=d-(365*y+y/4-y/100),m=(5*q+2)/153,D=q-(153*m+2)/5+1,M=m<10?m+3:m-9,Y=y+e*400+(M<=2);
    snprintf(o,24,file?"%04u-%02u-%02u-%02u%02u":"%04u-%02u-%02uT%02u:%02u:%02uZ",(unsigned)Y,(unsigned)M,(unsigned)D,(unsigned)(s/3600),(unsigned)(s/60%60),(unsigned)(s%60)); }
  static int deg(int32_t v,char*o,int n){uint32_t a=v<0?0u-(uint32_t)v:(uint32_t)v;return snprintf(o,n,"%s%u.%07u",v<0?"-":"",(unsigned)(a/10000000),(unsigned)(a%10000000));}
  int head(uint32_t t,const char*version,char*o){seg=false;char w[24];when(t,w);return snprintf(o,BUF,"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gpx version=\"1.1\" creator=\"RC dash %s\" xmlns=\"http://www.topografix.com/GPX/1/1\" xmlns:tpx=\"http://www.garmin.com/xmlschemas/TrackPointExtension/v2\" xmlns:rc=\"urn:rc-dash:1\">\n<metadata><time>%s</time></metadata>\n<trk><name>RC run %.10s %.5s UTC</name><type>RC car</type>\n",version,w,w,w+11);}
  int point(const TrackPt&p,char*o){ char a[16],b[16],w[24];deg(p.la,a,sizeof a);deg(p.lo,b,sizeof b);when(p.t,w);int n=0;
#define PUT(...) n+=snprintf(o+n,BUF-n,__VA_ARGS__)
    if(!seg||(p.flags&TP_NEW)){PUT("%s<trkseg>\n",seg?"</trkseg>\n":"");seg=true;} PUT("<trkpt lat=\"%s\" lon=\"%s\">",a,b);if(p.flags&TP_ELE)PUT("<ele>%.1f</ele>",p.ele/4.);PUT("<time>%s</time>",w);if(p.sats)PUT("<sat>%u</sat>",(unsigned)p.sats);
    PUT("<extensions><tpx:TrackPointExtension><tpx:speed>%.2f</tpx:speed></tpx:TrackPointExtension>",p.kph/360.);if(p.flags&TP_TILT)PUT("<rc:roll>%.1f</rc:roll><rc:pitch>%.1f</rc:pitch>",p.roll/10.,p.pitch/10.);if(p.flags&TP_VOLT)PUT("<rc:battery>%.2f</rc:battery>",p.volt/100.);
    PUT("</extensions></trkpt>\n");
#undef PUT
    return n; }
  int tail(char*o){return snprintf(o,BUF,"%s</trk>\n</gpx>\n",seg?"</trkseg>\n":"");} };
