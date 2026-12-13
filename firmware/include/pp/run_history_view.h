#pragma once
#include "history_store.h"
#ifdef PP_RUN_HISTORY_READER
#include "run_history.h"
#include <cstdio>

namespace pp {
// One bounded JSON object for a History row or a selected result/details.
// Circuit data stays with its existing serializers and lap-detail reader.
struct RunHistoryView {
  char json[2048]{};
  size_t size=0;

  bool load(HistoryStore* history,uint32_t sequence) {
    size=0;
    json[0]=0;
    uint8_t payload[RunHistoryCodec::MaxBytes];
    size_t length=0;
    ArchivedRun r{};
    if(!history || !sequence || !history->readRunPayload(sequence,payload,sizeof payload,length) ||
       !RunHistoryCodec::decode(payload,length,r)) return false;
    const bool loop=r.mode==SessionMode::TimedStage;
    if(!append("{\"sequence\":%u,\"sealed\":true,\"mode\":\"%s\",\"session\":%u,"
               "\"entries\":[{\"raceEntryId\":%u,\"lane\":%u,\"mugId\":%u,\"name\":\"",
               unsigned(sequence),loop?"TIMED_STAGE":"DRAG",unsigned(r.session),
               unsigned(r.entry.raceEntryId),unsigned(r.entry.lane),unsigned(r.entry.mugId))) return false;
    for(const unsigned char* p=reinterpret_cast<const unsigned char*>(r.entry.mugName);*p;++p) {
      if(*p<32 || *p=='"' || *p=='\\' || *p=='<' || *p=='>' || *p=='&') {
        if(!append("\\u%04x",unsigned(*p))) return false;
      } else if(!append("%c",int(*p))) return false;
    }
    if(!append("\"}],\"run\":{")) return false;
    using U=unsigned long long;
    if(loop) {
      const auto& a=r.loop;
      if(!append("\"stage\":%u,\"attempt\":%u,\"target\":%u,\"dnf\":%s,",
                 unsigned(a.stage),unsigned(a.attempt),unsigned(r.target),a.dnf?"true":"false")) return false;
      if(!a.dnf && !append("\"rawUs\":%llu,\"penaltyUs\":%llu,\"adjustedUs\":%llu,",
                          U(a.raw),U(a.penalty),U(a.adjusted))) return false;
      if(!append("\"splitsUs\":[")) return false;
      for(uint32_t i=0;i<a.splitCount;++i)
        if(!append("%s%llu",i?",":"",U(a.splits[i]))) return false;
      return append("]}}");
    }
    const auto& d=r.drag;
    return append("\"red\":%s,\"reactionUs\":%lld,\"elapsedUs\":%llu}}",
                  d.red?"true":"false",static_cast<long long>(d.reactionUs),U(d.elapsedUs));
  }
private:
  bool append(const char* literal) { return append("%s",literal); }

  template<class First,class... Args> bool append(const char* format,First first,Args... args) {
    const int written=std::snprintf(json+size,sizeof json-size,format,first,args...);
    if(written<0 || size_t(written)>=sizeof json-size) {
      size=0;
      json[0]=0;
      return false;
    }
    size+=size_t(written);
    return true;
  }
};
}
#endif
