#pragma once

#if defined(PP_S5_TASTER_PANEL)

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <cstring>
#include "board_display_esp32s3.h"
#include "taster_graphical_presentation.h"
#include "wp7_aa_font.h"
#include "wp7_barlow_bold_28.h"
#include "wp7_barlow_bold_40.h"
#include "wp7_barlow_semibold_24.h"
#include "wp7_barlow_semibold_30.h"
#include "wp7_ready_artwork.h"
#include "ui_dirty_regions.h"

namespace pp::taster_link::presentation {

class Renderer final {
 public:
  explicit Renderer(pp::Esp32S3BoardDisplay& panel) : panel_(panel) {}

  void invalidate() { havePrevious_ = false; }

  bool draw(const Frame& frame) {
    auto* gfx = panel_.graphicalCanvas();
    if (!gfx || (havePrevious_ && equal(frame, previous_))) return false;
    DirtyRegionSet dirty;
    if (!havePrevious_ || frame.scene != previous_.scene || frame.mode != previous_.mode ||
        std::strcmp(frame.heading,previous_.heading) || frame.laneCount != previous_.laneCount ||
        frame.paused != previous_.paused || frame.pausePhase != previous_.pausePhase) {
      dirty.mark(Wp7UiComponent::FullFrame);
    } else {
      for (uint8_t i=0; i<5; ++i) {
        const bool changed = frame.showLights != previous_.showLights ||
          frame.green != previous_.green || frame.redCount != previous_.redCount ||
          frame.redLit != previous_.redLit || frame.paused != previous_.paused;
        if (changed) {
          const auto component=static_cast<Wp7UiComponent>(
            static_cast<uint8_t>(Wp7UiComponent::Light0)+i);
          dirty.mark(UiRect{static_cast<int16_t>(308+i*60),12,44,48},
                     uiComponentBit(component));
        }
      }
      if (std::strcmp(frame.clockLabel,previous_.clockLabel) ||
          std::strcmp(frame.clock,previous_.clock))
        dirty.mark(UiRect{615,8,160,70},uiComponentBit(Wp7UiComponent::ActiveTop));
      if (std::strcmp(frame.status,previous_.status) || frame.simulated!=previous_.simulated)
        dirty.mark(UiRect{18,438,764,28},uiComponentBit(Wp7UiComponent::BottomMessage));
      for (uint8_t i=0;i<2;++i) if (!equalLane(frame.lanes[i],previous_.lanes[i])) {
        const uint64_t bits=i==0
          ? uiComponentBit(Wp7UiComponent::Lane1Static)|uiComponentBit(Wp7UiComponent::Lane1Metrics)|uiComponentBit(Wp7UiComponent::Lane1Target)
          : uiComponentBit(Wp7UiComponent::Lane2Static)|uiComponentBit(Wp7UiComponent::Lane2Metrics)|uiComponentBit(Wp7UiComponent::Lane2Target);
        dirty.mark(UiRect{18,static_cast<int16_t>(i==0?142:294),764,132},bits);
      }
    }
    if (dirty.has(Wp7UiComponent::FullFrame)) {
      paint(gfx,frame);
    } else {
      for (uint8_t i=0;i<5;++i) {
        const auto component=static_cast<Wp7UiComponent>(
          static_cast<uint8_t>(Wp7UiComponent::Light0)+i);
        if (dirty.has(component)) drawLight(gfx,frame,i);
      }
      if (dirty.has(Wp7UiComponent::ActiveTop)) drawClock(gfx,frame);
      if (dirty.has(Wp7UiComponent::Lane1Static)||dirty.has(Wp7UiComponent::Lane1Metrics)||
          dirty.has(Wp7UiComponent::Lane1Target)) lane(gfx,frame.lanes[0],0,frame);
      if (dirty.has(Wp7UiComponent::Lane2Static)||dirty.has(Wp7UiComponent::Lane2Metrics)||
          dirty.has(Wp7UiComponent::Lane2Target)) lane(gfx,frame.lanes[1],1,frame);
      if (dirty.has(Wp7UiComponent::BottomMessage)) drawFooter(gfx,frame);
    }
    previous_ = frame;
    havePrevious_ = true;
    return true;
  }

 private:
  static constexpr uint16_t kBackground = 0x10A3;
  static constexpr uint16_t kPanel = 0x1928;
  static constexpr uint16_t kText = 0xFFFF;
  static constexpr uint16_t kMuted = 0xA514;
  static constexpr uint16_t kYellow = 0xFFE0;
  static constexpr uint16_t kRed = 0xF800;
  static constexpr uint16_t kGreen = 0x07E0;
  static constexpr uint16_t kLaneGreen = 0x26CF;
  static constexpr uint16_t kLaneRed = 0xF9EA;

  static bool equalLane(const Lane& a, const Lane& b) {
    return a.present == b.present && a.graphic == b.graphic &&
      !std::strcmp(a.progress,b.progress) && !std::strcmp(a.last,b.last) &&
      !std::strcmp(a.best,b.best) && !std::strcmp(a.position,b.position) &&
      !std::strcmp(a.finish,b.finish);
  }
  static bool equal(const Frame& a, const Frame& b) {
    if (a.scene != b.scene || a.mode != b.mode || std::strcmp(a.heading,b.heading) ||
        std::strcmp(a.status,b.status) || std::strcmp(a.clockLabel,b.clockLabel) ||
        std::strcmp(a.clock,b.clock) || a.simulated != b.simulated ||
        a.showLights != b.showLights || a.green != b.green || a.paused != b.paused ||
        a.redCount != b.redCount || a.redLit != b.redLit ||
        a.pausePhase != b.pausePhase || a.laneCount != b.laneCount) return false;
    return equalLane(a.lanes[0],b.lanes[0]) && equalLane(a.lanes[1],b.lanes[1]);
  }
  static uint16_t blend(uint16_t background, uint16_t foreground, uint8_t coverage) {
    const uint32_t inverse = 15U - coverage;
    const uint32_t red = (((background >> 11) & 31U) * inverse +
                          ((foreground >> 11) & 31U) * coverage + 7U) / 15U;
    const uint32_t green = (((background >> 5) & 63U) * inverse +
                            ((foreground >> 5) & 63U) * coverage + 7U) / 15U;
    const uint32_t blue = ((background & 31U) * inverse +
                           (foreground & 31U) * coverage + 7U) / 15U;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
  }
  static const Wp7AaGlyph* glyph(const Wp7AaFont* font, uint8_t code) {
    if (!font) return nullptr;
    const uint16_t first = pgm_read_word(&font->first);
    const uint16_t last = pgm_read_word(&font->last);
    return code < first || code > last ? nullptr : font->glyph + (code - first);
  }
  static void text(Arduino_RGB_Display* gfx, const char* value, int centerX,
                   int top, const Wp7AaFont* font, uint16_t color,
                   uint16_t background) {
    if (!gfx || !value || !font) return;
    int width = 0;
    int minY = 0, maxY = 0;
    bool hasPixels = false;
    for (const auto* p = reinterpret_cast<const uint8_t*>(value); *p; ++p) {
      const auto* g = glyph(font,*p);
      if (!g) continue;
      const int gw = pgm_read_byte(&g->width), gh = pgm_read_byte(&g->height);
      const int xo = static_cast<int8_t>(pgm_read_byte(&g->xOffset));
      const int yo = static_cast<int8_t>(pgm_read_byte(&g->yOffset));
      if (gw && gh) {
        if (!hasPixels) { minY = yo; maxY = yo + gh; hasPixels = true; }
        else { if (yo < minY) minY = yo; if (yo + gh > maxY) maxY = yo + gh; }
        (void)xo;
      }
      width += pgm_read_byte(&g->xAdvance);
    }
    if (!hasPixels) return;
    int x = centerX - width / 2;
    const int baseline = top - minY;
    gfx->startWrite();
    for (const auto* p = reinterpret_cast<const uint8_t*>(value); *p; ++p) {
      const auto* g = glyph(font,*p);
      if (!g) continue;
      const uint32_t offset = pgm_read_dword(&g->bitmapOffset);
      const uint8_t gw = pgm_read_byte(&g->width), gh = pgm_read_byte(&g->height);
      const int xo = static_cast<int8_t>(pgm_read_byte(&g->xOffset));
      const int yo = static_cast<int8_t>(pgm_read_byte(&g->yOffset));
      uint32_t index = 0;
      for (uint8_t row = 0; row < gh; ++row) {
        for (uint8_t col = 0; col < gw; ++col, ++index) {
          const uint8_t packed = pgm_read_byte(&font->bitmap[offset + (index >> 1)]);
          const uint8_t alpha = (index & 1U) ? (packed & 15U) : (packed >> 4);
          if (alpha) gfx->writePixel(x + xo + col, baseline + yo + row,
                                     blend(background,color,alpha));
        }
      }
      x += pgm_read_byte(&g->xAdvance);
    }
    gfx->endWrite();
    (void)maxY;
  }
  static void car(Arduino_RGB_Display* gfx, const Wp7RleAsset& asset,
                  int x, int y, int width, int height) {
    for (uint16_t r = 0; r < asset.runCount; ++r) {
      const auto& run = asset.runs[r];
      for (uint16_t i = 0; i < run.length; ++i) {
        const int sx = static_cast<int>(run.x) + i;
        const int dx = x + sx * width / asset.width;
        const int dy = y + static_cast<int>(run.y) * height / asset.height;
        gfx->drawPixel(dx,dy,asset.pixels[run.pixelOffset+i]);
      }
    }
  }
  static void drawLight(Arduino_RGB_Display* gfx, const Frame& f, int index) {
    const int center = 330 + index*60;
    uint16_t fill = 0x2945;
    if (f.paused) fill = ((index & 1) == f.pausePhase) ? kYellow : 0x2945;
    else if (f.green) fill = kGreen;
    else if (f.showLights && index < f.redCount && index < f.redLit) fill = kRed;
    gfx->fillCircle(center,36,18,fill);
    gfx->drawCircle(center,36,20,0x5AEB);
  }
  static void lights(Arduino_RGB_Display* gfx, const Frame& f) {
    for (int i = 0; i < 5; ++i) drawLight(gfx,f,i);
  }
  static void lane(Arduino_RGB_Display* gfx, const Lane& row, int index,
                   const Frame& f) {
    const int y = index == 0 ? 142 : 294;
    const uint16_t stripe = index == 0 ? kLaneGreen : kLaneRed;
    gfx->fillRect(18,y,764,132,kPanel);
    gfx->fillRect(18,y,7,132,stripe);
    gfx->drawRect(18,y,764,132,0x3A4A);
    const auto& asset = row.graphic == wire::Graphic::RedEtype ? kWp7Etype : kWp7Mgb;
    car(gfx,asset,35,y+34,126,56);
    char label[16]{};
    std::snprintf(label,sizeof label,"LANE %u",static_cast<unsigned>(index+1));
    text(gfx,label,226,y+14,&Wp7BarlowSemiCondensedBold28,kText,kPanel);
    text(gfx,row.progress,226,y+52,&Wp7BarlowSemiCondensedBold40,kYellow,kPanel);
    text(gfx,"LAST",472,y+16,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kPanel);
    text(gfx,row.last,472,y+55,&Wp7BarlowSemiCondensedBold28,kText,kPanel);
    text(gfx,"BEST",604,y+16,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kPanel);
    text(gfx,row.best,604,y+55,&Wp7BarlowSemiCondensedBold28,kText,kPanel);
    if (f.scene == Scene::Finished && row.finish[0]) {
      text(gfx,"FINISH",727,y+16,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kPanel);
      text(gfx,row.finish,727,y+55,&Wp7BarlowSemiCondensedBold28,kText,kPanel);
    } else if (row.position[0]) {
      text(gfx,row.position,727,y+40,&Wp7BarlowSemiCondensedBold40,kYellow,kPanel);
    }
  }
  static void drawHeader(Arduino_RGB_Display* gfx,const Frame& f) {
    text(gfx,"P&P",72,15,&Wp7BarlowSemiCondensedBold40,kYellow,kBackground);
    text(gfx,f.heading,205,21,&Wp7BarlowSemiCondensedBold28,kText,kBackground);
    lights(gfx,f);
  }
  static void drawClock(Arduino_RGB_Display* gfx,const Frame& f) {
    gfx->fillRect(615,8,160,70,kBackground);
    if (f.clock[0]) {
      text(gfx,f.clockLabel,686,15,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kBackground);
      text(gfx,f.clock,686,44,&Wp7BarlowSemiCondensedBold40,kYellow,kBackground);
    }
  }
  static void drawFooter(Arduino_RGB_Display* gfx,const Frame& f) {
    gfx->fillRect(18,438,764,28,0x0A62);
    const uint16_t statusInk = f.scene == Scene::Fault || f.scene == Scene::Stale
                                  ? kRed : f.scene == Scene::Paused ? kYellow : kText;
    text(gfx,f.status,255,438,&Wp7BarlowSemiCondensedSemiBold30,statusInk,0x0A62);
    if (f.simulated) text(gfx,"SIMULATED / NOT RECORDED",612,442,
                          &Wp7BarlowSemiCondensedSemiBold24,kYellow,0x0A62);
  }
  static void drawPause(Arduino_RGB_Display* gfx,const Frame& f) {
    if (!f.paused) return;
    gfx->fillRect(240,210,320,64,blend(kBackground,0xD4A0,5));
    gfx->drawRect(240,210,320,64,kYellow);
    text(gfx,"PAUSED",400,218,&Wp7BarlowSemiCondensedBold40,kYellow,
         blend(kBackground,0xD4A0,5));
  }
  static void paint(Arduino_RGB_Display* gfx, const Frame& f) {
    gfx->fillScreen(kBackground);
    drawHeader(gfx,f);
    drawClock(gfx,f);
    for (int i = 0; i < f.laneCount && i < 2; ++i) lane(gfx,f.lanes[i],i,f);
    drawFooter(gfx,f);
    drawPause(gfx,f);
  }

  pp::Esp32S3BoardDisplay& panel_;
  Frame previous_{};
  bool havePrevious_ = false;
};

}  // namespace pp::taster_link::presentation

#endif  // PP_S5_TASTER_PANEL
