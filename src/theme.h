// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Colour themes. Ten colours each, 0xRRGGBB. The dash works out the rest: night map, parks, water, buildings.
// Warnings stay the same in every theme: red for stop, amber for caution.
#pragma once
#include <stdint.h>
enum{C_BACK,C_BOX,C_BAR,C_TEXT,C_SOFT,C_MAIN,C_SECOND,C_THIRD,C_LAND,C_ROAD,NCOL};
struct Theme{const char*name;uint32_t c[NCOL];};
static const Theme THEMES[]={
  //                 background boxes    top bar  text     soft text main     second   third    map land map roads
  {"Trail",        {0x1A201D,0x323C36,0x101412,0xFAF8F0,0xBEB8A0,0xFF7020,0x26A69A,0xFFBE28,0xE2DCC2,0xFAF6E8}},
  {"Daylight",     {0xF4F1E8,0xDDD8C8,0xE9E4D6,0x1A2420,0x50554B,0xB84500,0x00756B,0x946200,0xE2DCC2,0xFFFFFF}},
  {"Midnight",     {0x0E1726,0x22314A,0x070D18,0xEAF2FF,0x9DB2CF,0x4DB8FF,0x7C8CFF,0xFFC857,0x2B405C,0x7F9BBF}},
  {"Neon",         {0x160B26,0x35204F,0x0B0514,0xFFF2FF,0xC3A6DE,0xFF4FC3,0x22D3EE,0xF5E663,0x2A1B40,0x6B4E91}},
  {"Racing green", {0x0C2A1E,0x1C4733,0x061810,0xF6F1DE,0xB4C3A4,0xE2B44A,0x58B47C,0xE8E2C8,0x2C543D,0x86AB8A}},
  {"High contrast",{0x000000,0x333333,0x000000,0xFFFFFF,0xD8D8D8,0xFFD400,0x4FA8FF,0xFF9A3D,0x1C1C1C,0x8A8A8A}},
};
static const int NTHEMES=sizeof(THEMES)/sizeof(THEMES[0]); // this number also means "your own"
