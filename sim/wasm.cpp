// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// The same dash for the browser
#include "../src/dash.h"
static uint16_t B[320*240]; static uint32_t O[320*240]; static char IN[1024]; static Dash D; static int W,H;
#define EX(n) __attribute__((export_name(#n)))
extern "C"{
EX(init) void init_(int w,int h){W=w;H=h;D=Dash();D.begin(B,w,h);}
EX(frame) uint32_t*frame_(uint32_t t){D.frame(t);for(int i=0;i<W*H;i++){uint32_t c=B[i],r=(c>>11)*255/31,g=((c>>5)&63)*255/63,b=(c&31)*255/31;O[i]=0xFF000000u|b<<16|g<<8|r;}return O;}
EX(input) char*input_(){return IN;} EX(feed) void feed_(int n){D.feed(IN,n<0?0:n>1024?1024:n);} EX(next) void next_(){D.next();} EX(home) void home_(){D.home();} EX(view) int view_(){return D.view();}
EX(link) void link_(int on){D.setLink(on);} EX(night) void night_(int m){D.autoNight=m==2;if(m<2)D.night=m;} EX(motion) void mot_(float p,float r,float x,float y){D.setMotion(p,r,x,y);} EX(demo) void demo_(int on){D.demoSound=on;}
EX(themes) int nth_(){return NTHEMES;} EX(theme) int th_(){return D.theme();} EX(theme_name) const char*thn_(int i){return i>=0&&i<NTHEMES?THEMES[i].name:"";} EX(theme_rgb) const uint32_t*thc_(int i){return i>=0&&i<NTHEMES?THEMES[i].c:D.own;}
EX(sound) int16_t*sound_(int n){static int16_t S[4096];D.snd.render(S,n>4096?4096:n);return S;} EX(throttle) void thr_(float v){D.setThrottle(v);} }
