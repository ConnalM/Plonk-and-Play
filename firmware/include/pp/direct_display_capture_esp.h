#pragma once
#include "direct_display.h"
#include <Arduino.h>
#include <cstdio>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace pp::taster_link::direct {

// Keep each hardware-UART write within one ESP32-S3 TX FIFO. Offset
// and total allow incomplete or interleaved diagnostic rows to be detected.
constexpr size_t CaptureFragmentPayload=56;
constexpr size_t CaptureFragmentSize=112;
inline int formatCaptureFragment(char* out,size_t capacity,unsigned row,
                                 const char* data,size_t offset,size_t length) {
  const auto part=std::min(CaptureFragmentPayload,length-offset);
  return std::snprintf(out,capacity,"[AUXPART] row=%u offset=%u total=%u %.*s\n",
      row,static_cast<unsigned>(offset),static_cast<unsigned>(length),
      static_cast<int>(part),data+offset);
}

// Formatting and UART writes run on a paced task. Neither AUX owner
// waits for space in the queue or takes a serial lock to publish.
template<class Output>
class CaptureSerial {
public:
  void start(Output& output) {
    output_=&output;
    if (!xTaskCreateStatic(drain,"aux-capture",sizeof(stack_),this,tskIDLE_PRIORITY+1,stack_,&task_))
      Serial.println("[AUXMATCH] serial_task_start_failed=1");
  }
  uint64_t maxWriteUs() const { return maxWriteUs_; }
private:
  static void drain(void* context) {
    auto& serial=*static_cast<CaptureSerial*>(context);
    char line[512];
    char fragment[CaptureFragmentSize];
    size_t offset=0,length=0;
    unsigned row=0;
    for (;;) {
      if (offset==length) {
        int count=serial.output_->nextLine(line,sizeof line);
        if (count<0 || static_cast<size_t>(count)>=sizeof line)
          count=std::snprintf(line,sizeof line,"[AUXMATCH] formatting_drop=1\n");
        if (count>0) {
          ++row;
          offset=0;
          length=static_cast<size_t>(count-1); // Keep the logical newline out of the fragments.
        }
      }
      const bool pending=offset<length;
      if (pending) {
        const int count=formatCaptureFragment(fragment,sizeof fragment,row,line,offset,length);
        if (count>0 && static_cast<size_t>(count)<sizeof fragment && Serial.availableForWrite()>=count) {
          const auto start=esp_timer_get_time();
          const auto written=Serial.write(reinterpret_cast<const uint8_t*>(fragment),static_cast<size_t>(count));
          serial.maxWriteUs_=std::max(serial.maxWriteUs_,static_cast<uint64_t>(esp_timer_get_time()-start));
          offset+=std::min(CaptureFragmentPayload,length-offset);
          if (written!=static_cast<size_t>(count)) Serial.println("[AUXMATCH] serial_short_write=1");
        } else if (count<=0 || static_cast<size_t>(count)>=sizeof fragment) {
          offset=length;
          Serial.println("[AUXMATCH] fragment_formatting_drop=1");
        }
      }
      vTaskDelay(pdMS_TO_TICKS(pending?25:100));
    }
  }
  Output* output_=nullptr;
  uint64_t maxWriteUs_=0;
  StaticTask_t task_{};
  StackType_t stack_[4096/sizeof(StackType_t)]{};
};

class CoreCaptureOutput {
public:
  explicit CoreCaptureOutput(Server& server):server_(server) {}
  void start() { serial_.start(*this); }
  int nextLine(char* line,size_t size) {
    if (!record_) {
      record_=server_.establishedCapture().front();
      established_=record_!=nullptr;
      if (!record_) record_=server_.admissionCapture().front();
      if (!record_) return status(line,size);
      slot_=0;
      return std::snprintf(line,size,"[AUXMATCH] side=core epoch=%llu link=%llu at_us=%llu admitted_us=%llu "
        "established=%u reason=%u sending=%u errno=%d power_save=%d pre_ip=%08lx pre_port=%u\n",
        (unsigned long long)record_->session.epoch,(unsigned long long)record_->session.link,
        (unsigned long long)record_->atUs,(unsigned long long)record_->admittedUs,established_?1u:0u,
        static_cast<unsigned>(record_->reason),record_->sending?1u:0u,record_->socketError,record_->powerSave,
        static_cast<unsigned long>(record_->preSession.stationIp),static_cast<unsigned>(record_->preSession.stationPort));
    }
    while (slot_<3) {
      const unsigned slot=slot_++;
      const auto& x=slot==0?record_->older:slot==1?record_->previous:record_->current;
      if (!x.seq) continue;
      return std::snprintf(line,size,"[AUXMATCH] side=core epoch=%llu link=%llu seq=%llu slot=%s first_req_us=%llu "
        "request_done_us=%llu stage_us=%llu send_call_us=%llu first_write_us=%llu last_write_us=%llu "
        "write_done_us=%llu req_wait_us=%llu send_wait_us=%llu gap_us=%llu "
        "request_bytes=%u reply_bytes=%u expected_bytes=%u\n",
        (unsigned long long)record_->session.epoch,(unsigned long long)record_->session.link,(unsigned long long)x.seq,
        slot==0?"older":slot==1?"previous":"current",(unsigned long long)x.firstRequestUs,
        (unsigned long long)x.requestCompleteUs,(unsigned long long)x.responseStagedUs,
        (unsigned long long)x.firstSendCallUs,(unsigned long long)x.firstSendProgressUs,
        (unsigned long long)x.lastSendProgressUs,(unsigned long long)x.sendCompleteUs,
        (unsigned long long)x.lastRequestWaitUs,(unsigned long long)x.lastSendWaitUs,(unsigned long long)x.maxPollGapUs,
        static_cast<unsigned>(x.requestBytes),static_cast<unsigned>(x.responseBytes),
        static_cast<unsigned>(x.expectedResponseBytes));
    }
    if (established_) server_.establishedCapture().release(); else server_.admissionCapture().release();
    record_=nullptr;
    return 0;
  }
private:
  int status(char* line,size_t size) {
    const unsigned establishedDropped=server_.establishedCapture().dropped();
    const unsigned admissionDropped=server_.admissionCapture().dropped();
    const unsigned establishedLimited=server_.establishedCaptureLimited();
    const unsigned idleCloseLimited=server_.idleCloseCaptureLimited();
    const unsigned admissionLimited=server_.admissionCaptureLimited();
    const auto maxWriteUs=serial_.maxWriteUs();
    if (establishedDropped==establishedDropped_ && admissionDropped==admissionDropped_ &&
        establishedLimited==establishedLimited_ && idleCloseLimited==idleCloseLimited_ &&
        admissionLimited==admissionLimited_ &&
        maxWriteUs==maxWriteUs_) return 0;
    establishedDropped_=establishedDropped;
    admissionDropped_=admissionDropped;
    establishedLimited_=establishedLimited;
    idleCloseLimited_=idleCloseLimited;
    admissionLimited_=admissionLimited;
    maxWriteUs_=maxWriteUs;
    return std::snprintf(line,size,"[AUXMATCH] side=core established_dropped=%u admission_dropped=%u "
        "established_limited=%u idle_close_limited=%u admission_limited=%u serial_stack_free=%u serial_max_write_us=%llu\n",
        establishedDropped,admissionDropped,establishedLimited,idleCloseLimited,admissionLimited,
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),(unsigned long long)maxWriteUs);
  }
  Server& server_;
  CaptureSerial<CoreCaptureOutput> serial_;
  const CoreFailureTrace* record_=nullptr;
  unsigned slot_=0;
  bool established_=false;
  unsigned establishedDropped_=~0u, admissionDropped_=~0u, establishedLimited_=~0u;
  unsigned idleCloseLimited_=~0u, admissionLimited_=~0u;
  uint64_t maxWriteUs_=0;
};

class TasterCaptureOutput {
public:
  explicit TasterCaptureOutput(Client& client):client_(client) {}
  void start() { serial_.start(*this); }
  int nextLine(char* line,size_t size) {
    if (!record_) {
      record_=client_.timeoutCapture().front();
      if (!record_) return status(line,size);
      slot_=0;
      const auto& a=record_->lastFailedAdmission;
      return std::snprintf(line,size,"[AUXMATCH] side=taster epoch=%llu link=%llu seq=%llu at_us=%llu "
        "last_poll_gap_us=%llu render_at_us=%llu render_us=%llu peeked=%u peek_bytes=%d peek_errno=%d "
        "rssi=%d power_save=%d failed_pre_ip=%08lx failed_pre_port=%u pre_start_us=%llu pre_ready_us=%llu pre_end_us=%llu\n",
        (unsigned long long)record_->session.epoch,(unsigned long long)record_->session.link,
        (unsigned long long)record_->current.seq,(unsigned long long)record_->atUs,
        (unsigned long long)record_->lastPollGapUs,(unsigned long long)record_->lastRenderAtUs,
        (unsigned long long)record_->lastRenderUs,record_->peeked?1u:0u,record_->peekBytes,record_->peekError,
        record_->apRssi,record_->powerSave,static_cast<unsigned long>(a.stationIp),static_cast<unsigned>(a.stationPort),
        (unsigned long long)a.startUs,(unsigned long long)a.readyUs,(unsigned long long)a.endUs);
    }
    while (slot_<2) {
      const unsigned slot=slot_++;
      const auto& x=slot==0?record_->previous:record_->current;
      if (!x.seq) continue;
      return std::snprintf(line,size,"[AUXMATCH] side=taster epoch=%llu link=%llu seq=%llu slot=%s "
        "start_us=%llu wrote_us=%llu first_read_us=%llu last_read_us=%llu read_done_us=%llu "
        "write_wait_us=%llu read_wait_us=%llu gap_us=%llu request_bytes=%u reply_bytes=%u expected_bytes=%u\n",
        (unsigned long long)record_->session.epoch,(unsigned long long)record_->session.link,(unsigned long long)x.seq,
        slot==0?"previous":"current",(unsigned long long)x.startUs,(unsigned long long)x.writtenUs,
        (unsigned long long)x.firstReadUs,(unsigned long long)x.lastReadUs,(unsigned long long)x.readCompleteUs,
        (unsigned long long)x.lastWriteWaitUs,(unsigned long long)x.lastReadWaitUs,(unsigned long long)x.maxPollGapUs,
        static_cast<unsigned>(x.requestBytes),static_cast<unsigned>(x.responseBytes),
        static_cast<unsigned>(x.expectedResponseBytes));
    }
    client_.timeoutCapture().release();
    record_=nullptr;
    return 0;
  }
private:
  int status(char* line,size_t size) {
    const unsigned dropped=client_.timeoutCapture().dropped();
    const unsigned limited=client_.timeoutCaptureLimited();
    const auto maxWriteUs=serial_.maxWriteUs();
    if (dropped==dropped_ && limited==limited_ && maxWriteUs==maxWriteUs_) return 0;
    dropped_=dropped;
    limited_=limited;
    maxWriteUs_=maxWriteUs;
    return std::snprintf(line,size,"[AUXMATCH] side=taster dropped=%u limited=%u serial_stack_free=%u "
        "serial_max_write_us=%llu\n",dropped,limited,
        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),(unsigned long long)maxWriteUs);
  }
  Client& client_;
  CaptureSerial<TasterCaptureOutput> serial_;
  const ClientTimeoutTrace* record_=nullptr;
  unsigned slot_=0,dropped_=~0u,limited_=~0u;
  uint64_t maxWriteUs_=0;
};

} // namespace pp::taster_link::direct
