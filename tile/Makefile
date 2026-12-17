CXXFLAGS	= -std=c++2a -Wall -I. -fPIC -D_DEFAULT_SOURCE -DHAVE_CONFIG_H `pkg-config --cflags x11 xcb xcb-aux cairo gdk-3.0 lua-5.5`
LDLIBS		= `pkg-config --libs x11 xcb xcb-aux cairo gdk-3.0 lua-5.5`
LUA_LIB_DIR	= $(shell pkg-config --variable=INSTALL_CMOD lua-5.5)

ALL		= Scanner.so cairobg tile # fs dt

all:  $(ALL)

tile	: tile-xcb.o tile-format.o tile-surface.o tile-pixbuf.o tile-scanner.o tile.o
	$(CXX) $(CXXFLAGS) $^ $(LDLIBS) -lfmt -o $@

# --------------------
# Standalone lua shared library
# --------------------

Scanner.so	: scanner.o
	$(CXX) $(LDFLAGS) `pkg-config --libs lua-5.5` -shared $^ -llua -o $@

scanner.o	: scanner.cc

# --------------------
# Install
# --------------------

install: Scanner.so
	install $^ $(LUA_LIB_DIR)

pkg-install: tile bg.lua
	install -d $(DESTDIR)/usr/local/bin
	install tile $(DESTDIR)/usr/local/bin
	install -d $(DESTDIR)/usr/local/share/tile
	install bg.lua $(DESTDIR)/usr/local/share/tile


# --------------------
# Duktape doesn't seem to be supported much now
# --------------------

dt	: dt.o duktape.o
	$(CXX) $(CXXFLAGS) $^ `pkg-config --libs cairo` -o $@

dt.o	: dt.cc
	$(CXX) $(CXXFLAGS) -I dukglue/include -I . `pkg-config --cflags cairo` -c $< -o $@

duktape.o: duktape.c
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f *.o *~ $(ALL)
