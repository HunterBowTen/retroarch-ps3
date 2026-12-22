/* Tests usb_exfat.c (RetroRSX's exFAT side) with FatFs on an exFAT image made by macOS. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "usb_exfat.h"

static int fails;
#define CHECK(c, ...) do { int ok_ = (c); printf(ok_ ? "ok: " : "FAIL: "); if (!ok_) fails++; printf(__VA_ARGS__); printf("\n"); } while (0)

static void list(const char *p)
{
   char n[800];
   struct usb_exfat_info i;
   void *d = usb_exfat_opendir(0, p);
   printf("dir %s:\n", p);
   if (!d) { printf("  (cannot open)\n"); fails++; return; }
   while (usb_exfat_readdir(d, n, sizeof n, &i) > 0)
      printf("  %s%s %llu\n", n, i.dir ? "/" : "", (unsigned long long)i.size);
   usb_exfat_closedir(d);
}

int main(void)
{
   char label[64];
   struct usb_exfat_info i;
   const char *big = "/ROMS/psx/Long Name \xc3\x9cn\xc3\xaf" "code Game/game.bin";
   const long size = 40000000;

   CHECK(!usb_exfat_mount(1, label, sizeof label), "a port with no drive is not mounted");
   CHECK(usb_exfat_mount(0, label, sizeof label), "mounted, label \"%s\"", label);
   CHECK(!strcmp(label, "RRSXTEST"), "label is RRSXTEST");
   CHECK(usb_exfat_stat(0, "", &i) && i.dir, "root \"\" is a directory");
   CHECK(usb_exfat_stat(0, "/", &i) && i.dir, "root \"/\" is a directory");
   CHECK(usb_exfat_stat(0, "/ROMS/", &i) && i.dir, "a directory with a trailing slash");
   CHECK(!usb_exfat_stat(0, "/nope", &i), "a missing path");
   CHECK(usb_exfat_stat(0, big, &i) && !i.dir && i.size == (unsigned long)size,
         "UTF-8 name: size %llu, mtime %ld", (unsigned long long)i.size, (long)i.mtime);
   list("/");
   list("/ROMS");
   list("/ROMS/psx/");
   {
      FILE *ref = fopen("src/game.bin", "rb"); /* run.sh runs it in its work folder */
      char *a = malloc(size), *b = malloc(size);
      long got;
      void *f = usb_exfat_open(0, big);
      CHECK(ref && fread(a, 1, size, ref) == (size_t)size, "reference file read");
      CHECK(f != NULL, "open the UTF-8 file");
      CHECK(usb_exfat_size(f) == (unsigned long)size, "size");
      got = usb_exfat_read(f, b, size);
      CHECK(got == size && !memcmp(a, b, size), "whole read matches (%ld bytes)", got);
      CHECK(usb_exfat_read(f, b, 10) == 0, "a read at the end gives 0");
      CHECK(usb_exfat_seek(f, -100, SEEK_END) == size - 100, "seek from the end");
      CHECK(usb_exfat_read(f, b, 1000) == 100 && !memcmp(b, a + size - 100, 100), "the tail");
      CHECK(usb_exfat_seek(f, 12345, SEEK_SET) == 12345, "SEEK_SET");
      CHECK(usb_exfat_seek(f, 10, SEEK_CUR) == 12355, "SEEK_CUR");
      CHECK(usb_exfat_read(f, b, 7) == 7 && !memcmp(b, a + 12355, 7), "a read after seeking");
      CHECK(usb_exfat_seek(f, 1, SEEK_END) == -1, "a seek past the end is refused");
      CHECK(usb_exfat_seek(f, -1, SEEK_SET) == -1, "a negative seek is refused");
      usb_exfat_close(f);
      free(a);
      free(b);
      fclose(ref);
   }
   CHECK(usb_exfat_open(0, "/ROMS/nes/missing.nes") == NULL, "opening a missing file fails");
   CHECK(usb_exfat_open(0, "/ROMS/nes/test.nes") != NULL, "a small file opens");
   usb_exfat_unmount(0);
   CHECK(!usb_exfat_stat(0, "/ROMS", &i), "nothing after unmounting");
   printf("%d failure(s)\n", fails);
   return fails != 0;
}
