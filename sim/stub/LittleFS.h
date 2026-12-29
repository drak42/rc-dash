// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arduino.h"
inline struct{bool begin(bool){return !disk.broken;}File open(const char*p,const char*m="r"){std::string s=p;if(s=="/")return File(s,true,false);if(*m=='w')return File(s,false,true);return disk.f.count(s)?File(s,false,false):File();}bool exists(const char*p){return disk.f.count(p)>0;}bool remove(const char*p){return disk.f.erase(p)>0;}size_t totalBytes(){return disk.total;}size_t usedBytes(){size_t n=8192;for(auto&x:disk.f)n+=(x.second.size()+4095)/4096*4096;return n;}}LittleFS;
