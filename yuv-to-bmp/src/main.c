#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(push, 1)
typedef struct
{
  unsigned short bfType;
  unsigned int bfSize;
  unsigned short bfReserved1;
  unsigned short bfReserved2;
  unsigned int bfOffBits;
} BITMAPFILEHEADER;

typedef struct
{
  unsigned int biSize;
  int biWidth;
  int biHeight;
  unsigned short biPlanes;
  unsigned short biBitCount;
  unsigned int biCompression;
  unsigned int biSizeImage;
  unsigned int biXPelsPerMeter;
  unsigned int biYPelsPerMeter;
  unsigned int biClrUsed;
  unsigned int biClrImportant;
} BITMAPINFO;

typedef struct
{
  char *inputFile;
  char *outputFile;
  int width;
  int height;
  int upCoeff;
  int downCoeff;
  int grayScale;
} args;
#pragma pack(pop)
 
int readYUV(char *fileName, int width, int height, unsigned char **yBuf, unsigned char **uBuf, unsigned char **vBuf)
{
  FILE *file = fopen(fileName, "rb");
  if (file == NULL)
  {
    perror("Can`t open YUV file");
    return 0;
  }

  int ySize = width * height;
  int uvSize = width / 2 * height / 2;
  *yBuf = malloc(ySize);
  *uBuf = malloc(uvSize);
  *vBuf = malloc(uvSize);
  if (*yBuf == NULL || *uBuf == NULL || *vBuf == NULL)
  {
    perror("Can`t allocate memory for Buf");
    free(*yBuf);
    free(*uBuf);
    free(*vBuf);
    fclose(file);
    return 0;
  }

  if (fread(*yBuf, 1, ySize, file) != (size_t)ySize || fread(*uBuf, 1, uvSize, file) != (size_t)uvSize ||
      fread(*vBuf, 1, uvSize, file) != (size_t)uvSize)
  {
    perror("Can`t read Buf");
    free(*yBuf);
    free(*uBuf);
    free(*vBuf);
    fclose(file);
    return 0;
  }

  fclose(file);

  return 1;
}

unsigned char clamp(float x)
{
  if (x < 0)
    return 0;
  if (x > 255)
    return 255;
  return (unsigned char)x;
}

void convertPixelToRGB(int y, int u, int v, unsigned char *r, unsigned char *g, unsigned char *b)
{
  float kr = 0.299f;
  float kb = 0.114f;
  u -= 128;
  v -= 128;

  float rf = y + 2 * v * (1 - kr);
  float gf = y - (2 * kr * v * (1 - kr) + 2 * kb * u * (1 - kb)) / (1 - kr - kb);
  float bf = y + 2 * u * (1 - kb);

  *r = clamp(rf);
  *g = clamp(gf);
  *b = clamp(bf);
}

unsigned char * convertYUVtoRGB(unsigned char *yBuf, unsigned char *uBuf, unsigned char *vBuf, int width, int height)
{
  unsigned char *rgb = malloc(width * height * 3);
  if (rgb == NULL)
  {
    perror("Can`t allocate memory for rgb");
    return NULL;
  }

  for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++)
    {
      int ind = (y * width + x) * 3;
      unsigned char r, g, b;
      int yInd = ind / 3;
      int uvInd = y / 2 * width / 2 + x / 2;
      convertPixelToRGB(yBuf[yInd], uBuf[uvInd], vBuf[uvInd], &r, &g, &b);
      rgb[ind] = r;
      rgb[ind + 1] = g;
      rgb[ind + 2] = b;
    }
  
  return rgb;
}

int createBMP(char *fileName, unsigned char *rgb, int width, int height)
{
  int realWidth = (width * 3 + 3) & ~3;
  int bitmapSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFO);
  int pixelsSize = realWidth * height;

  BITMAPFILEHEADER header = {0};
  BITMAPINFO info = {0};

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

  FILE *file = fopen(fileName, "wb");
  if (file == NULL)
  {
    perror("Can`t open BMP file");
    return 0;
  }

  if (fwrite(&header, sizeof(BITMAPFILEHEADER), 1, file) != 1 || fwrite(&info, sizeof(BITMAPINFO), 1, file) != 1)
  {
    perror("Can`t write header info to BMP file");
    fclose(file);
    return 0;
  }

  for (int y = 0; y < height; y++)
  {
    unsigned char *row = malloc(realWidth);
    if (row == NULL)
    {
      perror("Can`t allocate memory to row in BMP file");
      fclose(file);
      return 0;
    }

    for (int x = 0; x < width; x++)
    {
      int rgbInd = (y * width + x) * 3;
      row[x * 3] = rgb[rgbInd + 2];
      row[x * 3 + 1] = rgb[rgbInd + 1];
      row[x * 3 + 2] = rgb[rgbInd];
    }
    for (int x = width * 3; x < realWidth; x++)
      row[x] = 0;

    if (fwrite(row, realWidth, 1, file) != 1)
    {
      perror("Can`t write row to BMP file");
      free(row);
      fclose(file);
      return 0;
    }
    free(row);
  }

  fclose(file);

  return 1;
}

int parseArgs(int argc, char *argv[], args *arguments)
{
  int i = 1;
  while (i < argc)
  {
    if (strcmp(argv[i], "--input") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No input argument");
        return 0;
      }
      arguments->inputFile = argv[++i];
    }
    else if (strcmp(argv[i], "--output") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No output argument");
        return 0;
      }
      arguments->outputFile = argv[++i];
    }
    else if (strcmp(argv[i], "--width") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No width argument");
        return 0;
      }
      arguments->width = atoi(argv[++i]);
      if (arguments->width <= 0)
      {
        printf("Incorrect width");
        return 0;
      }
    }
    else if (strcmp(argv[i], "--height") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No height argument");
        return 0;
      }
      arguments->height = atoi(argv[++i]);
      if (arguments->height <= 0)
      {
        printf("Incorrect height");
        return 0;
      }
    }
    else if (strcmp(argv[i], "--up-size") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No up-size argument");
        return 0;
      }
      arguments->upCoeff = atoi(argv[++i]);
      if (arguments->upCoeff <= 0)
      {
        printf("Incorrect up-size");
        return 0;
      }
    }
    else if (strcmp(argv[i], "--down-size") == 0)
    {
      if (i + 1 >= argc)
      {
        printf("No down-size argument");
        return 0;
      }
      arguments->downCoeff = atoi(argv[++i]);
      if (arguments->downCoeff <= 0)
      {
        printf("Incorrect down-size");
        return 0;
      }
    }
    else if (strcmp(argv[i], "--to-gray-scale") == 0)
      arguments->grayScale = 1;
    i++;
  }

  if (arguments->inputFile == NULL)
  {
    printf("Missing input file argument");
    return 0;
  }
  else if (arguments->outputFile == NULL)
  {
    printf("Missing output file argument");
    return 0;
  }
  else if (arguments->width == 0)
  {
    printf("Missing width file argument");
    return 0;
  }
  else if (arguments->height == 0)
  {
    printf("Missing height file argument");
    return 0;
  }

  return 1;
}

unsigned char * scale(unsigned char *rgb, int width, int height, int newWidth, int newHeight)
{
  unsigned char *result = malloc(newWidth * newHeight * 3);
  if (result == NULL)
  {
    perror("Can`t allocate memory to scale image");
    free(rgb);
    return NULL;
  }

  float xr = (float)(width - 1) / (newWidth - 1);
  float yr = (float)(height - 1) / (newHeight - 1);

  for (int y = 0; y < newHeight; y++)
    for (int x = 0; x < newWidth; x++)
    {
      float baseX = x * xr;
      float baseY = y * yr;
      int x1 = (int)baseX;
      int y1 = (int)baseY;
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
        float res = (1 - dx) * (1 - dy) * rgb[id00 + c] +
          dx * (1 - dy) * rgb[id01 + c] +
          (1 - dx) * dy * rgb[id10 + c] +
          dx * dy * rgb[id11 + c];
        result[(y * newWidth + x) * 3 + c] = (unsigned char)res;
      }
    }

  free(rgb);
  return result;
}

void grayScale(unsigned char *rgb, int width, int height)
{
  for (int i = 0; i < width * height * 3; i += 3)
    rgb[i] = rgb[i + 1] = rgb[i + 2] = (unsigned char)(0.299f * rgb[i] + 0.587f * rgb[i + 1] + 0.114f * rgb[i + 2]);
}

void freeBufs(unsigned char **yBuf, unsigned char **uBuf, unsigned char **vBuf)
{
  free(*yBuf);
  free(*uBuf);
  free(*vBuf);
}

int main(int argc, char *argv[])
{
  args arguments = { NULL, NULL, 0, 0, 1, 1, 0 };

  if (!parseArgs(argc, argv, &arguments))
    return 1;

  unsigned char *yBuf = NULL;
  unsigned char *uBuf = NULL;
  unsigned char *vBuf = NULL;
  if (!readYUV(arguments.inputFile, arguments.width, arguments.height, &yBuf, &uBuf, &vBuf))
    return 1;

  unsigned char *rgb = convertYUVtoRGB(yBuf, uBuf, vBuf, arguments.width, arguments.height);
  if (rgb == NULL)
  {
    freeBufs(&yBuf, &uBuf, &vBuf);
    return 1;
  }

  int newWidth = arguments.width * arguments.upCoeff / arguments.downCoeff;
  int newHeight = arguments.height * arguments.upCoeff / arguments.downCoeff;
  unsigned char *resultRGB;
  if (newWidth != arguments.width || newHeight != arguments.height)
    resultRGB = scale(rgb, arguments.width, arguments.height, newWidth, newHeight);
  else
    resultRGB = rgb;
  if (resultRGB == NULL)
  {
    freeBufs(&yBuf, &uBuf, &vBuf);
    return 1;
  }
  if (arguments.grayScale)
    grayScale(resultRGB, newWidth, newHeight);

  int createdFlag = createBMP(arguments.outputFile, resultRGB, newWidth, newHeight);

  freeBufs(&yBuf, &uBuf, &vBuf);
  free(resultRGB);

  if (!createdFlag)
    return 1;
  return 0;
}
