// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Pick ONE board and ONE screen in platformio.ini:  -DBOARD_x -DSCREEN_y . Any board works with any screen.
// Odd wiring? Override a pin the same way, for example -DPIN_CS=10 . PIN = -1 means not connected.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
// ---------------------------------------------------------------- boards: SCK SDA CS DC RST BL, BOOT button, extra button, throttle input
#if defined(BOARD_XIAO_S3)        // Seeed XIAO ESP32S3:  D8 D10 D1 D2 D3 D4, button D5, throttle D7
  #define PINS 7,9,2,3,4,5,0,6,44
#elif defined(BOARD_XIAO_C3)      // Seeed XIAO ESP32C3:  same D numbers as the S3
  #define PINS 8,10,3,4,5,6,9,7,20
#elif defined(BOARD_ESP32_DEV)    // classic ESP32 dev board (WROOM-32, 30 or 38 pins)
  #define PINS 18,23,5,21,22,4,0,27,26
#elif defined(BOARD_S3_DEV)       // ESP32-S3 dev board (DevKitC-1 and copies)
  #define PINS 12,11,10,9,8,7,0,6,5
#elif defined(BOARD_T_DISPLAY)    // LILYGO T-Display (ESP32, 1.14" screen built in): use with SCREEN_114
  #define PINS 18,19,5,16,23,4,0,35,27
#elif defined(BOARD_WS_147)       // Waveshare ESP32-S3-LCD-1.47 (screen built in): use with SCREEN_147
  #define PINS 40,45,42,41,39,48,0,-1,1
#else
  #error "Pick a board: -DBOARD_XIAO_S3, _XIAO_C3, _ESP32_DEV, _S3_DEV, _T_DISPLAY or _WS_147"
#endif
struct Pins{int sck,sda,cs,dc,rst,bl,btn,btn2,thr;}; static constexpr Pins PB={PINS};
#ifndef PIN_SCK
  #define PIN_SCK PB.sck
#endif
#ifndef PIN_SDA
  #define PIN_SDA PB.sda
#endif
#ifndef PIN_CS
  #define PIN_CS PB.cs
#endif
#ifndef PIN_DC
  #define PIN_DC PB.dc
#endif
#ifndef PIN_RST
  #define PIN_RST PB.rst
#endif
#ifndef PIN_BL
  #define PIN_BL PB.bl
#endif
static constexpr int P_BTN=PB.btn,P_BTN2=PB.btn2,P_THR=PB.thr;
// ---------------------------------------------------------------- screens: glass width and height upright, offsets, chip memory, invert, red/blue swap, MHz, SPI mode
#if defined(SCREEN_096)           // 0.96" 160x80   ST7735S
  #define PANEL lgfx::Panel_ST7735S
  #define SCR 80,160,26,1,132,162,true,true,27,0
#elif defined(SCREEN_18)          // 1.8"  160x128  ST7735S
  #define PANEL lgfx::Panel_ST7735S
  #define SCR 128,160,2,1,132,162,false,false,27,0
#elif defined(SCREEN_114)         // 1.14" 240x135  ST7789, includes the Adafruit Newxie (add -DPIN_RST=-1)
  #define PANEL lgfx::Panel_ST7789
  #define SCR 135,240,52,40,240,320,true,false,40,0
#elif defined(SCREEN_13)          // 1.3" or 1.54" 240x240 ST7789 with a CS pin
  #define PANEL lgfx::Panel_ST7789
  #define SCR 240,240,0,0,240,320,true,false,40,0
#elif defined(SCREEN_13_NOCS)     // 1.3" 240x240 ST7789, the common 7-pin kind without CS
  #define PANEL lgfx::Panel_ST7789
  #define SCR 240,240,0,0,240,320,true,false,40,3
  #undef PIN_CS
  #define PIN_CS -1
#elif defined(SCREEN_147)         // 1.47" 320x172  ST7789
  #define PANEL lgfx::Panel_ST7789
  #define SCR 172,320,34,0,240,320,true,false,40,0
#elif defined(SCREEN_19)          // 1.9"  320x170  ST7789
  #define PANEL lgfx::Panel_ST7789
  #define SCR 170,320,35,0,240,320,true,false,40,0
#elif defined(SCREEN_20)          // 2.0"  320x240  ST7789
  #define PANEL lgfx::Panel_ST7789
  #define SCR 240,320,0,0,240,320,true,false,40,0
#elif defined(SCREEN_28)          // 2.2", 2.4" or 2.8" 320x240 ILI9341
  #define PANEL lgfx::Panel_ILI9341
  #define SCR 240,320,0,0,240,320,false,false,40,0
#else
  #error "Pick a screen: -DSCREEN_096, _18, _114, _13, _13_NOCS, _147, _19, _20 or _28"
#endif
struct Scr{int w,h,ox,oy,mw,mh;bool inv,bgr;int mhz,mode;}; static constexpr Scr SC={SCR};
#ifndef SCREEN_INVERT             // colours look like a photo negative? set -DSCREEN_INVERT=0 or 1
  #define SCREEN_INVERT SC.inv
#endif
#ifndef SCREEN_SWAP               // red and blue swapped? set -DSCREEN_SWAP=0 or 1
  #define SCREEN_SWAP SC.bgr
#endif
static constexpr int SCR_W=SC.h,SCR_H=SC.w;    // used sideways
class Screen:public lgfx::LGFX_Device{ PANEL panel;lgfx::Bus_SPI bus;lgfx::Light_PWM light; public:Screen(){
  {auto c=bus.config();c.spi_host=SPI2_HOST;c.spi_mode=SC.mode;c.freq_write=SC.mhz*1000000;c.spi_3wire=true;c.use_lock=true;c.dma_channel=SPI_DMA_CH_AUTO;c.pin_sclk=PIN_SCK;c.pin_mosi=PIN_SDA;c.pin_miso=-1;c.pin_dc=PIN_DC;bus.config(c);panel.setBus(&bus);}
  {auto c=panel.config();c.pin_cs=PIN_CS;c.pin_rst=PIN_RST;c.pin_busy=-1;c.memory_width=SC.mw;c.memory_height=SC.mh;c.panel_width=SC.w;c.panel_height=SC.h;c.offset_x=SC.ox;c.offset_y=SC.oy;c.readable=false;c.invert=SCREEN_INVERT;c.rgb_order=SCREEN_SWAP;c.dlen_16bit=false;c.bus_shared=false;panel.config(c);}
  if(PIN_BL>=0){auto c=light.config();c.pin_bl=PIN_BL;c.invert=false;c.freq=12000;c.pwm_channel=2;light.config(c);panel.setLight(&light);} setPanel(&panel);} };
