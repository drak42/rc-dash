// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Small anti-aliased software renderer into an RGB565 buffer. No Arduino code: also runs on a PC and in a browser.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "font_data.h"
typedef uint16_t Col;
constexpr Col rgb(int r,int g,int b){return (Col)(((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3));}
inline Col mix(Col a,Col b,int t){ // t 0..255
  int r=(a>>11),g=(a>>5)&63,l=a&31; r+=(((b>>11)-r)*t)/255; g+=((((b>>5)&63)-g)*t)/255; l+=(((b&31)-l)*t)/255; return (Col)((r<<11)|(g<<5)|l);}
struct P2{float x,y;};
struct Canvas{
  uint16_t*b=nullptr;int W=0,H=0,x0=0,y0=0,x1=0,y1=0,s0=0,s1=0; // s0..s1: the strip being drawn, usually the whole screen
  void init(uint16_t*buf,int w,int h){W=w;H=h;strip(buf,0,h);}
  void strip(uint16_t*buf,int a,int z){b=buf-(intptr_t)a*W;s0=a;s1=z;unclip();}
  void unclip(){x0=0;y0=s0;x1=W;y1=s1;}
  void clip(int x,int y,int w,int h){x0=x<0?0:x;y0=y<s0?s0:y;x1=x+w>W?W:x+w;y1=y+h>s1?s1:y+h;}
  inline void px(int x,int y,Col c,int a){if(x<x0||y<y0||x>=x1||y>=y1||a<=0)return;uint16_t&p=b[y*W+x];p=a>=255?c:mix(p,c,a);}
  void rect(int x,int y,int w,int h,Col c,int a=255){int xa=x<x0?x0:x,xb=x+w>x1?x1:x+w,ya=y<y0?y0:y,yb=y+h>y1?y1:y+h;for(int j=ya;j<yb;j++){uint16_t*p=b+j*W;for(int i=xa;i<xb;i++)p[i]=a>=255?c:mix(p[i],c,a);}}
  void vgrad(int x,int y,int w,int h,Col c,Col d,int a0=255,int a1=255){for(int j=0;j<h;j++){int t=h>1?j*255/(h-1):0;rect(x,y+j,w,1,mix(c,d,t),a0+(a1-a0)*t/255);}}
  void rrect(float x,float y,float w,float h,float r,Col c,int a=255){
    if(r*2>w)r=w/2; if(r*2>h)r=h/2; int ya=(int)floorf(y),yb=(int)ceilf(y+h);
    for(int j=ya;j<yb;j++){ if(j<y0||j>=y1)continue; float cy=j+.5f,dy=0; if(cy<y+r)dy=y+r-cy; else if(cy>y+h-r)dy=cy-(y+h-r);
      if(dy<=0){int xa=(int)lroundf(x),xb=(int)lroundf(x+w);rect(xa,j,xb-xa,1,c,a);continue;}
      float in=r*r-dy*dy, dx=in>0?sqrtf(in):0; float l=x+r-dx,q=x+w-r+dx; if(in<=0&&dy>r+.5f)continue; int xa=(int)ceilf(l+.5f),xb=(int)floorf(q-.5f); if(xb>xa)rect(xa,j,xb-xa,1,c,a);
      for(int i=(int)floorf(x);i<xa;i++){float ex=x+r-(i+.5f);if(ex<0)ex=0;float v=r+.5f-sqrtf(ex*ex+dy*dy);if(v>0){int k=(int)((v>1?1:v)*a);px(i,j,c,k);px((int)lroundf(2*x+w)-1-i,j,c,k);}} } }
  void circle(float cx,float cy,float r,Col c,int a=255){for(int j=(int)floorf(cy-r-1);j<=cy+r+1;j++){if(j<y0||j>=y1)continue;for(int i=(int)floorf(cx-r-1);i<=cx+r+1;i++){float dx=i+.5f-cx,dy=j+.5f-cy,v=r+.5f-sqrtf(dx*dx+dy*dy);if(v>0)px(i,j,c,(int)((v>1?1:v)*a));}}}
  void ring(float cx,float cy,float r,float t,Col c,float a0=0,float a1=7,int a=255){ // angles clockwise from the top
    for(int j=(int)floorf(cy-r-1);j<=cy+r+1;j++)for(int i=(int)floorf(cx-r-1);i<=cx+r+1;i++){float dx=i+.5f-cx,dy=j+.5f-cy,d=sqrtf(dx*dx+dy*dy),v=t/2+.5f-fabsf(d-(r-t/2));if(v<=0)continue;if(a1<6.4f||a0>0){float g=atan2f(dx,-dy);if(g<0)g+=6.2832f;if(a0<0&&g>3.1416f)g-=6.2832f;if(g<a0||g>a1)continue;}px(i,j,c,(int)((v>1?1:v)*a));}}
  void poly(const P2*p,int n,Col c,int a=255){ // even-odd, 4 sub-lines per row
    static uint16_t cov[512]; float mn=1e9f,mx=-1e9f,xl=1e9f,xr=-1e9f; for(int i=0;i<n;i++){mn=fminf(mn,p[i].y);mx=fmaxf(mx,p[i].y);xl=fminf(xl,p[i].x);xr=fmaxf(xr,p[i].x);}
    if(!(mx>mn)||xr<x0||xl>x1||mx<y0||mn>y1)return; int ya=mn<y0?y0:(int)mn,yb=mx>=y1?y1-1:(int)mx,xa=xl<x0?x0:(int)xl,xb=xr>=x1?x1-1:(int)xr; if(xb>=512)xb=511;
    for(int y=ya;y<=yb;y++){ memset(cov+xa,0,(xb-xa+1)*2); bool any=false;
      for(int s=0;s<4;s++){float Y=y+.125f+s*.25f,X[16];int k=0;
        for(int i=0,j=n-1;i<n&&k<16;j=i++){float u=p[i].y,v=p[j].y;if((u<=Y)!=(v<=Y))X[k++]=p[i].x+(Y-u)*(p[j].x-p[i].x)/(v-u);}
        for(int i=1;i<k;i++){float t=X[i];int j=i;while(j&&X[j-1]>t){X[j]=X[j-1];j--;}X[j]=t;}
        for(int i=0;i+1<k;i+=2){float l=fmaxf(X[i],(float)xa),r=fminf(X[i+1],(float)xb+1);if(r<=l)continue;any=true;int il=(int)l,ir=(int)r;if(il==ir){cov[il]+=(uint16_t)((r-l)*64);continue;}cov[il]+=(uint16_t)((il+1-l)*64);for(int q=il+1;q<ir;q++)cov[q]+=64;if(ir<=xb)cov[ir]+=(uint16_t)((r-ir)*64);}}
      if(any){uint16_t*o=b+y*W;for(int x=xa;x<=xb;x++){int v=cov[x];if(v){v=v>=255?a:v*a/255;o[x]=v>=255?c:mix(o[x],c,v);}}} } }
  void line(float ax,float ay,float bx,float by,float w,Col c,int a=255,bool cap=true){float dx=bx-ax,dy=by-ay,l=sqrtf(dx*dx+dy*dy);if(l>1e-3f){dx*=w/2/l;dy*=w/2/l;P2 q[4]={{ax-dy,ay+dx},{bx-dy,by+dx},{bx+dy,by-dx},{ax+dy,ay-dx}};poly(q,4,c,a);}if(cap&&a>=255){circle(ax,ay,w/2,c);circle(bx,by,w/2,c);}}
  // ---- text
  static const Font&font(float px){int k=0;for(int i=1;i<NFONTS;i++)if(fabsf(FONTS[i].size-px)<fabsf(FONTS[k].size-px))k=i;return FONTS[k];}
  static float textW(const char*s,const Font&f){int w=0;for(;*s;s++){uint8_t c=*s;w+=f.g[(c<32||c>126)?'?'-32:c-32].adv4;}return w/4.f;}
  // align 0 left, 1 centre, 2 right; y is the middle of a capital letter; mw cuts long text with ..
  void text(float x,float y,const char*s,float size,Col c,int al=0,float mw=0,int a=255){const Font&f=font(size);char t[72];strncpy(t,s,71);t[71]=0;
    if(mw>0&&textW(t,f)>mw){int n=strlen(t);while(n>0){t[n]=0;if(textW(t,f)+textW("..",f)<=mw)break;n--;}while(n>0&&t[n-1]==' ')n--;strcpy(t+n,"..");}
    if(al)x-=textW(t,f)*(al==1?.5f:1.f); const Glyph&cap=f.g['H'-32]; float top=y-cap.y-cap.h/2.f; int Y=(int)lroundf(top); x=roundf(x);
    for(char*p=t;*p;p++){uint8_t ch=*p;const Glyph&g=f.g[(ch<32||ch>126)?'?'-32:ch-32];const uint8_t*d=f.bits+g.off;int X=(int)(x+.5f)+g.x;for(int j=0,i=0;j<g.h;j++)for(int k=0;k<g.w;k++,i++){int v=(i&1)?d[i>>1]&15:d[i>>1]>>4;if(v)px(X+k,Y+g.y+j,c,v*17*a/255);}x+=g.adv4/4.f;} }
};
