LDLIBS_SCALE	= $(shell pkg-config --libs gtk+-3.0 gdk-3.0 gegl-0.4)
CFLAGS		= $(shell pkg-config --cflags gtk+-3.0 gdk-3.0 gegl-0.4)
CXX		= g++ -std=c++20

ALL: scale gdkscale pixbuf2cairo draw imlib_scale pcre2_split jxl-check

jxl-check	: jxl-check.o
	$(CC) -std=c17 -Wall $(shell pkg-config --cflags --libs gdk-pixbuf-2.0) $< -o $@


pcre2_split	: pcre2_split.o
	$(CC) $< -lpcre2-8 -o $@

pcre2_split.o	: pcre2_split.c
	$(CC) -g -std=c23 -Wall -c $< -o $@

pixbuf2cairo: pixbuf2cairo.c
	$(CC) -std=c17 -Wall `pkg-config --cflags --libs gdk-pixbuf-2.0 cairo babl-0.1` $< -o $@

scale	: scale.o
	$(CXX) $(LDFLAGS) $^ -rdynamic $(LDLIBS_SCALE) -o $@

scale.o : scale.cc
	$(CXX) $(CXXFLAGS) $(CFLAGS)  -c $< -o $@

gdkscale : gdkscale.o
	$(CC) $(CFLAGS) $(LDLIBS_SCALE) $< -o $@

gdkscale.o : gdkscale.c
	$(CC) $(CFLAGS) $(CFLAGS_SCALE)  -c $< -o $@

draw	: pixbuf_cairo_pango.o
	$(CC) $(CFLAGS) $< `pkg-config --libs gtk+-3.0` -o $@

pixbuf_cairo_pango.o: pixbuf_cairo_pango.c
	$(CC) $(CFLAGS) -c $^ -o $@

imlib_scale: path_split.o imlib_scale.o
	$(CC) $^ -lImlib2 $(shell pkg-config --libs cairo babl-0.1) -o $@

imlib_scale.o: imlib_scale.c
	$(CC) $(shell pkg-config --cflags cairo babl-0.1) -c $< -o $@

clean:
	rm -f $(ALL) *.o *~
