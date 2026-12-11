#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>

#define F(x) x
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define RAD_TO_DEG 57.29577951308232f
class String {};
inline uint32_t reloj = 10000;
inline uint32_t millis() { return reloj; }
inline void digitalWrite(int, int) {}
inline bool pinesPrueba[32] = {};
inline int digitalRead(int pin) { return pinesPrueba[pin]; }
inline void pinMode(int pin, int) { pinesPrueba[pin] = HIGH; }
template<class T> T constrain(T x, T lo, T hi) { return std::max(lo, std::min(x, hi)); }
struct SerialPrueba {
  std::string entrada;
  std::ostringstream salida;
  explicit operator bool() const { return true; }
  int available() { return entrada.size(); }
  int read() { char c = entrada.front(); entrada.erase(0, 1); return c; }
  template<class T> void print(T x) { salida << x; }
  template<class T> void print(T x, int) { salida << x; }
  void println() { salida << '\n'; }
  template<class T> void println(T x) { print(x); println(); }
  template<class T> void println(T x, int) { println(x); }
  template<class... T> void printf(const char* fmt, T... args) {
    char texto[512]; snprintf(texto, sizeof(texto), fmt, args...); salida << texto;
  }
};
inline SerialPrueba Serial;
