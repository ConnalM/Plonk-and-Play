#define PP_S5_TASTER_PANEL
#define PP_TASTER_RENDERER_HOST_TEST
#include "pp/taster_graphical_renderer.h"
#include <cassert>
#include <cstring>

using namespace pp::taster_link::presentation;
namespace wire=pp::taster_link::wire;

static size_t pixelsInHeader(const Arduino_RGB_Display& gfx) {
  size_t count=0;
  for(int y=0;y<50;++y) for(int x=0;x<800;++x)
    if(gfx.pixels[y*800+x]!=0x10A3) ++count;
  return count;
}
static size_t pixelsIn(const Arduino_RGB_Display& gfx,int x0,int x1,int y0,int y1) {
  size_t count=0;
  for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x)
    if(gfx.pixels[y*800+x]!=0x10A3) ++count;
  return count;
}
static bool anyColor(const Arduino_RGB_Display& gfx,uint16_t color,int x0,int x1,int y0,int y1) {
  for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x)
    if(gfx.pixels[y*800+x]==color) return true;
  return false;
}
static bool anyFooterInk(const Arduino_RGB_Display& gfx,int x0,int x1) {
  for(int y=438;y<466;++y) for(int x=x0;x<x1;++x)
    if(gfx.pixels[y*800+x]!=0x0A62) return true;
  return false;
}
static bool rangeIsBackground(const Arduino_RGB_Display& gfx,int x0,int x1) {
  for(int y=0;y<480;++y) for(int x=x0;x<x1;++x)
    if(gfx.pixels[y*800+x]!=0x10A3) return false;
  return true;
}

int main() {
  pp::Esp32S3BoardDisplay panel;
  Renderer renderer(panel);
  Frame frame{};
  frame.scene=Scene::Ready;
  frame.mode=wire::DisplayMode::Laps;
  std::strcpy(frame.heading,"LAP RACE");
  std::strcpy(frame.status,"READY");
  std::strcpy(frame.clockLabel,"ELAPSED");
  std::strcpy(frame.clock,"00:00");
  frame.fields=ClockField;
  frame.simulated=true;

  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(panel.canvas.pixels[438*800+18]==0x0A62);
  assert(anyFooterInk(panel.canvas,18,500));
  assert(anyFooterInk(panel.canvas,500,782));
  assert(anyColor(panel.canvas,0xFFE0,0,800,55,432));

  std::strcpy(frame.clock,"00:01");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0); // Incremental clock draw preserves header.
  assert(panel.canvas.pixels[438*800+18]==0x0A62); // And footer band.
  assert(anyFooterInk(panel.canvas,18,500)); // Timing/status text survives.
  assert(anyFooterInk(panel.canvas,500,782)); // Simulated marker survives.
  assert(anyColor(panel.canvas,0xFFE0,0,800,55,432));

  std::strcpy(frame.status,"LINK STALE");
  frame.scene=Scene::Stale;
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(anyColor(panel.canvas,0xF800,18,500,438,466)); // Real stale warning stays visible.

  frame.fullScreenStart=true;
  frame.scene=Scene::Starting;
  frame.showLights=true;
  frame.redCount=5;
  frame.redLit=2;
  std::strcpy(frame.status,"STARTING");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)==0); // Countdown fully clears the old header.
  assert(panel.canvas.pixels[438*800+18]==0x10A3); // Old footer is cleared too.

  frame.fullScreenStart=false;
  frame.showLights=false;
  frame.scene=Scene::Racing;
  frame.fields=ClockField|LaneField|RacerField|LapsField|GapAheadField|
               PositionField|LastLapField|BestLapField;
  frame.laneCount=2;
  std::strcpy(frame.heading,"LAP RACE");
  std::strcpy(frame.status,"RACING");
  std::strcpy(frame.clock,"00:02");
  for(int i=0;i<2;++i) {
    frame.lanes[i].present=true;
    frame.lanes[i].label[i]=0;
    std::snprintf(frame.lanes[i].label,sizeof frame.lanes[i].label,"LANE %d",i+1);
    std::snprintf(frame.lanes[i].racer,sizeof frame.lanes[i].racer,"MUG %d",i+1);
    std::snprintf(frame.lanes[i].progress,sizeof frame.lanes[i].progress,"%d / 1000",i+3);
    std::strcpy(frame.lanes[i].gapAhead,"1 LAP");
    std::strcpy(frame.lanes[i].position,"P1");
    std::strcpy(frame.lanes[i].last,"00:00.00");
    std::strcpy(frame.lanes[i].best,"00:00.00");
  }
  assert(renderer.draw(frame));
  assert(pixelsIn(panel.canvas,18,782,88,114)>0); // V21 table headings are shared across both rows.
  const size_t laneBefore=pixelsIn(panel.canvas,18,782,120,430);
  std::strcpy(frame.lanes[0].racer,"1234567890ABCDEF"); // Maximum display-label length.
  std::strcpy(frame.lanes[0].progress,"1000 / 1000");
  std::strcpy(frame.clock,"00:03");
  assert(renderer.draw(frame)); // Lane metrics and clock update without a full-screen wipe.
  assert(pixelsIn(panel.canvas,18,782,92,430)>laneBefore/2);
  assert(!rangeIsBackground(panel.canvas,18,782));
  assert(rangeIsBackground(panel.canvas,0,18) && rangeIsBackground(panel.canvas,782,800));

  frame.scene=Scene::Paused;
  frame.paused=true;
  frame.overlay=1;
  std::strcpy(frame.status,"PAUSED");
  assert(renderer.draw(frame));
  assert(panel.canvas.pixels[176*800+205]==0xFFE0); // Pause overlay border.

  frame.scene=Scene::Finished;
  frame.paused=false;
  frame.overlay=0;
  std::strcpy(frame.heading,"WINNER: 1234567890ABCDEF");
  std::strcpy(frame.status,"RACE FINISHED");
  frame.fields=LaneField|RacerField|LapsField|PositionField|BestLapField|FinishTimeField;
  frame.laneCount=2; frame.pageCount=1;
  std::strcpy(frame.lanes[0].label,"LANE 1");
  std::strcpy(frame.lanes[0].racer,"MUG 1");
  std::strcpy(frame.lanes[0].position,"P1");
  std::strcpy(frame.lanes[0].progress,"10 LAPS");
  std::strcpy(frame.lanes[0].last,"00:06.12");
  std::strcpy(frame.lanes[0].best,"00:05.98");
  std::strcpy(frame.lanes[0].finish,"01:02.76");
  frame.lanes[0].winner=true;
  std::strcpy(frame.lanes[1].label,"LANE 2");
  std::strcpy(frame.lanes[1].racer,"MUG 2");
  std::strcpy(frame.lanes[1].position,"P2");
  std::strcpy(frame.lanes[1].progress,"10 LAPS");
  std::strcpy(frame.lanes[1].last,"00:07.12");
  std::strcpy(frame.lanes[1].best,"00:06.98");
  std::strcpy(frame.lanes[1].finish,"01:03.80");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(anyFooterInk(panel.canvas,18,500));
  assert(panel.canvas.pixels[120*800+18]==0xFFE0); // Winner border first pixel.
  assert(panel.canvas.pixels[121*800+19]==0xFFE0); // V21's two-pixel winner stroke.
  assert(panel.canvas.pixels[275*800+18]!=0xFFE0); // Non-winner has no highlight.
  assert(!anyColor(panel.canvas,0xFFE0,0,800,55,87)); // No finished clock label/value area.
  frame.heading[0]='\0';
  std::strcpy(frame.heading,"RACE COMPLETE - TIE");
  std::strcpy(frame.lanes[1].position,"P1");
  frame.lanes[0].winner=false;
  assert(renderer.draw(frame));
  assert(panel.canvas.pixels[120*800+18]!=0xFFE0 && panel.canvas.pixels[275*800+18]!=0xFFE0);

  frame.scene=Scene::Fault;
  std::strcpy(frame.status,"TIMING FAULT");
  assert(renderer.draw(frame));
  assert(anyColor(panel.canvas,0xF800,18,500,438,466));

  frame.fullScreenStart=true;
  frame.scene=Scene::Starting;
  frame.showLights=true;
  frame.redLit=3;
  std::strcpy(frame.status,"STARTING");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)==0);
  frame.fullScreenStart=false;
  frame.scene=Scene::Finished;
  frame.showLights=false;
  frame.fields=ClockField;
  std::strcpy(frame.heading,"WINNER");
  std::strcpy(frame.status,"RACE FINISHED");
  std::strcpy(frame.clockLabel,"ELAPSED");
  std::strcpy(frame.clock,"00:04");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(anyFooterInk(panel.canvas,18,500));
  return 0;
}
