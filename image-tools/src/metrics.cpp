#include <iostream>
#include <cmath>

#include "../include/metrics.h"

double metrics::mse(image& first, image& second)
{
  if (first.getWidth() != second.getWidth() || first.getHeight() != second.getHeight())
    throw std::runtime_error("Image size mismatch");

  const auto& firstData = first.getData();
  const auto& secondData = second.getData();
  double result = 0;
  for (size_t i = 0; i < firstData.size(); i++)
  {
    double diff = static_cast<double>(firstData[i]) - static_cast<double>(secondData[i]);
    result += diff * diff;
  }

  return result / firstData.size();
}

double metrics::psnr(image& first, image& second)
{
  double mseValue = mse(first, second);
  return 10 * std::log10(255 * 255 / mseValue);
}
