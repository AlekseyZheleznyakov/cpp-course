#include <fstream>

#include "../include/bmp.h"

image bmp::read(const std::string& fileName)
{
  std::ifstream file(fileName, std::ios::binary);
  if (!file)
    throw std::runtime_error("Can`t open file");

  BITMAPFILEHEADER header;
  file.read(reinterpret_cast<char*>(&header), sizeof(BITMAPFILEHEADER));
  BITMAPINFO info;
  file.read(reinterpret_cast<char*>(&info), sizeof(BITMAPINFO));

  file.seekg(header.bfOffBits, std::ios::beg);
  int width = info.biWidth;
  int height = std::abs(info.biHeight);
  image result(width, height);

  int rowSize = (width * 3 + 3) & ~3;
  std::vector<uint8_t> row(rowSize, 0);
  for (int y = 0; y < height; y++)
  {
    file.read((char*)(row.data()), rowSize);
    if (!file)
      throw std::runtime_error("Can`t read file");
    for (int x = 0; x < width; x++)
    {
      uint8_t b = row[x * 3];
      uint8_t g = row[x * 3 + 1];
      uint8_t r = row[x * 3 + 2];
      if (info.biHeight >= 0)
        result.setPixel(x, y, r, g, b);
      else
        result.setPixel(x, height - y - 1, r, g, b);
    }
  }

  return result;
}

void bmp::create(const std::string &fileName, image & image)
{
  int width = image.getWidth();
  int height = image.getHeight();
  int realWidth = (width * 3 + 3) & ~3;
  int bitmapSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFO);
  int pixelsSize = realWidth * height;

  BITMAPFILEHEADER header = {};
  BITMAPINFO info = {};

  header.bfType = 0x4D42;
  header.bfSize = bitmapSize + pixelsSize;
  header.bfReserved1 = 0;
  header.bfReserved2 = 0;
  header.bfOffBits = bitmapSize;

  info.biSize = sizeof(BITMAPINFO);
  info.biWidth = width;
  info.biHeight = -height;
  info.biPlanes = 1;
  info.biBitCount = 24;
  info.biCompression = 0;
  info.biSizeImage = pixelsSize;
  info.biXPelsPerMeter = 0;
  info.biYPelsPerMeter = 0;
  info.biClrUsed = 0;
  info.biClrImportant = 0;

  std::ofstream file(fileName, std::ios::binary);
  if (!file)
    throw std::runtime_error("Can`t open file");

  file.write(reinterpret_cast<char*>(&header), sizeof(BITMAPFILEHEADER));
  file.write(reinterpret_cast<char*>(&info), sizeof(BITMAPINFO));

  std::vector<uint8_t> row(realWidth, 0);
  for (int y = 0; y < height; y++)
  {
    for (int x = 0; x < width; x++)
    {
      uint8_t r, g, b;
      image.getPixel(x, y, r, g, b);
      row[x * 3] = b;
      row[x * 3 + 1] = g;
      row[x * 3 + 2] = r;
    }
    file.write(reinterpret_cast<char*>(row.data()), realWidth);
    if (!file)
      throw std::runtime_error("Can`t open file");
  }
}
