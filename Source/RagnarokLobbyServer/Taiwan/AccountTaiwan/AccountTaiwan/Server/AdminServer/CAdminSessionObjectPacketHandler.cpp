class CAdminSessionObjectPacketHandler {
public:
  /* 0000 */ char unknown_0000[0x8];
  /* 0008 */ void* field_0008;

  void ResetField8();
};

// OFFSET: 0x00413435
// FUNCTION: fn_00718
void CAdminSessionObjectPacketHandler::ResetField8() {
  this->field_0008 = nullptr;
}
