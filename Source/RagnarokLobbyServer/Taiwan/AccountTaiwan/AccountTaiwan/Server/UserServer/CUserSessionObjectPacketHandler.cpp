class CUserSessionObject {
public:
  virtual void Slot0() = 0;
  virtual ~CUserSessionObject() = 0;
  virtual void Close(const char* file, int line, unsigned long delay) = 0;
};

class CUserSessionObjectPacketHandler {
public:
  /* 0000 */ char unknown_0000[0x8];
  /* 0008 */ CUserSessionObject* m_session;

  void DispatchPacket(short header, int packetSize, const char* packet);
  void fn_00912(const char* packet);
  bool fn_00913(const char* packet);
};

// OFFSET: 0x00417C40
// FUNCTION: fn_00911
void CUserSessionObjectPacketHandler::DispatchPacket(short header, int packetSize, const char* packet) {
  switch (header) {
  case 0x64:
    this->fn_00913(packet);
    break;
  case 0xA74:
    this->fn_00912(packet);
    break;
  default:
    this->m_session->Close(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
        "cusersessionobjectpackethandler.cpp",
        442, 5000);
    break;
  }
}
