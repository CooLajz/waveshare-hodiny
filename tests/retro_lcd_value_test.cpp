#include "RetroLcdFormat.h"
#include <cassert>
#include <cstring>
void check(float value,unsigned places,unsigned decimals,const char *expected,bool extra=false) {
  char out[32];bool external=true;
  retroLcdFormatValue(out,sizeof(out),value,places,decimals,&external);
  assert(std::strcmp(out,expected)==0);assert(external==extra);
  char commaExpected[32];
  std::strcpy(commaExpected, expected);
  if (char *point = std::strchr(commaExpected, '.')) *point = ',';
  retroLcdFormatValue(out, sizeof(out), value, places, decimals, &external, ',');
  assert(std::strcmp(out, commaExpected) == 0 && external == extra);
}
int main() {
  assert(clockDecimalSeparator(DecimalSeparator::Automatic, false) == ',');
  assert(clockDecimalSeparator(DecimalSeparator::Automatic, true) == '.');
  for (bool english : {false, true}) {
    assert(clockDecimalSeparator(DecimalSeparator::Comma, english) == ',');
    assert(clockDecimalSeparator(DecimalSeparator::Dot, english) == '.');
  }
  char number[20];
  char *fraction = formatClockNumber(number, sizeof(number), -12.375f, 2, ',');
  assert(std::strcmp(number, "-12,38") == 0 && fraction == number + 3);
  assert(std::strcmp(fraction, ",38") == 0);
  assert(formatClockNumber(number, sizeof(number), 23.5f, 1, '.') == number + 2);
  assert(std::strcmp(number, "23.5") == 0);
  assert(!formatClockNumber(number, sizeof(number), 23.6f, 0, ','));
  assert(std::strcmp(number, "24") == 0);
  assert(!formatClockNumber(number, sizeof(number), NAN, 2, ','));
  assert(std::strcmp(number, "--") == 0);
  check(-.6f,2,1,"-0.6");check(-1,2,0,"-1");check(-1,2,1,"-1.0");
  check(-9.9f,2,1,"-9.9");check(-10,2,1,"10.0",true);check(-10,2,0,"10",true);
  check(-11,2,0,"11",true);check(-99,2,0,"99",true);
  check(-9.96f,2,1,"10.0",true);check(-99.96f,2,1,"--.-");
  check(-.04f,2,1," 0.0");check(-0.0f,2,1," 0.0");check(.6f,2,1," 0.6");
  check(-1,1,0,"1",true);check(-1,3,0," -1");check(-10,3,0,"-10");
  check(-1,4,2,"  -1.00");check(-100,4,0,"-100");check(-1000,4,0,"1000",true);
  check(NAN,2,1,"--.-");check(INFINITY,2,0,"--");
  char shortOut[3];bool external=true;retroLcdFormatValue(shortOut,sizeof(shortOut),-10,2,1,&external);
  assert(shortOut[0]=='\0' && !external);
}
