// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Just enough of the board's storage, Wi-Fi and web server to run src/share.h on a PC. Storage is kept in memory.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>
#include <stdexcept>
using std::min;using std::max;
inline uint32_t fakeMs=1000;inline uint32_t millis(){return fakeMs;}inline void delay(uint32_t n){fakeMs+=n;}inline uint32_t esp_random(){return (uint32_t)rand()*7919u;}
#define F(x) x
struct Restarted{}; inline struct{void restart(){throw Restarted();}}ESP;
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}long toInt()const{return atol(c_str());}};
struct Disk{std::map<std::string,std::string> f;size_t total=0x1E0000;bool broken=false;};inline Disk disk;
#define FILE_READ "r"
#define FILE_WRITE "w"
class File{std::string n_,pend_;size_t at_=0;bool ok_=false,dir_=false;std::vector<std::string> l_;
public:File(){}File(const std::string&n,bool dir,bool w):n_(n),ok_(true),dir_(dir){if(dir)for(auto&x:disk.f)l_.push_back(x.first);else if(w)disk.f[n]="";}
  operator bool()const{return ok_;}const char*name()const{return n_.c_str()+(n_.size()>1?1:0);}File openNextFile(){return at_<l_.size()?File(l_[at_++],false,false):File();}
  size_t write(const uint8_t*d,size_t n){if(disk.broken)return 0;pend_.append((const char*)d,n);return n;}void flush(){disk.f[n_]+=pend_;pend_="";}void close(){if(ok_&&!dir_&&!pend_.empty())flush();ok_=false;} // what was not flushed is lost with the power
  int read(uint8_t*d,size_t n){auto&s=disk.f[n_];n=min(n,s.size()-min(at_,s.size()));memcpy(d,s.data()+at_,n);at_+=n;return(int)n;}bool seek(size_t p){at_=p;return true;}};
