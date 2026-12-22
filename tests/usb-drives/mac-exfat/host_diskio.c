/* FatFs disk layer over an image file (IMG), for testing usb_exfat.c on a Mac. Port 0 only. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "ff.h"
#include "diskio.h"

static FILE *img;
static uint64_t sectors;

DSTATUS disk_status(BYTE p) { return (p == 0 && img) ? STA_PROTECT : STA_NOINIT; }

DSTATUS disk_initialize(BYTE p)
{
   if (p)
      return STA_NOINIT | STA_NODISK;
   if (!img)
   {
      if (!(img = fopen(getenv("IMG"), "rb")))
         return STA_NOINIT | STA_NODISK;
      fseeko(img, 0, SEEK_END);
      sectors = (uint64_t)ftello(img) / 512;
   }
   return STA_PROTECT;
}

DRESULT disk_read(BYTE p, BYTE *b, LBA_t s, UINT c)
{
   if (p || !img || s + c > sectors)
      return RES_PARERR;
   fseeko(img, (off_t)s * 512, SEEK_SET);
   return fread(b, 512, c, img) == c ? RES_OK : RES_ERROR;
}

DRESULT disk_ioctl(BYTE p, BYTE cmd, void *b)
{
   (void)p;
   if (cmd == GET_SECTOR_SIZE) { *(WORD*)b = 512; return RES_OK; }
   if (cmd == GET_SECTOR_COUNT) { *(LBA_t*)b = sectors; return RES_OK; }
   if (cmd == GET_BLOCK_SIZE) { *(DWORD*)b = 1; return RES_OK; }
   return RES_OK;
}

void usb_exfat_disk_forget(int port) { (void)port; }
