#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Owned by the player-one slot, under the same lock as padUpdate.
namespace nx_motion {
struct Filter {
 uint64_t sequence=0,lastMs=0;
 float up[3]={0,0,1}, horizontal=0,vertical=0;
 bool primed=false,oriented=false;
 static int offset(float speed,unsigned sensitivity){
  const float rate=std::abs(speed)-1.6f;
  if(!(rate>0))return 0;
  const float fraction=std::min(1.f,rate*sensitivity/600.f);
  // Clear the guest stick dead zone while retaining fine movement above it.
  return int(std::copysign(8800.f+23967.f*fraction,speed));
 }
 void apply(const HidSixAxisSensorState* samples,size_t count,uint64_t now,unsigned options,
            HidAnalogStickState& stick){
  if(!count){*this={};return;}
  // libnx returns newest first. Do not replay movement from before aim or a reconnect.
  const auto newest=samples[0].sampling_number;
  if(!primed||now<lastMs||now-lastMs>100||newest<sequence){
   *this={};primed=true;sequence=newest;lastMs=now;return;
  }
  float x=0,y=0;
  unsigned fresh=0;
  for(size_t i=count;i>0;--i){
   const auto& sample=samples[i-1];
   if(sample.sampling_number<=sequence)continue;
   const auto& a=sample.acceleration;
   const auto& v=sample.angular_velocity;
   if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))continue;
   const float norm=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);
   if(norm>.75f && norm<1.25f){
    // Follow gravity slowly so rolling the controller does not steer the camera.
    const float blend=oriented?.04f:1.f;
    const float gravity[]={-a.x/norm,-a.y/norm,-a.z/norm};
    for(int j=0;j<3;++j)up[j]+=blend*(gravity[j]-up[j]);
    oriented=true;
   }
   // Angular velocity in turns/s. Project yaw on world up and pitch on local X.
   x-=360.f*(v.x*up[0]+v.y*up[1]+v.z*up[2]);
   y+=360.f*v.x;
   ++fresh;
  }
  sequence=newest;
  if(fresh){
   float weight=1.f-std::exp(-float(std::max<uint64_t>(1,now-lastMs))/18.f);
   horizontal+=weight*(x/fresh-horizontal);
   vertical+=weight*(y/fresh-vertical);
   lastMs=now;
  }else if(now-lastMs>35){horizontal=vertical=0;return;}
  const unsigned gain=(options>>2)&15;
  stick.x=std::clamp(int(stick.x)+offset(options&64?-horizontal:horizontal,gain),-32768,32767);
  stick.y=std::clamp(int(stick.y)+offset(options&128?-vertical:vertical,gain),-32768,32767);
 }
};
struct Device {
 HidSixAxisSensorHandle handle{};
 bool started=false;
 unsigned source=0;
 uint64_t retryAt=0;
 Filter filter;
 void stop(){
  if(started)hidStopSixAxisSensor(handle);
  started=false;source=0;retryAt=0;filter={};
 }
 void poll(const PadState& pad,pad_picture::Style type,unsigned options,uint64_t now,HidAnalogStickState& stick){
  if(!options){if(source)stop();return;}
  const bool handheld=type==pad_picture::Portable;
  const auto id=handheld?HidNpadIdType_Handheld:HidNpadIdType_No1;
  const auto style=handheld?HidNpadStyleTag_NpadHandheld:
       type==pad_picture::Pro?HidNpadStyleTag_NpadFullKey:HidNpadStyleTag_NpadJoyDual;
  if(type==pad_picture::Unknown || !(padGetStyleSet(&pad)&style)){if(source)stop();return;}
  const bool pair=style==HidNpadStyleTag_NpadJoyDual;
  const int which=pair&&(padGetAttributes(&pad)&HidNpadAttribute_IsRightConnected)?1:0;
  const unsigned key=unsigned(type)*2+which;
  if(key!=source){stop();source=key;}
  if(!started){
   if(now<retryAt)return;
   retryAt=now+1000;
   HidSixAxisSensorHandle handles[2]{};
   if(R_FAILED(hidGetSixAxisSensorHandles(handles,pair?2:1,id,style)))return;
   handle=handles[which];
   if(R_FAILED(hidStartSixAxisSensor(handle)))return;
   started=true;
  }
  HidSixAxisSensorState samples[17]{};
  const size_t n=hidGetSixAxisSensorStates(handle,samples,17);
  filter.apply(samples,n,now,options,stick);
 }
};
}
