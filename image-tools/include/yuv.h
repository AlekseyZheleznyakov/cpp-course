#ifndef YUV_H_
#define YUV_H_

#include <string>

#include "image.h"

class yuv
{
private:
  static void pixelToRgb(uint8_t y, uint8_t u, uint8_t v, uint8_t& r, uint8_t& g, uint8_t& b);
  static void pixelRgbToYuv(uint8_t r, uint8_t g, uint8_t b, uint8_t& y, uint8_t& u, uint8_t& v);
public:
  static image read(const std::string &fileName, int width, int height);
  static void create(const std::string &fileName, image &image);
};

#endif // YUV_H_
