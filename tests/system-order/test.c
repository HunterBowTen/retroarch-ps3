/* Calls the menu's order of the systems as RetroArch does:
 *   sort DIR FILE...            the listing, sorted by name, in the menu's order
 *   move DIR FROM TO FILE...    the user moves the list at FROM to the place of the one at TO; then as sort
 *   label NAME                  the name the menu shows */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <retro_miscellaneous.h>
#include <compat/strl.h>
#include <file/file_path.h>
#include <lists/string_list.h>

#include "retrorsx/system_order.h"

static int print_sorted(const char *dir, int count, char *files[])
{
   int i;
   union string_list_elem_attr attr;
   struct string_list *list = string_list_new();

   attr.i = 0;
   for (i = 0; i < count; i++)
   {
      char path[PATH_MAX_LENGTH];
      fill_pathname_join(path, dir, files[i], sizeof(path));
      string_list_append(list, path, attr);
   }
   retrorsx_system_order_sort(list, dir);
   for (i = 0; i < (int)list->size; i++)
      puts(path_basename(list->elems[i].data));
   string_list_free(list);
   return 0;
}

int main(int argc, char *argv[])
{
   if (argc >= 3 && !strcmp(argv[1], "sort"))
      return print_sorted(argv[2], argc - 3, argv + 3);
   if (argc >= 5 && !strcmp(argv[1], "move"))
   {
      puts(retrorsx_system_order_move(argv[2], (const char *const*)(argv + 5), (size_t)(argc - 5),
            (size_t)atoi(argv[3]), (size_t)atoi(argv[4])) ? "saved" : "not saved");
      return 0;
   }
   if (argc == 3 && !strcmp(argv[1], "label"))
   {
      char name[32];
      strlcpy(name, argv[2], sizeof(name));
      retrorsx_system_label(name, sizeof(name));
      puts(name);
      return 0;
   }
   return 2;
}
