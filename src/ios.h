// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// iPhone link, no app needed: turns Apple's own Bluetooth messages (ANCS notifications, AMS music, CTS time)
// into the same text lines the phone page sends. Portable, so it is tested on the PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
class Ios{
public:
  typedef void(*Out)(const char*line,int n); Out out=nullptr;
  void reset(){n_=need_=0;title_[0]=artist_[0]=0;dur_=pos_=0;play_=false;}
  // text for the screen's font: common accents and curly quotes become plain letters, the rest '?'. Safe on cut-off text.
  static void ascii(char*d,int cap,const uint8_t*s,int n){int k=0;for(int i=0;i<n&&k<cap-1;){uint8_t c=s[i];if(c<128){d[k++]=(c<32||c=='|'||c==127)?' ':(char)c;i++;continue;}
      int len=c>=0xF0?4:c>=0xE0?3:c>=0xC0?2:1;uint32_t u=len==4?c&7:len==3?c&15:c&31;if(len==1||i+len>n){i+=len;continue;}for(int j=1;j<len;j++)u=u<<6|(s[i+j]&63);i+=len;
      static const char L[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";char q='?';if(u>=0xC0&&u<=0xFF)q=L[u-0xC0];else if(u==0x100||u==0x101||u==0x112||u==0x113||u==0x12A||u==0x12B||u==0x14C||u==0x14D||u==0x16A||u==0x16B){q=u<0x110?'A':u<0x120?'E':u<0x140?'I':u<0x160?'O':'U';if(u&1)q+=32;}
      else if(u==0x2018||u==0x2019)q='\'';else if(u==0x201C||u==0x201D)q='"';else if(u==0x2013||u==0x2014)q='-';else if(u==0x2026)q='.';else if(u==0xA0)q=' ';else if(u==0x200E||u==0x200F||(u>=0x202A&&u<=0x202E)||(u>=0x2066&&u<=0x2069)||u==0xFE0F||u==0x200D)continue;d[k++]=q;}
    d[k]=0;}
  // ANCS notification source, 8 bytes. True: ask for details with cmd (14 bytes).
  bool notice(const uint8_t*p,int n,uint8_t*cmd){if(n<8||p[0]!=0||(p[1]&4))return false;               // only new ones, not those already waiting
    need_=0;n_=0;cat_=p[2];memcpy(uid_,p+4,4);cmd[0]=0;memcpy(cmd+1,p+4,4);const uint8_t a[]={1,31,0,3,63,0};memcpy(cmd+5,a,6);need_=1;return true;}
  enum{CMD=11};
  // ANCS data source: the answer may arrive in several pieces
  void detail(const uint8_t*p,int n){if(!need_)return;if(n<0||n_+n>(int)sizeof b_){need_=0;return;}memcpy(b_+n_,p,n);n_+=n;if(n_<5)return;if(b_[0]!=0||memcmp(b_+1,uid_,4)){need_=0;return;}
    char t[32]="",m[64]="";int i=5;for(int k=0;k<2;k++){if(i+3>n_)return;int l=b_[i+1]|b_[i+2]<<8;if(l>200){need_=0;return;}if(i+3+l>n_)return;if(b_[i]==1)ascii(t,sizeof t,b_+i+3,l);else if(b_[i]==3)ascii(m,sizeof m,b_+i+3,l);i+=3+l;}
    need_=0;if(cat_==1)strcpy(m,"Incoming call");char s[128];say(s,snprintf(s,sizeof s,"N:%s|%s\n",t[0]?t:"iPhone",m));}
  // AMS entity update: entity, attribute, flags, text
  void media(const uint8_t*p,int n){if(n<3)return;char v[64];ascii(v,sizeof v,p+3,n-3);
    if(p[0]==2){if(p[1]==0)cp(artist_,v,40);else if(p[1]==2){cp(title_,v,48);pos_=0;}else if(p[1]==3)dur_=num(v);else return;}
    else if(p[0]==0&&p[1]==1){int st=atoi(v);play_=st==1;const char*c=strchr(v,',');if(c&&(c=strchr(c+1,',')))pos_=num(c+1);}else return;
    char s[128];say(s,snprintf(s,sizeof s,"M:%s|%s|%d|%d|%d\n",title_,artist_,play_?1:0,(int)pos_,(int)dur_));}
  // Current Time: year lo, year hi, month, day, hour, minute, second ...
  void time(const uint8_t*p,int n){if(n<7||p[4]>23||p[5]>59)return;char s[24];say(s,snprintf(s,sizeof s,"T:%d,%d\n",p[4],p[5]));}
private:
  uint8_t b_[260],uid_[4]={0},cat_=0;int n_=0,need_=0;char title_[48]="",artist_[40]="";float dur_=0,pos_=0;bool play_=false;
  static float num(const char*s){float f=strtof(s,nullptr);return isfinite(f)&&f>=0&&f<360000?f:0;} static void cp(char*d,const char*s,int n){snprintf(d,n,"%s",s);}
  void say(const char*s,int n){if(out&&n>0)out(s,n);}
};
