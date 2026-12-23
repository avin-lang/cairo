#ifndef AVIN_CAIRO_MIME_H
#define AVIN_CAIRO_MIME_H

#include <cairo.h>

/* Attaches a copy of the `length` bytes at `data` to `surface` as its data of type `mime_type`, in
   place of any it had. The copy is Cairo's to free: a document's surface goes on using it after the
   surface it was attached to is gone, so no caller can say when it is done with. */
cairo_status_t avin_cairo_surface_set_mime_copy(cairo_surface_t *surface, const char *mime_type,
                                                const unsigned char *data, unsigned long length);

/* Removes the data of type `mime_type` from `surface`, if it has any. */
cairo_status_t avin_cairo_surface_clear_mime(cairo_surface_t *surface, const char *mime_type);

#endif
