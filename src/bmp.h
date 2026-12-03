#ifndef BMP_H
#define BMP_H

bool write_bitmap(unsigned char *image, int height, int width, char *path);
unsigned char *createBitmapFileHeader(int height, int stride);
unsigned char *createBitmapInfoHeader(int height, int width);

#endif
