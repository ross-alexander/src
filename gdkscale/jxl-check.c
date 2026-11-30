#include <gdk-pixbuf/gdk-pixbuf.h>

void check_jxl_writable()
{
  GSList *formats = gdk_pixbuf_get_formats();
  gboolean jxl_writable = FALSE;

  for (GSList *l = formats; l != NULL; l = l->next)
    {
      GdkPixbufFormat *format = (GdkPixbufFormat *)l->data;
      char *name = gdk_pixbuf_format_get_name(format);
      int writable = gdk_pixbuf_format_is_writable(format);

      printf("%s %d\n", name, writable);
      
        if (g_strcmp0(name, "jxl") == 0) {
            if (gdk_pixbuf_format_is_writable(format)) {
                jxl_writable = TRUE;
            }
            g_free(name);
            break;
        }
        g_free(name);
    }
    g_slist_free(formats);

    if (jxl_writable) {
        g_print("JPEG XL writing IS supported!\n");
    } else {
        g_print("JPEG XL is either not installed or read-only on this system.\n");
    }
}

int main()
{
  check_jxl_writable();
}
