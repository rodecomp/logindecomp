#pragma once

class NInter {
public:
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) = 0;
  // OFFSET: 0x0040A689
  // FUNCTION: fn_00404
  virtual ~NInter() {
  }
};
