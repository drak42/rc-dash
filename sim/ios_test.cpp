// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Feeds the iPhone link with messages built to Apple's published formats, whole, in pieces and as rubbish.
#include "../src/ios.h"
#include "../src/dash.h"
#include <string>
static std::string got;static Dash D;static uint16_t B[240*135];static int fails=0;static void out(const char*s,int n){got.assign(s,n);D.feed(s,n);}
#define CHECK(x) do{if(!(x)){printf("FAIL %s  got <%s>\n",#x,got.c_str());fails++;}}while(0)
int main(){Ios p;p.out=out;D.begin(B,240,135);uint8_t cmd[16];uint8_t n[8]={0,0,4,1,9,8,7,6};
  CHECK(p.notice(n,8,cmd));const uint8_t want[Ios::CMD]={0,9,8,7,6,1,31,0,3,63,0};CHECK(!memcmp(cmd,want,Ios::CMD));
  std::string t="M\xC4\x81" "ia",m="Dinner\xE2\x80\x99s on | caf\xC3\xA9",r("\0\x09\x08\x07\x06",5);r+=(char)1;r+=(char)t.size();r+='\0';r+=t;r+=(char)3;r+=(char)m.size();r+='\0';r+=m;
  for(size_t step:{r.size(),(size_t)7,(size_t)1}){got="";p.notice(n,8,cmd);for(size_t i=0;i<r.size();i+=step)p.detail((const uint8_t*)r.data()+i,(int)std::min(step,r.size()-i));CHECK(got=="N:Maaia|Dinner's on   cafe\n"||got=="N:Maia|Dinner's on   cafe\n");}
  n[2]=1;p.notice(n,8,cmd);p.detail((const uint8_t*)r.data(),(int)r.size());CHECK(got=="N:Maia|Incoming call\n");n[1]=4;CHECK(!p.notice(n,8,cmd));n[1]=0;n[0]=2;CHECK(!p.notice(n,8,cmd));n[0]=0;
  auto am=[&](int e,int a,const char*s){std::string q;q+=(char)e;q+=(char)a;q+='\0';q+=s;p.media((const uint8_t*)q.data(),(int)q.size());};
  am(2,0,"Six60");am(2,2,"Don't Forget");am(2,3,"213.5");am(0,1,"1,1.0,42.7");CHECK(got=="M:Don't Forget|Six60|1|42|213\n");CHECK(!strcmp(D.ph.title,"Don't Forget")&&D.ph.playing);am(0,1,"0,0,50");CHECK(!D.ph.playing);am(0,1,"1,nan,nan");
  const uint8_t ct[10]={0xEA,7,12,29,18,45,3,2,0,0};p.time(ct,10);CHECK(got=="T:18,45\n");CHECK(D.ph.hh==18);
  srand(5);for(int i=0;i<200000;i++){uint8_t q[300];int l=rand()%300;for(int j=0;j<l;j++)q[j]=rand();q[0]=rand()%3;q[1]=rand()%4;switch(rand()%4){case 0:p.notice(q,l,cmd);if(rand()%2){q[0]=0;memcpy(q+1,q+4,4);}break;case 1:p.detail(q,l);break;case 2:p.media(q,l);break;default:p.time(q,l);}if(i%5000==0)D.frame(i/50+1);}
  printf(fails?"%d iPhone checks failed\n":"iPhone link checks passed\n",fails);return fails!=0;}
