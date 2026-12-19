/* 
 * Tux Racer 
 * Copyright (C) 1999-2001 Jasmin F. Patry
 * 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */

/* This code taken from Mesa 3Dfx demos by David Bucciarelli (tech.hmw@plus.it)
 */

#include "tuxracer.h"
#include "image.h"
#include <string.h>

#define IMAGIC      0x01da
#define IMAGIC_SWAP 0xda01

#define SWAP_SHORT_BYTES(x) ((((x) & 0xff) << 8) | (((x) & 0xff00) >> 8))
#define SWAP_LONG_BYTES(x) (((((x) & 0xff) << 24) | (((x) & 0xff00) << 8)) | \
((((x) & 0xff0000) >> 8) | (((x) & 0xff000000) >> 24)))

     typedef struct  
     {
       unsigned short imagic;
       unsigned short type;
       unsigned short dim;
       unsigned short sizeX, sizeY, sizeZ;
       unsigned long min, max;
       unsigned long wasteBytes;
       char name[80];
       unsigned long colorMap;
       FILE *file;
       unsigned char *tmp[5];
       unsigned int *rowStart;
       unsigned int *rowSize;
     } Image;


static Image *ImageOpen(char *fileName)
{
  Image *image;
  unsigned int *rowStart, *rowSize, ulTmp;
  size_t row_table_bytes;
  unsigned char color_map[4];
  int x, i;
  long file_size;
  unsigned long long table_end;

  image = (Image *)malloc(sizeof(Image));
  if (image == NULL) {
    fprintf(stderr, "Out of memory!\n");
    winsys_exit(-1);
  }
  memset(image, 0, sizeof(Image));
  if ((image->file = fopen(fileName, "rb")) == NULL) {
    free(image);
    return NULL;
  }
  if (fread(image, 1, 12, image->file) != 12) goto invalid;
  if (image->imagic == IMAGIC_SWAP) {
    image->type = SWAP_SHORT_BYTES(image->type);
    image->dim = SWAP_SHORT_BYTES(image->dim);
    image->sizeX = SWAP_SHORT_BYTES(image->sizeX);
    image->sizeY = SWAP_SHORT_BYTES(image->sizeY);
    image->sizeZ = SWAP_SHORT_BYTES(image->sizeZ);
  } else if (image->imagic != IMAGIC) goto invalid;

  /* Only 8-bit verbatim/RLE SGI images and 1..4 channels are supported. */
  if ((image->type != 0x0001 && image->type != 0x0101) ||
      image->dim < 1 || image->dim > 3 || !image->sizeX || !image->sizeY ||
      !image->sizeZ || image->sizeZ > 4) goto invalid;
  if (fseek(image->file, 0, SEEK_END) != 0 || (file_size = ftell(image->file)) < 512)
    goto invalid;
  /* Palette-mapped SGI data is not expanded by this direct-color decoder. */
  if (fseek(image->file, 104, SEEK_SET) != 0 ||
      fread(color_map, 1, sizeof(color_map), image->file) != sizeof(color_map) ||
      color_map[0] || color_map[1] || color_map[2] || color_map[3]) goto invalid;
  if (image->type == 0x0001 &&
      512ULL + (unsigned long long)image->sizeX * image->sizeY * image->sizeZ >
      (unsigned long long)file_size) goto invalid;

  if (image->type == 0x0101) {
    row_table_bytes = (size_t)image->sizeY * image->sizeZ * sizeof(unsigned int);
    table_end = 512ULL + 2ULL * row_table_bytes;
    /* Validate the complete offset/length tables before allocating scanlines. */
    if (table_end > (unsigned long long)file_size) goto invalid;
    image->rowStart = (unsigned int *)malloc(row_table_bytes);
    image->rowSize = (unsigned int *)malloc(row_table_bytes);
    if (image->rowStart == NULL || image->rowSize == NULL) {
      fprintf(stderr, "Out of memory!\n");
      winsys_exit(-1);
    }
    if (fseek(image->file, 512, SEEK_SET) != 0 ||
        fread(image->rowStart, 1, row_table_bytes, image->file) != row_table_bytes ||
        fread(image->rowSize, 1, row_table_bytes, image->file) != row_table_bytes)
      goto invalid;
    x = (int)(row_table_bytes / sizeof(unsigned int));
    rowStart = image->rowStart;
    rowSize = image->rowSize;
    for (i = 0; i < x; i++) {
      if (image->imagic == IMAGIC_SWAP) {
        ulTmp = rowStart[i]; rowStart[i] = SWAP_LONG_BYTES(ulTmp);
        ulTmp = rowSize[i]; rowSize[i] = SWAP_LONG_BYTES(ulTmp);
      }
      if (rowStart[i] < table_end || rowSize[i] == 0 ||
          rowSize[i] > (unsigned int)image->sizeX * 2u + 2u ||
          (unsigned long long)rowStart[i] + rowSize[i] > (unsigned long long)file_size)
        goto invalid;
    }
  }

  for (i = 0; i <= image->sizeZ; i++) {
    image->tmp[i] = (unsigned char *)malloc((size_t)image->sizeX * 256);
    if (image->tmp[i] == NULL) {
      fprintf(stderr, "Out of memory!\n");
      winsys_exit(-1);
    }
  }
  return image;
invalid:
  if (image->file) fclose(image->file);
  for (i = 0; i < 5; i++) free(image->tmp[i]);
  free(image->rowStart);
  free(image->rowSize);
  free(image);
  return NULL;
}

static void ImageClose( Image *image)
{
  int i;

  fclose(image->file);
  if ((image->type & 0xFF00) == 0x0100) {
    free(image->rowStart);
    free(image->rowSize);
  }
  for ( i = 0 ; i <= image->sizeZ ; i++ )
    free(image->tmp[i]);
  free(image);
}

/* Return failure for truncated or malformed RLE instead of reading outside
 * either the compressed row or its decoded destination. */
static int ImageGetRow(Image *image, unsigned char *buf, int y, int z)
{
  unsigned char *iPtr, *end, *oPtr;
  int count;
  if (image->type == 0x0101) {
    unsigned int row = y + z * image->sizeY;
    if (fseek(image->file, image->rowStart[row], SEEK_SET) != 0 ||
        fread(image->tmp[0], 1, image->rowSize[row], image->file) != image->rowSize[row])
      return 0;
    iPtr = image->tmp[0];
    end = iPtr + image->rowSize[row];
    oPtr = buf;
    while (iPtr < end) {
      unsigned char pixel = *iPtr++;
      count = (int)(pixel & 0x7F);
      if (!count) return oPtr == buf + image->sizeX;
      if (count > image->sizeX - (oPtr - buf)) return 0;
      if (pixel & 0x80) {
        if (end - iPtr < count) return 0;
        memcpy(oPtr, iPtr, count);
        iPtr += count; oPtr += count;
      } else {
        if (iPtr == end) return 0;
        memset(oPtr, *iPtr++, count);
        oPtr += count;
      }
    }
    return 0;
  }
  if (fseek(image->file, 512L + ((long)y * image->sizeX) +
            ((long)z * image->sizeX * image->sizeY), SEEK_SET) != 0) return 0;
  return fread(buf, 1, image->sizeX, image->file) == image->sizeX;
}

static int ImageGetRawData(Image *image, unsigned char *data)
{
  int i, j, k;
  int remain = (4 - ((image->sizeX * image->sizeZ) & 3)) & 3;
  for (i = 0; i < image->sizeY; i++) {
    for (k = 0; k < image->sizeZ; k++)
      if (!ImageGetRow(image, image->tmp[k+1], i, k)) return 0;
    for (j = 0; j < image->sizeX; j++)
      for (k = 1; k <= image->sizeZ; k++)
        *data++ = *(image->tmp[k] + j);
    data += remain;
  }
  return 1;
}

IMAGE *ImageLoad(char *fileName)
{
  Image *image;
  IMAGE *final;
  size_t sx;

  image = ImageOpen(fileName);

  if ( image == NULL ) {
      return NULL;
  }

  final = (IMAGE *)malloc(sizeof(IMAGE));
  if (final == NULL) 
    {
      fprintf(stderr, "Out of memory!\n");
      winsys_exit(-1);
    }
  final->imagic = image->imagic;
  final->type = image->type;
  final->dim = image->dim;
  final->sizeX = image->sizeX; 
  final->sizeY = image->sizeY;
  final->sizeZ = image->sizeZ;

  /* 
   * Round up so rows are long-word aligned 
   */
  sx = ( (image->sizeX) * (image->sizeZ) + 3) >> 2;

  final->data 
    = (unsigned char *)malloc(sx * (size_t)image->sizeY * sizeof(unsigned int));

  if (final->data == NULL) 
    {
      fprintf(stderr, "Out of memory!\n");
      winsys_exit(-1);
    }

  if (!ImageGetRawData(image, final->data)) {
    free(final->data);
    free(final);
    ImageClose(image);
    return NULL;
  }
  ImageClose(image);
  return final;
}
