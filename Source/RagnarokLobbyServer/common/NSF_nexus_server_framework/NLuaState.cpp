#include "NLuaState.h"

extern "C" {
void lua_close(lua_State* L);
lua_State* luaL_newstate(void);
}

// OFFSET: 0x004232A8
// FUNCTION: fn_01253
NLuaState::NLuaState() : m_pState(nullptr) {
  m_bOK = false;
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x004232CA
// FUNCTION: fn_01254
NLuaState::~NLuaState() {
  Destroy();
}

// OFFSET: 0x00423356
// FUNCTION: fn_01256
bool NLuaState::Create() {
  m_pState = luaL_newstate();
  return m_pState != nullptr;
}

// OFFSET: 0x00423368
// FUNCTION: fn_01257
void NLuaState::Destroy() {
  if (m_pState) {
    lua_close(m_pState);
    m_pState = nullptr;
  }
}
