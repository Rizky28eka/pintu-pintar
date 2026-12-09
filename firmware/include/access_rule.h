#pragma once
#include <stdint.h>

// Jendela waktu akses dalam menit sejak tengah malam (0-1439).
// Mengembalikan true bila `now_minute` berada di dalam [start, end).
// Jendela yang melewati tengah malam (start > end) ditangani.
inline bool within_window(uint16_t start_minute, uint16_t end_minute, uint16_t now_minute) {
  if (start_minute == end_minute) return false;
  if (start_minute < end_minute) return now_minute >= start_minute && now_minute < end_minute;
  return now_minute >= start_minute || now_minute < end_minute;
}
