#pragma once
#include "smooth_fonts.h"

namespace Smooth {
static const Face &face(uint8_t size) {
  return size==48 ? dial : size==28 ? title : body;
}

static const Glyph &nextGlyph(const Face &font,const String &text,uint16_t &i) {
  uint16_t code=tft.decodeUTF8((uint8_t*)text.c_str(),&i,text.length()-i);
  if (code<font.first || code>font.last) code=font.first<=32 ? '?' : '.';
  return font.glyph[code-font.first];
}

// Interpolate separately in each RGB565 channel, including on selected buttons.
static uint16_t blend(uint16_t fg,uint16_t bg,int a) {
  int r=((fg>>11)*a+(bg>>11)*(15-a)+7)/15;
  int g=(((fg>>5)&63)*a+((bg>>5)&63)*(15-a)+7)/15;
  int b=((fg&31)*a+(bg&31)*(15-a)+7)/15;
  return (r<<11)|(g<<5)|b;
}
}

uint16_t tftTextWidth(const String &text,uint8_t size) {
  const auto &font=Smooth::face(size);
  uint16_t width=0;
  for (uint16_t i=0;i<text.length();) width+=Smooth::nextGlyph(font,text,i).advance;
  return width;
}

void tftPrint(int8_t offset,const String &text,int16_t x,int16_t y,int color,int bg,uint8_t size) {
  const auto &font=Smooth::face(size);
  if (offset==ACENTER) x-=tftTextWidth(text,size)/2;
  uint16_t palette[16];
  for (int a=0;a<16;a++) palette[a]=Smooth::blend(color,bg,a);
  static uint16_t pixels[1024]; // Maximum glyph area checked at generation time.
  for (uint16_t i=0;i<text.length();) {
    const auto &g=Smooth::nextGlyph(font,text,i);
    const auto *alpha=font.alpha+g.offset;
    for (int j=0;j<g.width*g.height;j++) {
      uint8_t pair=alpha[j/2];
      pixels[j]=palette[(j&1) ? pair&15 : pair>>4];
    }
    if (g.height && g.width)
      tft.pushImage(x+g.left,y+font.baseline+g.top,g.width,g.height,pixels);
    x+=g.advance;
  }
}
