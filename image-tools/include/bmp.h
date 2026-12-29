#ifndef BMP_H_
#define BMP_H_

#include <string>

#include "image.h"

class bmp
{
private:
#pragma pack(push, 1)
  typedef struct
  {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
  } BITMAPFILEHEADER;

  typedef struct
  {
    uint32_t biSize;
    int biWidth;
    int biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    uint32_t biXPelsPerMeter;
    uint32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
  } BITMAPINFO;
#pragma pack(pop)

public:
  static image read(const std::string& fileName);
  static void create(const std::string& fileName, image& image);
};

#endif // BMP_H_
