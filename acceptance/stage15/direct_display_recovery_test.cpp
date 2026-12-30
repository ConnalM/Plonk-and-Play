#include "pp/direct_display_recovery.h"
#include <cassert>
#include <cstdio>

using namespace pp::taster_link;
namespace direct = pp::taster_link::direct;

namespace {
class Link {
public:
  direct::sr::Network network{true,1,htonl(INADDR_LOOPBACK),htonl(INADDR_LOOPBACK),{}};
  direct::Client client;
  int peer=-1;

  Link() {
    listener_=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    assert(listener_>=0 && direct::sr::nonblocking(listener_));
    const auto address=direct::sr::address(network.core,direct::Port);
    const int one=1;
    assert(!::setsockopt(listener_,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one));
    assert(!::bind(listener_,reinterpret_cast<const sockaddr*>(&address),sizeof address));
    assert(!::listen(listener_,1));
  }
  ~Link() { client.stop(); direct::sr::closeFd(peer); direct::sr::closeFd(listener_); }

  void acceptPeer() {
    direct::sr::closeFd(peer);
    assert(readable(listener_));
    peer=::accept(listener_,nullptr,nullptr);
    assert(peer>=0 && direct::sr::nonblocking(peer) && direct::sr::noDelay(peer));
  }
  void noPendingPeer() const {
    const auto fd=::accept(listener_,nullptr,nullptr);
    assert(fd<0 && direct::sr::wouldBlock(errno));
  }
  void request(uint64_t sequence,bool first) const {
    direct::Frame frame;
    while (frame.used<direct::Header) {
      assert(readable(peer));
      assert(frame.step(peer,false,direct::Header));
      assert(frame.io==direct::Frame::IoResult::Progress);
    }
    Session session{};
    bool extended=false;
    assert(frame.parse(sequence,session,extended) && extended);
    if (first) assert(session==Session{});
    else assert((session==Session{71,1}));
  }
  static direct::Frame reply(uint64_t sequence,uint64_t link,uint64_t coreTime) {
    wire::DisplaySnapshot out{};
    out.session={71,link};
    out.coreTimeUs=coreTime;
    out.lifecycle=wire::DisplayLifecycle::Racing;
    out.activeMode=out.proposalMode=wire::DisplayMode::Laps;
    out.proposalLaps=out.activeLaps=10;
    out.phase=wire::Phase::Go;
    out.phaseUntilUs=coreTime+100000;
    out.flags=wire::Simulated|wire::Green;
    direct::Frame frame;
    frame.header(sequence,out.session);
    assert(wire::encodeDisplay(out,frame.bytes.data()+direct::Header,wire::DisplayPayloadSize));
    return frame;
  }
  void sendBytes(const direct::Frame& frame,size_t start,size_t count) const {
    assert(::send(peer,frame.bytes.data()+start,count,0)==static_cast<int>(count));
  }

  void live() {
    client.poll(network,1);
    acceptPeer();
    client.poll(network,100);
    request(1,true);
    const auto frame=reply(1,1,10000);
    sendBytes(frame,0,frame.bytes.size());
    client.poll(network,10100);
    const auto view=client.view(10100);
    assert(view.hasSnapshot && view.state==health::State::Fresh);
    assert(view.snapshot.phase==wire::Phase::Go && (view.snapshot.flags&wire::Green));
    assert(view.state==health::State::Fresh && !view.mayControl);
    const auto expired=client.view(110000);
    assert(expired.state==health::State::Fresh);
    assert(expired.snapshot.phase==wire::Phase::None && !(expired.snapshot.flags&wire::Green));
  }

private:
  static bool readable(int fd) {
    fd_set pending;
    FD_ZERO(&pending);
    FD_SET(fd,&pending);
    timeval limit{1,0};
    return ::select(fd+1,&pending,nullptr,nullptr,&limit)==1;
  }
  int listener_=-1;
};

constexpr uint64_t NextRequest=91000;

void splitReply(bool overdue) {
  Link link;
  link.live();
  link.client.poll(link.network,NextRequest);
  link.request(2,false);
  const auto frame=Link::reply(2,1,20000);
  link.sendBytes(frame,0,7);
  link.client.poll(link.network,NextRequest+10000);
  assert(link.client.view(NextRequest+10000).snapshot.coreTimeUs==10000);
  link.sendBytes(frame,7,frame.bytes.size()-7);
  const auto boundary=NextRequest+direct::Deadline-(overdue?0:1);
  assert(link.client.view(boundary).state==health::State::Fresh);
  link.client.poll(link.network,boundary);
  const auto view=link.client.view(boundary);
  if (overdue) {
    assert(!view.hasSnapshot && !link.client.hasSocket());
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    const auto* trace=link.client.takeTimeoutTrace();
    assert(trace && trace->seq==2 && (trace->session==Session{71,1}));
    assert(trace->atUs==boundary && trace->requestStartUs==NextRequest &&
           trace->requestWrittenUs==NextRequest);
    assert(trace->lastPollGapUs==direct::Deadline-10000 && trace->maxPollGapUs==trace->lastPollGapUs);
    assert(trace->requestBytes==direct::Header && trace->responseBytes==7);
    assert(trace->expectedResponseBytes==frame.bytes.size());
    assert(trace->peeked && trace->peekBytes==static_cast<int>(frame.bytes.size()-7) && !trace->peekError);
    assert(!link.client.takeTimeoutTrace());
#endif
  } else {
    assert(view.hasSnapshot && view.snapshot.coreTimeUs==20000);
    assert(view.state==health::State::Fresh && !view.mayControl);
    assert(view.snapshot.phase==wire::Phase::None && !(view.snapshot.flags&wire::Green));
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    assert(!link.client.takeTimeoutTrace());
#endif
  }
}

void recoverOnSameAssociation() {
  Link link;
  link.live();
  link.client.poll(link.network,NextRequest);
  link.request(2,false);
  const auto staleAt=NextRequest+direct::Deadline;
  link.client.poll(link.network,staleAt);
  assert(!link.client.view(staleAt).hasSnapshot);

  direct::Recovery recovery;
  recovery.begin(link.client,link.network,staleAt);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  const auto* trace=link.client.takeTimeoutTrace();
  assert(trace && trace->atUs==staleAt && trace->responseBytes==0);
  assert(trace->peeked && trace->peekBytes<0 && direct::sr::wouldBlock(trace->peekError));
#endif
  const auto retryAt=staleAt+direct::Recovery::RetrySpacingUs;
  assert(recovery.poll(link.client,link.network,retryAt-1));
  link.noPendingPeer();
  assert(recovery.poll(link.client,link.network,retryAt));
  link.acceptPeer();
  assert(recovery.poll(link.client,link.network,retryAt+100));
  link.request(1,true);
  const auto frame=Link::reply(1,2,30000);
  link.sendBytes(frame,0,frame.bytes.size());
  assert(recovery.poll(link.client,link.network,retryAt+10100));
  const auto view=link.client.view(retryAt+10100);
  assert(view.hasSnapshot && view.state==health::State::Fresh && !view.mayControl);
  assert((view.snapshot.session==Session{71,2}));
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  const auto next=retryAt+90100;
  link.client.poll(link.network,next);
  link.client.poll(link.network,next+direct::Deadline);
  assert(link.client.diagnostics().clientResponseTimeout==2);
  assert(!link.client.takeTimeoutTrace());
#endif
}

void recoveryLimits() {
  Link link;
  const direct::Id expected{2,1},wrong{4,1};
  assert(direct::matchesAccessPoint(expected,expected,true,true));
  assert(!direct::matchesAccessPoint(expected,wrong,true,true));
  assert(!direct::matchesAccessPoint(expected,expected,false,true));
  assert(!direct::matchesAccessPoint(expected,expected,true,false));

  direct::Recovery recovery;
  recovery.begin(link.client,link.network,1);
  auto changed=link.network;
  ++changed.generation;
  assert(!recovery.poll(link.client,changed,2));
  changed=link.network;
  changed.interfaceName[0]='x';
  assert(!recovery.poll(link.client,changed,2));
  changed=link.network;
  changed.ready=false;
  assert(!recovery.poll(link.client,changed,2));
  assert(!recovery.poll(link.client,link.network,1+direct::Recovery::BudgetUs));
  link.noPendingPeer();

  const auto start=10000000;
  direct::Recovery noReply;
  noReply.begin(link.client,link.network,start);
  uint64_t attemptAt=start+direct::Recovery::RetrySpacingUs;
  for (unsigned n=0;n<direct::Recovery::MaxAttempts;++n) {
    assert(noReply.poll(link.client,link.network,attemptAt-1));
    link.noPendingPeer();
    assert(noReply.poll(link.client,link.network,attemptAt));
    link.acceptPeer();
    const auto requestAt=attemptAt+100;
    assert(noReply.poll(link.client,link.network,requestAt));
    link.request(1,true);
    const auto deadline=requestAt+direct::Deadline;
    const bool another=n+1<direct::Recovery::MaxAttempts;
    assert(noReply.poll(link.client,link.network,deadline)==another);
    assert(!link.client.view(deadline).hasSnapshot && !link.client.hasSocket());
    attemptAt=deadline+direct::Recovery::RetrySpacingUs;
  }
  assert(!noReply.poll(link.client,link.network,attemptAt));
  link.noPendingPeer();
}

#if defined(PP_S5_DIRECT_DIAGNOSTICS)
void coreExchangeHistory() {
  const auto ip=htonl(INADDR_LOOPBACK);
  const direct::sr::Network net{true,1,ip,ip,{}};
  direct::Server server;
  direct::Client client;
  const auto sample=[](Session session,uint64_t time,wire::DisplaySnapshot& out) {
    out.session=session;
    out.coreTimeUs=time;
    out.lifecycle=wire::DisplayLifecycle::Racing;
    out.activeMode=out.proposalMode=wire::DisplayMode::Laps;
    out.proposalLaps=out.activeLaps=10;
    out.flags=wire::Simulated;
    return true;
  };
  server.poll(net,1,71,sample);
  client.poll(net,100000);
  client.poll(net,100100);
  server.poll(net,110000,71,sample);
  const auto staged=server.takeDiagnostics();
  assert(staged.responseStaged==1 && staged.responseCompleted==0);
  server.poll(net,120000,71,sample);
  const auto completed=server.takeDiagnostics();
  assert(completed.responseStaged==0 && completed.responseCompleted==1);
  client.poll(net,130000);
  assert(client.view(130000).hasSnapshot);
  client.poll(net,210000);
  server.poll(net,220000,71,sample);
  client.poll(net,460000);
  server.poll(net,470000,71,sample);
  const auto* taster=client.takeTimeoutTrace();
  const auto* core=server.takeFailureTrace();
  assert(core && taster && core->session==taster->session && core->current.seq==taster->seq);
  assert(core->reason==direct::CoreFailure::Deadline && core->sending && core->atUs==470000);
  assert(core->current.seq==2 && core->current.requestCompleteUs==220000 &&
         core->current.responseStagedUs==220000 && core->current.maxPollGapUs==250000);
  assert(core->current.responseBytes==0 && core->current.sendCompleteUs==0);
  assert(core->previous.seq==1 && core->previous.firstSendProgressUs==120000 &&
         core->previous.sendCompleteUs==120000 && core->previous.responseBytes==core->previous.expectedResponseBytes);
  assert(server.diagnostics().responseStaged==1 && server.diagnostics().responseCompleted==0);
  assert(!server.takeFailureTrace());
}
#endif
}

int main() {
  splitReply(false);
  splitReply(true);
  recoverOnSameAssociation();
  recoveryLimits();
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  coreExchangeHistory();
#endif
  std::puts("Direct AUX recovery, split deadline, association guards, retry limits and expired GO PASS");
}
