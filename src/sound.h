// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Makes the engine sound and the short tones, 16000 samples a second. Portable: the ESP32 and the browser play the same.
#pragma once
#include <stdint.h>
#include <math.h>
enum Tone{S_NONE,S_HORN,S_MESSAGE,S_TURN,S_WARN,S_START,S_CLICK,S_COUNT};
class Sound{
  struct Note{int16_t f,g,ms;}; // two tones together, for so long
  static const Note*notes(int k){static const Note H[]={{420,526,620},{0,0,0}},M[]={{880,0,90},{1318,0,190},{0,0,0}},T[]={{1046,0,80},{0,0,50},{1046,0,80},{0,0,50},{1396,0,150},{0,0,0}},W[]={{700,0,150},{0,0,70},{700,0,150},{0,0,70},{700,0,260},{0,0,0}},S[]={{392,0,110},{523,0,110},{659,0,110},{784,0,260},{0,0,0}},C[]={{1600,0,14},{0,0,0}};
    static const Note*const A[S_COUNT]={nullptr,H,M,T,W,S,C};return k>0&&k<S_COUNT?A[k]:nullptr;}
  volatile int want_=0;volatile uint32_t seq_=0;uint32_t seen_=0; const Note*nt_=nullptr;int left_=0,len_=0; float pa_=0,pb_=0,fire_=0,amp_=0,env_=0,r_=700,ld_=0,lp_=0,nz_=0,hp_=0;int cyl_=0;uint32_t rnd_=1;
  static float tri(float p){return p<.5f?4*p-1:3-4*p;}
public:
  static const int RATE=16000; volatile float rpm=0,load=0,vol=.7f; // rpm 0 = engine off, load 0..1, vol 0..1
  void play(int k){want_=k;seq_=seq_+1;}
  void render(int16_t*o,int n){
    if(seen_!=seq_){seen_=seq_;nt_=notes(want_);left_=len_=nt_?nt_->ms*RATE/1000:0;pa_=pb_=0;}
    static const float LV[8]={1,.72f,.9f,.66f,.96f,.78f,.86f,.6f}; float R=rpm,L=load,V=vol;
    for(int i=0;i<n;i++){
      float on=R>0?1:0;amp_+=(on-amp_)*.0004f;if(on)r_+=(R-r_)*.0012f;ld_+=(L-ld_)*.002f;float e=0;
      if(amp_>.001f){ // eight cylinders, each fires a little differently: that makes the burble
        fire_+=r_*4/60/RATE;if(fire_>=1){fire_-=1;cyl_=(cyl_+1)&7;env_=LV[cyl_];}
        env_*=.9935f-.0012f*ld_;rnd_=rnd_*1664525u+1013904223u;nz_+=(((int32_t)rnd_)/2147483648.f-nz_)*.35f;
        float w=sinf(fire_*6.2832f*1.0f)*.55f+sinf(fire_*6.2832f*3)*.22f;lp_+=((w+nz_*(.35f+.5f*ld_))*env_-lp_)*(.18f+.3f*ld_);hp_+=(lp_-hp_)*.01f;e=(lp_-hp_)*(.75f+.5f*ld_)*amp_;}
      float t=0;if(nt_){int q=len_-left_;float g=fminf(1,fminf(q/60.f,left_/160.f));if(nt_->f){pa_+=nt_->f/(float)RATE;if(pa_>=1)pa_-=1;t=tri(pa_);if(nt_->g){pb_+=nt_->g/(float)RATE;if(pb_>=1)pb_-=1;t=(t+tri(pb_))*.6f;}t*=g*.6f;}if(--left_<=0){nt_++;if(nt_->ms)left_=len_=nt_->ms*RATE/1000;else nt_=nullptr;}}
      float s=(e*(nt_?.5f:1)+t)*V;s=s/(1+fabsf(s)*.35f);o[i]=(int16_t)(fmaxf(-1,fminf(1,s))*32000);}
  }
};
