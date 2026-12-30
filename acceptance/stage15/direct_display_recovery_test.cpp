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
  void request(uint64_t sequence,bool first,uint64_t link=1) const {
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
    else assert((session==Session{71,link}));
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
    auto& queue=link.client.timeoutCapture();
    const auto* trace=queue.front();
    assert(trace && trace->current.seq==2 && (trace->session==Session{71,1}));
    assert(trace->atUs==boundary && trace->current.startUs==NextRequest &&
           trace->current.writtenUs==NextRequest);
    assert(trace->lastPollGapUs==direct::Deadline-10000 && trace->current.maxPollGapUs==trace->lastPollGapUs);
    assert(trace->current.requestBytes==direct::Header && trace->current.responseBytes==7);
    assert(trace->current.expectedResponseBytes==frame.bytes.size());
    assert(trace->current.firstReadUs==NextRequest+10000 && trace->current.readCompleteUs==0);
    assert(trace->previous.seq==1 && trace->previous.readCompleteUs==10100);
    assert(trace->peeked && trace->peekBytes==static_cast<int>(frame.bytes.size()-7) && !trace->peekError);
    queue.release();
    assert(!queue.front());
#endif
  } else {
    assert(view.hasSnapshot && view.snapshot.coreTimeUs==20000);
    assert(view.state==health::State::Fresh && !view.mayControl);
    assert(view.snapshot.phase==wire::Phase::None && !(view.snapshot.flags&wire::Green));
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    assert(!link.client.timeoutCapture().front());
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
  const auto* trace=link.client.timeoutCapture().front();
  assert(trace && trace->atUs==staleAt && trace->current.responseBytes==0);
  assert(trace->peeked && trace->peekBytes<0 && direct::sr::wouldBlock(trace->peekError));
  link.client.timeoutCapture().release();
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
  trace=link.client.timeoutCapture().front();
  assert(trace && trace->current.seq==2 && trace->previous.seq==1 && trace->session.link==2);
  link.client.timeoutCapture().release();
  assert(!link.client.timeoutCapture().front());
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
void coreExchangeHistory(bool completedLateReply) {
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
  server.poll(net,230000,71,sample);
  client.poll(net,240000);
  client.poll(net,320000);
  server.poll(net,330000,71,sample);
  if (completedLateReply) server.poll(net,340000,71,sample);
  server.takeDiagnostics();
  client.poll(net,570000);
  server.poll(net,580000,71,sample);
  const auto* taster=client.timeoutCapture().front();
  const auto* core=server.establishedCapture().front();
  assert(core && taster && core->session==taster->session);
  if (completedLateReply) {
    assert(core->current.seq==4);
    assert(core->reason==direct::CoreFailure::Closed || core->reason==direct::CoreFailure::SocketError);
    assert(core->previous.seq==taster->current.seq && core->previous.sendCompleteUs==340000);
    assert(core->older.seq==taster->previous.seq && core->older.sendCompleteUs==230000);
    assert(taster->peeked && taster->peekBytes==static_cast<int>(taster->current.expectedResponseBytes));
    assert(!client.view(570000).hasSnapshot);
    return;
  }
  assert(core->current.seq==taster->current.seq);
  assert(core->reason==direct::CoreFailure::Deadline && core->sending && core->atUs==580000);
  assert(core->current.seq==3 && core->current.firstRequestUs==330000 &&
         core->current.requestCompleteUs==330000 && core->current.responseStagedUs==330000 &&
         core->current.maxPollGapUs==250000);
  assert(core->current.responseBytes==0 && core->current.sendCompleteUs==0);
  assert(core->previous.seq==2 && core->previous.firstSendCallUs==230000 &&
         core->previous.firstSendProgressUs==230000 && core->previous.sendCompleteUs==230000 &&
         core->previous.responseBytes==core->previous.expectedResponseBytes);
  assert(taster->previous.seq==core->previous.seq && taster->previous.readCompleteUs==240000);
  assert(core->older.seq==1 && core->older.sendCompleteUs==120000);
  assert(server.diagnostics().responseTimeout==1 && server.diagnostics().responseCompleted==0);
  server.establishedCapture().release();
  assert(!server.establishedCapture().front());

  // Fill the admission queue with unrelated refused sockets. It cannot
  // drop or displace the separate, established retirement record.
  client.retryNow(net,700000);
  client.poll(net,700100);
  server.poll(net,710000,71,sample);
  server.poll(net,720000,71,sample);
  client.poll(net,730000);
  assert(client.view(730000).hasSnapshot);
  const auto address=direct::sr::address(ip,direct::Port);
  for (uint64_t now : {810000ULL,910000ULL,1010000ULL}) {
    int extra=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    assert(extra>=0 && !::connect(extra,reinterpret_cast<const sockaddr*>(&address),sizeof address));
    server.poll(net,now,71,sample);
    direct::sr::closeFd(extra);
  }
  assert(server.admissionCapture().dropped()==1);
  for (unsigned i=0;i<2;++i) {
    const auto* refused=server.admissionCapture().front();
    assert(refused && refused->reason==direct::CoreFailure::Busy && !refused->session.link);
    assert(refused->preSession.stationPort!=0);
    server.admissionCapture().release();
  }
  for (unsigned i=2;i<=direct::CoreAdmissionCaptureLimit;++i) {
    int extra=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    assert(extra>=0 && !::connect(extra,reinterpret_cast<const sockaddr*>(&address),sizeof address));
    server.poll(net,1110000+(i-2)*100000,71,sample);
    direct::sr::closeFd(extra);
    assert(bool(server.admissionCapture().front())==(i<direct::CoreAdmissionCaptureLimit));
    if (i<direct::CoreAdmissionCaptureLimit) server.admissionCapture().release();
  }
  assert(server.admissionCaptureLimited()==1);
  client.stop();
  server.poll(net,1510100,71,sample);
  core=server.establishedCapture().front();
  assert(core && core->session.link==2 && core->reason==direct::CoreFailure::Closed);
  assert(!core->preSession.stationPort && !server.establishedCapture().dropped());
  server.establishedCapture().release();

  // Once idle EOFs hit their quota, a qualifying anomalous retirement
  // can still reach the drain.
  for (unsigned i=1;i<=direct::CoreIdleCloseCaptureLimit+1;++i) {
    const uint64_t start=2000000+i*200000;
    client.retryNow(net,start);
    client.poll(net,start+100);
    server.poll(net,start+10000,71,sample);
    server.poll(net,start+20000,71,sample);
    client.poll(net,start+30000);
    assert(client.view(start+30000).hasSnapshot);
    client.stop();
    const bool forceNetworkChange=i>direct::CoreIdleCloseCaptureLimit;
    const auto retiredNetwork=forceNetworkChange?direct::sr::Network{}:net;
    server.poll(retiredNetwork,start+40000,71,sample);
    const auto* recorded=server.establishedCapture().front();
    assert(bool(recorded)==(i<direct::CoreIdleCloseCaptureLimit || forceNetworkChange));
    if (recorded) {
      assert(recorded->reason==(forceNetworkChange?direct::CoreFailure::NetworkChange:direct::CoreFailure::Closed));
      server.establishedCapture().release();
    }
  }
  assert(server.idleCloseCaptureLimited()==1 && !server.establishedCaptureLimited());
}

void firstSixTimeouts() {
  Link link;
  for (unsigned n=1;n<=direct::TasterCaptureLimit+1;++n) {
    const uint64_t start=n*1000000ULL;
    link.client.retryNow(link.network,start);
    link.acceptPeer();
    link.client.poll(link.network,start+100);
    link.request(1,true);
    const auto frame=Link::reply(1,n,start);
    link.sendBytes(frame,0,frame.bytes.size());
    link.client.poll(link.network,start+10100);
    assert(link.client.view(start+10100).hasSnapshot);
    link.client.poll(link.network,start+90100);
    link.request(2,false,n);
    link.client.poll(link.network,start+90100+direct::Deadline);
    assert(!link.client.view(start+90100+direct::Deadline).hasSnapshot);
  }
  auto& queue=link.client.timeoutCapture();
  for (unsigned n=1;n<=direct::TasterCaptureLimit;++n) {
    const auto* trace=queue.front();
    assert(trace && trace->session.link==n && trace->current.seq==2 && trace->previous.seq==1);
    queue.release();
  }
  assert(!queue.front() && !queue.dropped() && link.client.timeoutCaptureLimited()==1);
}
#endif
}

int main() {
  splitReply(false);
  splitReply(true);
  recoverOnSameAssociation();
  recoveryLimits();
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  coreExchangeHistory(false);
  coreExchangeHistory(true);
  firstSixTimeouts();
#endif
  std::puts("Direct AUX recovery, split deadline, association guards, retry limits and expired GO PASS");
}
