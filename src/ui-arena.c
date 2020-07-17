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
  GtkDrawingArea *arena;
  GtkLabel *filelabel;

  Map *map;

  int width;
  int height;

  GAsyncQueue *animation_queue;

  gulong connected_signals[LAST_CONN_SIGNAL];
};

G_DEFINE_TYPE_WITH_CODE(UIArena, ui_arena, GTK_TYPE_BOX, G_ADD_PRIVATE(UIArena))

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

  g_signal_connect(G_OBJECT(self->priv->arena), "draw",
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

  /* Add the Graphical Map and File Label to UIArean */
  gtk_box_set_homogeneous(GTK_BOX(self), FALSE);
  gtk_box_pack_start(GTK_BOX(self), head, FALSE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(self), GTK_WIDGET(self->priv->arena), TRUE, TRUE, 0);
  gtk_widget_show(GTK_WIDGET(self->priv->arena));
  gtk_widget_show(lab);
  gtk_widget_show(GTK_WIDGET(self->priv->filelabel));
  gtk_widget_show(head);
}

static void
ui_arena_class_init(UIArenaClass *klass)
{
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
ui_arena_new(Map *map)
{
  UIArena* arena = UI_ARENA(g_object_new(UI_TYPE_ARENA, NULL));

  if(NULL != map)
    {
      g_return_val_if_fail(G_IS_MAP(map), NULL);
      ui_arena_set_map(arena, map);
    }

  return GTK_WIDGET(arena);
}
