/* Calls the import of old saves as RetroArch does: SAVEFILE CONTENT CORE */
#include <stdarg.h>
#include <stdio.h>

#include "retrorsx/import_saves.h"

void RARCH_LOG(const char *fmt, ...) { }

void RARCH_WARN(const char *fmt, ...)
{
   va_list ap;
   va_start(ap, fmt);
   vfprintf(stderr, fmt, ap);
   va_end(ap);
}

int main(int argc, char *argv[])
{
   if (argc != 4)
      return 2;
   retrorsx_import_saves(argv[1], argv[2], argv[3]);
   return 0;
}
