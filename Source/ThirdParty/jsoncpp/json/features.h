#pragma once

namespace Json {

class Features {
public:
  /* 0000 */ bool allowComments_;
  /* 0001 */ bool strictRoot_;

  // INLINED
  __forceinline Features() : allowComments_(true), strictRoot_(false) {}

  // INLINED
  static __forceinline Features all() {
    return Features();
  }
};

}
