/* macOS has no <malloc.h> and no memalign */
#include <stdlib.h>
#define memalign(align, size) aligned_alloc(align, ((size_t)(size) + (align) - 1) / (align) * (align))
