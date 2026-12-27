/* Calls the reset of the DOS core's old options as RetroArch does, and saves an options file as RetroArch does:
 *   reset CORE FILE | save FILE KEY=VALUE... | get FILE KEY
 * and the copy of a core's default controls: remap ROOT REMAPS CORE */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <file/config_file.h>

#include "retrorsx/default_remap.h"
#include "retrorsx/dos_options.h"

void RARCH_LOG(const char *fmt, ...)
{
   va_list ap;
   va_start(ap, fmt);
   vfprintf(stdout, fmt, ap);
   va_end(ap);
}

void RARCH_WARN(const char *fmt, ...)
{
   va_list ap;
   va_start(ap, fmt);
   vfprintf(stderr, fmt, ap);
   va_end(ap);
}

int main(int argc, char *argv[])
{
   if (argc == 4 && !strcmp(argv[1], "reset"))
      retrorsx_dos_options(argv[2], argv[3]);
   else if (argc == 5 && !strcmp(argv[1], "remap"))
      retrorsx_default_remap(argv[2], argv[3], argv[4]);
   else if (argc >= 3 && !strcmp(argv[1], "save"))
   {
      /* runloop.c, when a core closes: the file as it is, then every option of the core */
      int i;
      config_file_t *conf = config_file_new_from_path_to_string(argv[2]);
      if (!conf && !(conf = config_file_new_alloc()))
         return 1;
      for (i = 3; i < argc; i++)
      {
         char *value = strchr(argv[i], '=');
         if (!value)
            return 2;
         *value = '\0';
         config_set_string(conf, argv[i], value + 1);
      }
      if (!config_file_write(conf, argv[2], true))
         return 1;
      config_file_free(conf);
   }
   else if (argc == 4 && !strcmp(argv[1], "get"))
   {
      config_file_t *conf             = config_file_new_from_path_to_string(argv[2]);
      struct config_entry_list *entry = conf ? config_get_entry(conf, argv[3]) : NULL;
      if (!entry || !entry->value)
         return 1;
      puts(entry->value);
      config_file_free(conf);
   }
   else
      return 2;
   return 0;
}
