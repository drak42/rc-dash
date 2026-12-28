// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Turns raw accelerometer (g) and gyro (degrees a second) readings into pitch, roll and g-force. Portable, tested on the PC.
// Car axes: x forward, y left, z up. pitch + = nose up, roll + = right side down, gx + = speeding up, gy + = pushed left (a left turn).
#pragma once
#include <math.h>
class Motion{
  struct V{float x,y,z;}; static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
  static V unit(V a){float l=sqrtf(dot(a,a));return l>1e-6f?V{a.x/l,a.y/l,a.z/l}:V{0,0,1};}
  V X{1,0,0},Y{0,1,0},Z{0,0,1},up{0,0,1},bias{0,0,0},wl{0,0,0},raw{0,0,1}; float still=0,fall=0,turn=0; bool have=false,known=false;
  V body(V a)const{return{dot(a,X),dot(a,Y),dot(a,Z)};}
public:
  float pitch=0,roll=0,gx=0,gy=0,peak=0,air=0; // peak and air stay until they are taken
  // which way is up on the sensor when the car stands level, and how far its X arrow is turned from straight ahead (degrees, anticlockwise seen from above)
  void mount(float ux,float uy,float uz,float turnDeg){turn=turnDeg;Z=unit({ux,uy,uz});float t=-turn*.0174533f;V f=Z.z<0?V{cosf(t),-sinf(t),0}:V{cosf(t),sinf(t),0};float d=dot(f,Z);V p{f.x-Z.x*d,f.y-Z.y*d,f.z-Z.z*d};if(dot(p,p)<.09f){f={0,0,1};d=dot(f,Z);p={-Z.x*d,-Z.y*d,1-Z.z*d};}X=unit(p);Y=cross(Z,X);have=false;}
  void level(float*o){V z=unit(raw);o[0]=z.x;o[1]=z.y;o[2]=z.z;mount(z.x,z.y,z.z,turn);} // the car stands level now
  void add(float ax,float ay,float az,float wx,float wy,float wz,float dt){
    V a{ax,ay,az},w{wx,wy,wz};if(!(dt>0)||!isfinite(ax+ay+az+wx+wy+wz))return;if(dt>.1f)dt=.1f;float l=sqrtf(dot(a,a)),k=fminf(1,dt*4);
    raw={raw.x+(a.x-raw.x)*k,raw.y+(a.y-raw.y)*k,raw.z+(a.z-raw.z)*k};
    // standing still? then what the gyro says is its own error
    k=fminf(1,dt*3);wl={wl.x+(w.x-wl.x)*k,wl.y+(w.y-wl.y)*k,wl.z+(w.z-wl.z)*k};V d{w.x-wl.x,w.y-wl.y,w.z-wl.z};still=dot(d,d)<4&&dot(wl,wl)<1200&&fabsf(l-1)<.06f?still+dt:0;if(still>1.2f){known=true;k=fminf(1,dt*2);bias={bias.x+(wl.x-bias.x)*k,bias.y+(wl.y-bias.y)*k,bias.z+(wl.z-bias.z)*k};}
    V b=body(a),r=body({w.x-bias.x,w.y-bias.y,w.z-bias.z});const float R=.0174533f*dt;r={r.x*R,r.y*R,r.z*R};
    if(!have){if(l<.5f)return;up=unit(b);have=true;} V c=cross(up,r);up=unit({up.x+c.x,up.y+c.y,up.z+c.z}); // the gyro turns the picture at once
    float off=fabsf(l-1),t=off<.08f?1:off<.3f?(.3f-off)/.22f:0;k=fminf(1,dt/(still>.5f?.4f:known?5:1.5f)*t);V m=unit(b);up=unit({up.x+(m.x-up.x)*k,up.y+(m.y-up.y)*k,up.z+(m.z-up.z)*k}); // gravity slowly corrects it, but not during bumps, and gently while driving
    pitch=atan2f(up.x,sqrtf(up.y*up.y+up.z*up.z))*57.2958f;roll=atan2f(up.y,up.z)*57.2958f;
    V g{b.x-up.x,b.y-up.y,b.z-up.z};k=fminf(1,dt*12);gx+=(g.x-gx)*k;gy+=(g.y-gy)*k;float f=sqrtf(dot(g,g));
    if(l<.4f)fall+=dt;else{if(fall>.15f)air=fall;fall=0;} if(l>=.4f&&f>peak)peak=f; // weightless is a jump, not a knock
  }
  float takePeak(){float p=peak;peak=0;return p;} float takeAir(){float p=air;air=0;return p;}
};
