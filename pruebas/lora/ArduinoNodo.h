#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <sstream>
#include <iostream>

extern uint32_t reloj;
inline uint32_t millis() { return reloj; }
#define F(x) x
#ifndef NODO_ID
#define NODO_ID 1
#endif

class String {
  std::string v;
public:
  String(const char* s = "") : v(s) {}
  const char* c_str() const { return v.c_str(); }
  void trim() { auto a=v.find_first_not_of(" \t\r\n"); auto b=v.find_last_not_of(" \t\r\n"); v = a==std::string::npos ? "" : v.substr(a,b-a+1); }
  bool startsWith(const char* s) const { return v.rfind(s,0)==0; }
  bool equalsIgnoreCase(const char* s) const { std::string a=v,b=s; for(char& c:a)c=tolower(c); for(char& c:b)c=tolower(c); return a==b; }
  void replace(const char* a,const char* b) { size_t p=0; std::string aa=a,bb=b; while((p=v.find(aa,p))!=std::string::npos){v.replace(p,aa.size(),bb);p+=bb.size();} }
  bool operator==(const char* s) const { return v==s; }
  friend std::ostream& operator<<(std::ostream& o,const String& s) { return o<<s.v; }
};

struct SerialMock {
  template<class T> void print(const T& x) { texto << x; }
  template<class T> void println(const T& x) { texto << x << '\n'; }
  void println() { texto << '\n'; }
  template<class... T> void printf(const char* fmt,T... args) { char b[512]; snprintf(b,sizeof(b),fmt,args...); texto << b << '\n'; }
  std::ostringstream texto;
};
extern SerialMock Serial;

inline uint32_t modemBaud = 9600;
inline bool modificarBaudio = true;

class HardwareSerial {
  std::string entrada;
  uint32_t baud = 0;
  void responder(const char* cmd) {
    if (baud != modemBaud) return;
    if (!strcmp(cmd,"AT+ADDRESS?")) {
      entrada += "+ADDRESS=" + std::to_string(NODO_ID) + "\r\n";
      return;
    }
    const char* r = nullptr;
    if (!strcmp(cmd,"AT")) r = "+OK\r\n";
    else if (!strcmp(cmd,"AT+MODE=0") || cmd==std::string("AT+ADDRESS=")+std::to_string(NODO_ID) ||
             !strcmp(cmd,"AT+NETWORKID=6") || !strcmp(cmd,"AT+BAND=433000000") ||
             !strcmp(cmd,"AT+PARAMETER=9,7,1,12") || !strcmp(cmd,"AT+CPIN=12345678") ||
             !strcmp(cmd,"AT+CRFOP=0")) r = "+OK\r\n";
    else if (!strcmp(cmd,"AT+NETWORKID?")) r = "+NETWORKID=6\r\n";
    else if (!strcmp(cmd,"AT+BAND?")) r = "+BAND=433000000\r\n";
    else if (!strcmp(cmd,"AT+PARAMETER?")) r = "+PARAMETER=9,7,1,12\r\n";
    else if (!strcmp(cmd,"AT+CPIN?")) r = "+CPIN=12345678\r\n";
    else if (!strncmp(cmd,"AT+SEND=",8)) r = "+OK\r\n";
    if (r) entrada += r;
  }
public:
  explicit HardwareSerial(int) {}
  void setRxBufferSize(int) {}
  void setTxBufferSize(int) {}
  void begin(uint32_t b,int, int, int) {
    baud = b;
    if (b == modemBaud) entrada = "+READY\r\n"; // arranque del modulo
    else entrada.clear();
  }
  void end() { baud = 0; entrada.clear(); }
  int available() { return (int)entrada.size(); }
  int read() { int c = (unsigned char)entrada[0]; entrada.erase(0,1); return c; }
  size_t write(const uint8_t* d,size_t n) {
    std::string cmd((const char*)d,n);
    while (!cmd.empty() && (cmd.back()=='\r' || cmd.back()=='\n')) cmd.pop_back();
    responder(cmd.c_str());
    return n;
  }
  void print(const char* s) {
    std::string cmd(s);
    responder(cmd.c_str());
  }
};
