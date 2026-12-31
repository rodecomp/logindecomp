#pragma once

#include "RagnarokLobbyServer/common/InfoScript.h"

#include <windows.h>

extern CInfoScript g_AccountConfigInfo;
extern char g_szModuleFileName[MAX_PATH];

void CleanupNetwork();
DWORD GetLocalIP();
