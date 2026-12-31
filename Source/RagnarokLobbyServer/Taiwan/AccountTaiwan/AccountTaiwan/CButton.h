#pragma once

#include <windows.h>
#include <string>

class CButton {
public:
  /* 0000 */ HWND m_hWnd;
  /* 0004 */ int m_nID;
  /* 0008 */ int m_nX;
  /* 000C */ int m_nY;
  /* 0010 */ int m_nWidth;
  /* 0014 */ int m_nHeight;
  /* 0018 */ std::string m_strName;

  CButton(const int in_nID, const std::string in_strName);
  ~CButton();

  void OnCreate(
      HWND in_hParentWnd, HINSTANCE in_hInstance, const int in_nX, const int in_nY, const int in_nWidth, const int in_nHeight, const char* in_pName);
};
