#ifndef METRICS_H_
#define METRICS_H_

#include "image.h"

class metrics
{
public:
  static double mse(image &first, image &second);
  static double psnr(image &first, image &second);
};

#endif // METRICS_H_
