#ifndef _IMAGE_H_
#define _IMAGE_H_
#ifdef ESP32
  #include <pgmspace.h>
#else
  #include <avr/pgmspace.h>
#endif
extern const unsigned char gImage_70X70[] PROGMEM;


#endif

