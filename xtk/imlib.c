#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cairo.h>

#include <assert.h>

#include <Imlib2.h>
#include <babl/babl.h>

#include "common.h"

const char* id(void)
{
  return "imlib";
}

xtk_info_t info = {.id = "imlib"};


cairo_surface_t *imlib_cairo_babl_convert(Imlib_Image img)
{
  babl_init();

  // Set the current image context
  imlib_context_set_image(img);

  // Retrieve original dimensions
  int width = imlib_image_get_width();
  int height = imlib_image_get_height();
  
  /* --------------------
     Use babl to convert to cairo ARGB32
     -------------------- */
  
  const Babl *src_format, *dst_format;
  cairo_format_t cairo_format;

  /* RGB with Tone Reponse Curve (aka gamma correction) from source */
  
  src_format = babl_format_new(babl_model("R'G'B'A"), babl_type("u8"),
			       babl_component("B'"),
			       babl_component("G'"),
			       babl_component("R'"),
			       babl_component("A"),
			       nullptr);


  /* Default to having alpha */
  
  cairo_format = CAIRO_FORMAT_ARGB32;
  dst_format = babl_format("cairo-ARGB32");
      
  cairo_surface_t *surface = cairo_image_surface_create(cairo_format, width, height);

  assert(surface);
  
  /*
  cairo_t *cr = cairo_create(surface);
  cairo_set_source_rgb(cr, 1.0, 0.0, 0.0);
  cairo_paint(cr);
  cairo_destroy(cr);
  */
  cairo_surface_flush(surface);

  const Babl *fish = babl_fish(src_format, dst_format); 

  assert(src_format);
  assert(dst_format);
  assert(fish);
  
  babl_process_rows(fish,
		    imlib_image_get_data_for_reading_only(),
		    width * 4,
		    cairo_image_surface_get_data(surface),
		    cairo_image_surface_get_stride(surface),
		    width,
		    height);
  babl_exit();
  cairo_surface_mark_dirty(surface);
  return surface;
}

/* ----------------------------------------------------------------------
--
-- xtk_create
--
---------------------------------------------------------------------- */

xtk_t* create(int w, int h, char *path)
{
  xtk_t *xtk = calloc(1, sizeof(xtk_t));
  xtk->width = w;
  xtk->height = h;

  Imlib_Image img = imlib_load_image(path);
  if (!img)
    {
      printf("Failed to load %s\n", path);
      return nullptr;
    }
  
  // Set the current image context
  imlib_context_set_image(img);

  // Retrieve original dimensions
  int width = imlib_image_get_width();
  int height = imlib_image_get_height();
  const char *fmt = imlib_image_format();
  printf("Original size: %d × %d [%s]\n", width, height, fmt);

  cairo_surface_t *surface = imlib_cairo_babl_convert(img);
  xtk->width = cairo_image_surface_get_width(surface);
  xtk->height = cairo_image_surface_get_height(surface);
  xtk->source = surface;
  xtk->title = strdup(path);

  printf("imlib: %s [%d × %d]\n", path, xtk->width, xtk->height);

  return xtk;
}
