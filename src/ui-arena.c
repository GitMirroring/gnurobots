/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots, ui-arena.c
 *
 * GNU Robots is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GNU Robots is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GNU Robots.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ui-arena.h"

#include "configs.h"
#include "map.h"

#include "xpm/space.xpm"
#include "xpm/food.xpm"
#include "xpm/wall.xpm"
#include "xpm/prize.xpm"
#include "xpm/baddie.xpm"
#include "xpm/robot_north.xpm"
#include "xpm/robot_east.xpm"
#include "xpm/robot_south.xpm"
#include "xpm/robot_west.xpm"
#include "xpm/robot.xpm"

#include <stdlib.h>
#include <glib.h>

#define TILE_SIZE	16

enum conn_signals
{
 MAP_UPDATE,
 MAP_MOVE,
 DRAW,
 BUTTON_PRESSED,
 MOTION_NOTIFY,
 LAST_CONN_SIGNAL
};

enum tile_index
{
 TILE_SPACE,
 TILE_FOOD,
 TILE_WALL,
 TILE_PRIZE,
 TILE_BADDIE,
 TILE_ROBOT_NORTH,
 TILE_ROBOT_SOUTH,
 TILE_ROBOT_EAST,
 TILE_ROBOT_WEST,
 TILE_ROBOT,
 TILE_LAST
};

static GdkPixbuf* tile_buf[TILE_LAST] = { 0 };

static char** xpm[TILE_LAST] = \
  {space_xpm, food_xpm, wall_xpm, prize_xpm, baddie_xpm,
   robot_north_xpm, robot_south_xpm, robot_east_xpm,
   robot_west_xpm, robot_xpm};

struct _UIArenaAnimate
{
  cairo_surface_t *surface;
  UIArena *arena;
  gint from_x;
  gint from_y;
  gint to_x;
  gint to_y;
  gint x_delta;
  gint y_delta;
  gint tile;
  gint movement;

  gint max_iteration;
  gint iteration;
};

typedef struct _UIArenaAnimate UIArenaAnimate;

struct _UIArenaPrivate
{
  cairo_surface_t *surface;
  GtkDrawingArea  *arena;
  GtkLabel        *filelabel;
  GtkWidget       *toolbar;
  GSList          *toolbar_tiles;

  Map *map;

  int width;
  int height;

  GAsyncQueue *animation_queue;

  gulong connected_signals[LAST_CONN_SIGNAL];

  gboolean map_edit;
};

enum ui_arena_properties
  {
   UI_ARENA_PROP_0,
   UI_ARENA_PROP_MAP,
   UI_ARENA_PROP_MAP_EDIT,
   UI_ARENA_PROP_LAST
  };

G_DEFINE_TYPE_WITH_CODE(UIArena, ui_arena, GTK_TYPE_BOX, G_ADD_PRIVATE(UIArena))

static void ui_arena_map_edit_init(UIArena *self);

static gboolean
ui_arena_draw_handler(GtkWidget *widget, cairo_t *cr, UIArena *uiarena)
{
  cairo_set_source_surface(cr, uiarena->priv->surface, 0, 0);
  cairo_paint(cr);

  return FALSE;
}

static void
ui_arena_init(UIArena *self)
{
  gtk_orientable_set_orientation(GTK_ORIENTABLE(self),
				 GTK_ORIENTATION_VERTICAL);

  self->priv = ui_arena_get_instance_private(self);

  self->priv->map = NULL;
  self->priv->width = TILE_SIZE * DEFAULT_MAP_COLUMNS;
  self->priv->height = TILE_SIZE * DEFAULT_MAP_ROWS;

  self->priv->animation_queue = g_async_queue_new_full(g_free);

  /* Set Up the Graphical Map Display */
  self->priv->arena = GTK_DRAWING_AREA(gtk_drawing_area_new());
  gtk_widget_set_size_request(GTK_WIDGET(self->priv->arena),
			      self->priv->width,
			      self->priv->height);
  self->priv->surface = cairo_image_surface_create
    (CAIRO_FORMAT_ARGB32,
     self->priv->width,
     self->priv->height);

  self->priv->connected_signals[DRAW] = g_signal_connect(G_OBJECT(self->priv->arena), "draw",
		   G_CALLBACK(ui_arena_draw_handler), self);

  gtk_widget_set_events(GTK_WIDGET(self->priv->arena),
			GDK_EXPOSURE_MASK | GDK_BUTTON_PRESS_MASK);

  /* Set up the Map File Name Display */
  GtkWidget* head = gtk_grid_new();
  gtk_grid_set_column_homogeneous(GTK_GRID(head), FALSE);
  gtk_grid_set_column_spacing(GTK_GRID(head), 10);
  self->priv->filelabel = GTK_LABEL(gtk_label_new("No map loaded."));
  gtk_label_set_justify(self->priv->filelabel, GTK_JUSTIFY_LEFT);
  gtk_label_set_selectable(self->priv->filelabel, TRUE);
  GtkWidget* lab = GTK_WIDGET(gtk_label_new("Map"));
  gtk_grid_attach(GTK_GRID(head), lab, 0, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(head), GTK_WIDGET(self->priv->filelabel), 1, 0, 1, 1);

  /* Add the Graphical Map and File Label to UIArena */
  gtk_box_set_homogeneous(GTK_BOX(self), FALSE);
  gtk_box_pack_start(GTK_BOX(self), head, FALSE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(self), GTK_WIDGET(self->priv->arena), TRUE, TRUE, 0);
  gtk_widget_show(GTK_WIDGET(self->priv->arena));
  gtk_widget_show(lab);
  gtk_widget_show(GTK_WIDGET(self->priv->filelabel));
  gtk_widget_show(head);
}

static void
ui_arena_set_property(GObject *self, guint prop_id, const GValue *value,
		      GParamSpec *pspec)
{
  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(IS_UI_ARENA(self));

  UIArena *arena = UI_ARENA(self);
  GObject *obj;

  switch (prop_id)
    {
    case UI_ARENA_PROP_MAP:
      obj = g_value_get_object(value);
      if(NULL != arena->priv->map)
	g_object_unref(arena->priv->map);
      arena->priv->map = NULL;
      if(NULL != obj)
	{
	  g_assert(G_IS_MAP(obj));
	  arena->priv->map = g_object_ref(MAP(obj));
	  ui_arena_set_map(arena, arena->priv->map);
	}
      break;
    case UI_ARENA_PROP_MAP_EDIT:
      arena->priv->map_edit = g_value_get_boolean(value);
      /* Setup for Map editing */
      if(arena->priv->map_edit)
	ui_arena_map_edit_init(arena);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(self, prop_id, pspec);
      break;
    }
}

static void
ui_arena_get_property(GObject *self, guint prop_id, GValue *value,
		      GParamSpec *pspec)
{
  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(IS_UI_ARENA(self));

  UIArena *arena = UI_ARENA(self);

  switch (prop_id)
    {
    case UI_ARENA_PROP_MAP:
      g_value_set_object(value, g_object_ref(G_OBJECT(arena->priv->map)));
      break;
    case UI_ARENA_PROP_MAP_EDIT:
      g_value_set_boolean(value, arena->priv->map_edit);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(self, prop_id, pspec);
      break;
    }
}

static void
ui_arena_class_init(UIArenaClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  for(gint i = 0; i < TILE_LAST; i++)
    {
      tile_buf[i] = gdk_pixbuf_new_from_xpm_data((const gchar **)xpm[i]);
      if(gdk_pixbuf_get_width(tile_buf[i]) != TILE_SIZE ||
	 gdk_pixbuf_get_height(tile_buf[i]) != TILE_SIZE)
	g_warning("ui_arena_class_init: tile %d has width %d; height %d. Expected %d",
		  i,
		  gdk_pixbuf_get_width(tile_buf[i]),
		  gdk_pixbuf_get_height(tile_buf[i]),
		  TILE_SIZE);
    }

  object_class->set_property = ui_arena_set_property;
  object_class->get_property = ui_arena_get_property;

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), UI_ARENA_PROP_MAP,
     g_param_spec_object("map",
			 "GNU Robots Map",
			 "Map to use for the robot's exploration.",
			 G_TYPE_OBJECT,
			 G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
  g_object_class_install_property
    (G_OBJECT_CLASS(klass), UI_ARENA_PROP_MAP_EDIT,
     g_param_spec_boolean("map-edit",
			  "Map Edit Mode",
			  "Use map editing mode instead of robot exploration mode.",
			  FALSE,
			  G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
}

static void
ui_arena_draw_tile(cairo_t *cr, GdkPixbuf *tile, gint x, gint y)
{
  gdk_cairo_set_source_pixbuf (cr, tile, x, y);
  cairo_rectangle(cr, x, y,
		  TILE_SIZE, TILE_SIZE);
  cairo_fill(cr);
}

Map *
ui_arena_get_map(UIArena *self)
{
  g_return_val_if_fail(IS_UI_ARENA(self), NULL);
  
  return(self->priv->map);
}

static gint
ui_arena_get_loc_tile_index(UIArena *self, gint x, gint y)
{
  gint retval = TILE_WALL;
  switch(map_get_loc_thing_char(self->priv->map, x, y))
    {
    case SPACE:
      retval = TILE_SPACE;
      break;
    case FOOD:
      retval = TILE_FOOD;
      break;
    case PRIZE:
      retval = TILE_PRIZE;
      break;
    case WALL:
      retval = TILE_WALL;
      break;
    case BADDIE:
      retval = TILE_BADDIE;
      break;
    case ROBOT:
      switch(map_get_thing_orientation(self->priv->map, x, y))
	{
	case NORTH:
	  retval = TILE_ROBOT_NORTH;
	  break;
	case SOUTH:
	  retval = TILE_ROBOT_SOUTH;
	  break;
	case EAST:
	  retval = TILE_ROBOT_EAST;
	  break;
	case WEST:
	  retval = TILE_ROBOT_WEST;
	  break;
	default:
	  retval = TILE_ROBOT;
	  g_warning("ui_arena_get_loc_tile_index: unexpected robot dir %d",
		    map_get_thing_orientation(self->priv->map, x, y));
	}
      break;
    default:
      retval = TILE_WALL;
      g_warning("ui_arena_get_loc_tile_index: unexpected tile %d", map_get_loc_thing_char(self->priv->map, x, y));
    }
  return(retval);
}

void
ui_arena_draw(UIArena *self)
{
  g_return_if_fail(IS_UI_ARENA(self));

  cairo_t *cr = cairo_create(self->priv->surface);
  cairo_push_group(cr);
  gint col, row;

  gint num_cols = map_get_max_x(self->priv->map);
  gint num_rows = map_get_max_y(self->priv->map);
  for (row = 0; row < num_rows; row++)
    {
      for (col = 0; col < num_cols; col++)
	{
	  if(!(0 != g_async_queue_length(self->priv->animation_queue) &&
	       ROBOT == map_get_loc_thing_char(self->priv->map, col, row)))
	    ui_arena_draw_tile(cr,
			       tile_buf[ui_arena_get_loc_tile_index(self, col, row)],
			       col * TILE_SIZE,
			       row * TILE_SIZE);
	  else
	    ui_arena_draw_tile(cr,
			       tile_buf[TILE_SPACE],
			       col * TILE_SIZE,
			       row * TILE_SIZE);
	}
    }

  cairo_pop_group_to_source(cr);
  cairo_paint(cr);

  cairo_rectangle_int_t rect = {0, 0,
				map_get_max_x(self->priv->map) * TILE_SIZE,
				map_get_max_y(self->priv->map) * TILE_SIZE};
  cairo_region_t *crect = cairo_region_create_rectangle(&rect);
  GdkDrawingContext *gcx = gdk_window_begin_draw_frame(gtk_widget_get_window(GTK_WIDGET(self->priv->arena)), crect);
  cairo_region_destroy(crect);
  cairo_t *gcr = gdk_drawing_context_get_cairo_context(gcx);
  cairo_set_source_surface(gcr, self->priv->surface, 0, 0);
  cairo_paint(gcr);

  gdk_window_end_draw_frame(gtk_widget_get_window(GTK_WIDGET(self->priv->arena)), gcx);
  gtk_widget_queue_draw(GTK_WIDGET(self->priv->arena));
}

static gboolean
ui_arena_animate(GAsyncQueue *animation_queue)
{
  UIArenaAnimate *animation = g_async_queue_pop(animation_queue);
  if(NULL == animation)
    return FALSE;

  GtkWidget *arena = GTK_WIDGET(UI_ARENA(animation->arena)->priv->arena);

  cairo_rectangle_int_t rect =
    {(animation->from_x < animation->to_x ? animation->from_x : animation->to_x),
     (animation->from_y < animation->to_y ? animation->from_y : animation->to_y),
     abs(animation->from_x - animation->to_x) + TILE_SIZE,
     abs(animation->from_y - animation->to_y) + TILE_SIZE};
  cairo_region_t *crect = cairo_region_create_rectangle(&rect);
  UIArena *uiarena = UI_ARENA(animation->arena);
  cairo_t *cr = cairo_create(uiarena->priv->surface);

  cairo_push_group(cr);
  cairo_rectangle(cr, rect.x, rect.y, rect.width, rect.height);
  cairo_clip(cr);

  ui_arena_draw_tile
    (cr,
     tile_buf[TILE_SPACE],
     animation->from_x,
     animation->from_y);
  ui_arena_draw_tile
    (cr,
     tile_buf[animation->tile],
     animation->from_x + animation->x_delta * (animation->max_iteration - animation->iteration + 1) * animation->movement,
     animation->from_y + animation->y_delta * (animation->max_iteration - animation->iteration + 1) * animation->movement);

  cairo_pop_group_to_source(cr);
  cairo_paint(cr);

  GdkDrawingContext *gcx = gdk_window_begin_draw_frame
    (gtk_widget_get_window(arena), crect);
  cairo_region_destroy(crect);
  cairo_t *gcr = gdk_drawing_context_get_cairo_context(gcx);
  g_assert(NULL != uiarena->priv->surface);
  cairo_set_source_surface(gcr, uiarena->priv->surface, 0, 0);
  cairo_paint(gcr);

  gtk_widget_queue_draw_area(arena, rect.x, rect.y, rect.width, rect.height);
  gdk_window_end_draw_frame(gtk_widget_get_window(arena), gcx);
  gtk_widget_queue_draw(arena);

  animation->iteration = animation->iteration - 1;

  if(0 == animation->iteration)
      g_free(animation);
  else
      g_async_queue_push_front(animation_queue, animation);

  if(0 == g_async_queue_length(animation_queue))
    {
      ui_arena_draw(uiarena);
      return FALSE;
    }
  else
    return TRUE;
}

static void
ui_arena_move_robot(UIArena *self, gint from_x, gint from_y,
	gint to_x, gint to_y)
{
  UIArenaAnimate *animation = g_malloc(sizeof(UIArenaAnimate));
  animation->arena = self;
  animation->movement = TILE_SIZE / 8;
  animation->max_iteration = 8;
  animation->iteration = 8;
  animation->tile = TILE_ROBOT;
  animation->x_delta = 0;
  animation->y_delta = 0;
  animation->from_x = from_x * TILE_SIZE;
  animation->from_y = from_y * TILE_SIZE;
  animation->to_x = to_x * TILE_SIZE;
  animation->to_y = to_y * TILE_SIZE;
  if(from_y - to_y > 0 && from_x - to_x == 0)
    {
      animation->y_delta = -1;
      animation->tile = TILE_ROBOT_NORTH;
    }
  else if(from_y - to_y < 0 && from_x - to_x == 0)
    {
      animation->y_delta = 1;
      animation->tile = TILE_ROBOT_SOUTH;
    }
  else if(from_y - to_y == 0 && from_x - to_x < 0)
    {
      animation->x_delta = 1;
      animation->tile = TILE_ROBOT_EAST;
    }
  else if(from_y - to_y == 0 && from_x - to_x > 0)
    {
      animation->x_delta = -1;
      animation->tile = TILE_ROBOT_WEST;
    }
  else if(from_y == to_y && from_x == to_x)
    {
      g_debug("ui_arena_move_robot: Called but no move requested (%d, %d)->(%d, %d).",
	      from_x, from_y, to_x, to_y);
    }
  else
    {
      animation->tile = TILE_ROBOT;
      g_warning("ui_arena_move_robot: Weird unknown robot direction (%d, %d)->(%d, %d). I'm Confused.",
		from_x, from_y, to_x, to_y);
    }

  if(0 == g_async_queue_length(self->priv->animation_queue))
    {
      g_async_queue_push(self->priv->animation_queue, animation);
      gdk_threads_add_timeout(SLEEP_TIME/8, G_SOURCE_FUNC(ui_arena_animate), self->priv->animation_queue);
      
    }
  else
    { /* Entries in the queue mean that there should already be an
	 animation timeout running */
      g_async_queue_push(self->priv->animation_queue, animation);
    }
}

void
ui_arena_move_robot_marshal(gpointer data_wrapper[])
{
  MapMove *move = data_wrapper[1];
  ui_arena_move_robot(data_wrapper[0],
		      move->origin_x,
		      move->origin_y,
		      move->dest_x,
		      move->dest_y);

  g_free(move);
  g_free(data_wrapper);
}

static void
ui_arena_on_map_move(Map *map, gpointer param, gpointer data)
{
  g_return_if_fail(IS_UI_ARENA(data));

  gpointer* data_wrapper;
  data_wrapper = g_malloc(sizeof(gpointer) * 2);
  data_wrapper[0] = data;
  data_wrapper[1] = g_memdup(param, sizeof(MapMove));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_move_robot_marshal), data_wrapper);
}

static void
ui_arena_map_filename_update(UIArena *self)
{
  gchar* mapfile = map_get_filename(self->priv->map);

  gtk_label_set_text(self->priv->filelabel,
		     NULL != mapfile ? mapfile : "No map loaded.");

  gtk_widget_queue_draw(GTK_WIDGET(self->priv->filelabel));

  g_free(mapfile);
}

static void
ui_arena_on_map_update(Map *map, gpointer data)
{
  g_return_if_fail(IS_UI_ARENA(data));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_draw), data);
  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_map_filename_update), data);
}

void
ui_arena_set_map(UIArena *arena, Map *map)
{
  g_return_if_fail(IS_UI_ARENA(arena));
  g_return_if_fail(G_IS_MAP(map));

  arena->priv->map = map;
  gint num_cols = map_get_max_x(arena->priv->map);
  gint num_rows = map_get_max_y(arena->priv->map);
  arena->priv->width = num_cols * TILE_SIZE;
  arena->priv->height = num_rows * TILE_SIZE + 32;
  ui_arena_map_filename_update(arena);

  gtk_widget_set_size_request(GTK_WIDGET(arena), arena->priv->width,
			      arena->priv->height);
  arena->priv->connected_signals[MAP_UPDATE] = g_signal_connect(map, "map-update", G_CALLBACK(ui_arena_on_map_update), arena);
  arena->priv->connected_signals[MAP_MOVE] = g_signal_connect(map, "map-move",   G_CALLBACK(ui_arena_on_map_move), arena);
  ui_arena_draw(arena);
}

GtkWidget *
ui_arena_new(Map *map, gboolean map_edit)
{
  UIArena* arena = NULL;

  if(NULL == map)
    arena = UI_ARENA(g_object_new(UI_TYPE_ARENA,
				  "map-edit", map_edit,
				  NULL));
  else
    arena = UI_ARENA(g_object_new(UI_TYPE_ARENA,
				  "map", map,
				  "map-edit", map_edit,
				  NULL));

  return GTK_WIDGET(arena);
}

/***************** Map Update Functions *****************/

/** Number of tile types the user can edit on the map
 */
#define NUM_TILES 6
/** Characters used for each tile type (see configs.h), in the same
 *  order as the toolbar.
 */
static const gint tile_char[NUM_TILES] =
  {SPACE,      WALL,      PRIZE,      FOOD,      BADDIE,      ROBOT};
/** Descriptions for each tile type (see configs.h), in the same
 *  order as the toolbar.
 */
static const gchar* tile_text[NUM_TILES] =
  {"Space",    "Wall",    "Prize",    "Food",    "Baddie",    "Robot"};
/** tile_index for each tile type (see configs.h), in the same
 *  order as the toolbar.
 */
static const gint tile_index[NUM_TILES] =
  {TILE_SPACE, TILE_WALL, TILE_PRIZE, TILE_FOOD, TILE_BADDIE, TILE_ROBOT};

/** Check the toolbar to determine which tile type is currently selected.
 *
 * \param[in] self the UIArena being checked.
 *
 * \returns a character representing the location type (as defined in
 * configs.h).
 */
static gchar
toolbar_selected_char(UIArena *self)
{
  gchar retval = '\0';
  gint item = NUM_TILES + 1;
  for(gint i = 0; i < g_slist_length(self->priv->toolbar_tiles); i++)
    {
      GtkToolItem *button = GTK_TOOL_ITEM(g_slist_nth_data(self->priv->toolbar_tiles, i));
      if(gtk_toggle_tool_button_get_active(GTK_TOGGLE_TOOL_BUTTON(button)))
	{
	  for(gint j = 0; j < NUM_TILES; j++)
	    {
	      if(g_strcmp0(gtk_tool_button_get_label(GTK_TOOL_BUTTON(button)), tile_text[j]) == 0)
		{
		  item = j;
		  break;
		}
	    }
	  break;
	}
    }
  g_return_val_if_fail(item < NUM_TILES, retval); /* No toolbar tile is selected */
  retval = tile_char[item];
  return retval;
}

/** Change the map at location x, y (GUI coordinates) to match the
 * currently selected tile type.
 *
 * \param[in] self the UIArena being modified.
 * \param[in] x    the x GUI coordinate (will be converted to a map
 *                 coordinate).
 * \param[in] y    the y GUI coordinate (will be converted to a map
 *                 coordinate).
 */
static void
map_edit(UIArena *self, gint x, gint y)
{
  x = (x - (x % TILE_SIZE)) / TILE_SIZE;
  y = (y - (y % TILE_SIZE)) / TILE_SIZE;

  g_debug("ui-arena:button_press_handler: Primary button (x, y): (%d, %d)\n", x, y);
  gchar loc_char = toolbar_selected_char(self);
  g_debug("ui-arena: button_press_handler: '%c' is selected for (%d, %d)\n", loc_char, x, y);
  gchar old_loc_char = map_get_loc_thing_char(self->priv->map, x, y);
  if(old_loc_char != loc_char)
    {
      if(old_loc_char == WALL)
	map_set_loc(self->priv->map, x, y, FALSE);
      else if(loc_char == WALL)
	map_set_loc(self->priv->map, x, y, TRUE);

      switch(loc_char)
	{
	case WALL:
	case SPACE:
	  map_remove_thing(self->priv->map, x, y);
	  break;
	case FOOD:
	case PRIZE:
	case BADDIE:
	case ROBOT:
	  map_place_thing(self->priv->map, x, y, loc_char, EAST, NULL);
	  break;
	default:
	  g_error("ui-arena: button_press_handler: Unknown loc_char: %c", loc_char);
	}
    }
}

/* Handle button click events, modifying the map if the primary button
 * is clicked.
 */
static gboolean
button_press_handler(GtkWidget      *widget,
		     GdkEventButton *event,
		     gpointer        data)
{
  if (event->button == GDK_BUTTON_PRIMARY)
    {
      map_edit(UI_ARENA(data), event->x, event->y);
    }
  else if (event->button == GDK_BUTTON_SECONDARY)
    {
      g_debug("Secondary button\n");
    }

  /* We've handled the event, stop processing */
  return TRUE;
}

/* Handle motion events by continuing to draw if button 1 is
 * still held down. 
 */
static gboolean
motion_notify_handler (GtkWidget      *widget,
		       GdkEventMotion *event,
		       gpointer        data)
{
  if (event->state & GDK_BUTTON1_MASK)
      map_edit(UI_ARENA(data), event->x, event->y);

  /* We've handled it, stop processing */
  return TRUE;
}

/** Set up a toolbar and event handlers for map editing.
 *
 * The toolbar will be added to UIArena at the start (will fall after
 * any other items already packed at the start).
 *
 * \param[in, out] self the UIArena object to be modified.
 */
static void
ui_arena_map_edit_init(UIArena *self)
{
  GtkIconTheme *theme = gtk_icon_theme_get_default();
  gtk_icon_theme_append_search_path(theme, "/home/mhenry/programs/gnurobots/icons");

  self->priv->connected_signals[BUTTON_PRESSED] =
    g_signal_connect(G_OBJECT(self->priv->arena), "button-press-event",
		     G_CALLBACK(button_press_handler), self);
  self->priv->connected_signals[MOTION_NOTIFY] =
    g_signal_connect(G_OBJECT(self->priv->arena), "motion-notify-event",
		     G_CALLBACK(motion_notify_handler), self);
  gtk_widget_add_events (GTK_WIDGET(self->priv->arena),
			 GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK);

  self->priv->toolbar = gtk_toolbar_new();
  self->priv->toolbar_tiles = NULL;
  GSList *group = NULL;
  for(gint i = 0; i < NUM_TILES; i++)
    {
      GtkToolItem *item = gtk_radio_tool_button_new(group);
      gtk_tool_button_set_label(GTK_TOOL_BUTTON(item), tile_text[i]);
      gtk_tool_item_set_tooltip_text(GTK_TOOL_ITEM(item), tile_text[i]);
      GtkWidget *image = gtk_image_new_from_pixbuf(tile_buf[tile_index[i]]);
      gtk_tool_button_set_icon_widget(GTK_TOOL_BUTTON(item), image);
      gtk_toolbar_insert(GTK_TOOLBAR(self->priv->toolbar), item, i);
      group = gtk_radio_tool_button_get_group(GTK_RADIO_TOOL_BUTTON(item));
      self->priv->toolbar_tiles =
	g_slist_append(self->priv->toolbar_tiles, item);
    }

  gtk_box_pack_start(GTK_BOX(self), self->priv->toolbar, FALSE, TRUE, 0);
  gtk_widget_show_all(self->priv->toolbar);
}
