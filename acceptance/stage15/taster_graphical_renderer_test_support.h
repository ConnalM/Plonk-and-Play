#pragma once

#include "taster_graphical_presentation.h"
#include <array>
#include <cstdint>
#include <algorithm>

template <typename T> inline T ppTestPgmRead(const T* value) { return *value; }
#define pgm_read_word(value) ppTestPgmRead(value)
#define pgm_read_byte(value) ppTestPgmRead(value)
#define pgm_read_dword(value) ppTestPgmRead(value)

struct Wp7AaGlyph {
  uint32_t bitmapOffset;
  uint8_t width,height,xAdvance;
  int8_t xOffset,yOffset;
};
struct Wp7AaFont {
  const uint8_t* bitmap;
  const Wp7AaGlyph* glyph;
  uint16_t first,last;
  uint8_t yAdvance;
};
inline const std::array<Wp7AaGlyph,95> ppTestGlyphs=[] {
  std::array<Wp7AaGlyph,95> a{};
  for(size_t i=0;i<a.size();++i) a[i]={static_cast<uint32_t>(i*5),3,3,4,0,0};
  return a;
}();
inline const std::array<uint8_t,475> ppTestBitmap=[] {
  std::array<uint8_t,475> a{}; a.fill(0xff); return a;
}();
inline const Wp7AaFont ppTestFont{ppTestBitmap.data(),ppTestGlyphs.data(),32,126,5};
#define Wp7BarlowSemiCondensedSemiBold24 ppTestFont
#define Wp7BarlowSemiCondensedSemiBold30 ppTestFont
#define Wp7BarlowSemiCondensedBold28 ppTestFont
#define Wp7BarlowSemiCondensedBold40 ppTestFont

struct Wp7RleRun { uint16_t x,y,length,pixelOffset; };
struct Wp7RleAsset { uint16_t width,height,background; const Wp7RleRun* runs; uint16_t runCount; const uint16_t* pixels; uint16_t pixelCount; };
inline constexpr Wp7RleAsset kWp7Mgb{1,1,0,nullptr,0,nullptr,0};
inline constexpr Wp7RleAsset kWp7Etype{1,1,0,nullptr,0,nullptr,0};

struct UiRect { int16_t x,y,w,h; };
enum class Wp7UiComponent : uint8_t { FullFrame,ActiveTop,BottomMessage,Lane1Static,Lane1Metrics,Lane1Target,Lane2Static,Lane2Metrics,Lane2Target };
inline constexpr uint64_t uiComponentBit(Wp7UiComponent value) { return uint64_t(1)<<static_cast<uint8_t>(value); }
class DirtyRegionSet {
 public:
  void mark(Wp7UiComponent value) { bits_|=uiComponentBit(value); }
  void mark(UiRect,uint64_t bits) { bits_|=bits; }
  bool has(Wp7UiComponent value) const { return (bits_&uiComponentBit(value))!=0; }
 private: uint64_t bits_=0;
};

class Arduino_RGB_Display {
 public:
  static constexpr int Width=800,Height=480;
  std::array<uint16_t,Width*Height> pixels{};
  void fillScreen(uint16_t color) { pixels.fill(color); }
  void fillRect(int x,int y,int w,int h,uint16_t color) {
    for(int py=std::max(0,y);py<std::min(Height,y+h);++py)
      for(int px=std::max(0,x);px<std::min(Width,x+w);++px) pixels[py*Width+px]=color;
  }
  void writePixel(int x,int y,uint16_t color) {
    if(x>=0&&x<Width&&y>=0&&y<Height) pixels[y*Width+x]=color;
  }
  void drawPixel(int x,int y,uint16_t color) { writePixel(x,y,color); }
  void startWrite() {}
  void endWrite() {}
  void fillCircle(int,int,int,uint16_t) {}
  void drawCircle(int,int,int,uint16_t) {}
  void drawRect(int,int,int,int,uint16_t) {}
};
namespace pp {
class Esp32S3BoardDisplay {
 public:
  Arduino_RGB_Display* graphicalCanvas() { return &canvas; }
  Arduino_RGB_Display canvas{};
};
}
