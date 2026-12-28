// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Feeds the Android link with messages in Gadgetbridge's format, whole, in pieces and as rubbish.
#include "../src/android.h"
#include "../src/dash.h"
#include <string>
static std::string got;static Dash D;static uint16_t B[240*135];static int fails=0;static void out(const char*s,int n){got.assign(s,n);D.feed(s,n);}
#define CHECK(x) do{if(!(x)){printf("FAIL line %d %s  got <%s>\n",__LINE__,#x,got.c_str());fails++;}}while(0)
static Android A;static int step=1<<20;static void send(const std::string&s){got="";std::string m="\x10"+s+"\n";for(size_t i=0;i<m.size();i+=step)A.feed((const uint8_t*)m.data()+i,(int)std::min((size_t)step,m.size()-i));}
int main(){A.out=out;D.begin(B,240,135);D.frame(1000);D.setLink(true);
  for(int st:{1<<20,128,20,1}){step=st;A.reset();
    send("setTime(1684413470);E.setTimeZone(12.0);(s=>s&&(s.timezone=12.0,require('Storage').write('setting.json',s)))(require('Storage').readJSON('setting.json',1))");CHECK(got=="T:0,37\n");
    send("setTime(1684413470);E.setTimeZone(-3.5);");CHECK(got=="T:9,7\n");
    send(R"(GB({"t":"notify","id":1575479849,"src":"Hangouts","title":"A Name","body":"message contents"}))");CHECK(got=="N:A Name|message contents\n");
    send(R"(GB({"t":"notify","id":-5,"src":"SMS Message","title":null,"subject":null,"body":"Caf\xe9 at 6?\nBring \"M\u0101ia\" | ok \ud83d\ude00","sender":"Wh\u0101nau","tel":"+64","reply":true,"actions":[{"title":"a]}b"},{"title":"c"}]}))");CHECK(got=="N:Whanau|Cafe at 6? Bring \"Maia\"   ok ?\n");
    send(R"(GB({"t":"notify","id":7,"src":"Chat","title":atob("w4nDqcOp6enp"),"body":"x"}))");CHECK(got.substr(0,2)=="N:"&&got.find("eee|x")!=std::string::npos);
    send("GB({\"t\":\"notify\",\"id\":7,\"title\":\"Long\",\"body\":\""+std::string(5000,'z')+"\"})");CHECK(got.substr(0,10)=="N:Long|zzz"&&got.size()<120);
    send(R"(GB({"t":"notify-","id":1575479849}))");CHECK(got=="");send(R"(GB({"t":"call","cmd":"incoming","name":"Sam","number":"+441234"}))");CHECK(got=="N:Sam|Incoming call\n");send(R"(GB({"t":"call","cmd":"end"}))");CHECK(got=="");
    send(R"(GB({"t":"musicstate","state":"play","position":12,"shuffle":1,"repeat":1}))");CHECK(got=="");send(R"(GB({"t":"musicinfo","artist":"My Artist","album":"My Album","track":"Track One","dur":241,"c":2,"n":2}))");CHECK(got=="M:Track One|My Artist|1|0|241\n");
    send(R"(GB({"t":"musicstate","state":"pause","position":42,"shuffle":1,"repeat":1}))");CHECK(got=="M:Track One|My Artist|0|42|241\n");CHECK(!D.ph.playing&&!strcmp(D.ph.artist,"My Artist"));
    send(R"(GB({"t":"nav","instr":"High St towards Tollgate Rd","distance":"966yd","action":"left_slight","eta":"08:39"}))");CHECK(got=="D:-2|966yd|High St towards Tollgate Rd|08:39\n");CHECK(D.ph.nav&&D.ph.ndir==-2&&!strcmp(D.ph.ndist,"966yd")&&!strcmp(D.ph.neta,"08:39"));
    send(R"(GB({"t":"nav","instr":"Merge","distance":"80 m"}))");CHECK(D.ph.ndir==10);send(R"(GB({"t":"nav"}))");CHECK(got=="D:\n");CHECK(!D.ph.nav);
    CHECK(!A.wantsGps());send(R"(GB({"t":"is_gps_active"}))");CHECK(A.wantsGps());CHECK(!A.wantsGps());
    send(R"(GB({"t":"gps","lat":-41.29,"lon":174.78,"alt":4,"speed":0,"time":1684413470805,"satellites":0,"hdop":30,"externalSource":true,"gpsSource":"network"}))");CHECK(got=="G:0.0,0.0,0.0,-1\n");
    send(R"(GB({"t":"gps","lat":-41.289,"lon":174.781,"alt":4,"speed":23.4,"course":90.5,"time":1,"satellites":11,"hdop":5.2,"externalSource":true,"gpsSource":"gps"}))");CHECK(got=="G:83.6,110.6,23.4,90\n");CHECK(D.ph.fix);
    send(R"(GB({"t":"gps","lat":-41.3,"lon":174.7,"speed":1,"hdop":900,"gpsSource":"network"}))");CHECK(got=="");A.pageGps=true;send(R"(GB({"t":"gps","lat":-41.289,"lon":174.781,"speed":9,"gpsSource":"gps"}))");CHECK(got=="");A.pageGps=false;
    send("GB({\"t\":\"gps\",\"lat\":nan,\"lon\":1})");CHECK(got=="");send("print('hello')");CHECK(got=="");}
  srand(9);const char*W[]={"GB({","\"t\":","\"nav\"","\"notify\"","\"gps\"","\"lat\":","\"title\":","atob(\"","\\","\"","\\u","\\x","{","}","[","]",",","\n","9","-","e","null","setTime(","\x10","\xff"};
  for(int i=0;i<300000;i++){const char*w=W[rand()%25];uint8_t r=rand();if(rand()%5)A.feed((const uint8_t*)w,(int)strlen(w));else A.feed(&r,1);if(i%5000==0)D.frame(i/50+2000);}
  printf(fails?"%d Android checks failed\n":"Android link checks passed\n",fails);return fails!=0;}
