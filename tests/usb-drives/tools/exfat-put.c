// exfat-put VOLUME LOCAL /PATH/ON/VOLUME
// Puts a file on an exFAT file system image (made by mkfs.exfat, no partition table) through a writable build
// of FatFs, making its folders first: Linux has no tool that copies into exFAT without mounting. fsck.exfat
// checks the result (scripts/usb-drives-test.sh).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ff.h"
#include "diskio.h"

static FILE* image;

DSTATUS disk_status(BYTE pdrv) { return pdrv == 0 && image ? 0 : STA_NOINIT; }
DSTATUS disk_initialize(BYTE pdrv) { return disk_status(pdrv); }
DRESULT disk_read(BYTE pdrv, BYTE* buff, LBA_t sector, UINT count) {
    (void)pdrv;
    if (fseeko(image, (off_t)sector * 512, SEEK_SET) || fread(buff, 512, count, image) != count) return RES_ERROR;
    return RES_OK;
}
DRESULT disk_write(BYTE pdrv, const BYTE* buff, LBA_t sector, UINT count) {
    (void)pdrv;
    if (fseeko(image, (off_t)sector * 512, SEEK_SET) || fwrite(buff, 512, count, image) != count) return RES_ERROR;
    return RES_OK;
}
DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void* buff) {
    (void)pdrv;
    if (cmd == GET_SECTOR_SIZE) *(WORD*)buff = 512;
    else if (cmd == GET_SECTOR_COUNT) {
        fseeko(image, 0, SEEK_END);
        *(LBA_t*)buff = (LBA_t)(ftello(image) / 512);
    } else if (cmd == GET_BLOCK_SIZE) *(DWORD*)buff = 1;
    return RES_OK;
}

static void die(const char* what, FRESULT r) {
    fprintf(stderr, "exfat-put: %s: FatFs error %d\n", what, (int)r);
    exit(1);
}

int main(int argc, char** argv) {
    FATFS fs;
    FIL fil;
    FRESULT r;
    char path[4096], buf[65536];
    size_t n;
    FILE* in;
    if (argc != 4) {
        fprintf(stderr, "usage: exfat-put VOLUME LOCAL /PATH\n");
        return 2;
    }
    if (!(image = fopen(argv[1], "r+b")) || !(in = fopen(argv[2], "rb"))) {
        perror("exfat-put");
        return 1;
    }
    if ((r = f_mount(&fs, "0:", 1)) != FR_OK) die("mount", r);
    snprintf(path, sizeof(path), "0:%s", argv[3]);
    for (char* at = strchr(path + 3, '/'); at; at = strchr(at + 1, '/')) {
        *at = '\0';
        if ((r = f_mkdir(path)) != FR_OK && r != FR_EXIST) die(path, r);
        *at = '/';
    }
    if ((r = f_open(&fil, path, FA_WRITE | FA_CREATE_ALWAYS)) != FR_OK) die(path, r);
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        UINT put;
        if ((r = f_write(&fil, buf, (UINT)n, &put)) != FR_OK || put != n) die("write", r);
    }
    fclose(in);
    if ((r = f_close(&fil)) != FR_OK) die("close", r);
    f_mount(NULL, "0:", 0);
    fclose(image);
    return 0;
}
