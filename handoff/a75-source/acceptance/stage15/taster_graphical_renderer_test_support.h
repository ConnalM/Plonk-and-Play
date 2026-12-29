#pragma once

#include "pp/taster_graphical_presentation.h"
#include "pp/wp7_aa_font.h"
#include "pp/wp7_barlow_bold_28.h"
#include "pp/wp7_barlow_bold_40.h"
#include "pp/wp7_barlow_semibold_24.h"
#include "pp/wp7_barlow_semibold_30.h"
#include "pp/wp7_ready_artwork.h"
#include <array>
#include <cstdint>
#include <algorithm>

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
  void fillCircle(int cx,int cy,int radius,uint16_t color) {
    for(int y=-radius;y<=radius;++y) for(int x=-radius;x<=radius;++x)
      if(x*x+y*y<=radius*radius) writePixel(cx+x,cy+y,color);
  }
  void drawCircle(int cx,int cy,int radius,uint16_t color) {
    for(int y=-radius;y<=radius;++y) for(int x=-radius;x<=radius;++x)
      if(std::abs(x*x+y*y-radius*radius)<=radius) writePixel(cx+x,cy+y,color);
  }
  void drawRect(int x,int y,int w,int h,uint16_t color) {
    for(int px=x;px<x+w;++px) { writePixel(px,y,color); writePixel(px,y+h-1,color); }
    for(int py=y;py<y+h;++py) { writePixel(x,py,color); writePixel(x+w-1,py,color); }
  }
};
namespace pp {
class Esp32S3BoardDisplay {
 public:
  Arduino_RGB_Display* graphicalCanvas() { return &canvas; }
  Arduino_RGB_Display canvas{};
};
}
