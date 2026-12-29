#ifndef IMAGE_H_
#define IMAGE_H_

#include <vector>
#include <cstdint>

enum class scaleType
{
  Random,
  Average,
  Interpolation
};

class image
{
private:
  int width;
  int height;
  std::vector<uint8_t> data;

  void scaleRandom(int newWidth, int newHeight, float xr, float yr, image &resultImage);
  void scaleAverage(int newWidth, int newHeight, float xr, float yr, image &resultImage);
  void scaleInterpolation(int newWidth, int newHeight, float xr, float yr, image &resultImage);

public:
  image() : width(0), height(0)
  {
  }

  image(int newWidth, int newHeight) : width(newWidth), height(newHeight), data(newWidth * newHeight * 3, 0)
  {
  }

  int getWidth();
  int getHeight();
  std::vector<uint8_t>& getData();
  void setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
  void getPixel(int x, int y, uint8_t &r, uint8_t &g, uint8_t &b);
  image scale(int newWidth, int newHeight, scaleType method = scaleType::Interpolation);
  void grayScale(int width, int height);
};

#endif // IMAGE_H_
