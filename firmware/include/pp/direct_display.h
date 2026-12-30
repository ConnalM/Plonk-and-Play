#pragma once
#include "taster_link_socket_runtime.h"
#include <algorithm>

namespace pp::taster_link::direct {
namespace sr = socket_runtime;
using Id = std::array<uint8_t,6>;
inline bool validId(const Id& id) { return id != Id{} && !(id[0]&1); }

// Only complete scans can select a radio. Never substitute a different
// transmitter for the remembered one, even when there is just one left.
struct Choices {
  std::array<Id,8> ids{};
  size_t count = 0;
  bool incomplete = false;
  void add(Id id) {
    if (!validId(id)) { incomplete = true; return; }
    for (size_t i=0;i<count;++i) if (id==ids[i]) return;
    if (count==ids.size()) incomplete=true;
    else ids[count++]=id;
  }
  Id automatic(Id saved) const {
    if (incomplete) return {};
    if (saved==Id{} && count==1) return ids[0];
    for (size_t i=0;i<count;++i) if (ids[i]==saved) return saved;
    return {};
  }
};

// One outstanding read per connection. No command or result-write opcode.
// PPD2, sequence, boot epoch, link id. First request uses zero session.
constexpr uint16_t Port = 42754;
constexpr uint64_t Deadline = 250000;
constexpr size_t Header = 28;
struct Frame {
  std::array<uint8_t,Header + wire::DisplayPayloadSize> bytes{};
  size_t used = 0;
  enum class IoResult : uint8_t { None, Progress, WouldBlock, Closed, Error } io=IoResult::None;
  void header(uint64_t seq, Session s, bool extended=true) {
    auto* p=bytes.data();
    wire::displayPut(p,extended?0x50504433:0x50504432,4);
    wire::displayPut(p,seq,8);
    wire::displayPut(p,s.epoch,8);
    wire::displayPut(p,s.link,8);
    used=0;
  }
  bool parse(uint64_t seq, Session& s, bool& extended) const {
    const auto* p=bytes.data();
    const auto magic=wire::displayGet(p,4);
    if ((magic!=0x50504432&&magic!=0x50504433) || wire::displayGet(p,8)!=seq) return false;
    extended=magic==0x50504433;
    s={wire::displayGet(p,8),wire::displayGet(p,8)};
    return true;
  }
  // Source-compatible parser for callers that only need the session. The
  // transport path uses the overload above so it can preserve peer version.
  bool parse(uint64_t seq, Session& s) const {
    bool extended=false;
    return parse(seq,s,extended);
  }
  bool step(int fd, bool writing, size_t size) {
    auto* p=bytes.data()+used;
#ifdef MSG_NOSIGNAL
    constexpr int flags=MSG_DONTWAIT|MSG_NOSIGNAL;
#else
    constexpr int flags=MSG_DONTWAIT;
#endif
    const auto n=writing ? ::send(fd,p,size-used,flags) :
                           ::recv(fd,p,size-used,MSG_DONTWAIT);
    if (n<=0) {
      io=n<0 && sr::wouldBlock(errno) ? IoResult::WouldBlock :
         (n==0 ? IoResult::Closed : IoResult::Error);
      return io==IoResult::WouldBlock;
    }
    io=IoResult::Progress;
    used+=size_t(n);
    return true;
  }
};

#if defined(PP_S5_DIRECT_DIAGNOSTICS)
struct AuxDiagnostics {
  uint32_t incompleteRequest=0, responseTimeout=0, peerClosed=0, peerError=0;
  uint32_t protocolReject=0, sessionMismatch=0, sampleReject=0, tasterDenied=0;
  uint32_t responseStaged=0, responseCompleted=0;
  uint32_t clientConnectTimeout=0, clientResponseTimeout=0, clientSendClosed=0;
  uint32_t clientSendError=0, clientReceiveClosed=0, clientReceiveError=0;
  uint32_t clientDecodeReject=0, clientResponseReceived=0, staleRecovery=0;
  uint32_t projectionReject[8]{};
};

using DiagnosticClock = uint64_t (*)();
struct ClientTimeoutTrace {
  Session session{};
  uint64_t seq=0, atUs=0, requestStartUs=0, requestWrittenUs=0;
  uint64_t lastPollGapUs=0, maxPollGapUs=0;
  size_t requestBytes=0, responseBytes=0, expectedResponseBytes=0;
  bool peeked=false;
  int peekBytes=0, peekError=0;
};

struct CoreExchangeTrace {
  uint64_t seq=0, requestCompleteUs=0, responseStagedUs=0;
  uint64_t firstSendProgressUs=0, lastSendProgressUs=0, sendCompleteUs=0;
  uint64_t maxPollGapUs=0;
  size_t requestBytes=0, responseBytes=0, expectedResponseBytes=0;
};
enum class CoreFailure { None, NetworkChange, Deadline, Closed, SocketError, Rejected };
struct CoreFailureTrace {
  Session session{};
  uint64_t atUs=0;
  CoreFailure reason=CoreFailure::None;
  bool sending=false;
  int socketError=0;
  CoreExchangeTrace current{}, previous{};
};
#endif

class Server {
  int listener=-1, peer=-1;
  sr::Network net{};
  Session session{};
  uint64_t seq=0, until=0, retry=0, acceptAt=0;
  bool sending=false;
  bool peerExtended=true;
  size_t responseSize=Header+wire::DisplayPayloadSize;
  Frame frame{};
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  AuxDiagnostics diag{};
  DiagnosticClock diagnosticClock=nullptr;
  CoreExchangeTrace exchange{}, previousExchange{};
  CoreFailureTrace failureTrace{};
  uint64_t lastPollUs=0;
  bool failurePending=false;
  uint64_t diagnosticTime(uint64_t now) const { return diagnosticClock?diagnosticClock():now; }
  void recordFailure(uint64_t now,CoreFailure reason,int error=0) {
    // Sequence 2 or higher means the first reply was fully sent. Do not
    // spend the one-shot record on a peer that fails before then.
    if (seq<2 || failureTrace.reason!=CoreFailure::None) return;
    failureTrace={session,diagnosticTime(now),reason,sending,error,exchange,previousExchange};
    failurePending=true;
  }
#endif
 public:
  ~Server(){ stop(); }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  const AuxDiagnostics& diagnostics() const { return diag; }
  AuxDiagnostics takeDiagnostics() { const auto copy=diag; diag={}; return copy; }
  void setDiagnosticClock(DiagnosticClock clock) { diagnosticClock=clock; }
  const CoreFailureTrace* takeFailureTrace() {
    if (!failurePending) return nullptr;
    failurePending=false;
    return &failureTrace;
  }
  void noteProjectionReject(uint8_t reason) {
    if (reason<sizeof(diag.projectionReject)/sizeof(diag.projectionReject[0])) ++diag.projectionReject[reason];
  }
#endif
  void stop(){ sr::closeFd(peer); sr::closeFd(listener); }
  template<class Sample>
  void poll(sr::Network n, uint64_t now, uint64_t epoch, Sample sample) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    if (peer>=0 && now>=lastPollUs) exchange.maxPollGapUs=std::max(exchange.maxPollGapUs,now-lastPollUs);
    lastPollUs=now;
#endif
    if (!n.ready || !epoch || !net.same(n)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (peer>=0) recordFailure(now,CoreFailure::NetworkChange);
#endif
      stop(); net=n; retry=0;
    }
    if (!n.ready || !epoch) return;
    if (listener<0) {
      if (now<retry) return;
      retry=now+1000000;
      listener=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
      auto addr=sr::address(n.local,Port);
      // Allow rebinding after an interface restart with old sockets in TIME_WAIT.
      const int reuse=1;
      if (listener>=0) (void)::setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof reuse);
      if (listener<0 || !sr::nonblocking(listener) || !sr::bindInterface(listener,n) ||
          ::bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof addr) || ::listen(listener,1)) {
        stop(); return;
      }
    }
    if (peer>=0 && now>=until) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (sending) ++diag.responseTimeout; else ++diag.incompleteRequest;
      recordFailure(now,CoreFailure::Deadline);
#endif
      sr::closeFd(peer);
    }
    if (now>=acceptAt) {
      acceptAt=now+100000;
      int fd=::accept(listener,nullptr,nullptr);
      if (fd>=0) {
        if (peer>=0 || session.link==UINT64_MAX || !sr::nonblocking(fd) || !sr::noDelay(fd))
          sr::closeFd(fd);
        else {
          peer=fd; session={epoch,session.link+1}; seq=1; sending=false;
          frame.used=0; until=now+1000000;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
          exchange={}; exchange.seq=seq;
          previousExchange={};
#endif
        }
      }
    }
    if (peer<0) return;
    const size_t size=sending?responseSize:Header;
    if (!frame.step(peer,sending,size)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (frame.io==Frame::IoResult::Closed) {
        ++diag.peerClosed;
        recordFailure(now,CoreFailure::Closed);
      } else if (frame.io==Frame::IoResult::Error) {
        const int error=errno;
        ++diag.peerError;
        recordFailure(now,CoreFailure::SocketError,error);
      }
#endif
      sr::closeFd(peer); return;
    }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    if (sending) {
      exchange.responseBytes=frame.used;
      if (frame.io==Frame::IoResult::Progress) {
        exchange.lastSendProgressUs=diagnosticTime(now);
        if (!exchange.firstSendProgressUs) exchange.firstSendProgressUs=exchange.lastSendProgressUs;
      }
    } else {
      exchange.requestBytes=frame.used;
    }
#endif
    if (frame.used!=size) return;
    frame.used=0;
    if (sending) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.responseCompleted;
      exchange.sendCompleteUs=exchange.lastSendProgressUs;
      previousExchange=exchange;
      exchange={}; exchange.seq=seq+1;
#endif
      sending=false; until=now+1000000;
      if (!++seq) sr::closeFd(peer);
      return;
    }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    exchange.requestCompleteUs=diagnosticTime(now);
#endif
    Session req{};
    wire::DisplaySnapshot snapshot{};
    if (!frame.parse(seq,req,peerExtended)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.protocolReject;
      recordFailure(now,CoreFailure::Rejected);
#endif
      sr::closeFd(peer); return;
    }
    if (!(req==(seq==1?Session{}:session))) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.sessionMismatch;
      recordFailure(now,CoreFailure::Rejected);
#endif
      sr::closeFd(peer); return;
    }
    if (!sample(session,now,snapshot)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.sampleReject;
      recordFailure(now,CoreFailure::Rejected);
#endif
      sr::closeFd(peer); return;
    }
    responseSize=Header+(peerExtended?wire::DisplayPayloadSize:wire::LegacyDisplayPayloadSize);
    if (snapshot.tasterAllowed || !(snapshot.session==session) ||
        !(peerExtended?wire::encodeDisplay(snapshot,frame.bytes.data()+Header,wire::DisplayPayloadSize):
                       wire::encodeDisplayLegacy(snapshot,frame.bytes.data()+Header,wire::LegacyDisplayPayloadSize))) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (snapshot.tasterAllowed) ++diag.tasterDenied; else ++diag.protocolReject;
      recordFailure(now,CoreFailure::Rejected);
#endif
      sr::closeFd(peer); return;
    }
    frame.header(seq,session,peerExtended); sending=true; until=now+Deadline;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    ++diag.responseStaged;
    exchange.responseStagedUs=diagnosticTime(now);
    exchange.expectedResponseBytes=responseSize;
#endif
  }
};

class Client {
  int fd=-1;
  sr::Network net{};
  Frame frame{};
  Session session{};
  uint64_t seq=1, since=0, received=0, next=0, retry=0, rtt=0;
  uint64_t legacyProbeAt=0;
  size_t responseSize=Header+wire::DisplayPayloadSize;
  bool legacyMode=false;
  enum Phase { Connecting, Ready, Sending, Receiving } phase=Connecting;
  health::View current{};
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  AuxDiagnostics diag{};
  DiagnosticClock diagnosticClock=nullptr;
  ClientTimeoutTrace timeoutTrace{};
  uint64_t lastPollUs=0,requestWrittenUs=0,maxPollGapUs=0;
  bool timeoutPending=false;
  uint64_t diagnosticTime(uint64_t now) const { return diagnosticClock?diagnosticClock():now; }
  void recordTimeout(uint64_t now,uint64_t lastGap) {
    // Only capture the first timeout after a validated snapshot. The
    // record survives stop() and does not depend on subsequent recovery.
    if (!current.hasSnapshot || timeoutTrace.seq) return;
    timeoutTrace.session=session;
    timeoutTrace.seq=seq;
    timeoutTrace.atUs=diagnosticTime(now);
    timeoutTrace.requestStartUs=since;
    timeoutTrace.requestWrittenUs=requestWrittenUs;
    timeoutTrace.lastPollGapUs=lastGap;
    timeoutTrace.maxPollGapUs=maxPollGapUs;
    timeoutTrace.expectedResponseBytes=responseSize;
    timeoutTrace.requestBytes=phase==Receiving?Header:frame.used;
    if (phase==Receiving) {
      timeoutTrace.responseBytes=frame.used;
      timeoutTrace.peeked=true;
      // Only the unused tail is touched, and the socket is closed by
      // the caller regardless of the result. Never decode an overdue reply.
      timeoutTrace.peekBytes=static_cast<int>(::recv(fd,frame.bytes.data()+frame.used,
          responseSize-frame.used,MSG_PEEK|MSG_DONTWAIT));
      if (timeoutTrace.peekBytes<0) timeoutTrace.peekError=errno;
    }
    timeoutPending=true;
  }
#endif
 public:
  ~Client(){ stop(); }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  const AuxDiagnostics& diagnostics() const { return diag; }
  AuxDiagnostics takeDiagnostics() { const auto copy=diag; diag={}; return copy; }
  void noteStaleRecovery() { ++diag.staleRecovery; }
  void setDiagnosticClock(DiagnosticClock clock) { diagnosticClock=clock; }
  const ClientTimeoutTrace* takeTimeoutTrace() {
    if (!timeoutPending) return nullptr;
    timeoutPending=false;
    return &timeoutTrace;
  }
#endif
  void stop(){
    sr::closeFd(fd); session={}; current={}; seq=1; frame.used=0;
  }
  bool hasSocket() const { return fd>=0; }
  // The association owner supplies its own retry budget and spacing.
  void retryNow(sr::Network n,uint64_t now) {
    retry=0;
    poll(n,now);
  }
  health::View view(uint64_t now) const {
    auto v=current;
    if (!v.hasSnapshot) return v;
    if (now<received || now-received>=health::Policy::SnapshotAgeUs-rtt)
      v.state=health::State::Stale;
    else {
      v.coreNow.lower=v.snapshot.coreTimeUs;
      v.coreNow.upper=v.snapshot.coreTimeUs+now-received+rtt+200;
    }
    // Expire transient signals on the returned copy even between polls.
    // A Drag tree green has its own wire field, independent of circuit Go.
    auto& s=v.snapshot;
    if (v.state!=health::State::Fresh || !s.phaseUntilUs || v.coreNow.upper>=s.phaseUntilUs) {
      s.phase=wire::Phase::None;
      s.redLit=0;
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
      if (s.light==5) s.light=0;
#endif
    }
    if (s.phase!=wire::Phase::Go) s.flags&=static_cast<uint16_t>(~wire::Green);
    return v;
  }
  void poll(sr::Network n,uint64_t now) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    const auto lastGap=lastPollUs && now>=lastPollUs?now-lastPollUs:0;
    lastPollUs=now;
    if (fd>=0 && (phase==Sending || phase==Receiving)) maxPollGapUs=std::max(maxPollGapUs,lastGap);
#endif
    if (!n.ready || !net.same(n)) { stop(); net=n; retry=0; legacyMode=false; legacyProbeAt=0; }
    if (!n.ready) return;
    if (fd<0) {
      if (now<retry) return;
      if(legacyMode&&now>=legacyProbeAt) legacyMode=false;
      retry=now+1000000;
      fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
      auto src=sr::address(n.local,0), dest=sr::address(n.core,Port);
      if (fd<0 || fd>=FD_SETSIZE || !sr::nonblocking(fd) || !sr::noDelay(fd) ||
          !sr::bindInterface(fd,n) || ::bind(fd,reinterpret_cast<sockaddr*>(&src),sizeof src)) {
        stop(); return;
      }
      const int rc=::connect(fd,reinterpret_cast<sockaddr*>(&dest),sizeof dest);
      if (rc && errno!=EINPROGRESS && !sr::wouldBlock(errno)) { stop(); return; }
      phase=rc?Connecting:Ready; since=next=now;
    }
    if (phase==Connecting) {
      if (now-since>=2000000) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
        ++diag.clientConnectTimeout;
#endif
        stop(); return;
      }
      fd_set set; FD_ZERO(&set); FD_SET(fd,&set); timeval timeout{};
      int result=::select(fd+1,nullptr,&set,nullptr,&timeout);
      if (!result) return;
      int error=0; socklen_t length=sizeof error;
      if (result<0 || ::getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&length) || error) { stop(); return; }
      phase=Ready;
    }
    if (phase==Ready) {
      if (now<next) return;
      frame.header(seq,session,!legacyMode); since=now; phase=Sending;
      responseSize=Header+(legacyMode?wire::LegacyDisplayPayloadSize:wire::DisplayPayloadSize);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      requestWrittenUs=0;
      maxPollGapUs=0;
#endif
    }
    if (now-since>=Deadline) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.clientResponseTimeout;
      recordTimeout(now,lastGap);
#endif
      stop(); return;
    }
    if (phase==Sending) {
      if (!frame.step(fd,true,Header)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
        if (frame.io==Frame::IoResult::Closed) ++diag.clientSendClosed;
        else if (frame.io==Frame::IoResult::Error) ++diag.clientSendError;
#endif
        stop(); return;
      }
      if (frame.used==Header) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
        requestWrittenUs=diagnosticTime(now);
#endif
        frame.used=0; phase=Receiving;
      }
      return;
    }
    if (!frame.step(fd,false,responseSize)) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (frame.io==Frame::IoResult::Closed) ++diag.clientReceiveClosed;
      else if (frame.io==Frame::IoResult::Error) ++diag.clientReceiveError;
#endif
      if(frame.io==Frame::IoResult::Closed&&!legacyMode) { legacyMode=true;legacyProbeAt=now+10000000; }
      stop(); return;
    }
    if (frame.used!=responseSize) return;
    Session incoming{};
    wire::DisplaySnapshot s{};
    bool extended=false;
    if (!frame.parse(seq,incoming,extended) || extended==legacyMode || !incoming.valid() ||
        (session.valid() && !(incoming==session)) ||
        !(extended?wire::decodeDisplay(incoming,frame.bytes.data()+Header,wire::DisplayPayloadSize,s):
                   wire::decodeDisplayLegacy(incoming,frame.bytes.data()+Header,wire::LegacyDisplayPayloadSize,s)) ||
        s.tasterAllowed || s.coreTimeUs>UINT64_MAX-1000000 ||
        (current.hasSnapshot && s.coreTimeUs<=current.snapshot.coreTimeUs) || !++seq) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      ++diag.clientDecodeReject;
#endif
      if(!legacyMode) { legacyMode=true;legacyProbeAt=now+10000000; }
      stop(); return;
    }
    legacyMode=!extended;
    current.snapshot=s; current.hasSnapshot=true; current.state=health::State::Fresh;
    session=incoming; received=now; rtt=now-since; next=now+80000; phase=Ready;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    ++diag.clientResponseReceived;
#endif
  }
};
}
