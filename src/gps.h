// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Reads the text every GPS module sends (NMEA: RMC and GGA lines). Portable, tested on the PC.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
class Gps{
  char l_[100];int n_=0;
  static double deg(const char*s,char h){double v=atof(s);int d=(int)(v/100);v=d+(v-d*100)/60;return h=='S'||h=='W'?-v:v;}
  bool line(){
    char*st=strchr(l_,'*');if(l_[0]!='$'||!st||!st[1]||!st[2])return false;uint8_t x=0;for(char*p=l_+1;p<st;p++)x^=(uint8_t)*p;if(strtoul(st+1,nullptr,16)!=x)return false;good++;*st=0;
    char*f[20];int n=0;f[n++]=l_;for(char*p=l_;*p&&n<20;p++)if(*p==','){*p=0;f[n++]=p+1;} if(strlen(f[0])<6)return false;const char*t=f[0]+3;
    if(!strcmp(t,"GGA")&&n>7){sats=atoi(f[7]);ele=n>9&&*f[6]>'0'&&*f[9]?(float)atof(f[9]):NAN;return false;}
    if(strcmp(t,"RMC")||n<10)return false; if(*f[2]!='A'){fix=false;return false;}
    if(!*f[3]||!*f[5])return false;double a=deg(f[3],*f[4]),o=deg(f[5],*f[6]);if(!(fabs(a)<=90&&fabs(o)<=180))return false;lat=a;lon=o;kph=(float)(atof(f[7])*1.852);hdg=*f[8]&&kph>3?(float)atof(f[8]):-1; // direction means nothing at walking pace
    if(strlen(f[1])>=6&&strlen(f[9])>=6){auto two=[](const char*s){return(s[0]-'0')*10+s[1]-'0';};int y=2000+two(f[9]+4),m=two(f[9]+2),d=two(f[9]);y-=m<=2;int e=y/400,q=y-e*400,j=(153*(m+(m>2?-3:9))+2)/5+d-1;utc=((int64_t)e*146097+q*365+q/4-q/100+j-719468)*86400+two(f[1])*3600+two(f[1]+2)*60+two(f[1]+4);}
    fix=true;return true;}
public:
  double lat=0,lon=0;float kph=0,hdg=-1,ele=NAN;int sats=0;bool fix=false;int64_t utc=0;uint32_t good=0; // good = lines with a right checksum
  bool feed(char c){if(c=='$')n_=0;if(c=='\n'||c=='\r'){l_[n_]=0;bool r=n_>8&&line();n_=0;return r;}if(n_<(int)sizeof l_-1)l_[n_++]=c;else n_=0;return false;} // true = a new position
};
