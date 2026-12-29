// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Arduino.h"
#define WIFI_AP 2
inline struct{int st=0;std::string net,pass;void persistent(bool){}void mode(int){}bool softAP(const char*n,const char*p,int,int,int){net=n;pass=p;return true;}int softAPgetStationNum(){return st;}void softAPdisconnect(bool){}}WiFi;
