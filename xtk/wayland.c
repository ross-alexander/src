#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#include <sys/mman.h>

#include <cairo.h>

#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

#include "xdg-shell-client-protocol.h"

#include "common.h"

const char *id()
{
  return "wayland";
}

xtk_info_t info = {.id = "wayland"};

enum pointer_event_mask {
  POINTER_EVENT_ENTER = 1 << 0,
  POINTER_EVENT_LEAVE = 1 << 1,
  POINTER_EVENT_MOTION = 1 << 2,
  POINTER_EVENT_BUTTON = 1 << 3,
  POINTER_EVENT_AXIS = 1 << 4,
  POINTER_EVENT_AXIS_SOURCE = 1 << 5,
  POINTER_EVENT_AXIS_STOP = 1 << 6,
  POINTER_EVENT_AXIS_DISCRETE = 1 << 7,
};

struct pointer_event {
  uint32_t event_mask;
  wl_fixed_t surface_x, surface_y;
  uint32_t button, state;
  uint32_t time;
  uint32_t serial;
  struct {
    bool valid;
    wl_fixed_t value;
    int32_t discrete;
  } axes[2];
  uint32_t axis_source;
};


/* Wayland code */
struct client_state {
  const char *id;
    /* Globals */
  struct wl_display *wl_display;
  struct xkb_context *xkb_context;
};

struct toplevel_state {
  const char *id;
  /* client state */
  struct client_state *state;
  /* Objects */
  struct wl_registry *wl_registry;
  struct wl_compositor *wl_compositor;
  struct xdg_wm_base *xdg_wm_base;
  struct wl_shm *wl_shm;
  struct wl_seat *wl_seat;
  struct wl_keyboard *wl_keyboard;
  struct wl_pointer *wl_pointer;
  struct wl_touch *wl_touch;
  struct wl_surface *wl_surface;
  struct xdg_surface *xdg_surface;
  struct xdg_toplevel *xdg_toplevel;
  struct pointer_event pointer_event;
  struct xkb_state *xkb_state;
  struct xkb_keymap *xkb_keymap;
  /* toplevel */
  int width, height;
  bool closed;
  cairo_surface_t *surface;
};

/* ----------------------------------------------------------------------
   --
   -- xdg_toplevel_surface
   --
   ---------------------------------------------------------------------- */

static void xdg_toplevel_configure(void *data,
				   struct xdg_toplevel *xdg_toplevel, int32_t width, int32_t height,
				   struct wl_array *states)
{
  struct toplevel_state *state = data;
  if (width == 0 || height == 0) {
    /* Compositor is deferring to us */
    return;
  }
  state->width = width;
  state->height = height;
}

static void xdg_toplevel_close(void *data, struct xdg_toplevel *toplevel)
{
  struct toplevel_state *state = data;
  state->closed = true;
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
  .configure = xdg_toplevel_configure,
  .close = xdg_toplevel_close,
};


/* ----------------------------------------------------------------------
   --
   -- wl_buffer
   --
   ---------------------------------------------------------------------- */

static void wl_buffer_release(void *data, struct wl_buffer *wl_buffer)
{
    /* Sent by the compositor when it's no longer using this buffer */
  wl_buffer_destroy(wl_buffer);
}

static const struct wl_buffer_listener wl_buffer_listener = {
  .release = wl_buffer_release,
};


/* ----------------------------------------------------------------------

   draw_frame

   ---------------------------------------------------------------------- */

static struct wl_buffer *draw_frame(struct toplevel_state *state)
{
  const int width = state->width, height = state->height;
  int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);
  int size = stride * height;

  /* Create shared memory file */
  
  int fd = memfd_create("buffer", 0);
  if (fd == -1)
    {
      fprintf(stderr, "draw_frame: failed to create buffer: %s\n", strerror(errno));
      return nullptr;
    }
  ftruncate(fd, size);

  /* Map file into virtual memory */

  printf("draw_frame: buffer created\n");
  
  uint32_t *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (data == MAP_FAILED)
    {
      close(fd);
      fprintf(stderr, "draw_frame: mmap failed: %s\n", strerror(errno));
      return nullptr;
    }
  
  /* Create wayland shared memory buffer */

  struct wl_shm_pool *pool = wl_shm_create_pool(state->wl_shm, fd, size);
  struct wl_buffer *buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride, WL_SHM_FORMAT_XRGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);

  fprintf(stdout, "draw_frame: %d × %d × %d\n", width, height, stride);

  /* Create cairo surface on memory mapped region */

  cairo_surface_t *surface = cairo_image_surface_create_for_data((void*)data, CAIRO_FORMAT_ARGB32, width, height, stride);
  
  cairo_t *cairo = cairo_create(surface);

  if (state->surface)
    {
      cairo_set_source_surface(cairo, state->surface, 0, 0);
      cairo_paint(cairo);
    }
  else
    {
      cairo_set_source_rgb(cairo, 1.0, 0.0, 0.0);
      cairo_pattern_t *p = cairo_pattern_create_linear(0, 0, width, height);
      
  /* offset, red, green, blue, alpha */
      cairo_pattern_add_color_stop_rgba(p, 0, 1, 0, 0, 1.0);
      cairo_pattern_add_color_stop_rgba(p, 1, 0, 1, 0, 1.0);
      
      cairo_set_source(cairo, p);
      cairo_rectangle(cairo, 0, 0, width, height);
      cairo_fill(cairo);
    }
  cairo_destroy(cairo);
  cairo_surface_destroy(surface);
      
  munmap(data, size);
  wl_buffer_add_listener(buffer, &wl_buffer_listener, NULL);
  return buffer;
}

/* ----------------------------------------------------------------------
   --
   -- xdg_surface_configure
   --
   ---------------------------------------------------------------------- */

static void xdg_surface_configure(void *data, struct xdg_surface *xdg_surface, uint32_t serial)
{
  struct toplevel_state *state = data;
  xdg_surface_ack_configure(xdg_surface, serial);

  struct wl_buffer *buffer = draw_frame(state);
  wl_surface_attach(state->wl_surface, buffer, 0, 0);
  wl_surface_commit(state->wl_surface);
}

static const struct xdg_surface_listener xdg_surface_listener = {
  .configure = xdg_surface_configure,
};

/* ----------------------------------------------------------------------
   --
   -- xdg_wm_base
   --
   ---------------------------------------------------------------------- */

static void xdg_wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base, uint32_t serial)
{
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_ping,
};


/* ----------------------------------------------------------------------
   --
   -- keyboard
   --
   ---------------------------------------------------------------------- */

static void wl_keyboard_keymap(void *data, struct wl_keyboard *wl_keyboard, uint32_t format, int32_t fd, uint32_t size)
{
  struct toplevel_state *client_state = data;
  assert(format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1);
  
  char *map_shm = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
  assert(map_shm != MAP_FAILED);

  struct xkb_keymap *xkb_keymap = xkb_keymap_new_from_string(client_state->state->xkb_context, map_shm,
							     XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
  munmap(map_shm, size);
  close(fd);
  
  struct xkb_state *xkb_state = xkb_state_new(xkb_keymap);
  xkb_keymap_unref(client_state->xkb_keymap);
  xkb_state_unref(client_state->xkb_state);
  client_state->xkb_keymap = xkb_keymap;
  client_state->xkb_state = xkb_state;
}

static void wl_keyboard_enter(void *data, struct wl_keyboard *wl_keyboard,
			      uint32_t serial, struct wl_surface *surface,
			      struct wl_array *keys)
{
       struct toplevel_state *client_state = data;
       fprintf(stderr, "keyboard enter; keys pressed are:\n");
       uint32_t *key;
       wl_array_for_each(key, keys)
	 {
	   char buf[128];
	   xkb_keysym_t sym = xkb_state_key_get_one_sym(client_state->xkb_state, *key + 8);
	   xkb_keysym_get_name(sym, buf, sizeof(buf));
	   fprintf(stdout, "sym: %-12s (%d), ", buf, sym);
	   xkb_state_key_get_utf8(client_state->xkb_state,*key + 8, buf, sizeof(buf));
	   fprintf(stdout, "utf8: '%s'\n", buf);
       }
}

static void wl_keyboard_key(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, uint32_t time, uint32_t key, uint32_t state)
{
  struct toplevel_state *client_state = data;
  char buf[128];
  uint32_t keycode = key + 8;
  xkb_keysym_t sym = xkb_state_key_get_one_sym(client_state->xkb_state, keycode);
  xkb_keysym_get_name(sym, buf, sizeof(buf));
  const char *action = state == WL_KEYBOARD_KEY_STATE_PRESSED ? "press" : "release";
  fprintf(stdout, "key %s: sym: %-12s (%d), ", action, buf, sym);
  xkb_state_key_get_utf8(client_state->xkb_state, keycode, buf, sizeof(buf));
  fprintf(stdout, "utf8: '%s'\n", buf);
  if (strlen(buf) > 0 && buf[0] == 'q')
    exit(0);
}

static void
wl_keyboard_leave(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, struct wl_surface *surface)
{
       fprintf(stderr, "keyboard leave\n");
}

static void
wl_keyboard_modifiers(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, uint32_t mods_depressed,
               uint32_t mods_latched, uint32_t mods_locked,
               uint32_t group)
{
       struct toplevel_state *client_state = data;
       xkb_state_update_mask(client_state->xkb_state,
               mods_depressed, mods_latched, mods_locked, 0, 0, group);
}

static void
wl_keyboard_repeat_info(void *data, struct wl_keyboard *wl_keyboard,
               int32_t rate, int32_t delay)
{
       /* Left as an exercise for the reader */
}

static const struct wl_keyboard_listener wl_keyboard_listener = {
  .keymap = wl_keyboard_keymap,
  .enter = wl_keyboard_enter,
  .leave = wl_keyboard_leave,
  .key = wl_keyboard_key,
  .modifiers = wl_keyboard_modifiers,
  .repeat_info = wl_keyboard_repeat_info,
};


/* ----------------------------------------------------------------------
   --
   -- wl_pointer
   --
   ---------------------------------------------------------------------- */

static void wl_pointer_enter(void *data, struct wl_pointer *wl_pointer,
			     uint32_t serial, struct wl_surface *surface,
			     wl_fixed_t surface_x, wl_fixed_t surface_y)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_ENTER;
  client_state->pointer_event.serial = serial;
  client_state->pointer_event.surface_x = surface_x;
  client_state->pointer_event.surface_y = surface_y;
}

static void wl_pointer_leave(void *data, struct wl_pointer *wl_pointer,
			     uint32_t serial, struct wl_surface *surface)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.serial = serial;
  client_state->pointer_event.event_mask |= POINTER_EVENT_LEAVE;
}

static void wl_pointer_motion(void *data, struct wl_pointer *wl_pointer, uint32_t time,
			       wl_fixed_t surface_x, wl_fixed_t surface_y)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_MOTION;
  client_state->pointer_event.time = time;
  client_state->pointer_event.surface_x = surface_x, client_state->pointer_event.surface_y = surface_y;
}

static void wl_pointer_button(void *data, struct wl_pointer *wl_pointer, uint32_t serial,
			      uint32_t time, uint32_t button, uint32_t state)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_BUTTON;
  client_state->pointer_event.time = time;
  client_state->pointer_event.serial = serial;
  client_state->pointer_event.button = button, client_state->pointer_event.state = state;
}

static void wl_pointer_axis(void *data, struct wl_pointer *wl_pointer, uint32_t time,
			    uint32_t axis, wl_fixed_t value)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_AXIS;
  client_state->pointer_event.time = time;
  client_state->pointer_event.axes[axis].valid = true;
  client_state->pointer_event.axes[axis].value = value;
}

static void wl_pointer_axis_source(void *data, struct wl_pointer *wl_pointer, uint32_t axis_source)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_AXIS_SOURCE;
  client_state->pointer_event.axis_source = axis_source;
}

static void wl_pointer_axis_stop(void *data, struct wl_pointer *wl_pointer, uint32_t time, uint32_t axis)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.time = time;
  client_state->pointer_event.event_mask |= POINTER_EVENT_AXIS_STOP;
  client_state->pointer_event.axes[axis].valid = true;
}

static void wl_pointer_axis_discrete(void *data, struct wl_pointer *wl_pointer,
				     uint32_t axis, int32_t discrete)
{
  struct toplevel_state *client_state = data;
  client_state->pointer_event.event_mask |= POINTER_EVENT_AXIS_DISCRETE;
  client_state->pointer_event.axes[axis].valid = true;
  client_state->pointer_event.axes[axis].discrete = discrete;
}

static void wl_pointer_frame(void *data, struct wl_pointer *wl_pointer)
{
  struct toplevel_state *client_state = data;
  struct pointer_event *event = &client_state->pointer_event;
  
  // fprintf(stderr, "wl_pointer_frame: @ %d\n", event->time);

  if (event->event_mask & POINTER_EVENT_ENTER)
    {
      // fprintf(stderr, "entered %f, %f ", wl_fixed_to_double(event->surface_x), wl_fixed_to_double(event->surface_y));
    }
  
  if (event->event_mask & POINTER_EVENT_LEAVE)
    {
      // fprintf(stderr, "leave");
    }

  if (event->event_mask & POINTER_EVENT_MOTION)
    {
      // fprintf(stderr, "motion %f, %f ", wl_fixed_to_double(event->surface_x), wl_fixed_to_double(event->surface_y));
    }

  if (event->event_mask & POINTER_EVENT_BUTTON)
    {
      char *state = event->state == WL_POINTER_BUTTON_STATE_RELEASED ? "released" : "pressed";
      fprintf(stdout, "wl_pointer_frame: %s\n", client_state->id);
      fprintf(stderr, "button %d %s\n", event->button, state);
      if (event->state != WL_POINTER_BUTTON_STATE_RELEASED)
	{
	  if (event->button == 272)
	    xdg_toplevel_move(client_state->xdg_toplevel, client_state->wl_seat, event->serial);
	  if (event->button == 273)
	    xdg_toplevel_resize(client_state->xdg_toplevel, client_state->wl_seat, event->serial, XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM_RIGHT);
	}
    }
  uint32_t axis_events = POINTER_EVENT_AXIS
    | POINTER_EVENT_AXIS_SOURCE
    | POINTER_EVENT_AXIS_STOP
    | POINTER_EVENT_AXIS_DISCRETE;
  char *axis_name[2] = {
    [WL_POINTER_AXIS_VERTICAL_SCROLL] = "vertical",
    [WL_POINTER_AXIS_HORIZONTAL_SCROLL] = "horizontal",
  };
  char *axis_source[4] = {
    [WL_POINTER_AXIS_SOURCE_WHEEL] = "wheel",
    [WL_POINTER_AXIS_SOURCE_FINGER] = "finger",
    [WL_POINTER_AXIS_SOURCE_CONTINUOUS] = "continuous",
    [WL_POINTER_AXIS_SOURCE_WHEEL_TILT] = "wheel tilt",
  };
  if (event->event_mask & axis_events) {
    for (size_t i = 0; i < 2; ++i) {
      if (!event->axes[i].valid) {
	continue;
      }
      fprintf(stderr, "%s axis ", axis_name[i]);
      if (event->event_mask & POINTER_EVENT_AXIS) {
	fprintf(stderr, "value %f ", wl_fixed_to_double(event->axes[i].value));
      }
      if (event->event_mask & POINTER_EVENT_AXIS_DISCRETE) {
	fprintf(stderr, "discrete %d ",
		event->axes[i].discrete);
      }
      if (event->event_mask & POINTER_EVENT_AXIS_SOURCE) {
	fprintf(stderr, "via %s ", axis_source[event->axis_source]);
      }
      if (event->event_mask & POINTER_EVENT_AXIS_STOP) {
	fprintf(stderr, "(stopped) ");
      }
    }
  }
  
  // fprintf(stderr, "\n");
  memset(event, 0, sizeof(*event));
}

static const struct wl_pointer_listener wl_pointer_listener = {
  .enter = wl_pointer_enter,
  .leave = wl_pointer_leave,
  .motion = wl_pointer_motion,
  .button = wl_pointer_button,
  .axis = wl_pointer_axis,
  .frame = wl_pointer_frame,
  .axis_source = wl_pointer_axis_source,
  .axis_stop = wl_pointer_axis_stop,
  .axis_discrete = wl_pointer_axis_discrete,
};

/* ----------------------------------------------------------------------
   --
   -- wl_seat
   --
   ---------------------------------------------------------------------- */

static void wl_seat_capabilities(void *data, struct wl_seat *wl_seat, uint32_t capabilities)
{
  struct toplevel_state *state = data;

  bool have_pointer = capabilities & WL_SEAT_CAPABILITY_POINTER;

  if (have_pointer)
    {
      printf("wl_seat_capabilities: have pointer\n");
      if (state->wl_pointer == NULL)
	{
	  state->wl_pointer = wl_seat_get_pointer(state->wl_seat);
	  wl_pointer_add_listener(state->wl_pointer, &wl_pointer_listener, state);
	  printf("wl_seat_capabilities: pointer listener added\n");
	}
      else
	{
	  wl_pointer_release(state->wl_pointer);
	  state->wl_pointer = NULL;
	  printf("wl_seat_capabilities: pointer listener removed\n");
	}
    }
  else
    {
      printf("wl_seat_capabilities: no pointer\n");
    }

  bool have_keyboard = capabilities & WL_SEAT_CAPABILITY_KEYBOARD;

  if (have_keyboard && state->wl_keyboard == NULL)
    {
      state->wl_keyboard = wl_seat_get_keyboard(state->wl_seat);
      wl_keyboard_add_listener(state->wl_keyboard, &wl_keyboard_listener, state);
      printf("wl_seat_capabilities: add keyboard\n");
    }
  else if (!have_keyboard && state->wl_keyboard != NULL)
    {
      wl_keyboard_release(state->wl_keyboard);
      printf("wl_seat_capabilities: no keyboard\n");
      state->wl_keyboard = NULL;
    }
  else
    {
      printf("wl_seat_capabilities: %d\n", have_keyboard);
    }
}

static void wl_seat_name(void *data, struct wl_seat *wl_seat, const char *name)
{
  fprintf(stderr, "seat name: %s\n", name);
}

static const struct wl_seat_listener wl_seat_listener = {
  .capabilities = wl_seat_capabilities,
  .name = wl_seat_name,
};

/* ----------------------------------------------------------------------
   --
   -- registry_global
   --
   ---------------------------------------------------------------------- */

static void registry_global(void *data, struct wl_registry *wl_registry, uint32_t name, const char *interface, uint32_t version)
{
    struct toplevel_state *state = data;

    printf("registry_global: %s\n", interface);
    
    if (strcmp(interface, wl_shm_interface.name) == 0)
      {
        state->wl_shm = wl_registry_bind(wl_registry, name, &wl_shm_interface, 1);
      }
    else if (strcmp(interface, wl_compositor_interface.name) == 0)
      {
        state->wl_compositor = wl_registry_bind(wl_registry, name, &wl_compositor_interface, 4);
      }
    else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
      {
        state->xdg_wm_base = wl_registry_bind(wl_registry, name, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(state->xdg_wm_base, &xdg_wm_base_listener, state);
      }
    else if (strcmp(interface, wl_seat_interface.name) == 0)
      {
	state->wl_seat = wl_registry_bind(wl_registry, name, &wl_seat_interface, 7);
	wl_seat_add_listener(state->wl_seat, &wl_seat_listener, state);
      }
}


static void registry_global_remove(void *data, struct wl_registry *wl_registry, uint32_t name)
{
    /* This space deliberately left blank */
}

static const struct wl_registry_listener wl_registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};


/* ----------------------------------------------------------------------
   --
   -- do_xtk
   --
   ---------------------------------------------------------------------- */

int do_xtk(int argc, char *argv[], unsigned int nwin, xtk_t **xtk)
{
  struct client_state state;
  //  struct toplevel_state toplevel;

  memset(&state, 0, sizeof(state));
  //  memset(&toplevel, 0, sizeof(toplevel));

  state.id = "global";

  state.wl_display = wl_display_connect(NULL);
  assert(state.wl_display);
  state.xkb_context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

  /* set default frame size */

  unsigned int n_toplevels = nwin > 0 ? nwin : 1;
  struct toplevel_state *toplevels = calloc(sizeof(struct toplevel_state), n_toplevels);

  for (int i = 0; i < n_toplevels; i++)
    {
      struct toplevel_state* toplevel = &toplevels[i];
      toplevel->id = "toplevel";
      toplevel->state = &state;
      
      if (nwin > 0)
	{
	  toplevel->width = xtk[i]->width;
	  toplevel->height = xtk[i]->height;
	  toplevel->surface = xtk[i]->source;
	}
      else
	{
      toplevel->width = 640;
      toplevel->height = 480;
      toplevel->surface = nullptr;
	}
  
      /* get registry */

      printf("wayland: get registry\n");
  
      toplevel->wl_registry = wl_display_get_registry(state.wl_display);
      wl_registry_add_listener(toplevel->wl_registry, &wl_registry_listener, toplevel);
  
      wl_display_roundtrip(state.wl_display);

  /* Create surface with compositor */

      printf("wayland: create surface\n");

      toplevel->wl_surface = wl_compositor_create_surface(toplevel->wl_compositor);

      /* Use XDG surface */
      
      printf("wayland: create XDG surface\n");
      
      toplevel->xdg_surface = xdg_wm_base_get_xdg_surface(toplevel->xdg_wm_base, toplevel->wl_surface);
      xdg_surface_add_listener(toplevel->xdg_surface, &xdg_surface_listener, toplevel);

      /* Get toplevel surface */
      
      printf("wayland: Set surface to top level\n");
      
      toplevel->xdg_toplevel = xdg_surface_get_toplevel(toplevel->xdg_surface);
      xdg_toplevel_add_listener(toplevel->xdg_toplevel, &xdg_toplevel_listener, toplevel);
      xdg_toplevel_set_title(toplevel->xdg_toplevel, "Example client");

      wl_surface_commit(toplevel->wl_surface);
    }

  while (wl_display_dispatch(state.wl_display))
    {
      /* This space deliberately left blank */
    }
  return 0;
}
