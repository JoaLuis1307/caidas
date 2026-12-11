#pragma once
#define SWSERIAL_8N1 2

class SoftwareSerial {
  std::string entrada;
  uint32_t baud = 0;
  void responder(const char* cmd) {
    if (baud != modemBaud) return;
    const char* r = nullptr;
    if (!strcmp(cmd,"AT")) r = "+OK\r\n";
    else if (!strcmp(cmd,"AT+MODE=0") || !strcmp(cmd,"AT+ADDRESS=100") ||
             !strcmp(cmd,"AT+NETWORKID=6") || !strcmp(cmd,"AT+BAND=433000000") ||
             !strcmp(cmd,"AT+PARAMETER=9,7,1,12") || !strcmp(cmd,"AT+CPIN=12345678") ||
             !strcmp(cmd,"AT+CRFOP=0")) r = "+OK\r\n";
    else if (!strcmp(cmd,"AT+ADDRESS?")) r = "+ADDRESS=100\r\n";
    else if (!strcmp(cmd,"AT+NETWORKID?")) r = "+NETWORKID=6\r\n";
    else if (!strcmp(cmd,"AT+BAND?")) r = "+BAND=433000000\r\n";
    else if (!strcmp(cmd,"AT+PARAMETER?")) r = "+PARAMETER=9,7,1,12\r\n";
    else if (!strcmp(cmd,"AT+CPIN?")) r = "+CPIN=12345678\r\n";
    if (r) entrada += r;
  }
public:
  SoftwareSerial(int,int) {}
  void begin(uint32_t b,uint32_t,int,int,bool,int,int) {
    baud=b;
    if (b==modemBaud) entrada="+READY\r\n"; else entrada.clear();
  }
  void end() { baud=0; entrada.clear(); }
  int available() { return (int)entrada.size(); }
  int read() { int c=(unsigned char)entrada[0]; entrada.erase(0,1); return c; }
  bool overflow() { return false; }
  void print(const char* s) { std::string cmd(s); responder(cmd.c_str()); }
};
