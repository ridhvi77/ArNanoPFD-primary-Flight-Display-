#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

Adafruit_ST7735 lcd(10,9,8);
constexpr uint8_t IMU=0x68;
constexpr uint16_t SKY=0x24BF, EARTH=0x9AE5, WHITE=0xFFFF, BLACK=0;
constexpr int L=8,R=119,T=24,B=125,CX=64,CY=75;
// With sensor components up: +X toward nose, +Y toward left.
float pitch,roll,yaw,levelP,levelR,bx,by,bz;
uint32_t lastSample,lastDraw;
int oldP=999,oldR=999,oldY=999;
struct Sample {int16_t ax,ay,az,gx,gy,gz;};
bool reg(uint8_t addr,uint8_t value){
  Wire.beginTransmission(IMU); Wire.write(addr); Wire.write(value);
  return Wire.endTransmission()==0;
}
int16_t wordIn(){uint16_t h=Wire.read(); return (h<<8)|uint8_t(Wire.read());}
bool readIMU(Sample &v){
  Wire.beginTransmission(IMU); Wire.write(0x3B);
  if(Wire.endTransmission(false)!=0 || Wire.requestFrom(IMU,uint8_t(14))!=14) return false;
  v.ax=wordIn(); v.ay=wordIn(); v.az=wordIn(); wordIn();
  v.gx=wordIn(); v.gy=wordIn(); v.gz=wordIn(); return true;
}
float accelPitch(const Sample &v){return atan2f(v.ax,hypotf(v.ay,v.az))*RAD_TO_DEG;}
float accelRoll(const Sample &v){return atan2f(v.ay,v.az)*RAD_TO_DEG;}
float wrap(float a){while(a>=180)a-=360; while(a< -180)a+=360; return a;}
void message(const __FlashStringHelper *s){lcd.fillScreen(BLACK);lcd.setCursor(8,55);lcd.print(s);}
void panel(int p,int r,int h){
  const float c=cosf(r*DEG_TO_RAD),s=sinf(r*DEG_TO_RAD);
  const int shift=constrain(p,-70,70);
  // Repaint directly in horizontal runs, never blank the moving window.
  lcd.startWrite();
  for(int y=T;y<=B;++y){
    float d=(y-CY)*c-shift;
    if(fabsf(s)<0.001f){lcd.writeFastHLine(L,y,R-L+1,d<0?SKY:EARTH);}
    else{
      int cut=constrain(int(ceilf(CX-d/s)),L,R+1);
      if(cut>L)lcd.writeFastHLine(L,y,cut-L,s>0?SKY:EARTH);
      if(cut<=R)lcd.writeFastHLine(cut,y,R-cut+1,s>0?EARTH:SKY);
    }
  }
  lcd.endWrite();
  for(int a=-30;a<=30;a+=10){
    int w=a==0?26:(a%20==0?16:10);
    float t=shift-a;
    for(int u=-w;u<=w;++u){
      int x=lroundf(CX+u*c+t*s),y=lroundf(CY-u*s+t*c);
      if(x>=L&&x<=R&&y>=T&&y<=B)lcd.drawPixel(x,y,WHITE);
    }
  }
  lcd.drawFastHLine(CX-27,CY,20,WHITE); lcd.drawFastHLine(CX+8,CY,20,WHITE);
  lcd.drawFastVLine(CX-8,CY,5,WHITE); lcd.drawFastVLine(CX+8,CY,5,WHITE);
  lcd.fillRect(CX-1,CY-1,3,3,WHITE);
  lcd.fillRect(0,10,128,14,BLACK);
  for(int a=-60;a<=60;a+=15){int x=CX+a; lcd.drawFastVLine(x,10,a%30==0?5:3,WHITE);}
  int x=CX+constrain(r,-60,60); lcd.fillTriangle(x,14,x-3,18,x+3,18,0xFFE0);
  lcd.setTextColor(WHITE,BLACK);
  lcd.setCursor(7,0);lcd.print(F("-60      0      +60"));
  lcd.fillRect(0,129,128,31,BLACK); lcd.setCursor(7,132);
  lcd.print(F("P:"));lcd.print(p);lcd.print(F("  R:"));lcd.print(r);
  lcd.setCursor(7,146);lcd.print(F("REL HDG (GYRO):"));lcd.print(h);
}
void setup(){
  lcd.initR(INITR_BLACKTAB); lcd.setRotation(2); lcd.setTextColor(WHITE,BLACK);
  Wire.begin(); Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000,true);
#endif
  message(F("Hold still and level"));
  if(!reg(0x6B,1)||!reg(0x1A,3)||!reg(0x1B,0)||!reg(0x1C,0)){
    message(F("IMU error: check I2C"));return;
  }
  delay(350);
  Sample v;
  for(int i=0;i<180;++i){
    if(!readIMU(v)){message(F("IMU error: check I2C"));return;}
    bx+=v.gx; by+=v.gy; bz+=v.gz;
    levelP+=accelPitch(v); levelR+=accelRoll(v); delay(8);
  }
  bx/=180;by/=180;bz/=180;levelP/=180;levelR/=180;
  pitch=levelP;roll=levelR; lcd.fillScreen(BLACK);lastSample=micros();
}
void loop(){
  if(!lastSample)return;
  uint32_t now=micros();
  if(now-lastSample<10000)return;
  float dt=min(0.1f,(now-lastSample)*0.000001f); lastSample=now;
  Sample v;
  if(!readIMU(v)){if(oldP!=999)message(F("IMU lost: check I2C"));oldP=999;return;}
  if(oldP==999)lcd.fillScreen(BLACK);
  float gx=(v.gx-bx)/131.0f,gy=(v.gy-by)/131.0f,gz=(v.gz-bz)/131.0f;
  float rp=roll*DEG_TO_RAD,pp=pitch*DEG_TO_RAD;
  float sr=sinf(rp),cr=cosf(rp),cp=cosf(pp);
  float turn=gy*sr+gz*cr;
  roll=wrap(roll+dt*(gx+turn*sinf(pp)/max(0.2f,cp)));
  pitch=constrain(pitch+dt*(-gy*cr+gz*sr),-89.0f,89.0f);
  yaw=wrap(yaw-dt*turn/max(0.2f,cp));
  float mag=(float)v.ax*v.ax+(float)v.ay*v.ay+(float)v.az*v.az;
  if(mag>193273528.0f && mag<386547057.0f){ // approximately 0.85–1.20 g
    float k=dt/(0.45f+dt);
    roll=wrap(roll+k*wrap(accelRoll(v)-roll));
    pitch+=k*(accelPitch(v)-pitch);
  }
  if(millis()-lastDraw<65)return;
  int p=lroundf(levelP-pitch),r=lroundf(wrap(levelR-roll));
  int h=(lroundf(yaw)+360)%360;
  if(p!=oldP||r!=oldR||h!=oldY){panel(p,r,h);oldP=p;oldR=r;oldY=h;}
  lastDraw=millis();
}
