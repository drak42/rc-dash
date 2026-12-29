// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Saves runs in the board's own flash, and hands them out as GPX files over the dash's own small Wi-Fi network.
// Needs the pins from board.h first.
#pragma once
#ifndef RUN_LOG       // 0 = never record runs
#define RUN_LOG 1
#endif
#if PIN_GPS>=0 && RUN_LOG
#define HAS_RUNS 1
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <vector>
#include <algorithm>
#include "dash.h"
#include "track.h"
#include "version.h"
extern "C"{ struct QRCode;uint16_t lgfx_qrcode_getBufferSize(uint8_t);int8_t lgfx_qrcode_initText(struct QRCode*,uint8_t*,uint8_t,uint8_t,const char*);bool lgfx_qrcode_getModule(struct QRCode*,uint_fast8_t,uint_fast8_t); }
struct QRCode{uint8_t version,size,ecc,mode,mask;uint8_t*modules;}; // as in LovyanGFX's lgfx_qrcode.h, whose macro names clash with others
namespace runs{
static const uint32_t SPARE=32768;static bool ok=false,full=false,bad=false;static File rf;static Track track;static TrackPt q[12];static int nq=0,saved=0,last=0;static uint32_t base=0,size=0,tw=0,tfix=0;
static void path(int n,char*o){snprintf(o,20,"/r%05d.bin",n);}
static int num(const char*s){const char*p=strrchr(s,'/');p=p?p+1:s;int n=0,e=0;return sscanf(p,"r%5d.bin%n",&n,&e)==1&&e==10&&!p[10]&&n>0?n:0;}
static uint32_t used(){return base+(size+4095)/4096*4096;}
static bool begin(){ if(!LittleFS.begin(true))return false;File d=LittleFS.open("/");saved=last=0;for(File f=d.openNextFile();f;f=d.openNextFile()){int n=num(f.name());if(n){saved++;last=max(last,n);}}base=LittleFS.usedBytes();size=0;full=used()+SPARE>LittleFS.totalBytes();return ok=true;}
// written every 10 seconds, so a flat battery costs at most that much
static void write(){ if(!nq||!rf)return;size_t w=rf.write((const uint8_t*)q,nq*sizeof(TrackPt));rf.flush();if(w!=nq*sizeof(TrackPt)){bad=true;rf.close();}size+=nq*sizeof(TrackPt);nq=0;tw=millis();if(used()+SPARE>LittleFS.totalBytes()){full=true;rf.close();} }
static void close(){write();if(rf)rf.close();base=used();size=0;track.reset();nq=0;}
static void save(const TrackPt&p){ if(full||bad)return;if(!rf){char n[20];path(++last,n);rf=LittleFS.open(n,FILE_WRITE);if(!rf||rf.write((const uint8_t*)TRACK_MAGIC,8)!=8){bad=true;return;}size=8;saved++;tw=millis();}q[nq++]=p;if(nq==12)write(); }
static void fix(Dash&d,int64_t utc,double la,double lo,float kph,float ele,int sats){ tfix=millis()|1;if(!ok||!d.keepRuns||full||bad)return;float p,r;if(!d.tilt(p,r))p=r=NAN;TrackPt o[2];int n=track.add(utc,la,lo,kph,ele,sats,r,p,d.volts(),o);for(int i=0;i<n;i++)save(o[i]); }
static void poll(Dash&d,uint32_t now){ if(!d.keepRuns&&(rf||track.started()))close();if(nq&&now-tw>10000)write();static uint32_t t=0;if(now-t<250)return;t=now;bool live=tfix&&now-tfix<10000;
  Run r;r.state=!ok||bad?R_BAD:!d.keepRuns?R_OFF:full?R_FULL:track.started()?R_ON:live?R_READY:R_GPS;r.lost=!live;r.m=track.sum.m;r.secs=track.sum.secs;r.top=track.sum.top;r.saved=saved;r.used=ok?(int)min<uint32_t>(100,used()*100ull/(LittleFS.totalBytes()-SPARE)):0;d.setRun(r); }
// ---- handing them out: the dash restarts into this, without Bluetooth, and restarts again when done
static bool readRun(int n,File&f){char p[20];path(n,p);if(n<1||n>99999||!LittleFS.exists(p))return false;f=LittleFS.open(p,FILE_READ);uint8_t m[8];return f&&f.read(m,8)==8&&!memcmp(m,TRACK_MAGIC,8);}
template<class F>static void each(File&f,F fn){TrackPt p[32];int k;while((k=f.read((uint8_t*)p,sizeof p)/(int)sizeof(TrackPt))>0)for(int i=0;i<k;i++)if(trackOk(p[i]))fn(p[i]);}
static WebServer web(80);static uint32_t tuse=0;
static void list(){ tuse=millis();web.setContentLength(CONTENT_LENGTH_UNKNOWN);web.send(200,"text/html; charset=utf-8","");
  web.sendContent(F("<!DOCTYPE html><html lang=en><meta name=viewport content='width=device-width,initial-scale=1'><title>RC Dash runs</title><style>:root{color-scheme:dark}body{font:17px/1.45 system-ui,sans-serif;background:#1a201d;color:#faf8f0;margin:0 auto;padding:20px;max-width:560px}h1{font-size:22px}p,small{color:#beb8a0}li{list-style:none;background:#323c36;border-left:5px solid #ff7020;border-radius:6px;padding:14px;margin:12px 0}ul{padding:0}b{display:block}a,button{font:inherit;display:inline-block;padding:10px 16px;border-radius:6px;border:0;margin:10px 8px 0 0}a{background:#ff7020;color:#101412;font-weight:600;text-decoration:none}button{background:#4a564f;color:#faf8f0}form{display:inline}</style><h1>Runs on this dash</h1>"));
  File d=LittleFS.open("/");int any=0;std::vector<int> v;for(File f=d.openNextFile();f;f=d.openNextFile()){int n=num(f.name());if(n)v.push_back(n);}std::sort(v.begin(),v.end(),[](int a,int b){return a>b;});web.sendContent("<ul>");
  for(int n:v){File f;TrackSum s;bool good=readRun(n,f);if(good)each(f,[&](const TrackPt&p){s.add(p);});char w[24]="",o[620];if(s.n)Gpx::when(s.t0,w);
    if(s.n)snprintf(o,sizeof o,"<li><b><time datetime='%s'>%s</time></b>%.2f km, %u:%02u min, top %.0f km/h<br><small>%u points</small><br><a href='/run?n=%d' download>Save GPX</a>",w,w,s.m/1000,(unsigned)(s.secs/60),(unsigned)(s.secs%60),s.top,(unsigned)s.n,n);else snprintf(o,sizeof o,"<li><b>Run %d</b>can't be read<br>",n);
    web.sendContent(o);snprintf(o,sizeof o,"<form method=post action=/delete onsubmit=\"return confirm('Delete this run from the dash?')\"><input type=hidden name=n value=%d><button>Delete</button></form></li>",n);web.sendContent(o);any++;}
  char o[260];snprintf(o,sizeof o,"</ul><p>%s%d%% of the space is used.</p>",any?"":"No runs yet. ",(int)(LittleFS.usedBytes()*100ull/LittleFS.totalBytes()));web.sendContent(o);
  web.sendContent(F("<p>On an iPhone the file goes to Files, Downloads. Press the dash's button when you are done.</p><script>document.querySelectorAll('time').forEach(t=>t.textContent=new Date(t.dateTime).toLocaleString([],{dateStyle:'medium',timeStyle:'short'}))</script></html>"));web.sendContent(""); }
static void gpx(){ tuse=millis();File f;TrackPt a;if(!readRun(web.arg("n").toInt(),f)||f.read((uint8_t*)&a,sizeof a)!=sizeof a||!trackOk(a)){web.send(404,"text/plain","No such run");return;}f.seek(8);
  char w[24],h[70];Gpx::when(a.t,w,true);snprintf(h,sizeof h,"attachment; filename=\"rc-run-%s.gpx\"",w);web.sendHeader("Content-Disposition",h);web.setContentLength(CONTENT_LENGTH_UNKNOWN);web.send(200,"application/gpx+xml","");
  static char o[2560];int n=0;Gpx g;n=g.head(a.t,DASH_VERSION,o);bool up=true;each(f,[&](const TrackPt&p){if(!up)return;n+=g.point(p,o+n);if(n>(int)sizeof o-Gpx::BUF){web.sendContent(o,n);n=0;up=web.client().connected();tuse=millis();}});if(up){n+=g.tail(o+n);web.sendContent(o,n);web.sendContent("");}else web.client().stop(); }
static void del(){tuse=millis();char p[20];int n=web.arg("n").toInt();if(n>0&&n<=99999){path(n,p);LittleFS.remove(p);}web.sendHeader("Location","/");web.send(303,"text/plain","");}
// QR codes: first to join the Wi-Fi, then to open the page
static uint8_t dark[41*41];static int qr(const char*s){ static uint8_t m[256];QRCode c;for(int v=2;v<=6;v++){static const uint8_t room[]={0,0,32,53,78,106,134};if(strlen(s)>room[v]||lgfx_qrcode_getBufferSize(v)>sizeof m)continue;if(lgfx_qrcode_initText(&c,m,v,0,s))continue;for(int y=0;y<c.size;y++)for(int x=0;x<c.size;x++)dark[y*c.size+x]=lgfx_qrcode_getModule(&c,x,y);return c.size;}return 0; }
template<class Show>static void share(Dash&d,Preferences&st,const char*name,bool(*pressed)(),Show show){
  if(!ok)begin();WiFi.persistent(false);WiFi.mode(WIFI_AP);char net[33],pass[9]="",t[120];snprintf(net,sizeof net,"%.27s runs",name);
  if(st.getString("wifi",pass,sizeof pass)!=9){for(int i=0;i<8;i++)pass[i]="abcdefghjkmnpqrstuvwxyz23456789"[esp_random()%31];pass[8]=0;st.putString("wifi",pass);} // made up once for each dash
  WiFi.softAP(net,pass,1,0,2);web.on("/",HTTP_GET,list);web.on("/run",HTTP_GET,gpx);web.on("/delete",HTTP_POST,del);web.onNotFound([]{web.send(404,"text/plain","Open http://192.168.4.1");});web.begin();
  int k=snprintf(t,sizeof t,"WIFI:T:WPA;S:");for(const char*p=net;*p;p++){if(strchr("\\;,:\"",*p))t[k++]='\\';t[k++]=*p;}snprintf(t+k,sizeof t-k,";P:%s;;",pass);int was=-1;bool down=false;tuse=millis();
  for(;;){ web.handleClient();int on=WiFi.softAPgetStationNum()>0;if(on!=was){was=on;int n=qr(on?"http://192.168.4.1":t);d.share(net,pass,on,n?dark:nullptr,n);show();}
    bool b=pressed();if(b)down=true;else if(down){delay(30);break;}if(millis()-tuse>600000)break;delay(2); } // ten quiet minutes, then back to normal
  WiFi.softAPdisconnect(true);delay(100);ESP.restart(); }
}
#else
#define HAS_RUNS 0
#endif
