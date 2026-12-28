#pragma once

#if defined(PP_S5_TASTER_PANEL)

#if defined(PP_TASTER_RENDERER_HOST_TEST)
#include "taster_graphical_renderer_test_support.h"
#else
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "board_display_esp32s3.h"
#include "taster_graphical_presentation.h"
#include "wp7_aa_font.h"
#include "wp7_barlow_bold_28.h"
#include "wp7_barlow_bold_40.h"
#include "wp7_barlow_semibold_24.h"
#include "wp7_barlow_semibold_30.h"
#include "wp7_ready_artwork.h"
#include "ui_dirty_regions.h"
#endif
#include <algorithm>
#include <cstring>

namespace pp::taster_link::presentation {

class Renderer final {
 public:
  explicit Renderer(pp::Esp32S3BoardDisplay& panel) : panel_(panel) {}

  void invalidate() { havePrevious_ = false; }

  bool draw(const Frame& frame) {
    auto* gfx = panel_.graphicalCanvas();
    if (!gfx || (havePrevious_ && equal(frame, previous_))) return false;
    DirtyRegionSet dirty;
    if (!havePrevious_ || requiresFullRedraw(previous_,frame)) {
      dirty.mark(Wp7UiComponent::FullFrame);
    } else {
      if (std::strcmp(frame.clockLabel,previous_.clockLabel) ||
          std::strcmp(frame.clock,previous_.clock))
        dirty.mark(UiRect{615,8,160,70},uiComponentBit(Wp7UiComponent::ActiveTop));
      if (std::strcmp(frame.status,previous_.status) || frame.simulated!=previous_.simulated)
        dirty.mark(UiRect{18,438,764,28},uiComponentBit(Wp7UiComponent::BottomMessage));
      for (uint8_t i=0;i<2;++i) if (!equalLane(frame.lanes[i],previous_.lanes[i])) {
        const uint64_t bits=i==0
          ? uiComponentBit(Wp7UiComponent::Lane1Static)|uiComponentBit(Wp7UiComponent::Lane1Metrics)|uiComponentBit(Wp7UiComponent::Lane1Target)
          : uiComponentBit(Wp7UiComponent::Lane2Static)|uiComponentBit(Wp7UiComponent::Lane2Metrics)|uiComponentBit(Wp7UiComponent::Lane2Target);
        const int top=finishedTable(frame)?120:92;
        const int bottom=frame.pageCount>1?400:430;
        const int rowHeight=frame.laneCount?(bottom-top)/frame.laneCount:0;
        dirty.mark(UiRect{18,static_cast<int16_t>(top+i*rowHeight),764,
                          static_cast<int16_t>(rowHeight>8?rowHeight-8:rowHeight)},bits);
      }
    }
    if (dirty.has(Wp7UiComponent::FullFrame)) {
      paint(gfx,frame);
    } else if (frame.fullScreenStart) {
      drawStart(gfx,frame);
    } else {
      if (dirty.has(Wp7UiComponent::ActiveTop)) drawClock(gfx,frame,false);
      if (frame.scene==Scene::Finished) drawFinishedHeadings(gfx,frame);
      if (dirty.has(Wp7UiComponent::Lane1Static)||dirty.has(Wp7UiComponent::Lane1Metrics)||
          dirty.has(Wp7UiComponent::Lane1Target)) {
        const int bottom=frame.pageCount>1?400:430;
        const int top=finishedTable(frame)?120:92;
        const int rowHeight=frame.laneCount?(bottom-top)/frame.laneCount:0;
        lane(gfx,frame.lanes[0],&previous_.lanes[0],frame,top,
             rowHeight>8?rowHeight-8:rowHeight);
      }
      if (dirty.has(Wp7UiComponent::Lane2Static)||dirty.has(Wp7UiComponent::Lane2Metrics)||
          dirty.has(Wp7UiComponent::Lane2Target)) {
        const int bottom=frame.pageCount>1?400:430;
        const int top=finishedTable(frame)?120:92;
        const int rowHeight=frame.laneCount?(bottom-top)/frame.laneCount:0;
        lane(gfx,frame.lanes[1],&previous_.lanes[1],frame,top+rowHeight,
             rowHeight>8?rowHeight-8:rowHeight);
      }
      if (dirty.has(Wp7UiComponent::BottomMessage)) drawFooter(gfx,frame);
      if (frame.overlay) drawOverlay(gfx,frame);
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
      !std::strcmp(a.label,b.label) && !std::strcmp(a.racer,b.racer) &&
      !std::strcmp(a.progress,b.progress) && !std::strcmp(a.last,b.last) &&
      !std::strcmp(a.best,b.best) && !std::strcmp(a.position,b.position) &&
      !std::strcmp(a.gapAhead,b.gapAhead) && !std::strcmp(a.finish,b.finish);
  }
  static bool equal(const Frame& a, const Frame& b) {
    if (a.fullScreenStart && b.fullScreenStart)
      return a.scene==b.scene && a.showLights==b.showLights && a.green==b.green &&
        a.redCount==b.redCount && a.redLit==b.redLit && a.simulated==b.simulated &&
        !std::strcmp(a.status,b.status);
    if (a.scene != b.scene || a.mode != b.mode || std::strcmp(a.heading,b.heading) ||
        std::strcmp(a.status,b.status) || std::strcmp(a.clockLabel,b.clockLabel) ||
        std::strcmp(a.clock,b.clock) || a.simulated != b.simulated ||
        a.showLights != b.showLights || a.green != b.green ||
        a.fullScreenStart != b.fullScreenStart || a.overlay != b.overlay ||
        a.fields != b.fields || a.pageIndex != b.pageIndex || a.paused != b.paused ||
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
                   uint16_t background, int clipLeft=0, int clipRight=799,
                   uint8_t scale=1) {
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
      width += pgm_read_byte(&g->xAdvance) * scale;
    }
    if (!hasPixels) return;
    int x = centerX - width / 2;
    const int baseline = top - minY * scale;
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
          const int pixelX=x+(xo+col)*scale;
          const int pixelY=baseline+(yo+row)*scale;
          if (alpha) {
            const uint16_t ink=blend(background,color,alpha);
            for(uint8_t dy=0;dy<scale;++dy) for(uint8_t dx=0;dx<scale;++dx)
              if(pixelX+dx>=clipLeft && pixelX+dx<=clipRight)
                gfx->writePixel(pixelX+dx,pixelY+dy,ink);
          }
        }
      }
      x += pgm_read_byte(&g->xAdvance) * scale;
    }
    gfx->endWrite();
    (void)maxY;
  }
  static void car(Arduino_RGB_Display* gfx, const Wp7RleAsset& asset,
                  int x, int y, int width, int height) {
    gfx->startWrite();
    for (uint16_t r = 0; r < asset.runCount; ++r) {
      const auto& run = asset.runs[r];
      for (uint16_t i = 0; i < run.length; ++i) {
        const int sx = static_cast<int>(run.x) + i;
        const int dx = x + sx * width / asset.width;
        const int dy = y + static_cast<int>(run.y) * height / asset.height;
        gfx->drawPixel(dx,dy,asset.pixels[run.pixelOffset+i]);
      }
    }
    gfx->endWrite();
  }
  static void drawLight(Arduino_RGB_Display* gfx, const Frame& f, int index,
                        int center, int y, int radius) {
    uint16_t fill = 0x2945;
    if (f.paused) fill = ((index & 1) == f.pausePhase) ? kYellow : 0x2945;
    else if (f.green && f.showLights) fill = kGreen;
    else if (f.showLights && index < f.redCount && index < f.redLit) fill = kRed;
    gfx->fillCircle(center,y,radius-2,fill);
    gfx->drawCircle(center,y,radius,0x5AEB);
  }
  static bool finishedTable(const Frame& f) {
    return f.scene==Scene::Finished && (f.fields&~ClockField)!=0;
  }
  static void lane(Arduino_RGB_Display* gfx, const Lane& row,const Lane* previous,
                   const Frame& f, int y, int height) {
    const bool finished=finishedTable(f);
    if (!previous || finished) {
      const uint16_t stripe = row.graphic==wire::Graphic::RedEtype?kLaneRed:kLaneGreen;
      gfx->fillRect(18,y,764,height,kPanel);
      if(!finished) gfx->fillRect(18,y,7,height,stripe);
      gfx->drawRect(18,y,764,height,finished&&std::strcmp(row.position,"P1")==0?kYellow:0x3A4A);
    }
    uint8_t count=0;
    constexpr uint16_t fields[]={LaneField,RacerField,LapsField,GapAheadField,
                                  PositionField,LastLapField,BestLapField,FinishTimeField};
    const char* labels[]={"LANE","RACER",f.scene==Scene::Finished?"CLASS":"LAPS",
                          "GAP AHEAD","POSITION","LAST LAP","BEST LAP","FINISH TIME"};
    for (auto field:fields) if (f.fields&field) ++count;
    if (!count) return;
    const int width=764/count;
    uint8_t column=0;
    for (uint8_t n=0;n<8;++n) {
      if (!(f.fields&fields[n])) continue;
      const int left=18+column*width;
      const int center=left+width/2;
      bool changed=finished||previous==nullptr;
      if (previous && !finished) {
        switch (fields[n]) {
          case LaneField: changed=row.graphic!=previous->graphic||std::strcmp(row.label,previous->label); break;
          case RacerField: changed=std::strcmp(row.racer,previous->racer)!=0; break;
          case LapsField: changed=std::strcmp(row.progress,previous->progress)!=0; break;
          case GapAheadField: changed=std::strcmp(row.gapAhead,previous->gapAhead)!=0; break;
          case PositionField: changed=std::strcmp(row.position,previous->position)!=0; break;
          case LastLapField: changed=std::strcmp(row.last,previous->last)!=0; break;
          case BestLapField: changed=std::strcmp(row.best,previous->best)!=0; break;
          case FinishTimeField: changed=std::strcmp(row.finish,previous->finish)!=0; break;
          default: break;
        }
      }
      if (changed) {
        if (previous) {
          const int clearLeft=left+(fields[n]==LaneField&&column==0?9:2);
          gfx->fillRect(clearLeft,y+36,width-(clearLeft-left)-2,height-40,kPanel);
        }
        const int clipLeft=left+(fields[n]==LaneField&&column==0?9:2);
        const int clipRight=left+width-3;
        if(!finished)
          text(gfx,labels[n],center,y+16,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kPanel,clipLeft,clipRight);
      }
      if (!changed) { ++column; continue; }
      if (fields[n]==LaneField) {
        if(finished) {
          text(gfx,row.label,center,y+height/2,&Wp7BarlowSemiCondensedBold40,kText,kPanel,left+4,left+width-4);
        } else {
          if(previous&&row.graphic!=previous->graphic&&column==0)
            gfx->fillRect(18,y,7,height,row.graphic==wire::Graphic::RedEtype?kLaneRed:kLaneGreen);
          const auto& asset=row.graphic==wire::Graphic::RedEtype?kWp7Etype:kWp7Mgb;
          const int carWidth=std::min(width-16,width>180?112:width>100?64:80);
          if (carWidth) car(gfx,asset,center-carWidth/2,y+32,carWidth,height>145?54:40);
          text(gfx,row.label,center,y+height-25,&Wp7BarlowSemiCondensedBold28,kText,kPanel,left+9,left+width-3);
        }
      } else if (fields[n]==RacerField) {
        text(gfx,row.racer,center,y+height/2,width<160?&Wp7BarlowSemiCondensedBold28:&Wp7BarlowSemiCondensedBold40,kText,kPanel,left+2,left+width-3);
      } else if (fields[n]==LapsField) {
        text(gfx,row.progress,center,y+height/2,width<160?&Wp7BarlowSemiCondensedBold28:&Wp7BarlowSemiCondensedBold40,kYellow,kPanel,left+2,left+width-3);
      } else if (fields[n]==GapAheadField) {
        text(gfx,row.gapAhead,center,y+height/2,&Wp7BarlowSemiCondensedBold28,kYellow,kPanel,left+2,left+width-3);
      } else if (fields[n]==PositionField) {
        text(gfx,row.position[0]?row.position:"--",center,y+height/2,
             width<160?&Wp7BarlowSemiCondensedBold28:&Wp7BarlowSemiCondensedBold40,kYellow,kPanel,left+2,left+width-3);
      } else if (fields[n]==LastLapField) {
        text(gfx,row.last,center,y+height/2,&Wp7BarlowSemiCondensedSemiBold24,kText,kPanel,left+2,left+width-3);
      } else if (fields[n]==BestLapField) {
        text(gfx,row.best,center,y+height/2,&Wp7BarlowSemiCondensedSemiBold24,kText,kPanel,left+2,left+width-3);
      } else if (fields[n]==FinishTimeField) {
        text(gfx,row.finish[0]?row.finish:"--",center,y+height/2,
             &Wp7BarlowSemiCondensedBold28,kText,kPanel,left+2,left+width-3);
      }
      ++column;
    }
  }
  static void drawHeader(Arduino_RGB_Display* gfx,const Frame& f) {
    text(gfx,"P&P",72,15,&Wp7BarlowSemiCondensedBold40,kYellow,kBackground);
    text(gfx,f.heading,440,21,&Wp7BarlowSemiCondensedBold28,kText,kBackground,110,785);
  }
  static void drawFinishedHeadings(Arduino_RGB_Display* gfx,const Frame& f) {
    constexpr uint16_t fields[]={LaneField,RacerField,LapsField,GapAheadField,PositionField,LastLapField,BestLapField,FinishTimeField};
    const char* labels[]={"LANE","RACER","LAPS","GAP AHEAD","POSITION","LAST LAP","BEST LAP","FINISH TIME"};
    uint8_t count=0;for(auto field:fields)if(f.fields&field)++count;
    if(!count)return;
    const int width=764/count;
    gfx->fillRect(18,88,764,26,kPanel);
    uint8_t column=0;
    for(uint8_t i=0;i<8;++i)if(f.fields&fields[i]){
      const int left=18+column*width;
      text(gfx,labels[i],left+width/2,94,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kPanel,left+2,left+width-3);
      ++column;
    }
  }
  static void drawClock(Arduino_RGB_Display* gfx,const Frame& f,bool full=true) {
    (void)full;
    if (f.fields==ClockField) {
      // The normal paint path has already drawn the persistent header; a
      // clock tick clears only the central clock area so the header and footer
      // remain visible. Full-screen start presentation has its own clear path.
      gfx->fillRect(0,55,800,377,kBackground);
      if (f.clock[0]) {
        text(gfx,f.clockLabel,400,64,&Wp7BarlowSemiCondensedSemiBold30,kMuted,kBackground);
        text(gfx,f.clock,400,220,&Wp7BarlowSemiCondensedBold40,kYellow,kBackground,0,799,2);
      }
      return;
    }
    gfx->fillRect(615,8,160,70,kBackground);
    if ((f.fields&ClockField) && f.clock[0]) {
      text(gfx,f.clockLabel,686,15,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kBackground);
      text(gfx,f.clock,686,44,&Wp7BarlowSemiCondensedBold40,kYellow,kBackground);
    }
  }
  static void drawFooter(Arduino_RGB_Display* gfx,const Frame& f) {
    gfx->fillRect(18,438,764,28,0x0A62);
    const uint16_t statusInk = f.scene == Scene::Fault || f.scene == Scene::Stale
                                  ? kRed : f.scene == Scene::Paused ? kYellow : kText;
    text(gfx,f.status,255,440,&Wp7BarlowSemiCondensedSemiBold24,statusInk,0x0A62);
    if (f.simulated) text(gfx,"SIMULATED / NOT RECORDED",612,442,
                          &Wp7BarlowSemiCondensedSemiBold24,kYellow,0x0A62);
  }
  static void drawStart(Arduino_RGB_Display* gfx,const Frame& f) {
    gfx->fillScreen(kBackground);
    const uint16_t ink=f.green?kGreen:kYellow;
    text(gfx,f.status,400,95,&Wp7BarlowSemiCondensedBold40,ink,kBackground);
    for(int i=0;i<5;++i) drawLight(gfx,f,i,100+i*150,255,58);
    if (f.simulated) text(gfx,"SIMULATED / NOT RECORDED",400,438,
                          &Wp7BarlowSemiCondensedSemiBold24,kYellow,kBackground);
  }
  static void drawOverlay(Arduino_RGB_Display* gfx,const Frame& f) {
    if (!f.overlay) return;
    const uint16_t veil=blend(kBackground,0xD4A0,5);
    gfx->fillRect(205,176,390,128,veil);
    const uint16_t border=f.overlay==3&&f.green?kGreen:kYellow;
    gfx->drawRect(205,176,390,128,border);
    const char* title=f.overlay==1?"PAUSED":f.overlay==2?"RESUME":f.status;
    text(gfx,title,400,200,&Wp7BarlowSemiCondensedBold40,border,veil);
    if (f.overlay==1 || f.overlay==2 || f.overlay==3) {
      for(int i=0;i<5;++i) drawLight(gfx,f,i,280+i*60,258,22);
    }
  }
  static void paint(Arduino_RGB_Display* gfx, const Frame& f) {
    if (f.fullScreenStart) { drawStart(gfx,f); return; }
    gfx->fillScreen(kBackground);
    drawHeader(gfx,f);
    drawClock(gfx,f,true);
    const bool finished=finishedTable(f);
    if(finished)drawFinishedHeadings(gfx,f);
    const int top=finished?120:92;
    const int bottom=f.pageCount>1?400:430;
    const int rowHeight=f.laneCount?((bottom-top)/f.laneCount):0;
    for (int i=0;i<f.laneCount&&i<2;++i)
      lane(gfx,f.lanes[i],nullptr,f,top+i*rowHeight,rowHeight-8);
    if (!f.laneCount && !(f.fields&ClockField))
      text(gfx,"No applicable fields",400,246,&Wp7BarlowSemiCondensedBold28,kMuted,kBackground);
    if (f.pageCount>1) {
      char page[24]{};
      std::snprintf(page,sizeof page,"PAGE %u / %u",unsigned(f.pageIndex+1),unsigned(f.pageCount));
      text(gfx,page,400,421,&Wp7BarlowSemiCondensedSemiBold24,kMuted,kBackground);
    }
    drawFooter(gfx,f);
    drawOverlay(gfx,f);
  }

  pp::Esp32S3BoardDisplay& panel_;
  Frame previous_{};
  bool havePrevious_ = false;
};

}  // namespace pp::taster_link::presentation

#endif  // PP_S5_TASTER_PANEL
