#define PP_DRAG_ENGINEERING 1
#define PP_TIMED_STAGE_ENGINEERING 1
#include "pp/direct_display.h"
#include "pp/s5_remote_card.h"
#include <cassert>
#include <cstdio>

using namespace pp::taster_link;
using namespace pp::taster_link::direct;
static wire::DisplaySnapshot mixedSnapshot(Session session,uint64_t coreTime) {
  wire::DisplaySnapshot out{};
  out.session=session; out.coreTimeUs=coreTime;
  out.lifecycle=wire::DisplayLifecycle::Racing;
  out.activeMode=out.proposalMode=wire::DisplayMode::Laps;
  out.proposalLaps=out.activeLaps=10;
  out.flags=wire::Simulated;
  return out;
}
static void ppd2ClientToPpd3Server() {
  sr::Network net{true,1,htonl(INADDR_LOOPBACK),htonl(INADDR_LOOPBACK),{}};
  Server server; uint64_t now=1;
  auto sample=[](Session session,uint64_t time,wire::DisplaySnapshot& out) {
    out=mixedSnapshot(session,time); return true;
  };
  server.poll(net,now,71,sample);
  int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  assert(fd>=0); auto address=sr::address(net.core,Port);
  assert(!connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof address));
  assert(sr::nonblocking(fd));
  for(int i=0;i<4;++i) { now+=100000; server.poll(net,now,71,sample); }
  Frame request; request.header(1,{},false);
  assert(send(fd,request.bytes.data(),Header,0)==static_cast<int>(Header));
  uint8_t response[Header+wire::LegacyDisplayPayloadSize]{}; size_t used=0;
  for(int i=0;i<20&&used<sizeof response;++i) {
    now+=10000; server.poll(net,now,71,sample);
    const int n=recv(fd,response+used,sizeof response-used,0);
    if(n>0) used+=static_cast<size_t>(n);
    else assert(n<0&&sr::wouldBlock(errno));
  }
  assert(used==sizeof response);
  std::memcpy(request.bytes.data(),response,Header);
  Session received{}; bool extended=true;
  assert(request.parse(1,received,extended)&&!extended&&(received==Session{71,1}));
  wire::DisplaySnapshot decoded{};
  assert(wire::decodeDisplayLegacy(received,response+Header,wire::LegacyDisplayPayloadSize,decoded));
  assert(decoded.coreTimeUs>0);
  sr::closeFd(fd); server.stop();
}
static void ppd3ClientToLegacyPpd2Server() {
  sr::Network net{true,1,htonl(INADDR_LOOPBACK+1),htonl(INADDR_LOOPBACK),{}};
  int listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP); int one=1;
  auto address=sr::address(net.core,Port);
  assert(listener>=0&&sr::nonblocking(listener));
  assert(!setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one));
  assert(!bind(listener,reinterpret_cast<sockaddr*>(&address),sizeof address));
  assert(!listen(listener,1));
  Client client; client.poll(net,1);
  int fd=accept(listener,nullptr,nullptr);
  assert(fd>=0&&sr::nonblocking(fd));
  client.poll(net,100);
  uint8_t request[Header]{}; assert(recv(fd,request,sizeof request,0)==static_cast<int>(sizeof request));
  const uint8_t* requestMagic=request;
  assert(wire::displayGet(requestMagic,4)==0x50504433);
  sr::closeFd(fd); client.poll(net,200); // Legacy server closes the unsupported PPD3 probe.
  client.poll(net,1000200);
  fd=accept(listener,nullptr,nullptr);
  assert(fd>=0&&sr::nonblocking(fd));
  client.poll(net,1000300);
  assert(recv(fd,request,sizeof request,0)==static_cast<int>(sizeof request));
  const uint8_t* magic=request;
  assert(wire::displayGet(magic,4)==0x50504432);
  const Session session{42,1};
  const size_t responseSize=Header+wire::LegacyDisplayPayloadSize;
  for(uint64_t seq=1;seq<=2;++seq) {
    const uint64_t sentAt=seq==1?1000300:1080600;
    if(seq==2) {
      client.poll(net,sentAt);
      assert(recv(fd,request,sizeof request,0)==static_cast<int>(sizeof request));
      const uint8_t* nextMagic=request;
      assert(wire::displayGet(nextMagic,4)==0x50504432);
      assert(wire::displayGet(nextMagic,8)==seq);
    }
    auto snapshot=mixedSnapshot(session,seq*1000);
    Frame response; response.header(seq,session,false);
    assert(wire::encodeDisplayLegacy(snapshot,response.bytes.data()+Header,wire::LegacyDisplayPayloadSize));
    assert(send(fd,response.bytes.data(),responseSize,0)==static_cast<int>(responseSize));
    client.poll(net,sentAt+100); client.poll(net,sentAt+200);
    assert(client.view(sentAt+200).hasSnapshot);
    assert(client.view(sentAt+200).snapshot.coreTimeUs==seq*1000);
  }
  client.stop(); sr::closeFd(fd); sr::closeFd(listener);
}
// Untrusted peer on a different loopback address. Never wait for a socket.
void badReply(bool timeout) {
  sr::Network net{true,1,htonl(INADDR_LOOPBACK),htonl(INADDR_LOOPBACK+1),{}};
  auto address=sr::address(net.core,Port);
  int listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
  int one=1;
  assert(listener>=0 && sr::nonblocking(listener));
  assert(!setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one));
  assert(!bind(listener,reinterpret_cast<sockaddr*>(&address),sizeof address));
  assert(!listen(listener,1));
  direct::Client client;
  client.poll(net,1);
  int fd=accept(listener,nullptr,nullptr);
  assert(fd>=0 && sr::nonblocking(fd));
  client.poll(net,100);
  Frame response;
  response.header(1,{42,1});
  response.bytes[0]^=1;
  assert(send(fd,response.bytes.data(),7,0)==7);
  client.poll(net,200);
  assert(!client.view(200).hasSnapshot);
  if (!timeout) {
    const int size=response.bytes.size()-7;
    assert(send(fd,response.bytes.data()+7,size,0)==size);
  }
  client.poll(net,timeout?Deadline+101:300);
  assert(!client.view(Deadline+101).hasSnapshot);
  client.stop();
  sr::closeFd(fd); sr::closeFd(listener);
}
int main() {
  ppd2ClientToPpd3Server();
  ppd3ClientToLegacyPpd2Server();
  badReply(true);
  badReply(false);
  Id a{2,1}, b{4,2};
  Choices c{};
  c.add(a); c.add(a);
  assert(c.automatic({})==a && c.automatic(b)==Id{});
  c.add(b);
  assert(c.automatic({})==Id{} && c.automatic(b)==b);
  c.add({});
  assert(c.automatic(a)==Id{});
  Frame f;
  Session s{};
  f.header(1,{4,5});
  assert(f.parse(1,s) && !f.parse(2,s));
  f.bytes[0]^=1;
  assert(!f.parse(1,s));

  Server server;
  direct::Client first, second;
  sr::Network n{true,1,htonl(INADDR_LOOPBACK),htonl(INADDR_LOOPBACK),{}};
  uint64_t now=1;
  auto mode=wire::DisplayMode::Laps;
  bool invalid=false;
  auto phase=wire::Phase::Go;
  uint64_t duration=200000;
  auto sample=[&](Session session,uint64_t time,wire::DisplaySnapshot& out){
    out.session=session;
    out.coreTimeUs=time;
    out.lifecycle=wire::DisplayLifecycle::Racing;
    out.activeMode=out.proposalMode=mode;
    out.phase=phase;
    out.phaseUntilUs=duration?time+duration:0;
    out.flags=wire::Simulated;
    if (phase==wire::Phase::Go) out.flags|=wire::Green;
    if (phase==wire::Phase::Countdown) out.redLit=out.redCount=3;
    if (mode==wire::DisplayMode::Drag && phase==wire::Phase::Go) out.light=5;
    out.tasterAllowed=invalid;
    out.launched=phase==wire::Phase::None;
    out.elapsedUs=12345678;
    return true;
  };
  auto run=[&](int cycles,bool contender=false){
    for(int i=0;i<cycles;++i,now+=10000){
      server.poll(n,now,71,sample);
      first.poll(n,now);
      if(contender) second.poll(n,now);
    }
  };
  run(30);
  const auto initial=first.view(now);
  assert(initial.hasSnapshot && !initial.mayControl);
  assert(!strcmp(remoteCard(initial).title,"Laps"));
  auto clear=[](const health::View& v) {
    assert(v.hasSnapshot && !v.mayControl && !v.snapshot.tasterAllowed);
    assert(v.snapshot.phase==wire::Phase::None && !(v.snapshot.flags&wire::Green));
    assert(!v.snapshot.redLit && v.snapshot.light!=5);
    assert(strcmp(remoteCard(v).status,"GO")!=0);
  };
  auto boundary=[&] {
    const auto v=first.view(now);
    assert(v.state==health::State::Fresh && v.coreNow.upper<v.snapshot.phaseUntilUs);
    auto expiry=now+(v.snapshot.phaseUntilUs-v.coreNow.upper);
    auto before=first.view(expiry-1);
    assert(before.snapshot.phase==phase);
    if (phase==wire::Phase::Countdown) assert(before.snapshot.redLit==3);
    else {
      assert(before.snapshot.flags&wire::Green);
      if (mode==wire::DisplayMode::Drag) assert(!strcmp(remoteCard(before).status,"GO"));
    }
    auto expired=first.view(expiry);
    assert(expired.state==health::State::Fresh);
    clear(expired);
    clear(first.view(expiry+1));
    clear(first.view(0));
  };
  boundary();
  phase=wire::Phase::Countdown; run(30); boundary();
  duration=1000000; run(30);
  assert(first.view(now).snapshot.redLit==3);
  clear(first.view(now+500000));
  phase=wire::Phase::Go; mode=wire::DisplayMode::Drag; run(30);
  clear(first.view(now+500000));
  duration=200000; run(30); boundary();
  duration=0; run(30); clear(first.view(now));
  phase=wire::Phase::None;
  run(40,true);
  assert(!second.view(now).hasSnapshot);
  assert(first.view(now).snapshot.session==initial.snapshot.session);
  for(auto m:{wire::DisplayMode::TimedStage,wire::DisplayMode::Drag}) {
    mode=m; run(30);
    auto view=first.view(now);
    assert(view.hasSnapshot && view.snapshot.activeMode==m && remoteCard(view).time[0]);
    auto stale=first.view(now+600000);
    assert(stale.state==health::State::Stale && !remoteCard(stale).time[0]);
  }
  ++n.generation;
  run(1);
  assert(!first.view(now).hasSnapshot);
  run(150);
  assert(first.view(now).hasSnapshot && !(initial.snapshot.session==first.view(now).snapshot.session));
  invalid=true; run(30);
  assert(!first.view(now).hasSnapshot);
  puts("Direct TCP selection, circuit/Loop/Drag, stale, single peer, reconnect and denial PASS");
}
