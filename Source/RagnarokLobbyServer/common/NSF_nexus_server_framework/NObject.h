#pragma once

class NObject {
public:
  static unsigned int m_LastID;

  /* 0004 */ unsigned int m_MyID;

  NObject();
  virtual ~NObject();

  // INLINED
  const unsigned int GetMyID() const {
    return m_MyID;
  }
};
