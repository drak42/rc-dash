// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Renders test pictures on the PC and checks the phone protocol.
#include "../src/dash.h"
#include <stdio.h>
#include <stdlib.h>
#include <chrono>
static uint16_t B[320*240+64],B2[320*240];
static void save(const char*d,int w,int h,const char*n){char p[200];snprintf(p,200,"%s/%s_%dx%d.ppm",d,n,w,h);FILE*f=fopen(p,"wb");fprintf(f,"P6 %d %d 255\n",w,h);for(int i=0;i<w*h;i++){int c=B[i];uint8_t q[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};fwrite(q,1,3,f);}fclose(f);}
int fails=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %s\n",#x);fails++;}}while(0)
int main(int,char**a){int S[7][2]={{240,135},{160,80},{320,172},{240,240},{320,240},{160,128},{320,170}};
  {int*s=S[atoi(a[2])];int w=s[0],h=s[1];Dash*d=new Dash;for(int i=0;i<64;i++)B[w*h+i]=0xBEEF;d->begin(B,w,h);uint32_t t=1000;auto run=[&](int ms){for(int i=0;i<ms;i+=40)d->frame(t+=40);};auto feed=[&](const char*x){d->feed(x,strlen(x));};
    run(1200);save(a[1],w,h,"1boot");run(2600);save(a[1],w,h,"2home");CHECK(d->view()==V_HOME);run(9000);CHECK(d->view()==V_NAV);save(a[1],w,h,"3nav");run(11500);save(a[1],w,h,"4alert");run(15000);d->night=true;d->autoNight=false;run(80);save(a[1],w,h,"5night");d->night=false;d->go(V_MUSIC);run(400);save(a[1],w,h,"6music");d->go(V_CAR);run(400);save(a[1],w,h,"7rig");
    d->go(V_TRAIL);run(3000);save(a[1],w,h,"7trail");for(int i=0;i<30;i++){d->setMotion(-12,38,.35f,-.6f,2.4f);run(40);}save(a[1],w,h,"7trail2");
    d->go(V_RUN);run(400);CHECK(d->view()==V_RUN);d->next();CHECK(d->view()==V_HOME);
    {Dash*e=new Dash;e->fitted=true;e->begin(B,w,h);uint32_t u=1000;auto step=[&]{for(int i=0;i<10;i++)e->frame(u+=100);};for(int i=0;i<4;i++)step();e->go(V_RUN);CHECK(e->view()!=V_RUN);Run r;r.state=R_READY;r.saved=3;e->setRun(r);e->go(V_RUN);CHECK(e->view()==V_RUN);r.state=R_ON;r.used=6;r.top=21;double x=0,y=0,g=0;
     for(int i=0;i<460;i++){g+=.045*sin(i*.031)+.02;x+=2.6*sin(g);y+=2.6*cos(g);r.m+=2.6f;r.secs++;e->setGps(-36.8485+y/111195,174.7633+x/88970,9.4f,90);e->setRun(r);step();}save(a[1],w,h,"7wrun");for(int k=R_GPS;k<=R_BAD;k++){r.state=k;e->setRun(r);step();}delete e;}
    d->go(V_NAV);d->setLink(true);run(500);save(a[1],w,h,"8toast");run(6000);
    feed("T:8,05\nB:64\nG:0,0,23,40\nL:50\nS:Queen Street\nR:c\nR:2,-10,-200,0,0,60,140,90,400\nR:1,-200,40,0,0,220,-60\nR:0,60,140,-120,200\nR:e\nM:Song|Artist|1|30|200\n");run(3000);save(a[1],w,h,"9phone");CHECK(d->ph.hh==8&&d->ph.mm==5);CHECK(d->ph.batt==64);CHECK(!strcmp(d->ph.street,"Queen Street"));CHECK(!strcmp(d->ph.artist,"Artist"));CHECK(d->ph.fix);
    // real directions: over the real streets, then without a position (big sign)
    feed("D:1|350 m|Queen Street|8:21\n");run(200);save(a[1],w,h,"Areal");CHECK(d->ph.nav&&d->ph.ndir==1);d->ph.fix=false;feed("D:-2|1.2 km|High St towards Tollgate Rd|8:21\n");run(80);save(a[1],w,h,"Bbig");feed("D:6|80 m|Take the 2nd exit onto SH1|8:21\n");run(80);save(a[1],w,h,"Cround");
    for(int i=-12;i<13;i++){char q[40];snprintf(q,40,"D:%d|9999 yd|x|\n",i);feed(q);run(40);}feed("D:\n");CHECK(!d->ph.nav);
    // colours: every theme draws, a broken palette changes nothing, your own is kept beside the ready-made ones
    d->setLink(false);d->setLink(true);run(6000);feed("C:9\nC:6\nC:-1\nC:x\n");CHECK(d->theme()==0&&!d->hasOwn);
    for(const char*x:{"P:\n","P:112233\n","P:112233,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB\n","P:112233,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB,CCDDE\n","P:112233,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB,CCDDEEF\n","P:112233,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB,CCDDEE,1\n","P:11223g,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB,CCDDEE\n"}){feed(x);CHECK(!d->hasOwn&&d->theme()==0);}
    feed("P:112233,445566,778899,AABBCC,DDEEFF,001122,334455,667788,99AABB,ccddee\n");CHECK(d->hasOwn&&d->theme()==NTHEMES&&d->own[0]==0x112233&&d->own[9]==0xCCDDEE);d->nextTheme();CHECK(d->theme()==0);for(int i=0;i<NTHEMES;i++)d->nextTheme();CHECK(d->theme()==NTHEMES);
    {uint32_t z=1000;for(int i=0;i<NTHEMES;i++){Dash*e=new Dash;e->begin(B,w,h);char q[8];snprintf(q,8,"C:%d\n",i);e->feed(q,strlen(q));CHECK(e->theme()==i);z=1000;auto to=[&](int v,int ms){if(v)e->go(v);for(int k=0;k<ms;k+=40)e->frame(z+=40);char n[24];snprintf(n,24,"T%d_%d%s",i,v,e->night?"n":"");save(a[1],w,h,n);};
      for(int k=0;k<3000;k+=40)e->frame(z+=40);to(V_HOME,800);to(V_NAV,9000);e->autoNight=false;e->night=true;to(V_NAV,80);e->night=false;to(V_MUSIC,400);to(V_CAR,400);to(V_TRAIL,1500);to(V_RUN,400);delete e;}}
    feed("C:0\n");CHECK(d->theme()==0&&d->hasOwn);
    // rubbish from the air must not break anything
    srand(3);for(int k=0;k<4000;k++){char q[300];int n=rand()%299;for(int i=0;i<n;i++)q[i]=rand()%4?"TGBLSMNVRDOAEHKCP:,|-0123456789ce\n"[rand()%35]:(char)rand();d->feed(q,n);if(k%50==0)run(40);}feed("\nG:nan,1,2,3\nG:1e30,0,0,0\nT:99,99\n");run(200);CHECK(isfinite(d->ph.x));CHECK(d->ph.hh<24);
    // strips must give exactly the same picture as the whole screen
    for(int v=V_HOME;v<V_COUNT;v++){d->go(v);d->tick(t+=700);d->draw(B,0,h);int r=(h+2)/3;for(int y=0;y<h;y+=r){int e=y+r>h?h:y+r;d->draw(B2+y*w,y,e);}CHECK(!memcmp(B,B2,w*h*2));}
    d->setLink(false);d->go(V_NAV);for(int i=0;i<2400;i++)d->frame(t+=170);for(int i=0;i<64;i++)CHECK(B[w*h+i]==0xBEEF);
    auto q=std::chrono::steady_clock::now();for(int i=0;i<300;i++)d->frame(t+=33);printf("%dx%d nav %.2f ms a frame on this PC\n",w,h,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-q).count()/300);}
  printf(fails?"%d checks failed\n":"all checks passed\n",fails);return fails!=0;}
