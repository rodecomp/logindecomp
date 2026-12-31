#pragma once

class CRijndael {
public:
  enum {
    DEFAULT_BLOCK_SIZE = 16,
    MAX_BLOCK_SIZE = 32,
    MAX_ROUNDS = 14,
    MAX_KC = 8,
    MAX_BC = 8
  };

  static const char sm_S[256];
  static const char sm_Si[256];
  static const int sm_T5[256];
  static const int sm_T6[256];
  static const int sm_T7[256];
  static const int sm_T8[256];
  static const int sm_U1[256];
  static const int sm_U2[256];
  static const int sm_U3[256];
  static const int sm_U4[256];
  static const char sm_rcon[30];
  static const int sm_shifts[3][4][2];
  static char const* sm_szErrorMsg1;

  /* 0004 */ bool m_bKeyInit;
  /* 0008 */ int m_Ke[MAX_ROUNDS + 1][MAX_BC];
  /* 01E8 */ int m_Kd[MAX_ROUNDS + 1][MAX_BC];
  /* 03C8 */ int m_keylength;
  /* 03CC */ int m_blockSize;
  /* 03D0 */ int m_iROUNDS;
  /* 03D4 */ char m_chain0[MAX_BLOCK_SIZE];
  /* 03F4 */ char m_chain[MAX_BLOCK_SIZE];
  /* 0414 */ int tk[MAX_KC];
  /* 0434 */ int a[MAX_BC];
  /* 0454 */ int t[MAX_BC];

  CRijndael();
  // OFFSET: 0x0040C01B
  // FUNCTION: fn_00432
  virtual ~CRijndael() {
  }
  void* ScalarDeletingDestructor(unsigned char flags);

  void MakeKey(char const* key, char const* chain, int keylength = DEFAULT_BLOCK_SIZE, int blockSize = DEFAULT_BLOCK_SIZE);
  void DefDecryptBlock(char const* in, char* result);
  void DecryptBlock(char const* in, char* result);
};

static_assert(sizeof(CRijndael) == 0x474, "");

void AESDecrypt(const char* in, char* out);
