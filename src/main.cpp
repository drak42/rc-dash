// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <freertos/stream_buffer.h>
#include "board.h"
#include "dash.h"
#include "android.h"
#include "version.h"
#include "extras.h"
#ifndef BT_NAME
#define BT_NAME "RC Dash"
#endif
#include <Preferences.h>
// Phone link: one writable characteristic that takes text lines, see docs/PROTOCOL.md
#define SVC "7c5d0001-5b1e-4f0a-9d3e-52c0da5b0a10"
#define CHR "7c5d0002-5b1e-4f0a-9d3e-52c0da5b0a10"
static Screen lcd; static Dash dash; static uint16_t*buf=nullptr; static int rows=SCR_H; static StreamBufferHandle_t rx; static volatile bool linked=false;
static volatile uint32_t tpage=0; // when the phone page last sent a position
// iPhone link: after pairing, the iPhone itself offers time, music and notifications (no app)
static Ios ios; static TaskHandle_t iosTask; static volatile uint16_t conn=0xFFFF; static volatile bool secured=false; static QueueHandle_t noticeQ;
// own buffer, whole lines only, so they never land inside a line from the phone page. Two tasks write here, hence the lock.
static StreamBufferHandle_t rxi; static SemaphoreHandle_t lock;
static void toDash(const char*s,int n){if(xSemaphoreTake(lock,pdMS_TO_TICKS(100))!=pdTRUE)return;if((int)xStreamBufferSpacesAvailable(rxi)>=n)xStreamBufferSend(rxi,s,n,0);xSemaphoreGive(lock);}
struct Srv:NimBLEServerCallbacks{
  void onConnect(NimBLEServer*,NimBLEConnInfo&i)override{if(conn==0xFFFF){conn=i.getConnHandle();secured=false;}linked=true;NimBLEDevice::startSecurity(i.getConnHandle());
    NimBLEDevice::startAdvertising();} // stay visible: the phone page has to find the dash even though the iPhone is already connected
  void onAuthenticationComplete(NimBLEConnInfo&i)override{if(i.isEncrypted()&&i.getConnHandle()==conn){secured=true;xTaskNotifyGive(iosTask);}}
  void onDisconnect(NimBLEServer*s,NimBLEConnInfo&i,int)override{if(i.getConnHandle()==conn){conn=0xFFFF;secured=false;}linked=s->getConnectedCount()>0;if(!linked)tpage=0;NimBLEDevice::startAdvertising();} };
struct Notice{uint8_t d[8];};
static void iosLoop(void*){
  for(;;){ ulTaskNotifyTake(pdTRUE,portMAX_DELAY); uint16_t h=conn; if(h==0xFFFF)continue; NimBLEClient*c=NimBLEDevice::getServer()->getClient(h); if(!c)continue; ios.reset(); xQueueReset(noticeQ);
    if(auto*s=c->getService(NimBLEUUID((uint16_t)0x1805)))if(auto*t=s->getCharacteristic(NimBLEUUID((uint16_t)0x2A2B))){NimBLEAttValue v=t->readValue();ios.time(v.data(),v.size());if(t->canNotify())t->subscribe(true,[](NimBLERemoteCharacteristic*,uint8_t*d,size_t n,bool){ios.time(d,n);});}
    if(auto*s=c->getService(NimBLEUUID("89D3502B-0F36-433A-8EF4-C502AD55F8DC")))if(auto*u=s->getCharacteristic(NimBLEUUID("2F7CABCE-808D-411F-9A0C-BB92BA96C102"))){
      u->subscribe(true,[](NimBLERemoteCharacteristic*,uint8_t*d,size_t n,bool){ios.media(d,n);}); const uint8_t track[]={2,0,2,3},player[]={0,1}; u->writeValue(track,4,true);u->writeValue(player,2,true);}
    NimBLERemoteCharacteristic*cp=nullptr;
    if(auto*s=c->getService(NimBLEUUID("7905F431-B5CE-4E99-A40F-4B1E122D00D0"))){ cp=s->getCharacteristic(NimBLEUUID("69D1D8F3-45E1-49A8-9821-9BBDFDAAD9D9"));
      if(auto*d=s->getCharacteristic(NimBLEUUID("22EAC6E9-24D6-4BB5-BE44-B36ACE7C7BFB")))d->subscribe(true,[](NimBLERemoteCharacteristic*,uint8_t*p,size_t n,bool){ios.detail(p,n);});
      if(auto*q=s->getCharacteristic(NimBLEUUID("9FBF120D-6301-42D9-8C58-25E699A21DBD")))q->subscribe(true,[](NimBLERemoteCharacteristic*,uint8_t*p,size_t n,bool){Notice x;if(n>=8){memcpy(x.d,p,8);xQueueSend(noticeQ,&x,0);}}); }
    Serial.printf("iPhone services: notifications %s\n",cp?"yes":"no");
    Notice x;while(conn==h&&secured){if(xQueueReceive(noticeQ,&x,pdMS_TO_TICKS(500))==pdTRUE&&cp){uint8_t cmd[Ios::CMD];if(ios.notice(x.d,8,cmd)){cp->writeValue(cmd,Ios::CMD,true);vTaskDelay(pdMS_TO_TICKS(400));}}}
  } }
// Android link: the serial service the free app Gadgetbridge talks to. Its messages are turned into dash lines in loop(), which has more stack than the Bluetooth task.
static Android droid; static NimBLECharacteristic*uart=nullptr; static StreamBufferHandle_t rxa;
struct Uart:NimBLECharacteristicCallbacks{ void onWrite(NimBLECharacteristic*c,NimBLEConnInfo&)override{NimBLEAttValue v=c->getValue();xStreamBufferSend(rxa,v.data(),v.size(),pdMS_TO_TICKS(200));} };
static Uart uartCb;
struct Chr:NimBLECharacteristicCallbacks{ void onWrite(NimBLECharacteristic*c,NimBLEConnInfo&)override{NimBLEAttValue v=c->getValue();for(size_t i=0;i+1<v.size();i++)if(v.data()[i]=='G'&&v.data()[i+1]==':'&&(!i||v.data()[i-1]=='\n'))tpage=millis()|1;xStreamBufferSend(rx,v.data(),v.size(),pdMS_TO_TICKS(200));} };
static Srv srvCb; static Chr chrCb;
static Preferences prefs; static bool flip=false;
static volatile uint32_t rise=0,width=0,seen=0;
static void IRAM_ATTR thrIsr(){uint32_t t=micros();if(digitalRead(P_THR))rise=t;else{uint32_t w=t-rise;if(w>800&&w<2200){width=w;seen=millis();}}}
static bool pressed(){return !digitalRead(P_BTN)||(P_BTN2>=0&&!digitalRead(P_BTN2));}
static void show(){for(int y=0;y<SCR_H;y+=rows){int e=min(y+rows,(int)SCR_H);dash.draw(buf,y,e);lcd.pushImage(0,y,SCR_W,e-y,(lgfx::rgb565_t*)buf);}}
void setup(){
  Serial.begin(115200);
  // whole screen in memory if it fits beside Bluetooth, otherwise in 2, 3 or more strips
  for(int n=1;n<=12&&!buf;n++){rows=(SCR_H+n-1)/n;size_t need=SCR_W*rows*2;if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)>need+110000||n==12)buf=(uint16_t*)heap_caps_malloc(need,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);} if(!buf){Serial.println("no memory for the screen");while(true)delay(1000);}
  prefs.begin("dash");flip=prefs.getBool("flip",false);lcd.init();lcd.setRotation(flip?3:1);lcd.setBrightness(0);lcd.fillScreen(0); dash.begin(buf,SCR_W,SCR_H);ex::colours(dash);Serial.printf("RC dash v" DASH_VERSION ", screen %dx%d, %d rows at a time\n",SCR_W,SCR_H,rows);
  pinMode(P_BTN,INPUT_PULLUP);if(P_BTN2>=0)pinMode(P_BTN2,INPUT_PULLUP); if(P_THR>=0){pinMode(P_THR,INPUT_PULLDOWN);attachInterrupt(digitalPinToInterrupt(P_THR),thrIsr,CHANGE);}
#if HAS_RUNS  // the button was held on the Run page: hand out the runs over Wi-Fi instead of starting normally
  if(prefs.getBool("share",false)){prefs.putBool("share",false);lcd.setBrightness(200);runs::share(dash,prefs,BT_NAME,pressed,show);}
#endif
  ex::begin(dash);
  rx=xStreamBufferCreate(8192,1); NimBLEDevice::init(BT_NAME);NimBLEDevice::setMTU(247);NimBLEDevice::setSecurityAuth(true,false,true);NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  ios.out=toDash;droid.out=[](const char*s,int n){dash.feed(s,n);};rxa=xStreamBufferCreate(4096,1);rxi=xStreamBufferCreate(2048,1);lock=xSemaphoreCreateMutex();noticeQ=xQueueCreate(8,sizeof(Notice));xTaskCreatePinnedToCore(iosLoop,"ios",6144,nullptr,1,&iosTask,0); auto*s=NimBLEDevice::createServer();s->setCallbacks(&srvCb);
  auto*v=s->createService(SVC);v->createCharacteristic(CHR,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(&chrCb);
  auto*g=s->createService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");g->createCharacteristic("6E400002-B5A3-F393-E0A9-E50E24DCCA9E",NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(&uartCb);uart=g->createCharacteristic("6E400003-B5A3-F393-E0A9-E50E24DCCA9E",NIMBLE_PROPERTY::NOTIFY);
  auto*a=NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData ad,sr;ad.setFlags(BLE_HS_ADV_F_DISC_GEN|BLE_HS_ADV_F_BREDR_UNSUP); // type 0x15 = "I would like this service", Apple's ANCS, low byte first
  const uint8_t want[]={17,0x15,0xD0,0x00,0x2D,0x12,0x1E,0x4B,0x0F,0xA4,0x99,0x4E,0xCE,0xB5,0x31,0xF4,0x05,0x79};ad.addData(want,sizeof want);ad.setName(BT_NAME);
  sr.addServiceUUID(NimBLEUUID(SVC));a->setAdvertisementData(ad);a->setScanResponseData(sr);a->start(); }
void loop(){
  static bool mid=false;static uint32_t tmid=0;static bool was=false,down=false,held=false;static uint32_t t0=0,fps=0,tf=0; uint32_t now=millis();
  if(linked!=was){was=linked;if(!was){xStreamBufferReset(rx);xStreamBufferReset(rxa);droid.reset();mid=false;}dash.setLink(was);}
  char q[256];size_t n;int guard=0;while(guard++<32&&(n=xStreamBufferReceive(rx,q,sizeof q,0))>0){dash.feed(q,n);mid=q[n-1]!='\n';}
  if(mid&&now-tmid>1500){dash.feed("\n",1);mid=false;}if(!mid)tmid=now; if(!mid)while((n=xStreamBufferReceive(rxi,q,sizeof q,0))>0)dash.feed(q,n);
  if(!mid){droid.pageGps=tpage&&now-tpage<10000;guard=0;while(guard++<16&&(n=xStreamBufferReceive(rxa,q,sizeof q,0))>0)droid.feed((const uint8_t*)q,n);}
  if(droid.wantsGps()){const char*m=Android::gpsOn();for(int k=strlen(m);k>0;){int l=k>20?20:k;uart->notify((const uint8_t*)m,l);m+=l;k-=l;delay(8);}} // yes please, send positions
  // button: short press = next screen, hold = home, hold on the home page = next colours (on the trail page: the car stands level now, clear the peaks), 4 seconds = turn the picture upside down (remembered)
  bool b=pressed(); if(b&&!down){down=true;held=false;t0=now;} static bool turned=false,give=false,paint=false;if(b&&!held&&now-t0>600){held=true;turned=false;paint=dash.view()==V_HOME;if(dash.view()==V_RUN&&dash.hasRun()){turned=give=true;static const char m[]="\nN:Let go of the button|Restarting to share your runs\n";dash.feed(m,sizeof m-1);}else if(ex::found&&dash.view()==V_TRAIL){ex::wantLevel=true;turned=true;dash.levelled();}else dash.home();} if(b&&held&&!turned&&now-t0>4000){turned=true;flip=!flip;prefs.putBool("flip",flip);lcd.setRotation(flip?3:1);} if(!b&&down){down=false;if(!held&&now-t0>25)dash.next();else if(held&&paint&&!turned)dash.nextTheme();} // on letting go, so 4 seconds still only turns the picture
#if HAS_RUNS
  if(give&&!b){runs::close();prefs.putBool("share",true);delay(50);ESP.restart();} // after letting go: on some boards this button also stops the board from starting
#endif
  if(seen&&now-seen<300){float t=((int)width-1500)/450.f;dash.fitted=true;dash.setThrottle(fabsf(t)<.06f?0:constrain(t,-1.f,1.f));}
  ex::poll(dash,now);
  dash.tick(now);show(); if(now<900)lcd.setBrightness(now/5);else lcd.setBrightness(dash.night?90:200);
  if(++fps&&now-tf>=5000){Serial.printf("%.1f fps, free %u\n",fps*1000.f/(now-tf),(unsigned)ESP.getFreeHeap());fps=0;tf=now;} delay(1); }
