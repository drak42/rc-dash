// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Android link through the free app Gadgetbridge: reads the text it sends to Espruino devices (GB({"t":"notify",..}) and setTime(..))
// and turns it into the same lines the phone page sends. Written from the published message format. Portable, so it is tested on the PC.
#pragma once
#include "ios.h"
class Android{
public:
  Ios::Out out=nullptr; bool pageGps=false; // pageGps: the phone page is already sending positions, so leave those alone
  void reset(){n_=0;kn_=0;org_=false;sat_=false;ask_=false;title_[0]=artist_[0]=0;dur_=pos_=0;play_=false;}
  bool wantsGps(){bool a=ask_;ask_=false;return a;} // the app asked whether we need positions: answer once
  static const char*gpsOn(){return "{\"t\":\"gps_power\",\"status\":true}\n";}
  void feed(const uint8_t*p,int n){for(int i=0;i<n;i++){char k=(char)p[i];if(k=='\n'){b_[n_]=0;line();n_=0;}else if(k==16&&n_==0)continue;else if(n_<(int)sizeof b_-1)b_[n_++]=k;}} // too long: the start is enough
private:
  enum{KEYS=16,VAL=100}; char b_[1200];int n_=0; struct KV{char k[12];char v[VAL];}kv_[KEYS];int kn_=0; bool org_=false,sat_=false,ask_=false; double la0_=0,lo0_=0; char title_[48]="",artist_[40]="";float dur_=0,pos_=0;bool play_=false;
  const char*get(const char*k)const{for(int i=0;i<kn_;i++)if(!strcmp(kv_[i].k,k))return kv_[i].v;return"";}
  void say(const char*s,int n){if(out&&n>0)out(s,n);}
  static void put(char*d,int cap,int&n,uint32_t u){char q[4];int l=0;if(u<0x80)q[l++]=(char)u;else if(u<0x800){q[l++]=(char)(0xC0|u>>6);q[l++]=(char)(0x80|(u&63));}else{q[l++]=(char)(0xE0|u>>12);q[l++]=(char)(0x80|(u>>6&63));q[l++]=(char)(0x80|(u&63));}if(n+l<cap)for(int i=0;i<l;i++)d[n++]=q[i];}
  static int hex(const char*&p,int n){int v=0;for(int i=0;i<n;i++){char c=*p;int h=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(h<0)break;v=v*16+h;p++;}return v;}
  // p is just after the opening quote; stops after the closing one or at the end of the text
  static void str(const char*&p,char*d,int cap){int n=0;while(*p&&*p!='"'){uint32_t u=(uint8_t)*p++;if(u=='\\'){char c=*p;if(!c)break;p++;if(c=='x')u=hex(p,2);else if(c=='u'){u=hex(p,4);if(u>=0xDC00&&u<0xE000)continue;if(u>=0xD800&&u<0xDC00)u='?';}else if(c>='0'&&c<='7'){u=c-'0';for(int i=0;i<2&&*p>='0'&&*p<='7';i++)u=u*8+(*p++-'0');}else u=c=='n'||c=='t'||c=='r'||c=='v'||c=='f'||c=='b'?' ':(uint8_t)c;}
      put(d,cap,n,u<32?' ':u);}d[n]=0;if(*p=='"')p++;}
  static void b64(const char*&p,char*d,int cap){int n=0,bits=0;uint32_t a=0;for(;*p&&*p!='"';p++){char c=*p;int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;if(v<0)continue;a=(a<<6|v)&0xFFFFFF;bits+=6;if(bits>=8){bits-=8;uint32_t u=a>>bits&255;put(d,cap,n,u<32?' ':u);}}d[n]=0;if(*p=='"')p++;if(*p==')')p++;}
  static void skip(const char*&p){int dep=0;char t[4];while(*p){if(*p=='"'){p++;str(p,t,4);continue;}if(*p=='{'||*p=='[')dep++;else if(*p=='}'||*p==']'){if(!dep)return;if(!--dep){p++;return;}}else if(!dep&&*p==',')return;p++;}}
  void fields(const char*p){kn_=0;while(*p&&kn_<KEYS){while(*p==','||*p==' ')p++;if(*p!='"')return;p++;KV&e=kv_[kn_];str(p,e.k,sizeof e.k);while(*p==' ')p++;if(*p!=':')return;p++;while(*p==' ')p++;e.v[0]=0;
      if(*p=='"'){p++;str(p,e.v,VAL);}else if(!strncmp(p,"atob(\"",6)){p+=6;b64(p,e.v,VAL);}else if(*p=='{'||*p=='[')skip(p);else{int n=0;while(*p&&*p!=','&&*p!='}'){if(n<VAL-1)e.v[n++]=*p;p++;}e.v[n]=0;if(!strcmp(e.v,"null"))e.v[0]=0;}kn_++;}}
  static void txt(char*d,int cap,const char*s){Ios::ascii(d,cap,(const uint8_t*)s,(int)strlen(s));}
  static float num(const char*s,float lo,float hi,float bad){char*e;float f=strtof(s,&e);return e!=s&&isfinite(f)&&f>=lo&&f<=hi?f:bad;}
  void line(){
    char s[200],a[64],m[72]; const char*q=strstr(b_,"setTime(");
    if(q&&!strstr(b_,"GB(")){long long t=strtoll(q+8,nullptr,10);const char*z=strstr(q,"setTimeZone(");float tz=z?num(z+12,-14,14,0):0;if(t<1000000000LL||t>99999999999LL)return;int mi=(int)(((t+(long long)(tz*3600))/60)%1440);say(s,snprintf(s,sizeof s,"T:%d,%d\n",mi/60,mi%60));return;}
    if(strncmp(b_,"GB({",4))return;fields(b_+4);const char*t=get("t");
    if(!strcmp(t,"notify")){const char*h=get("title");if(!*h)h=get("sender");if(!*h)h=get("src");const char*o=get("body");if(!*o)o=get("subject");if(!*h&&!*o)return;txt(a,32,*h?h:"Message");txt(m,64,o);say(s,snprintf(s,sizeof s,"N:%s|%s\n",a,m));}
    else if(!strcmp(t,"call")){if(strcmp(get("cmd"),"incoming"))return;const char*h=get("name");if(!*h)h=get("number");txt(a,32,*h?h:"Phone");say(s,snprintf(s,sizeof s,"N:%s|Incoming call\n",a));}
    else if(!strcmp(t,"musicinfo")){char o[48];strcpy(o,title_);txt(title_,sizeof title_,get("track"));txt(artist_,sizeof artist_,get("artist"));dur_=num(get("dur"),0,359999,0);if(strcmp(o,title_))pos_=0;music();}
    else if(!strcmp(t,"musicstate")){play_=!strcmp(get("state"),"play");pos_=num(get("position"),0,359999,0);if(title_[0])music();}
    else if(!strcmp(t,"nav")){static const struct{const char*n;int d;}A[]={{"continue",0},{"left",-1},{"right",1},{"left_slight",-2},{"right_slight",2},{"keep_left",-2},{"keep_right",2},{"left_sharp",-3},{"right_sharp",3},{"uturn_left",-4},{"uturn_right",4},{"roundabout_straight",5},{"roundabout_left",-6},{"roundabout_right",6},{"roundabout_uturn",7},{"offroute",8},{"finish",9}};
      const char*in=get("instr"),*di=get("distance"),*ac=get("action");if(!*in&&!*di&&!*ac){say("D:\n",3);return;}int d=10;for(auto&x:A)if(!strcmp(x.n,ac))d=x.d;char e[16],k[16];txt(a,48,in);txt(k,12,di);txt(e,12,get("eta"));say(s,snprintf(s,sizeof s,"D:%d|%s|%s|%s\n",d,k,a,e));}
    else if(!strcmp(t,"is_gps_active"))ask_=true;
    else if(!strcmp(t,"gps")){if(pageGps){org_=false;return;}bool sat=!strcmp(get("gpsSource"),"gps");if(sat)sat_=true;else if(sat_)return; // rough network positions only until the real thing starts
      char*e;const char*u=get("lat");double la=strtod(u,&e);if(e==u||!isfinite(la)||fabs(la)>85)return;u=get("lon");double lo=strtod(u,&e);if(e==u||!isfinite(lo)||fabs(lo)>180)return;if(num(get("hdop"),0,1e9f,0)>100)return;
      double x=0,y=0;if(org_){double dl=lo-lo0_;if(dl>180)dl-=360;if(dl<-180)dl+=360;x=dl*111320*cos(la0_*.017453292519943);y=(la-la0_)*110574;}if(!org_||fabs(x)>25000||fabs(y)>25000){org_=true;la0_=la;lo0_=lo;x=y=0;}
      float v=num(get("speed"),0,399,0),c=v<2?-1:num(get("course"),0,360,-1);say(s,snprintf(s,sizeof s,"G:%.1f,%.1f,%.1f,%.0f\n",x,y,(double)v,(double)c));}
  }
  void music(){char s[128];say(s,snprintf(s,sizeof s,"M:%s|%s|%d|%d|%d\n",title_,artist_,play_?1:0,(int)pos_,(int)dur_));}
};
