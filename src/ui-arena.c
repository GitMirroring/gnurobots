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
#include "grobot.h"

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
#include <glib/gprintf.h>

extern GRobot *robot;

#define TILE_SIZE	16

enum conn_signals
{
	MAP_UPDATE,
	MAP_MOVE,
	ROBOT_UPDATE,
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

struct _UIArenaPrivate
{
  Map *map;
  GRobot *robot;

  GdkPixbuf *buf;

  int width;
  int height;

  gulong connected_signals[LAST_CONN_SIGNAL];
};

#define UI_ARENA_GET_PRIVATE(obj) \
    G_TYPE_INSTANCE_GET_PRIVATE(obj, UI_TYPE_ARENA, UIArenaPrivate)

G_DEFINE_TYPE(UIArena, ui_arena, GTK_TYPE_DRAWING_AREA)

GtkWidget *
ui_arena_new()
{
	return GTK_WIDGET(g_object_new(UI_TYPE_ARENA, NULL));
}

static void
ui_arena_load_images()
{
  for(gint i = 0; i < TILE_LAST; i++)
    {
      tile_buf[i] = gdk_pixbuf_new_from_xpm_data(xpm[i]);
    }
}

static gboolean
ui_arena_expose(GtkWidget *widget, GdkEventExpose *event, UIArena *arena)
{
  ui_arena_draw(UI_ARENA(widget));

  return FALSE;
}

static void
ui_arena_init(UIArena *arena)
{
	arena->priv = UI_ARENA_GET_PRIVATE(arena);

	arena->priv->map = NULL;
	arena->priv->width = 400;
	arena->priv->height = 200;

	gtk_widget_set_size_request(GTK_WIDGET(arena),
				    arena->priv->width,
				    arena->priv->height);

	g_signal_connect(G_OBJECT(arena), "expose_event",
		G_CALLBACK(ui_arena_expose), arena);

	gtk_widget_set_events(GTK_WIDGET(arena),
		GDK_EXPOSURE_MASK | GDK_BUTTON_PRESS_MASK);
}

static void
ui_arena_class_init(UIArenaClass *klass)
{
  ui_arena_load_images();
  g_type_class_add_private(G_OBJECT_CLASS(klass),
			   sizeof(UIArenaPrivate));
}

static void
ui_arena_draw_tile(cairo_t *cr, GdkPixbuf *tile, gint x, gint y)
{
  gdk_cairo_set_source_pixbuf (cr, tile, x, y);
  cairo_rectangle(cr, x, y,
		  gdk_pixbuf_get_width(tile), gdk_pixbuf_get_height(tile));
  cairo_fill(cr);
}

static void
ui_arena_on_map_update(Map *map, gpointer data)
{
  g_return_if_fail(IS_UI_ARENA(data));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_draw), data);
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
  switch(map_get_loc(self->priv->map, x, y))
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
      switch(g_robot_get_dir(self->priv->robot))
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
	  g_warning("ui_arena_get_loc_tile_index: unexpected robot dir %d", g_robot_get_dir(self->priv->robot));
	}
      break;
    default:
      retval = TILE_WALL;
      g_warning("ui_arena_get_loc_tile_index: unexpected tile %d", map_get_loc(self->priv->map, x, y));
    }
  return(retval);
}

void
ui_arena_draw(UIArena *arena)
{
  cairo_t *cr = gdk_cairo_create((GTK_WIDGET(arena))->window);
  gint col, row;

  gint num_cols = map_get_max_x(arena->priv->map);
  gint num_rows = map_get_max_y(arena->priv->map);
  for (row = 0; row < num_rows; row++)
    {
      for (col = 0; col < num_cols; col++)
	{
	  ui_arena_draw_tile(cr,
			     tile_buf[ui_arena_get_loc_tile_index(arena, col, row)],
			     col * TILE_SIZE,
			     row * TILE_SIZE);
	}
    }

  gtk_widget_queue_draw(GTK_WIDGET(arena));

  cairo_destroy(cr);
}

void
ui_arena_update_status_unmarshal(gpointer data_wrapper[])
{
  GRobot_change *change = data_wrapper[1];
  // Probably only needed for turning right now
  // TODO: (orientation and position should be owned by MAP so that the map updates handle this)
  if(g_strcmp0("robot-turn", change->status_message) == 0)
    ui_arena_draw(UI_ARENA(data_wrapper[0]));

  g_free(change);
  g_free(data_wrapper);
}

void
ui_arena_on_stats_update(GRobot *robot, gpointer param, gpointer data)
{
  g_return_if_fail(IS_UI_ARENA(data));
  /* TODO: this check currently won't work because G_IS_ROBOT isn't fully defined in grobot.h
  g_return_if_fail(G_IS_ROBOT(robot)); */

  gpointer* data_wrapper;
  data_wrapper = g_malloc(sizeof(gpointer) * 2);
  data_wrapper[0] = data;
  data_wrapper[1] = g_memdup(param, sizeof(GRobot_change));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_update_status_unmarshal), data_wrapper);
}

void
ui_arena_set_robot(UIArena *arena, GRobot *robot)
{
  g_return_if_fail(IS_UI_ARENA(arena));
  g_return_if_fail(G_IS_ROBOT(robot));

  arena->priv->robot = g_object_ref(robot);
  /* TODO: could use this function to place the robot in its initial position */
  gtk_widget_set_size_request(GTK_WIDGET(arena), arena->priv->width,
			      arena->priv->height);
  arena->priv->connected_signals[ROBOT_UPDATE] =
    g_signal_connect(robot,
		     "robot-stats-update",
		     G_CALLBACK(ui_arena_on_stats_update),
		     arena);
}

GRobot *ui_arena_get_robot(UIArena *arena)
{
  g_return_val_if_fail(IS_UI_ARENA(arena), NULL);

  return(arena->priv->robot);
}

void ui_arena_move_robot(UIArena *arena, gint from_x, gint from_y,
	gint to_x, gint to_y)
{
  const static gint movement = TILE_SIZE / 16;
  guint8 distance = dist(from_x, from_y, to_x, to_y);
  guint w_x = to_x * TILE_SIZE, w_y = to_y * TILE_SIZE, tw_x, tw_y;
  gboolean ok;

  g_assert(distance <= 1);

  gint cdir = -1;
  if(from_y - to_y > 0 && from_x - to_x == 0)
    cdir = NORTH;
  else if(from_y - to_y < 0 && from_x - to_x == 0)
    cdir = SOUTH;
  else if(from_y - to_y == 0 && from_x - to_x > 0)
    cdir = WEST;
  else if(from_y - to_y == 0 && from_x - to_x < 0)
    cdir = EAST;

  gint bot_tile = TILE_ROBOT;
  switch (cdir)
    {
    case NORTH:
      tw_y = from_y - movement;
      bot_tile = TILE_ROBOT_NORTH;
      break;
    case SOUTH:
      tw_y = from_y + movement;
      bot_tile = TILE_ROBOT_SOUTH;
      break;
    case EAST:
      tw_x = from_x + movement;
      bot_tile = TILE_ROBOT_EAST;
      break;
    case WEST:
      tw_x = from_x - movement;
      bot_tile = TILE_ROBOT_WEST;
      break;
    default:
      bot_tile = TILE_ROBOT;
      g_printf("Weird unknown robot direction. I'm Confused.\n");
    }

  cairo_t *cr = gdk_cairo_create((GTK_WIDGET(arena))->window);
  /* Check if robot is moving within a single box */
  if (distance == 0)
    {
      ui_arena_draw_tile(cr, tile_buf[TILE_SPACE], from_x * TILE_SIZE,
			 from_y * TILE_SIZE);
      ui_arena_draw_tile(cr, tile_buf[bot_tile], to_x * TILE_SIZE,
			 to_y * TILE_SIZE);

      gtk_widget_queue_draw_area(GTK_WIDGET(arena), 0, 0,
				 arena->priv->width,	arena->priv->height);

      g_usleep(USLEEP_TIME);
      return;
    }

  from_x *= TILE_SIZE;
  from_y *= TILE_SIZE;
  tw_y = w_y;
  tw_x = w_x;

  while (1)
    {
      ui_arena_draw_tile(cr, tile_buf[TILE_SPACE], from_x, from_y);
      ui_arena_draw_tile(cr, tile_buf[bot_tile], tw_x, tw_y);

      ok = FALSE;
      if (tw_x < w_x)
	{
	  tw_x += movement;
	  ok = TRUE;
	}
      else if (tw_x > w_x)
	{
	  tw_x -= movement;
	  ok = TRUE;
	}
      if (tw_y < w_y)
	{
	  tw_y += movement;
	  ok = TRUE;
	}
      else if (tw_y > w_y)
	{
	  tw_y -= movement;
	  ok = TRUE;
	}

      gtk_widget_queue_draw_area(GTK_WIDGET(arena), 0, 0,
				 arena->priv->width,	arena->priv->height);
      gdk_window_process_all_updates();

      g_usleep(USLEEP_TIME / 16);

      if (!ok)
	break;
    }
  cairo_destroy(cr);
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

gint on_map_move_count = 0;
void ui_arena_on_map_move(Map *map, gpointer param, gpointer data)
{
  g_return_if_fail(IS_UI_ARENA(data));

  on_map_move_count++;

  gpointer* data_wrapper;
  data_wrapper = g_malloc(sizeof(gpointer) * 2);
  data_wrapper[0] = data;
  data_wrapper[1] = g_memdup(param, sizeof(MapMove));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_arena_move_robot_marshal), data_wrapper);
}

void ui_arena_set_map(UIArena *arena, Map *map)
{
  arena->priv->map = map;
  gint num_cols = map_get_max_x(arena->priv->map);
  gint num_rows = map_get_max_y(arena->priv->map);
  arena->priv->width = num_cols * TILE_SIZE;
  arena->priv->height = num_rows * TILE_SIZE + 32;

  gtk_widget_set_size_request(GTK_WIDGET(arena), arena->priv->width,
			      arena->priv->height);
  arena->priv->connected_signals[MAP_UPDATE] = g_signal_connect(map, "map-update", G_CALLBACK(ui_arena_on_map_update), arena);
  arena->priv->connected_signals[MAP_MOVE] = g_signal_connect(map, "map-move",   G_CALLBACK(ui_arena_on_map_move),   arena);
}
