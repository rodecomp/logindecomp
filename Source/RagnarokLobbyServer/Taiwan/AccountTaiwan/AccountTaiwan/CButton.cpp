#include "CButton.h"

// OFFSET: 0x00406B30
// FUNCTION: fn_00220
CButton::CButton(const int in_nID, const std::string in_strName)
    : m_hWnd(nullptr), m_nID(in_nID), m_nX(0), m_nY(0), m_nWidth(0), m_nHeight(0), m_strName(in_strName) {
}

// OFFSET: 0x00406B85
// FUNCTION: fn_00221
CButton::~CButton() {
}

// OFFSET: 0x00406BC4
// FUNCTION: fn_00222
void CButton::OnCreate(
    HWND in_hParentWnd, HINSTANCE in_hInstance, const int in_nX, const int in_nY, const int in_nWidth, const int in_nHeight, const char* in_pName) {
  m_nX = in_nX;
  m_nY = in_nY;
  m_nWidth = in_nWidth;
  m_nHeight = in_nHeight;
  m_hWnd = CreateWindowA(
      "button", in_pName, WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, m_nX, m_nY, m_nWidth, m_nHeight, in_hParentWnd, reinterpret_cast<HMENU>(m_nID),
      in_hInstance, nullptr);
}
