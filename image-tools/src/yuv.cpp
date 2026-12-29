#include <algorithm>
#include <fstream>

#include "../include/yuv.h"

void yuv::pixelToRgb(uint8_t y, uint8_t u, uint8_t v, uint8_t& r, uint8_t& g, uint8_t& b)
{
  float kr = 0.299f;
  float kb = 0.114f;
  int Y = y;
  int U = u - 128;
  int V = v - 128;

  float rf = Y + 2 * V * (1 - kr);
  float gf = Y - (2 * kr * V * (1 - kr) + 2 * kb * U * (1 - kb)) / (1 - kr - kb);
  float bf = Y + 2 * U * (1 - kb);

  r = static_cast<uint8_t>(std::clamp(rf, 0.0f, 255.0f));
  g = static_cast<uint8_t>(std::clamp(gf, 0.0f, 255.0f));
  b = static_cast<uint8_t>(std::clamp(bf, 0.0f, 255.0f));
}

void yuv::pixelRgbToYuv(uint8_t r, uint8_t g, uint8_t b, uint8_t& y, uint8_t& u, uint8_t& v)
{
  float tmpY = 0.299 * r + 0.587 * g + 0.114 * b;
  float tmpU = -0.14713 * r - 0.28886 * g + 0.436 * b + 128.0f;
  float tmpV = 0.615 * r - 0.51499 * g - 0.10001 * b + 128.0f;

  y = static_cast<uint8_t>(std::clamp(tmpY, 0.0f, 255.0f));
  u = static_cast<uint8_t>(std::clamp(tmpU, 0.0f, 255.0f));
  v = static_cast<uint8_t>(std::clamp(tmpV, 0.0f, 255.0f));
}

image yuv::read(const std::string &fileName, int width, int height)
{
  std::ifstream file(fileName, std::ios::binary);
  if (!file)
    throw std::runtime_error("Can`t open file");

  int ySize = width * height;
  int uvSize = width / 2 * height / 2;
  std::vector<uint8_t> yBuf(ySize);
  std::vector<uint8_t> uBuf(uvSize);
  std::vector<uint8_t> vBuf(uvSize);

  file.read((char*)(yBuf.data()), ySize);
  file.read((char*)(uBuf.data()), uvSize);
  file.read((char*)(vBuf.data()), uvSize);
  if (!file)
    throw std::runtime_error("Can`t read file");

  image result(width, height);
  for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++)
    {
      uint8_t r, g, b;
      int yInd = y * width + x;
      int uvInd = y / 2 * width / 2 + x / 2;
      pixelToRgb(yBuf[yInd], uBuf[uvInd], vBuf[uvInd], r, g, b);
      result.setPixel(x, y, r, g, b);
    }

  return result;
}

void yuv::create(const std::string &fileName, image& image)
{
  int width = image.getWidth();
  int height = image.getHeight();

  std::ofstream file(fileName, std::ios::binary);
  if (!file)
    throw std::runtime_error("Can`t create file");

  int ySize = width * height;
  int uvSize = width / 2 * height / 2;
  std::vector<uint8_t> yBuf(ySize);
  std::vector<uint8_t> uBuf(uvSize);
  std::vector<uint8_t> vBuf(uvSize);

  for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++)
    {
      uint8_t r, g, b;
      image.getPixel(x, y, r, g, b);
      uint8_t Y, U, V;
      pixelRgbToYuv(r, g, b, Y, U, V);
      yBuf[y * width + x] = Y;
      if (x % 2 == 0 && y % 2 == 0)
      {
        int ind = y / 2 * width / 2 + x / 2;
        uBuf[ind] = U;
        vBuf[ind] = V;
      }
    }

  file.write((char*)(yBuf.data()), ySize);
  file.write((char*)(uBuf.data()), uvSize);
  file.write((char*)(vBuf.data()), uvSize);
  if (!file)
    throw std::runtime_error("Can`t write to file");
}
