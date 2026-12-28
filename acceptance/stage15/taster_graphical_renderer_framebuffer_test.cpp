#define PP_S5_TASTER_PANEL
#define PP_TASTER_RENDERER_HOST_TEST
#include "pp/taster_graphical_renderer.h"
#include <cassert>
#include <cstring>

using namespace pp::taster_link::presentation;

static size_t pixelsInHeader(const Arduino_RGB_Display& gfx) {
  size_t count=0;
  for(int y=0;y<50;++y) for(int x=0;x<800;++x)
    if(gfx.pixels[y*800+x]!=0x10A3) ++count;
  return count;
}
static bool anyColor(const Arduino_RGB_Display& gfx,uint16_t color,int y0,int y1) {
  for(int y=y0;y<y1;++y) for(int x=0;x<800;++x)
    if(gfx.pixels[y*800+x]==color) return true;
  return false;
}
static bool anyFooterInk(const Arduino_RGB_Display& gfx,int x0,int x1) {
  for(int y=438;y<466;++y) for(int x=x0;x<x1;++x)
    if(gfx.pixels[y*800+x]!=0x0A62) return true;
  return false;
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
  assert(anyColor(panel.canvas,0xFFE0,55,432));

  std::strcpy(frame.clock,"00:01");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0); // Incremental clock draw preserves header.
  assert(panel.canvas.pixels[438*800+18]==0x0A62); // And footer band.
  assert(anyFooterInk(panel.canvas,18,500));
  assert(anyFooterInk(panel.canvas,500,782));
  assert(anyColor(panel.canvas,0xFFE0,55,432));

  std::strcpy(frame.status,"LINK STALE");
  frame.scene=Scene::Stale;
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(panel.canvas.pixels[438*800+18]==0x0A62);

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
  frame.scene=Scene::Ready;
  frame.fields=ClockField;
  std::strcpy(frame.heading,"LAP RACE");
  std::strcpy(frame.status,"READY");
  std::strcpy(frame.clock,"00:02");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0); // Transition back restores persistent UI.

  std::strcpy(frame.clock,"00:03");
  assert(renderer.draw(frame));
  assert(pixelsInHeader(panel.canvas)>0);
  assert(panel.canvas.pixels[438*800+18]==0x0A62);
  return 0;
}
