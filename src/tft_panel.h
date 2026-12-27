#pragma once
#include <TFT_eSPI.h>

class TFTPanel : public TFT_eSPI {
  public:
    using TFT_eSPI::TFT_eSPI;
    void setPanelSize(int16_t w, int16_t h) {
      _init_width = _width = w;
      _init_height = _height = h;
      resetViewport();
    }
};
