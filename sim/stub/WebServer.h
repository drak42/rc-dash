// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arduino.h"
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
enum{HTTP_GET,HTTP_POST};
struct WebServer{ struct Client{bool connected(){return true;}void stop(){}};std::map<std::string,std::function<void()>> h;std::function<void()> nf,tick;std::map<std::string,std::string> args;std::string body,head;int code=0;
  WebServer(int){}void on(const char*p,int m,std::function<void()> f){h[(m?"POST ":"GET ")+std::string(p)]=f;}void onNotFound(std::function<void()> f){nf=f;}void begin(){}void handleClient(){if(tick)tick();}
  void setContentLength(size_t){}void send(int c,const char*t,const char*b){code=c;head+=std::string("Content-Type: ")+t+"\n";body=b;}void sendHeader(const char*k,const char*v){head+=std::string(k)+": "+v+"\n";}void sendContent(const char*s){body+=s;}void sendContent(const char*s,size_t n){body.append(s,n);}String arg(const char*k){return String(args[k]);}Client client(){return {};}
  void ask(const char*r,const char*n=""){body=head="";code=0;args["n"]=n;auto i=h.find(r);if(i==h.end())nf();else i->second();} };
