#include "CAccountServerMgr.h"
#include "AsyncDBLog/CAsyncDBLogMgr.h"
#include "AsyncWork/CAsyncWorkMgr.h"
#include "CUserVerify.h"
#include "Server/CServerMgr.h"
#include "RagnarokLobbyServer/common/CServerInfoList.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NUtil.h"

#include <new>
#include <timeapi.h>
#include <tuple>
#include <vector>
#include <windows.h>

struct ListNode {
  /* 0000 */ ListNode* m_pNext;
  /* 0004 */ ListNode* m_pPrev;
  /* 0008 */ unsigned int m_Value;
};

class CListAlloc {
public:
  /* 0000 */ ListNode* m_pHead;
  /* 0004 */ unsigned int m_Size;

  ListNode* fn_00426(ListNode* in_pNext, ListNode* in_pPrev);
  void fn_00428() noexcept;
  void fn_00429(ListNode* in_pPtr, const unsigned int in_Count);
};

static_assert(sizeof(ListNode) == 12, "");

struct ServerInfoVector {
  /* 0000 */ SSERVERINFO* m_pFirst;
  /* 0004 */ SSERVERINFO* m_pLast;
  /* 0008 */ SSERVERINFO* m_pEnd;

  void fn_00427();
};

// GLOBAL: gl_00148
volatile LONG g_dwTickCount;

// OFFSET: 0x0040BEBD
// FUNCTION: fn_00426
ListNode* CListAlloc::fn_00426(ListNode* in_pNext, ListNode* in_pPrev) {
  ListNode* pNode = std::allocator<ListNode>().allocate(1);
  if (in_pNext == nullptr) {
    in_pNext = pNode;
    in_pPrev = pNode;
  }
  try {
    pNode->m_pNext = in_pNext;
    pNode->m_pPrev = in_pPrev;
  } catch (...) {
    this->fn_00429(pNode, 1);
    throw;
  }
  return pNode;
}

// OFFSET: 0x0040BF13
// FUNCTION: fn_00427
void ServerInfoVector::fn_00427() {
  if (m_pFirst != nullptr) {
    std::allocator<SSERVERINFO>().deallocate(m_pFirst, m_pEnd - m_pFirst);
    m_pFirst = nullptr;
    m_pLast = nullptr;
    m_pEnd = nullptr;
  }
}

// OFFSET: 0x0040BF3F
// FUNCTION: fn_00428
void CListAlloc::fn_00428() noexcept {
  ListNode* pNode = m_pHead->m_pNext;
  m_pHead->m_pNext = m_pHead;
  m_pHead->m_pPrev = m_pHead;
  m_Size = 0;
  while (pNode != m_pHead) {
    ListNode* pNext = pNode->m_pNext;
    std::allocator<ListNode>().deallocate(pNode, 1);
    pNode = pNext;
  }
}

// OFFSET: 0x0040BF99
// FUNCTION: fn_00429
void CListAlloc::fn_00429(ListNode* in_pPtr, const unsigned int in_Count) {
  std::_Deallocate<8>(in_pPtr, in_Count * sizeof(ListNode));
}

// OFFSET: 0x0040BD97
// FUNCTION: fn_00425
unsigned int CAccountServerMgr::ThreadFunction() {
  std::tuple<bool, std::string, std::string, int> result = Startup();
  bool bQuit = false;
  if (!std::get<0>(result)) {
    MessageBoxA(nullptr, GetResultString(result), "Stratup1st Error", MB_OK);
  } else {
    NOutputTextMgr::m_cpSelf->Insert("server start...");
    do {
      if (WaitForSingleObject(this->m_MessageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
        std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> msg = this->m_MessageQueue.Get();
        if (std::get<0>(msg) == true && std::get<1>(msg) == MSG_THREAD_QUIT) {
          bQuit = true;
        }
      } else {
        DWORD dwStart = timeGetTime();
        InterlockedExchange(&g_dwTickCount, static_cast<LONG>(GetTickCount()));
        CServerMgr::m_cpSelf->Process();
        CAsyncWorkMgr::m_cpSelf->Process(1000);
        CAsyncDBLogMgr::m_cpSelf->Process(1000);
        CUserVerify::m_cpSelf->fn_00374();
        timeGetTime();
        DWORD dwEnd = timeGetTime();
        DWORD dwElapsed = dwStart - dwEnd;
        if (dwElapsed < 10) {
          Sleep(10 - dwElapsed);
        }
      }
    } while (!bQuit);
    CleanupAll();
  }
  return 0;
}
