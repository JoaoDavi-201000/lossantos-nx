#pragma once
#include "nx_settings.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace gtav::gyro {
// The input driver gets a single snapshot. Zero in the mode bits means disabled.
struct Settings {
 unsigned mode=0, sensitivity=5;
 bool flipX=false, flipY=false;
 constexpr unsigned pack() const {
  return mode | (sensitivity<<2) | (flipX?64:0) | (flipY?128:0);
 }
 static constexpr Settings unpack(unsigned v) {
  return {v&3,(v>>2)&15,bool(v&64),bool(v&128)};
 }
 constexpr bool valid() const {return mode<=2 && sensitivity>=1 && sensitivity<=10;}
 constexpr void step(unsigned row,int direction,bool confirm=false) {
  switch(row){
   case 1:mode=(mode+(direction>0?1:2))%3;break;
   case 2:sensitivity=confirm&&sensitivity==10?1:std::clamp(int(sensitivity)+direction,1,10);break;
   case 3:flipX=!flipX;break;
   case 4:flipY=!flipY;break;
  }
 }
};
inline std::atomic<unsigned> settings{Settings{}.pack()};
inline std::atomic<uint64_t> deadline{0};
inline void observe(uint64_t now,bool playing,bool aiming) {
 const unsigned mode=settings.load()&3;
 deadline.store(playing && (mode==2 || (mode==1 && aiming)) ? now+200 : 0);
}
inline unsigned active(uint64_t now,bool paused) {
 const unsigned flags=settings.load();
 return !paused && (flags&3) && now<deadline.load() ? flags : 0;
}
namespace fs=std::filesystem;
inline fs::path file;
inline void load(const fs::path& root){
 file=root/prefs::filename;
 deadline=0;settings=prefs::load(file).gyro;
}
inline bool commit(Settings next){
 if(!next.valid()||!prefs::change(file,[&](auto& v){v.gyro=next.pack();}))return false;
 deadline=0;settings=next.pack();
 return true;
}
using Words=std::array<std::string_view,8>;
inline constexpr std::array<Words,12> labels{{
 {"Gyroscope","Gyro sensitivity","Invert gyro X axis","Invert gyro Y axis","Off","Aiming only","Always on","On"},
 {"ジャイロ","ジャイロ感度","ジャイロの左右反転","ジャイロの上下反転","オフ","照準時のみ","常にオン","オン"},
 {"Gyroskop","Gyro-Empfindlichkeit","Gyro-X-Achse umkehren","Gyro-Y-Achse umkehren","Aus","Nur beim Zielen","Immer aktiv","Ein"},
 {"Gyroscope","Sensibilité du gyroscope","Inverser l’axe X du gyroscope","Inverser l’axe Y du gyroscope","Désactivé","En visant","Toujours actif","Activé"},
 {"Giroscopio","Sensibilidad del giroscopio","Invertir eje X del giroscopio","Invertir eje Y del giroscopio","Desactivado","Solo al apuntar","Siempre activo","Activado"},
 {"Giroscopio","Sensibilità giroscopio","Inverti asse X del giroscopio","Inverti asse Y del giroscopio","No","Solo in mira","Sempre attivo","Sì"},
 {"자이로","자이로 감도","자이로 좌우 반전","자이로 상하 반전","끄기","조준할 때만","항상 켜기","켜기"},
 {"陀螺儀","陀螺儀靈敏度","反轉陀螺儀水平軸","反轉陀螺儀垂直軸","關閉","僅在瞄準時","一律開啟","開啟"},
 {"Giroscópio","Sensibilidade do giroscópio","Inverter eixo horizontal do giroscópio","Inverter eixo vertical do giroscópio","Desligado","Somente ao mirar","Sempre ativo","Ligado"},
 {"陀螺仪","陀螺仪灵敏度","反转陀螺仪水平轴","反转陀螺仪垂直轴","关闭","仅在瞄准时","始终开启","开启"},
 {"Żyroskop","Czułość żyroskopu","Odwróć oś X żyroskopu","Odwróć oś Y żyroskopu","Wył.","Tylko przy celowaniu","Zawsze aktywny","Wł."},
 {"Гироскоп","Чувствительность гироскопа","Инверсия оси X гироскопа","Инверсия оси Y гироскопа","Выкл.","При прицеливании","Всегда","Вкл."}
}};
inline const Words& words(unsigned lang){return labels[lang>=1&&lang<=12?lang-1:0];}
}
