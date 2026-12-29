#include <iostream>

#include "../../include/yuv.h"
#include "../../include/bmp.h"
#include "../../include/metrics.h"

struct args
{
  std::string firstInputFile = "";
  std::string secondInputFile = "";
  std::string format = "";
  std::string metric = "";
  int width = 0;
  int height = 0;
};

args parseArgs(int argc, char* argv[])
{
  args arguments;
  int i = 1;
  while (i < argc)
  {
    std::string arg = argv[i];
    if (arg == "--input1" && i + 1 < argc)
      arguments.firstInputFile = argv[++i];
    else if (arg == "--input2" && i + 1 < argc)
      arguments.secondInputFile = argv[++i];
    else if (arg == "--format" && i + 1 < argc)
      arguments.format = argv[++i];
    else if (arg == "--width" && i + 1 < argc)
      arguments.width = std::atoi(argv[++i]);
    else if (arg == "--height" && i + 1 < argc)
      arguments.height = std::atoi(argv[++i]);
    else if (arg == "--metric" && i + 1 < argc)
      arguments.metric = argv[++i];
    i++;
  }

  if (arguments.firstInputFile.empty())
    throw std::runtime_error("Missing first input file argument");
  if (arguments.secondInputFile.empty())
    throw std::runtime_error("Missing second input file argument");
  if (arguments.format != "yuv" && arguments.format != "bmp")
    throw std::runtime_error("Unsupported format argument");
  if (arguments.metric.empty())
    throw std::runtime_error("Missing metric argument");
  if (arguments.metric != "mse" && arguments.metric != "psnr")
    throw std::runtime_error("Unsupported metric argument");
  if (arguments.format.empty())
    throw std::runtime_error("Missing format argument");
  if (arguments.format == "yuv" && arguments.width <= 0)
    throw std::runtime_error("Missing or not correct width file argument");
  if (arguments.format == "yuv" && arguments.height <= 0)
    throw std::runtime_error("Missing or not correct height file argument");

  return arguments;
}

int main(int argc, char* argv[])
{
  try
  {
    args arguments = parseArgs(argc, argv);

    image firstImage, secondImage;
    if (arguments.format == "yuv")
    {
      firstImage = yuv::read(arguments.firstInputFile, arguments.width, arguments.height);
      secondImage = yuv::read(arguments.secondInputFile, arguments.width, arguments.height);
    }
    else
    {
      firstImage = bmp::read(arguments.firstInputFile);
      secondImage = bmp::read(arguments.secondInputFile);
    }

    double coincidence = 0;
    if (arguments.metric == "mse")
      coincidence = metrics::mse(firstImage, secondImage);
    else
      coincidence = metrics::psnr(firstImage, secondImage);

    std::cout << "Coincidence: " << coincidence << "\n";
  }
  catch (std::runtime_error& e)
  {
    std::cout << e.what() << "\n";
    return 1;
  }
  return 0;
}
