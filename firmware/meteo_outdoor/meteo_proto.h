// ============================================================================
//  meteo_proto.h - формат пакетів між зовнішнім і внутрішнім блоками
//
//  Файл ОДНАКОВИЙ у скетчах meteo_indoor і meteo_outdoor.
//
//  Один обмін на кожне пробудження зовнішнього блоку:
//    зовнішній --- MpReading (ESP-NOW, усім) ---> внутрішній
//    зовнішній <-- MpReply (ESP-NOW, відправнику) --- внутрішній
//  У відповіді - інтервал вимірювань і, можливо, команда.
//  Якщо відповіді немає, зовнішній блок просто спробує наступного разу.
// ============================================================================
#pragma once
#include <stdint.h>

#define MP_MAGIC     0x4D54   // "MT": пакети з іншим числом - чужі, їх пропускаємо
#define MP_VERSION   1

// Тип пакета
enum MpType : uint8_t {
  MP_READING = 1,             // зовнішній -> внутрішній
  MP_REPLY   = 2,             // внутрішній -> зовнішній
};

// Команда у відповіді
enum MpCommand : uint8_t {
  MP_CMD_NONE     = 0,
  MP_CMD_MEASURE  = 1,        // виміряти ще раз через arg секунд
};

// Біти поля flags
enum MpFlags : uint8_t {
  MP_F_SENSOR_OK  = 1 << 0,   // BME280 відповів, температура/вологість/тиск правильні
  MP_F_COLD_BOOT  = 1 << 1,   // перший пакет після вставлення батарей або перезапуску
};

// Лише цілі числа фіксованого розміру, без float: обидва чипи
// розкладають структуру в пам'яті однаково, байт у байт.
// packed = без пропусків між полями.
struct __attribute__((packed)) MpReading {
  uint16_t magic;             // MP_MAGIC
  uint8_t  type;              // MP_READING
  uint8_t  version;           // MP_VERSION
  uint16_t seq;               // номер пакета, щоразу +1
  int16_t  tempCenti;         // температура, 0.01 °C  (2034 = 20.34 °C)
  uint16_t humCenti;          // вологість,   0.01 %
  uint32_t pressPa;           // тиск,        Па       (101325 = 1013.25 гПа)
  uint16_t vccMv;             // батареї,     мВ
  uint16_t intervalS;         // інтервал, з яким блок працює зараз, с
  uint8_t  flags;             // MpFlags
  uint8_t  attempt;           // 1 = перша спроба, 2.. = повтори
};

struct __attribute__((packed)) MpReply {
  uint16_t magic;             // MP_MAGIC
  uint8_t  type;              // MP_REPLY
  uint8_t  version;           // MP_VERSION
  uint16_t ackSeq;            // номер пакета, на який це відповідь
  uint16_t intervalS;         // який інтервал використовувати далі, с
  uint8_t  command;           // MpCommand
  uint8_t  reserved;          // не використовується
  uint16_t arg;               // аргумент команди
};
