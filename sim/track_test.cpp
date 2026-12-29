// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Drives a made-up lap through the GPS reader and the recorder, then fetches it the way a phone would.
#define PIN_GPS 1
#include <Arduino.h>
#include "../src/gps.h"
#include "../src/share.h"
static int fails=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);fails++;}}while(0)
static bool near(double a,double b,double e){if(fabs(a-b)<=e)return true;printf("  %.4f, wanted %.4f\n",a,b);return false;}
static uint16_t B[240*135];static Dash*d;static Gps g;static int64_t T=1798507805; // 29 Dec 2026, 01:30:05 UTC
static void nmea(const char*s){uint8_t x=0;for(const char*p=s+1;*p;p++)x^=(uint8_t)*p;char b[140];snprintf(b,sizeof b,"%s*%02X\r\n",s,(unsigned)x);for(char*p=b;*p;p++)if(g.feed(*p)){d->setGps(g.lat,g.lon,g.kph,g.hdg);runs::fix(*d,g.utc,g.lat,g.lon,g.kph,g.ele,g.sats);}}
static void go(double x,double y,float kph,bool live=true){ // metres east and north, one second
  double la=-36.8485+y/111194.927,lo=174.7633+x/(111194.927*cos(36.8485*.0174532925));char w[24],s[130],t[16],D[16];Gpx::when((uint32_t)T,w);snprintf(t,sizeof t,"%.2s%.2s%.2s",w+11,w+14,w+17);snprintf(D,sizeof D,"%.2s%.2s%.2s",w+8,w+5,w+2);la=-la;
  if(live){snprintf(s,sizeof s,"$GPGGA,%s,%02d%08.5f,S,%03d%08.5f,E,1,11,0.9,20.3,M,,M,,",t,(int)la,(la-(int)la)*60,(int)lo,(lo-(int)lo)*60);nmea(s);snprintf(s,sizeof s,"$GPRMC,%s.00,A,%02d%08.5f,S,%03d%08.5f,E,%.2f,90,%s,,,A",t,(int)la,(la-(int)la)*60,(int)lo,(lo-(int)lo)*60,kph/1.852,D);nmea(s);}
  T++;for(int i=0;i<4;i++){fakeMs+=250;d->setMotion(-4,12.5f,0,0);d->setBattery(11.8f);runs::poll(*d,fakeMs);d->frame(fakeMs);}}
static bool hold=false;static bool pressed(){return hold;}static int shows=0;static void show(){shows++;d->frame(fakeMs);}
static void put(const char*n,const std::string&s){FILE*f=fopen(n,"wb");fwrite(s.data(),1,s.size(),f);fclose(f);}
static int count(const std::string&s,const char*w){int n=0;for(size_t p=0;(p=s.find(w,p))!=std::string::npos;p++)n++;return n;}
static std::string file(int n){char p[20];runs::path(n,p);return disk.f[p];}
static void boot(){runs::rf=File();runs::track.reset();runs::nq=0;runs::full=runs::bad=runs::ok=false;runs::begin();} // power cut and on again
int main(){
  {char o[24];Gpx::when(1709210096,o);CHECK(!strcmp(o,"2024-02-29T12:34:56Z"));Gpx::when(1798507805,o);CHECK(!strcmp(o,"2026-12-29T01:30:05Z"));Gpx::when(1798761599,o,true);CHECK(!strcmp(o,"2026-12-31-2359"));Gpx::when(2147483648u,o);CHECK(!strcmp(o,"2038-01-19T03:14:08Z"));
   Gpx::deg(-5,o,24);CHECK(!strcmp(o,"-0.0000005"));Gpx::deg(1747633000,o,24);CHECK(!strcmp(o,"174.7633000"));}
  d=new Dash;d->begin(B,240,135);d->fitted=true;CHECK(runs::begin());runs::poll(*d,fakeMs+=300);CHECK(d->run().state==R_GPS);
  srand(4);auto jit=[](float m){return(rand()%2001-1000)/1000.f*m;};
  for(int i=0;i<120;i++)go(jit(1.5f),jit(1.5f),.3f);CHECK(disk.f.empty()&&d->run().state==R_READY);                     // on the bench: nothing is saved
  const double R=40;for(int i=0;i<=125;i++){double a=i*2/R;go(R*sin(a),R-R*cos(a),7.2f);}                                 // one lap of 251 m at 7.2 km/h
  CHECK(d->run().state==R_ON&&near(d->run().m,250,4)&&near(d->run().secs,125,4)&&near(d->run().top,7.2,.05));
  double was=d->run().m;for(int i=0;i<60;i++)go(jit(1.2f),jit(1.2f),.2f);CHECK(near(d->run().m,was,.5));                 // parked: no distance from GPS wander
  for(int i=0;i<100;i++)go(0,0,0,false);CHECK(d->run().lost&&d->run().state==R_ON);for(int i=0;i<40;i++)go(300+i*3,0,10.8f);CHECK(near(d->run().m,was+117,4)); // in a tunnel, out the other side
  for(int i=0;i<11;i++)go(420+i*3,0,10.8f);size_t n=file(1).size();int lost=(int)runs::track.sum.n-(int)(n-8)/24;printf("a power cut loses the last %d points of %u\n",lost,(unsigned)runs::track.sum.n);CHECK(lost<=11);CHECK((n-8)%24==0);
  boot();CHECK(runs::saved==1);for(int i=0;i<30;i++)go(i*3,0,10.8f);CHECK(runs::saved==2&&runs::num("r00002.bin")==2&&runs::num("/r00012.bin")==12&&!runs::num("r00012.bin.x")&&!runs::num("other")); // the next run gets its own file
  d->feed("K:0\n",4);runs::poll(*d,fakeMs+=300);CHECK(d->run().state==R_OFF);n=file(2).size();for(int i=0;i<30;i++)go(i*3,0,10.8f);CHECK(file(2).size()==n&&disk.f.size()==2);d->feed("K:1\n",4);
  {uint32_t k=disk.f["/r00001.bin"].size();disk.f["/r00001.bin"].resize(k-7);}                                              // half a point at the end must not matter
  disk.f["/r00009.bin"]="rubbish";runs::ok=false;
  // the phone's side
  static Preferences st;int step=0;auto&w=runs::web;std::string gpx,page;w.tick=[&]{fakeMs+=5;switch(step++){case 0:CHECK(WiFi.net=="RC Dash runs"&&WiFi.pass.size()==8);break;case 1:break;case 3:WiFi.st=1;break;
    case 5:w.ask("GET /");page=w.body;CHECK(w.code==200&&count(page,"<li>")==3&&count(page,"Save GPX")==2&&count(page,"can't be read")==1);put("sim/out/runs.html",page);break;
    case 6:w.ask("GET /run","1");gpx=w.body;CHECK(w.code==200&&w.head.find("rc-run-2026-12-29-01")!=std::string::npos);put("sim/out/run.gpx",gpx);break;
    case 7:for(const char*q:{"7","-1","","9","../r1","99999999999"}){w.ask("GET /run",q);CHECK(w.code==404);}w.ask("POST /delete","2");CHECK(w.code==303&&disk.f.size()==2);w.ask("GET /x");CHECK(w.code==404);break;case 9:hold=true;break;case 12:hold=false;break;}};
  bool back=false;auto pics=[&](const char*name,const char*text,int s){for(auto&z:{P2{240,135},P2{160,80},P2{320,172},P2{240,240},P2{320,240},P2{160,128},P2{320,170}}){int W=(int)z.x,H=(int)z.y;static uint16_t P[320*240];int n=runs::qr(text);CHECK(n>0);Dash*e=new Dash;e->begin(P,W,H);e->share("RC Dash runs","kmp4w7xz",s,runs::dark,n);e->draw(P,0,H);char f[80];snprintf(f,80,"sim/out/%s_%dx%d.ppm",name,W,H);FILE*o=fopen(f,"wb");fprintf(o,"P6 %d %d 255\n",W,H);for(int i=0;i<W*H;i++){int c=P[i];uint8_t q[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};fwrite(q,1,3,o);}fclose(o);delete e;}};
  pics("7xshare1","WIFI:T:WPA;S:RC Dash runs;P:kmp4w7xz;;",0);pics("7yshare2","http://192.168.4.1",1);
  try{runs::share(*d,st,"RC Dash",pressed,show);}catch(Restarted&){back=true;}CHECK(back&&shows==2);std::string pw=WiFi.pass;
  CHECK(count(gpx,"<trkseg>")==2&&count(gpx,"</trkseg>")==2&&count(gpx,"<ele>20.3</ele>")+count(gpx,"<ele>20.2</ele>")>100&&count(gpx,"<rc:roll>12.5</rc:roll>")>100&&count(gpx,"<rc:battery>11.80")>100&&count(gpx,"<tpx:speed>2.00")>100);
  w.tick=[]{fakeMs+=1000;};back=false;try{runs::share(*d,st,"RC Dash",pressed,show);}catch(Restarted&){back=true;}CHECK(back&&WiFi.pass==pw); // forgotten: goes back to normal by itself, same password next time
  // a full and a broken store
  boot();disk.total=8192+32768+4096*4;runs::ok=false;boot();for(int i=0;i<2000&&!runs::full;i++)go(i*3,0,10.8f);CHECK(runs::full&&disk.f.size()==3);n=runs::used();for(int i=0;i<50;i++)go(i*3,0,10.8f);CHECK(d->run().state==R_FULL&&runs::used()==n&&n<=disk.total);
  disk.total=0x1E0000;boot();disk.broken=true;for(int i=0;i<40;i++)go(i*3,0,10.8f);CHECK(d->run().state==R_BAD);disk.broken=false;
  {Track t;TrackPt o[2];for(int i=0;i<200000;i++){int k=t.add(1798507805+rand()%400,(rand()%36001-18000)/100.,(rand()%72001-36000)/100.,(float)(rand()%900),NAN,rand()%200-50,NAN,3,0,o);for(int j=0;j<k;j++){CHECK(trackOk(o[j]));char b[Gpx::BUF];Gpx q;q.seg=true;CHECK(q.point(o[j],b)<400);if(fails>9)return 1;}}CHECK(isfinite(t.sum.m));
   Track z;CHECK(!z.add(0,1,1,20,0,5,0,0,0,o)&&!z.add(1798507805,NAN,1,20,0,5,0,0,0,o));}
  printf(fails?"%d recording checks failed\n":"recording and GPX checks passed\n",fails);return fails!=0;}
