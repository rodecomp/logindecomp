#include "NObject.h"

// GLOBAL: gl_00001
unsigned int NObject::m_LastID = 0;

// OFFSET: 0x00423434
// FUNCTION: fn_01261
NObject::NObject() {
  m_MyID = ++m_LastID;
}

// OFFSET: 0x0042344B
// FUNCTION: fn_01262
NObject::~NObject() {
}
