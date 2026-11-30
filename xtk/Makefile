CFLAGS		= -Wall -std=c23 -g -D_GNU_SOURCE -fPIC -I.
CXXFLAGS	= -Wall -std=c++17 -g -D_GNU_SOURCE -fPIC -I.
LDFLAGS	=
PKG_CONFIG 	?= pkg-config

CFLAGS_CAIRO	= $(shell pkg-config --cflags cairo) 
CFLAGS_XAW	= $(shell pkg-config --cflags cairo-xlib xaw7)
CFLAGS_XLIB	= $(shell pkg-config --cflags cairo-xlib x11) 
CFLAGS_XCB	= $(shell pkg-config --cflags cairo-xcb xcb) 
CFLAGS_GDK	= $(shell pkg-config --cflags gdk-3.0) 
CFLAGS_GTK3	= $(shell pkg-config --cflags gtk+-3.0)
CFLAGS_GTK4	= $(shell pkg-config --cflags gtk4) 
CFLAGS_GEGL	= $(shell pkg-config --cflags gegl-0.4)
CFLAGS_BABL	= $(shell pkg-config --cflags babl-0.1)
CFLAGS_GLYCIN	= $(shell pkg-config --cflags glycin-2)
CFLAGS_IMLIB	= $(shell pkg-config --cflags imlib2)
CFLAGS_WAYLAND	= $(shell pkg-config --cflags wayland-client)

LDLIBS_CAIRO	= $(shell pkg-config --libs cairo)
LDLIBS_XAW	= $(shell pkg-config --libs xaw7)
LDLIBS_XCB	= $(shell pkg-config --libs xcb-aux xcb-atom xcb)
LDLIBS_GDK	= $(shell pkg-config --libs gdk-3.0)
LDLIBS_GTK3	= $(shell pkg-config --libs gtk+-3.0)
LDLIBS_GTK4	= $(shell pkg-config --libs gtk4) 
LDLIBS_GEGL     = $(shell pkg-config --libs gegl-0.4) 
LDLIBS_BABL     = $(shell pkg-config --libs babl-0.1) 
LDLIBS_GLYCIN	= $(shell pkg-config --libs glycin-2)
LDLIBS_IMLIB	= $(shell pkg-config --libs imlib2)
LDLIBS_WAYLAND	= $(shell pkg-config --libs xkbcommon wayland-client)

WAYLAND_PROTOCOLS_DIR	= $(shell $(PKG_CONFIG) wayland-protocols --variable=pkgdatadir)
WAYLAND_SCANNER		= $(shell $(PKG_CONFIG) --variable=wayland_scanner wayland-scanner)
XDG_SHELL_PROTOCOL	= $(WAYLAND_PROTOCOLS_DIR)/stable/xdg-shell/xdg-shell.xml

RENDER = render/gegl.so render/gdk.so render/cairo.so render/glycin.so render/imlib.so
DISPLAY = display/xcb.so display/xlib.so display/xaw.so display/gtk3.so display/gtk4.so display/wayland.so

ALL	= xtk $(RENDER) $(DISPLAY)

.suffix	: .so

%.so	: %.o
	$(CC) -shared $^ -o $@

all	: $(ALL)

xtk	: draw.o xtk.o
	$(CC) $(CFLAGS) $^ -rdynamic $(LDLIBS_CAIRO) -ldl -o $@

xtk.o	: xtk.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_XTK) -c $< -o $@

draw.o	: draw.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_CAIRO) -c $< -o $@

# Display libraries

xdg-shell-client.o: xdg-shell-client.c xdg-shell-client-protocol.h
	$(CC) $(CFLAGS) -g -o $@ -c $<

display/wayland.so	: xdg-shell-client.o wayland.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_WAYLAND) -o $@

wayland.o	: wayland.c common.h xdg-shell-client-protocol.h
	$(CC) $(CFLAGS) $(CFLAGS_CAIRO) $(CFLAGS_WAYLAND) -c $< -o $@


display/gtk2.so	: gtk2.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GTK2) -o $@

gtk2.o	: gtk2.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GTK2) -c $< -o $@

display/gtk3.so	: gtk3.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GTK3) -o $@

gtk3.o	: gtk3.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GTK3) -c $< -o $@

display/gtk4.so	: gtk4.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GTK4) -o $@

gtk4.o	: gtk4.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GTK4) -c $< -o $@

display/xaw.so	: visual.o xaw.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_XAW) -o $@

xaw.o	: xaw.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_XAW) -c $< -o $@

display/xlib.so	: visual.o xlib.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_XLIB) -o $@

xlib.o	: xlib.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_XLIB) -c $< -o $@

display/xcb.so	: xcb.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_XCB) -o $@

xcb.o	: xcb.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_XCB) -c $< -o $@

xm.so	: visual.o xm.o
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_XM) -o $@

xm.o	: xm.c
	$(CC) $(CFLAGS) $(CFLAGS_XM) -c $< -o $@

display/glx.so	: pbinfo.o pbutil.o glx.o | display
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GLX) -o $@

glx.o	: glx.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GLX) -c $< -o $@

visual.o	: visual.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_XLIB) -c $< -o $@

display:
	mkdir -p $@

# Render libraries

cairo.o: cairo.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_CAIRO) -c $< -o $@

render/cairo.so : cairo.o | render
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_CAIRO) -o $@

gdk.o : gdk.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GDK) $(CFLAGS_CAIRO) -c $< -o $@

render/gdk.so : gdk.o | render
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GDK) -o $@

gegl.o : gegl.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GEGL) $(CFLAGS_CAIRO) -c $< -o $@

render/gegl.so : gegl.o | render
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GEGL) $(LDLIBS_CAIRO) -o $@

glycin.o : glycin.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_GLYCIN) $(CFLAGS_BABL) $(CFLAGS_CAIRO) -c $< -o $@

render/glycin.so : glycin.o | render
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_GLYCIN) $(LDLIBS_BABL)  -o $@

imlib.o : imlib.c common.h
	$(CC) $(CFLAGS) $(CFLAGS_IMLIB) $(CFLAGS_BABL) $(CFLAGS_CAIRO) -c $< -o $@

render/imlib.so : imlib.o | render
	$(CC) $(LDFLAGS) $^ -shared $(LDLIBS_IMLIB) $(LDLIBS_BABL)  -o $@

render:
	mkdir -p $@

# --------------------
# Wayland bits
# --------------------

xdg-shell-client-protocol.h:
	$(WAYLAND_SCANNER) client-header $(XDG_SHELL_PROTOCOL) xdg-shell-client-protocol.h

xdg-shell-client.c:
	$(WAYLAND_SCANNER) private-code $(XDG_SHELL_PROTOCOL) xdg-shell-client.c

clean:
	rm -f *.o *~ $(ALL)

