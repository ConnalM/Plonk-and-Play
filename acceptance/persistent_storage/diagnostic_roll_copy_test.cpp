#include "pp/diagnostic_roll_copy.h"
#include <cassert>
#include <cstring>
#include <vector>
using namespace pp::diagnostic;

struct Stream {
  std::vector<uint8_t> bytes;
  size_t offset=0, writes=0;
  bool shortWrite=false;
  size_t read(uint8_t* dst, size_t n) {
    if (n>bytes.size()-offset) return 0;
    memcpy(dst,bytes.data()+offset,n);
    offset+=n;
    return n;
  }
  size_t write(const uint8_t* src, size_t n) {
    ++writes;
    if (shortWrite) return n-1;
    bytes.insert(bytes.end(),src,src+n);
    return n;
  }
};

int main() {
  uint8_t buf[RollBlockBytes]{};
  uint32_t t=0;
  auto clock=[&]{return t;};
  for (size_t n : {0U,4080U,4081U,255U*336U}) {
    Stream in,out;
    for (size_t i=0;i<n;++i) in.bytes.push_back(uint8_t(i));
    memset(buf,42,16);
    assert(copyRetainedFrames(in,out,buf,16,n,clock));
    assert(out.bytes.size()==16+n && out.writes==(16+n+4095)/4096);
    for (size_t i=0;i<16;++i) assert(out.bytes[i]==42);
    for (size_t i=0;i<n;++i) assert(out.bytes[i+16]==uint8_t(i));
  }
  Stream in,out;
  assert(!copyRetainedFrames(in,out,nullptr,16,0,clock));
  assert(!copyRetainedFrames(in,out,buf,16,1,clock));
  assert(!out.writes);
  out.shortWrite=true;
  assert(!copyRetainedFrames(in,out,buf,16,0,clock));
  out.shortWrite=false;
  in.bytes.resize(9000);
  t=UINT32_MAX-100;
  auto slow=[&]{auto at=t;t+=125;return at;};
  assert(!copyRetainedFrames(in,out,buf,16,9000,slow));
  assert(out.writes==2 && in.offset==4080);
}
