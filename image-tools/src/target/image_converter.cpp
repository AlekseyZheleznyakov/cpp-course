#include <iostream>

#include "../../include/yuv.h"
#include "../../include/bmp.h"

struct args
{
  std::string inputFile = "";
  std::string outputFile = "";
  std::string inputFormat = "";
  std::string outputFormat = "";
  scaleType typeOfScale = scaleType::Interpolation;
  int width = 0;
  int height = 0;
  int upCoeff = 1;
  int downCoeff = 1;
  bool grayScale = false;
};

args parseArgs(int argc, char* argv[])
{
  args arguments;
  int i = 1;
  while (i < argc)
  {
    std::string arg = argv[i];
    if (arg == "--input" && i + 1 < argc)
      arguments.inputFile = argv[++i];
    else if (arg == "--output" && i + 1 < argc)
      arguments.outputFile = argv[++i];
    else if (arg == "--input-format" && i + 1 < argc)
      arguments.inputFormat = argv[++i];
    else if (arg == "--output-format" && i + 1 < argc)
      arguments.outputFormat = argv[++i];
    else if (arg == "--width" && i + 1 < argc)
      arguments.width = std::atoi(argv[++i]);
    else if (arg == "--height" && i + 1 < argc)
      arguments.height = std::atoi(argv[++i]);
    else if (arg == "--up-size" && i + 1 < argc)
      arguments.upCoeff = std::atoi(argv[++i]);
    else if (arg == "--down-size" && i + 1 < argc)
      arguments.downCoeff = std::atoi(argv[++i]);
    else if (arg == "--to-gray-scale")
      arguments.grayScale = 1;
    else if (arg == "--scale-algorithm" && i + 1 < argc)
    {
      std::string type = argv[++i];
      if (type == "random")
        arguments.typeOfScale = scaleType::Random;
      else if (type == "average")
        arguments.typeOfScale = scaleType::Average;
      else
        arguments.typeOfScale = scaleType::Interpolation;
    }
    i++;
  }

  if (arguments.inputFile.empty())
    throw std::runtime_error("Missing input file argument");
  if (arguments.inputFormat != "yuv" && arguments.inputFormat != "bmp")
    throw std::runtime_error("Unsupported input format argument");
  if (arguments.outputFile.empty())
    throw std::runtime_error("Missing output file argument");
  if (arguments.outputFormat != "yuv" && arguments.outputFormat != "bmp")
    throw std::runtime_error("Unsupported output format argument");
  if (arguments.inputFormat.empty())
    throw std::runtime_error("Missing input format argument");
  if (arguments.outputFormat.empty())
    throw std::runtime_error("Missing output format argument");
  if (arguments.inputFormat == "yuv" && arguments.width <= 0)
    throw std::runtime_error("Missing or not correct width file argument");
  if (arguments.inputFormat == "yuv" && arguments.height <= 0)
    throw std::runtime_error("Missing or not correct height file argument");
  if (arguments.upCoeff == 0)
    throw std::runtime_error("Incorrect up-size argument");
  if (arguments.downCoeff == 0)
    throw std::runtime_error("Incorrect down-size argument");

  return arguments;
}

int main(int argc, char* argv[])
{
  try
  {
    args arguments = parseArgs(argc, argv);

    image inputImage;
    if (arguments.inputFormat == "yuv")
      inputImage = yuv::read(arguments.inputFile, arguments.width, arguments.height);
    else
    {
      inputImage = bmp::read(arguments.inputFile);
      arguments.width = inputImage.getWidth();
      arguments.height = inputImage.getHeight();
    }

    int newWidth = arguments.width * arguments.upCoeff / arguments.downCoeff;
    int newHeight = arguments.height * arguments.upCoeff / arguments.downCoeff;
    if (newWidth != arguments.width || newHeight != arguments.height)
      inputImage = inputImage.scale(newWidth, newHeight, arguments.typeOfScale);
    if (arguments.grayScale)
      inputImage.grayScale(newWidth, newHeight);

    if (arguments.outputFormat == "yuv")
      yuv::create(arguments.outputFile, inputImage);
    else
      bmp::create(arguments.outputFile, inputImage);
  }
  catch (std::runtime_error &e)
  {
    std::cout << e.what() << "\n";
    return 1;
  }
  return 0;
}
