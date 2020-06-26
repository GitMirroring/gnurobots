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

#include "map.h"
#include "configs.h"

#include <stdlib.h>

#include <glib.h>
#include <glib/gprintf.h>

#include <math.h>

#include "grobot.h"
extern GRobot *robot;

#define TILE_SIZE	16

enum conn_signals
{
	MAP_UPDATE,
	MAP_MOVE,
	ROBOT_UPDATE,
	LAST_CONN_SIGNAL
};

struct _UIArenaPrivate
{
  Map *map;
  GRobot *robot;

  GdkPixbuf *buf;

  int width;
  int height;

  GdkPixbuf *space;
  GdkPixbuf *food;
  GdkPixbuf *wall;
  GdkPixbuf *prize;
  GdkPixbuf *baddie;
  GdkPixbuf *robotDirs[4];
  GdkPixbuf *robotPix;

  gulong connected_signals[LAST_CONN_SIGNAL];
};

#define UI_ARENA_GET_PRIVATE(obj) \
    G_TYPE_INSTANCE_GET_PRIVATE(obj, UI_TYPE_ARENA, UIArenaPrivate)

G_DEFINE_TYPE(UIArena, ui_arena, GTK_TYPE_DRAWING_AREA)

static gboolean ui_arena_expose(GtkWidget *widget, GdkEventExpose *event,
	UIArena *arena);
static gboolean ui_arena_configure(GtkWidget *widget,
	GdkEventConfigure *event, UIArena *arena);
static void put_tile(UIArena *arena, GdkPixbuf *image, gint x, gint y);

GtkWidget *
ui_arena_new()
{
	return GTK_WIDGET(g_object_new(UI_TYPE_ARENA, NULL));
}

static void
ui_arena_load_images(UIArena *self)
{
  self->priv->space = gdk_pixbuf_new_from_xpm_data(space_xpm);
  self->priv->food = gdk_pixbuf_new_from_xpm_data(food_xpm);
  self->priv->wall = gdk_pixbuf_new_from_xpm_data(wall_xpm);
  self->priv->prize = gdk_pixbuf_new_from_xpm_data(prize_xpm);
  self->priv->baddie = gdk_pixbuf_new_from_xpm_data(baddie_xpm);
  self->priv->robotDirs[0] = gdk_pixbuf_new_from_xpm_data(robot_north_xpm);
  self->priv->robotDirs[1] = gdk_pixbuf_new_from_xpm_data(robot_east_xpm);
  self->priv->robotDirs[2] = gdk_pixbuf_new_from_xpm_data(robot_south_xpm);
  self->priv->robotDirs[3] = gdk_pixbuf_new_from_xpm_data(robot_west_xpm);
  self->priv->robotPix = gdk_pixbuf_new_from_xpm_data(robot_xpm);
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

	ui_arena_load_images(arena);
}

static void
ui_arena_class_init(UIArenaClass *klass)
{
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

static gboolean
ui_arena_expose(GtkWidget *widget, GdkEventExpose *event, UIArena *arena)
{
  ui_arena_draw(UI_ARENA(widget));

  return FALSE;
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
		  switch(map_get_loc(arena->priv->map, col, row))
			{
			case '\0':
				ui_arena_draw_tile(cr, arena->priv->wall, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case SPACE:
				ui_arena_draw_tile(cr, arena->priv->space, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case FOOD:
				ui_arena_draw_tile(cr, arena->priv->food, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case PRIZE:
				ui_arena_draw_tile(cr, arena->priv->prize, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case WALL:
				ui_arena_draw_tile(cr, arena->priv->wall, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case BADDIE:
				ui_arena_draw_tile(cr, arena->priv->baddie, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			case ROBOT:
				ui_arena_draw_tile(cr, arena->priv->robotDirs[g_robot_get_dir(robot)], col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			default:
				ui_arena_draw_tile(cr, arena->priv->wall, col * TILE_SIZE,
					row * TILE_SIZE);
				break;
			}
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

/* note that hook_delete_thing(x,y) is the same as
 * hook_add_thing(x,y,space) */
void ui_arena_add_thing(UIArena *arena, gint x, gint y, gint thing)
{
	gint w_x, w_y;

	w_x = x * TILE_SIZE;
	w_y = y * TILE_SIZE;

	gdk_threads_enter ();

	cairo_t *cr = gdk_cairo_create((GTK_WIDGET(arena))->window);
	switch (thing)
	{
	case SPACE:
		ui_arena_draw_tile(cr, arena->priv->space, w_x, w_y);
		break;
	case FOOD:
		ui_arena_draw_tile(cr, arena->priv->food, w_x, w_y);
		break;
	case PRIZE:
		ui_arena_draw_tile(cr, arena->priv->prize, w_x, w_y);
		break;
	case WALL:
		ui_arena_draw_tile(cr, arena->priv->wall, w_x, w_y);
		break;
	case BADDIE:
		ui_arena_draw_tile(cr, arena->priv->baddie, w_x, w_y);
		break;
	case ROBOT:
		ui_arena_draw_tile(cr, arena->priv->robotDirs[g_robot_get_dir(robot)], w_x, w_y);
		break;
	default:
		ui_arena_draw_tile(cr, arena->priv->wall, w_x, w_y);
		break;
	}

	cairo_destroy(cr);
	gtk_widget_queue_draw_area(GTK_WIDGET(arena), 0, 0, arena->priv->width,
		arena->priv->height);

	gdk_threads_leave ();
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

	cairo_t *cr = gdk_cairo_create((GTK_WIDGET(arena))->window);
	/* Check if robot is moving within a single box */
	if (distance == 0)
	{
		ui_arena_draw_tile(cr, arena->priv->space, from_x * TILE_SIZE,
			from_y * TILE_SIZE);
		ui_arena_draw_tile(cr, arena->priv->robotDirs[cdir], to_x * TILE_SIZE,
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

	switch (cdir)
	{
	case NORTH:
		tw_y = from_y - movement;
		break;
	case SOUTH:
		tw_y = from_y + movement;
		break;
	case EAST:
		tw_x = from_x + movement;
		break;
	case WEST:
		tw_x = from_x - movement;
		break;
	default:
		g_printf("Weird unknown robot direction. I'm Confused.\n");
	}

	while (1)
	{
		ui_arena_draw_tile(cr, arena->priv->space, from_x, from_y);
		ui_arena_draw_tile(cr, arena->priv->robotDirs[cdir], tw_x, tw_y);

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
