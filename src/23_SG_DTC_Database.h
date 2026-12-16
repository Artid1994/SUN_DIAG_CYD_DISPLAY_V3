#pragma once
#include <string.h>

// SUN DIAG GAUGE v1.1.1 BETA13 DTC Thai display-language refinement
// Source concept: HondaECU V330 DTC text pairs; separated by vehicle group for safe future override.
// Unknown code policy: never guess. Display UNKNOWN DTC when no exact pair exists.

enum SgDtcVehicleGroup : uint8_t {
  SG_DTC_GROUP_COMMON = 0,
  SG_DTC_GROUP_LEAD_GIORNO = 1,
  SG_DTC_GROUP_PCX_CLICK = 2,
  SG_DTC_GROUP_WAVE_CUB = 3
};

struct SgDtcDefinition {
  uint8_t mainCode;
  uint8_t subCode;
  const char *sensorTH;
  const char *sensorEN;
  const char *faultTH;
  const char *faultEN;
};

#define DTC(m,s,sTH,sEN,fTH,fEN) {m,s,sTH,sEN,fTH,fEN}

static const SgDtcDefinition SG_DTC_COMMON_DB[] = {
  DTC(1,1,"เซนเซอร์แรงดัน MAP","MAP","แรงดันต่ำ","LOW VOLTAGE"),
  DTC(1,2,"เซนเซอร์แรงดัน MAP","MAP","แรงดันสูง","HIGH VOLTAGE"),
  DTC(2,1,"ระบบสุญญากาศ","MAP","ท่อรั่ว/อุดตัน","PERFORMANCE"),
  DTC(7,1,"เซนเซอร์ความร้อน","ECT","สัญญาณต่ำ","LOW VOLTAGE"),
  DTC(7,2,"เซนเซอร์ความร้อน","ECT","สัญญาณสูง","HIGH VOLTAGE"),
  DTC(8,1,"เซนเซอร์คันเร่ง TPS","TP","แรงดันต่ำ","LOW VOLTAGE"),
  DTC(8,2,"เซนเซอร์คันเร่ง TPS","TP","แรงดันสูง","HIGH VOLTAGE"),
  DTC(9,1,"เซนเซอร์ไอดี IAT","IAT","สัญญาณต่ำ","LOW VOLTAGE"),
  DTC(9,2,"เซนเซอร์ไอดี IAT","IAT","สัญญาณสูง","HIGH VOLTAGE"),
  DTC(11,1,"ความเร็วล้อ VSS","VS","ไม่มีสัญญาณ","NO SIGNAL"),
  DTC(12,1,"หัวฉีดน้ำมัน","INJECTOR 1","วงจรขัดข้อง","CIRCUIT"),
  DTC(18,1,"เซนเซอร์เพลาข้อเหวี่ยง","CMP","ผิดพลาด","NO SIGNAL"),
  DTC(19,1,"เพลาลูกเบี้ยว CMP","CKP","ไม่มีสัญญาณ","NO SIGNAL"),
  DTC(21,1,"เซนเซอร์ O2","O2","สัญญาณต่ำ","LOW VOLTAGE"),
  DTC(21,2,"เซนเซอร์ O2","O2","สัญญาณสูง","HIGH VOLTAGE"),
  DTC(23,1,"ฮีตเตอร์ O2","O2 HEATER","วงจรฮีตเตอร์เสีย","MALFUNCTION"),
  DTC(29,1,"วาล์วเดินเบา IACV","IACV","วงจรขัดข้อง","CIRCUIT"),
  DTC(33,2,"EEPROM ECU","ECM EEPROM","ข้อมูลผิดพลาด","MALFUNCTION"),
  DTC(36,1,"วงจรหัวฉีด","A/F","สัญญาณผิดปกติ","SENSOR"),
  DTC(38,1,"วงจรคอยล์","A/F HEATER","สัญญาณผิดปกติ","MALFUNCTION"),
  DTC(86,1,"สื่อสารเรือนไมล์","SERIAL COM","สื่อสารขัดข้อง","MALFUNCTION"),
  DTC(91,1,"วงจรปั๊มน้ำมัน","IGN COIL","วงจรขัดข้อง","PRIMARY CIRCUIT")
};

// Lead/Giorno: กลุ่มรถออโต้ Shindengen ขนาดเล็ก เน้นหัวฉีดเดี่ยวและระบบเดินเบา
static const SgDtcDefinition SG_DTC_LEAD_GIORNO_DB[] = {
  DTC(12,1,"หัวฉีดน้ำมัน","INJECTOR","วงจรขัดข้อง","CIRCUIT"),
  DTC(29,1,"วาล์วเดินเบา IACV","IACV","วงจรขัดข้อง","CIRCUIT"),
  DTC(54,1,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันต่ำ","LOW VOLTAGE"),
  DTC(54,2,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันสูง","HIGH VOLTAGE"),
  DTC(88,1,"วงจรรีเลย์หลัก","EVAP","วงจรขัดข้อง","SOLENOID")
};

// PCX/Click: กลุ่มออโต้ที่อาจมี O2/A-F heater และ EVAP ตามปี/ตลาด
static const SgDtcDefinition SG_DTC_PCX_CLICK_DB[] = {
  DTC(12,1,"หัวฉีดน้ำมัน","INJECTOR","วงจรขัดข้อง","CIRCUIT"),
  DTC(21,1,"เซนเซอร์ O2","O2","สัญญาณต่ำ","LOW VOLTAGE"),
  DTC(21,2,"เซนเซอร์ O2","O2","สัญญาณสูง","HIGH VOLTAGE"),
  DTC(23,1,"ฮีตเตอร์ O2","O2 HEATER","วงจรฮีตเตอร์เสีย","MALFUNCTION"),
  DTC(36,1,"วงจรหัวฉีด","A/F","สัญญาณผิดปกติ","SENSOR"),
  DTC(38,1,"วงจรคอยล์","A/F HEATER","สัญญาณผิดปกติ","MALFUNCTION"),
  DTC(54,1,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันต่ำ","LOW VOLTAGE"),
  DTC(54,2,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันสูง","HIGH VOLTAGE"),
  DTC(88,1,"วงจรรีเลย์หลัก","EVAP","วงจรขัดข้อง","SOLENOID")
};

// Wave/Super Cub: กลุ่มเกียร์/Cub เน้นหัวฉีดเดี่ยว ความเร็วรถ และสัญญาณ CKP/CMP
static const SgDtcDefinition SG_DTC_WAVE_CUB_DB[] = {
  DTC(11,1,"ความเร็วล้อ VSS","VS","ไม่มีสัญญาณ","NO SIGNAL"),
  DTC(12,1,"หัวฉีดน้ำมัน","INJECTOR","วงจรขัดข้อง","CIRCUIT"),
  DTC(18,1,"เซนเซอร์เพลาข้อเหวี่ยง","CMP","ผิดพลาด","NO SIGNAL"),
  DTC(19,1,"เพลาลูกเบี้ยว CMP","CKP","ไม่มีสัญญาณ","NO SIGNAL"),
  DTC(54,1,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันต่ำ","LOW VOLTAGE"),
  DTC(54,2,"เซนเซอร์เอียงรถ","BANK ANGLE","แรงดันสูง","HIGH VOLTAGE")
};

#undef DTC

static inline size_t sgDtcUtf8SeqLen(unsigned char c) {
  if ((c & 0x80) == 0) return 1;
  if ((c & 0xE0) == 0xC0) return 2;
  if ((c & 0xF0) == 0xE0) return 3;
  if ((c & 0xF8) == 0xF0) return 4;
  return 1;
}

// Truncate a UTF-8 string to at most dstSize-1 bytes, never splitting a character.
// Appends "..." when there is room for the ellipsis and its null terminator.
static inline void sgDtcTruncateUtf8(char *dst, size_t dstSize) {
  if (dst == nullptr || dstSize == 0) return;
  const size_t len = strlen(dst);
  if (len < dstSize) return;
  if (dstSize == 1) {
    dst[0] = '\0';
    return;
  }

  const size_t limit = dstSize - 1;
  size_t out = 0;
  size_t i = 0;
  bool truncated = false;

  while (i < len) {
    const size_t seq = sgDtcUtf8SeqLen((unsigned char)dst[i]);
    if (i + seq > limit) {
      truncated = true;
      break;
    }
    // Keep room for "..." only if more characters remain after this one.
    if (out + seq + 3 > limit && i + seq < len) {
      truncated = true;
      break;
    }
    memcpy(dst + out, dst + i, seq);
    out += seq;
    i += seq;
  }

  if (truncated) {
    if (out + 4 <= dstSize) {
      memcpy(dst + out, "...", 4);
    } else {
      dst[out] = '\0';
    }
  } else {
    dst[out] = '\0';
  }
}

template <size_t N>
inline const SgDtcDefinition* sgDtcLookupTable(const SgDtcDefinition (&table)[N], uint8_t m, uint8_t s) {
  for (size_t i = 0; i < N; ++i) {
    if (table[i].mainCode == m && table[i].subCode == s) return &table[i];
  }
  return nullptr;
}

inline SgDtcVehicleGroup sgDtcVehicleGroupForProfile(SgProfileId p) {
  switch (p) {
    case SG_PROFILE_LEAD125:
    case SG_PROFILE_GIORNO:
      return SG_DTC_GROUP_LEAD_GIORNO;
    case SG_PROFILE_PCX150:
    case SG_PROFILE_PCX160:
    case SG_PROFILE_CLICK160:
      return SG_DTC_GROUP_PCX_CLICK;
    case SG_PROFILE_WAVE110I:
    case SG_PROFILE_WAVE125I:
    case SG_PROFILE_SUPERCUB:
      return SG_DTC_GROUP_WAVE_CUB;
    default:
      return SG_DTC_GROUP_COMMON;
  }
}

inline const SgDtcDefinition* sgDtcLookup(uint8_t m, uint8_t s, SgProfileId p) {
  const SgDtcVehicleGroup g = sgDtcVehicleGroupForProfile(p);
  const SgDtcDefinition *d = nullptr;
  if (g == SG_DTC_GROUP_LEAD_GIORNO) d = sgDtcLookupTable(SG_DTC_LEAD_GIORNO_DB, m, s);
  else if (g == SG_DTC_GROUP_PCX_CLICK) d = sgDtcLookupTable(SG_DTC_PCX_CLICK_DB, m, s);
  else if (g == SG_DTC_GROUP_WAVE_CUB) d = sgDtcLookupTable(SG_DTC_WAVE_CUB_DB, m, s);
  if (d) return d;
  return sgDtcLookupTable(SG_DTC_COMMON_DB, m, s);
}

// ---- Page 3 line formatting ------------------------------------------------
// C2 sends each code as "P 01-01 UNKNOWN DTC" (past) / "C 01-01 ..." (current).
// Parse that pair and replace the placeholder with the table description.
// Unknown pairs are never guessed: the original line stays as-is.
inline bool sgDtcParseCodeLine(const char *line, uint8_t &mainCode, uint8_t &subCode, char &kind) {
  if (!line) return false;
  char k = 0;
  unsigned a = 0, b = 0;
  if (sscanf(line, " %c %u-%u", &k, &a, &b) != 3) return false;
  if ((k != 'P' && k != 'C') || a > 255U || b > 255U) return false;
  kind = k;
  mainCode = (uint8_t)a;
  subCode = (uint8_t)b;
  return true;
}

// "P 01-01 UNKNOWN DTC" -> "01-01 [ค้างจำ] เซนเซอร์แรงดันอากาศ MAP (แรงดันต่ำ)"
// Any parseable MAIN-SUB code uses the DB when present; unknown codes get a
// safe Thai unknown label. Output is UTF-8 truncated at a character boundary.
inline void sgDtcFormatLine(const char *src, char *dst, size_t dstSize, SgProfileId profile) {
  if (dst == nullptr || dstSize == 0) return;
  dst[0] = '\0';
  if (!src) return;

  uint8_t m = 0, s = 0;
  char kind = 0;
  if (!sgDtcParseCodeLine(src, m, s, kind)) {
    snprintf(dst, dstSize, "%s", src);
    return;
  }

  char full[256] = {0};
  const char *state = (kind == 'P') ? "ค้างจำ" : "ปัจจุบัน";
  char prefix[64] = {0};
  snprintf(prefix, sizeof(prefix), "%02u-%02u [%s] ", (unsigned)m, (unsigned)s, state);

  const SgDtcDefinition *d = sgDtcLookup(m, s, profile);
  if (d != nullptr) {
    snprintf(full, sizeof(full), "%s%s (%s)", prefix, d->sensorTH, d->faultTH);
  } else {
    snprintf(full, sizeof(full), "%sรหัสไม่ทราบชนิด", prefix);
  }

  sgDtcTruncateUtf8(full, dstSize);
  strncpy(dst, full, dstSize - 1);
  dst[dstSize - 1] = '\0';
}