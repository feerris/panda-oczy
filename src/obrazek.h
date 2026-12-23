#pragma once
// Własny obrazek z MQTT: "#RRGGBB;CRC32;base64". Czysty C++, bez zależności od Arduino.
// Po base64 dane 240 wierszy: bajt N (liczba odcinków), potem N razy (poziom 0..15, długość);
// N = 0 oznacza: powtórz poprzedni wiersz tyle razy, ile mówi następny bajt.
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const int OBR_W = 240, OBR_H = 240;
static const size_t OBR_BYTES = OBR_W * OBR_H / 2;   // 4 bity na piksel (krycie koloru)

static inline int obrB64(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  return c == '+' ? 62 : c == '/' ? 63 : -1;
}

// Zwraca true tylko dla kompletnego i poprawnego obrazka. out musi mieć OBR_BYTES bajtów.
static bool obrazekDecode(const char* s, size_t len, uint8_t* out, uint32_t& rgb) {
  if (len < 18 || s[0] != '#' || s[7] != ';' || s[16] != ';') return false;
  char* end;
  rgb = strtoul(s + 1, &end, 16);
  if (end != s + 7) return false;
  uint32_t want = strtoul(s + 8, &end, 16);
  if (end != s + 16) return false;

  uint32_t crc = 0xFFFFFFFF, acc = 0;
  int bits = 0, y = 0, x = 0, runs = 0, level = 0;
  enum { ROW, REP, LEVEL, LENGTH } st = ROW;
  const int stride = OBR_W / 2;
  for (size_t i = 17; i < len && s[i] != '='; i++) {
    int v = obrB64(s[i]);
    if (v < 0) return false;
    acc = (acc << 6) | (uint32_t)v;
    bits += 6;
    if (bits < 8) continue;
    bits -= 8;
    uint8_t b = (acc >> bits) & 0xFF;
    crc ^= b;
    for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));

    switch (st) {
      case ROW:
        if (b == 0) { st = REP; break; }
        if (y >= OBR_H) return false;
        runs = b; x = 0; st = LEVEL;
        break;
      case REP:
        if (y == 0 || y + b > OBR_H) return false;
        for (int k = 0; k < b; k++, y++) memcpy(out + y * stride, out + (y - 1) * stride, stride);
        st = ROW;
        break;
      case LEVEL:
        if (b > 15) return false;
        level = b; st = LENGTH;
        break;
      case LENGTH:
        if (x + b > OBR_W) return false;
        for (int k = 0; k < b; k++, x++) {
          uint8_t& p = out[y * stride + x / 2];
          p = (x & 1) ? (uint8_t)((p & 0xF0) | level) : (uint8_t)((level << 4) | (p & 0x0F));
        }
        if (--runs) { st = LEVEL; break; }
        if (x != OBR_W) return false;
        y++; st = ROW;
        break;
    }
  }
  return st == ROW && y == OBR_H && (crc ^ 0xFFFFFFFF) == want;
}
