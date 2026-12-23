#include "avin_cairo_mime.h"

#include <stdlib.h>
#include <string.h>

cairo_status_t avin_cairo_surface_set_mime_copy(cairo_surface_t *surface, const char *mime_type,
                                                const unsigned char *data, unsigned long length) {
  /* Never a null pointer, which Cairo takes as "remove": data of no bytes is data. */
  unsigned char *copy = malloc(length > 0 ? length : 1);
  if (copy == NULL) return CAIRO_STATUS_NO_MEMORY;
  if (length > 0) memcpy(copy, data, length);
  cairo_status_t status = cairo_surface_set_mime_data(surface, mime_type, copy, length, free, copy);
  /* Cairo calls `free` only for data it took. */
  if (status != CAIRO_STATUS_SUCCESS) free(copy);
  return status;
}

cairo_status_t avin_cairo_surface_clear_mime(cairo_surface_t *surface, const char *mime_type) {
  return cairo_surface_set_mime_data(surface, mime_type, NULL, 0, NULL, NULL);
}
