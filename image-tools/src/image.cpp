#include <algorithm>

#include "../include/image.h"

int image::getWidth()
{
  return width;
}

int image::getHeight()
{
  return height;
}

std::vector<uint8_t>& image::getData()
{
  return data;
}

void image::setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
  int ind = (y * width + x) * 3;
  data[ind] = r;
  data[ind + 1] = g;
  data[ind + 2] = b;
}

void image::getPixel(int x, int y, uint8_t& r, uint8_t& g, uint8_t& b)
{
  int ind = (y * width + x) * 3;
  r = data[ind];
  g = data[ind + 1];
  b = data[ind + 2];
}

void image::scaleRandom(int newWidth, int newHeight, float xr, float yr, image &resultImage)
{
  for (int y = 0; y < newHeight; y++)
    for (int x = 0; x < newWidth; x++)
    {
      float baseX = x * xr;
      float baseY = y * yr;
      uint8_t r, g, b;
      getPixel(baseX, baseY, r, g, b);
      resultImage.setPixel(x, y, r, g, b);
    }
}

void image::scaleAverage(int newWidth, int newHeight, float xr, float yr, image &resultImage)
{
  for (int y = 0; y < newHeight; y++)
    for (int x = 0; x < newWidth; x++)
    {
      float baseXstart = x * xr;
      float baseXend = (x + 1) * xr;
      float baseYstart = y * yr;
      float baseYend = (y + 1) * yr;
      float rSum = 0;
      float gSum = 0;
      float bSum = 0;
      int size = 0;

      for (int tmpY = baseYstart; tmpY < baseYend && tmpY < height; tmpY++)
        for (int tmpX = baseXstart; tmpX < baseXend && tmpX < width; tmpX++)
        {
          uint8_t r, g, b;
          getPixel(tmpX, tmpY, r, g, b);
          rSum += r;
          gSum += g;
          bSum += b;
          size++;
        }
      resultImage.setPixel(x, y, static_cast<uint8_t>(rSum / size), 
                                 static_cast<uint8_t>(gSum / size), 
                                 static_cast<uint8_t>(bSum / size));
    }
}

void image::scaleInterpolation(int newWidth, int newHeight, float xr, float yr, image &resultImage)
{
  for (int y = 0; y < newHeight; y++)
    for (int x = 0; x < newWidth; x++)
    {
      float baseX = x * xr;
      float baseY = y * yr;
      int x1 = static_cast<int>(baseX);
      int y1 = static_cast<int>(baseY);
      int x2 = (x1 < width - 1) ? x1 + 1 : x1;
      int y2 = (y1 < height - 1) ? y1 + 1 : y1;
      float dx = baseX - x1;
      float dy = baseY - y1;
      int id00 = (y1 * width + x1) * 3;
      int id01 = (y1 * width + x2) * 3;
      int id10 = (y2 * width + x1) * 3;
      int id11 = (y2 * width + x2) * 3;

      for (int c = 0; c < 3; c++)
      {
        float res = (1 - dx) * (1 - dy) * data[id00 + c] +
          dx * (1 - dy) * data[id01 + c] +
          (1 - dx) * dy * data[id10 + c] +
          dx * dy * data[id11 + c];
        resultImage.data[(y * newWidth + x) * 3 + c] = (uint8_t)std::clamp(res, 0.0f, 255.0f);
      }
    }
}

image image::scale(int newWidth, int newHeight, scaleType method)
{
  image result(newWidth, newHeight);
  float xr = static_cast<float>(width - 1) / (newWidth - 1);
  float yr = static_cast<float>(height - 1) / (newHeight - 1);

  if (method == scaleType::Random)
    scaleRandom(newWidth, newHeight, xr, yr, result);
  else if (method == scaleType::Average)
    scaleAverage(newWidth, newHeight, xr, yr, result);
  else if (method == scaleType::Interpolation)
    scaleInterpolation(newWidth, newHeight, xr, yr, result);

  return result;
}

void image::grayScale(int width, int height)
{
  for (int i = 0; i < width * height * 3; i += 3)
    data[i] = data[i + 1] = data[i + 2] = static_cast<uint8_t>(0.299f * data[i] + 0.587f * data[i + 1] + 0.114f * data[i + 2]);
}
