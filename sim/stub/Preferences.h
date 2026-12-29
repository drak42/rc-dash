// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arduino.h"
struct Preferences{std::map<std::string,std::string> m;size_t getString(const char*k,char*o,size_t n){if(!m.count(k)||m[k].size()+1>n)return 0;strcpy(o,m[k].c_str());return m[k].size()+1;}size_t putString(const char*k,const char*v){m[k]=v;return strlen(v);}};
