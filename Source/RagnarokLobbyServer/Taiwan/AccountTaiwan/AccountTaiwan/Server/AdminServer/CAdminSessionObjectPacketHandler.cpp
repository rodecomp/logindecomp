class CAdminSessionObject {
public:
  /* 0000 */ char unknown_0000[0x24];
  /* 0024 */ unsigned int m_objectId;
};

class NPacketHandler {
public:
  /* 0004 */ void* m_recvQueue;

  virtual unsigned int GetObjectId() = 0;
  virtual void Slot5(int param1, int param2);
};

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* field_0008;

  unsigned int GetObjectId() override;

  void ResetField8();
};

// OFFSET: 0x00413427
// FUNCTION: fn_00717
unsigned int CAdminSessionObjectPacketHandler::GetObjectId() {
  if (this->field_0008 != nullptr) {
    return this->field_0008->m_objectId;
  }
  return 0;
}

// OFFSET: 0x00413435
// FUNCTION: fn_00718
void CAdminSessionObjectPacketHandler::ResetField8() {
  this->field_0008 = nullptr;
}

// OFFSET: 0x0041343A
// FUNCTION: fn_00719
void NPacketHandler::Slot5(int, int) {
}
