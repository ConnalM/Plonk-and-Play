#pragma once
#include "pp/core.h"
#include <map>
#include <vector>

struct WritableStore final : pp::Store {
  std::map<unsigned,std::vector<uint8_t>> slots;
  unsigned writes=0;
  bool available() const override { return true; }
  bool read(unsigned id,uint8_t* out,size_t n) override {
    auto it=slots.find(id);
    if(it==slots.end() || it->second.size()!=n)return false;
    memcpy(out,it->second.data(),n);
    return true;
  }
  bool write(unsigned id,const uint8_t* data,size_t n) override {
    ++writes;
    slots[id].assign(data,data+n);
    return true;
  }
};
