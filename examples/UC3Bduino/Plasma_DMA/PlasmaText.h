// MIT, UC3Bduino contributors. Bounded integer HUD formatting, no libc printf.
#ifndef UC3B_PLASMA_TEXT_H
#define UC3B_PLASMA_TEXT_H
#include <stdint.h>
class PlasmaText {
public:
  PlasmaText():used_(0) {data_[0]=0;}
  void reset() {used_=0;data_[0]=0;}
  void character(char c) {if (used_<sizeof(data_)-1) {data_[used_++]=c;data_[used_]=0;}}
  void text(const char *s) {while (*s && used_<sizeof(data_)-1) character(*s++);}
  void number(uint32_t v) {
    char digits[10];unsigned int n=0;
    do {digits[n++]=(char)('0'+v%10);v/=10;} while (v);
    while (n) character(digits[--n]);
  }
  void hundredths(uint32_t v) {number(v/100);character('.');character((char)('0'+v/10%10));character((char)('0'+v%10));}
  void milliseconds(uint32_t us) {number(us/1000);character('.');character((char)('0'+us/100%10));text("ms");}
  const char *get() const {return data_;}
private:
  char data_[64];unsigned int used_;
};
#endif
