/* Copyright (C) 1998 Jim Hall <jhall@freedos.org>
 * Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * GNU Robots Map object.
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

#include <stdio.h>

#include <glib.h>

#include "configs.h"
#include "map.h"

G_DEFINE_TYPE(Map, map, G_TYPE_OBJECT);

enum
{
 MAP_UPDATE,
 MAP_MOVE,
 LAST_SIGNAL
};

static guint map_signals[LAST_SIGNAL] = {0};
static gboolean map_update_signal_set = FALSE;

static void
map_constructed (GObject *obj)
{
  /* update the object state depending on constructor properties */

  /* Always chain up to the parent constructed function to complete object
   * initialisation. */
  G_OBJECT_CLASS (map_parent_class)->constructed (obj);
}

static void
map_finalize (GObject *obj)
{
  Map *self = MAP (obj);

  g_free (self->map_filename);

  /* Free the map if any */
  if (self->_map != NULL)
    {
      for (guint x = 0; x < map_get_max_x(self); x++)
	{
	  g_free (self->_map[x]);
	}
      g_free (self->_map);
    }

  /* Always chain up to the parent finalize function to complete object
   * destruction. */
  G_OBJECT_CLASS (map_parent_class)->finalize (obj);
}

static void
map_class_init (MapClass *klass)
{
  GObjectClass *gobject_class;

  gobject_class = G_OBJECT_CLASS(klass);
  gobject_class->constructed = map_constructed;
  gobject_class->finalize = map_finalize;

  map_signals[MAP_UPDATE] =
    g_signal_new("map-update",
		 G_TYPE_MAP,
		 G_SIGNAL_ACTION,
		 0,
                 NULL /* accumulator */,
                 NULL /* accumulator data */,
                 NULL /* C marshaller */,
                 G_TYPE_NONE /* return_type */,
                 0     /* n_params */,
                 NULL  /* param_types */);
  map_signals[MAP_MOVE] =
    g_signal_new("map-move",
		 G_TYPE_MAP,
		 G_SIGNAL_ACTION,
		 0,
                 NULL /* accumulator */,
                 NULL /* accumulator data */,
                 NULL /* C marshaller */,
                 G_TYPE_NONE /* return_type */,
                 1     /* n_params */,
                 G_TYPE_POINTER  /* param_types */);
  map_update_signal_set = TRUE;
}

gboolean map_init_map(Map *self)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);

  gint max_x = map_get_max_x(self);
  gint max_y = map_get_max_y(self);
  if(max_x == 0 || max_y == 0) {
    g_error("map_init_map: attempt to initialize map before setting max_x (%d) and max_y (%d).", max_x, max_y);
    return(FALSE);
  }

  /* Free the map if any */
  if (self->_map != NULL)
    {
      for (guint x = 0; x < max_x; x++)
	{
	  g_free (self->_map[x]);
	}
      g_free (self->_map);
    }

  /* Allocate the according to the new size */
  self->_map = g_malloc (max_x * sizeof (gint **));

  for (guint x = 0; x < max_x; x++)
    {
      self->_map[x] = g_malloc (max_y * sizeof (gint));
    }

  /* Set Reasonable Starting Values (all walls) */
  self->mass_update = TRUE;
  for (guint x = 0; x < max_x; x++)
    {
      for (guint y = 0; y < max_y; y++)
	{
	  map_set_loc(self, x, y, WALL);
	}
    }
  self->mass_update = FALSE;
  return(TRUE);
}

static void
map_init (Map *self)
{
  self->_map = NULL;
  self->max_x = 0;
  self->max_y = 0;
  self->mass_update = FALSE;
  self->map_filename = NULL;
}

gboolean
map_set_loc(Map *self, gint x, gint y, gchar thingchar)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);
  
  gboolean retval = TRUE;

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      switch (thingchar)
	{
	case SPACE:
	case WALL:
	case BADDIE:
	case PRIZE:
	case FOOD:
	case ROBOT:
	  self->_map[x][y] = thingchar;
	  break;
	default:
	  /* not a valid map char */
	  retval = FALSE;
	  break;
	}
    }
  else
    {
      g_printerr("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
		 x, map_get_max_x(self), y, map_get_max_y(self));
      exit(EXIT_FAILURE);
    }

  if(retval && ! self->mass_update)
    g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return(retval);
}

gboolean
map_move(Map *self, gint origin_x, gint origin_y, gint dest_x, gint dest_y)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);

  if(origin_x < 0 || origin_x >= self->max_x ||
     origin_y < 0 || origin_y >= self->max_y ||
     dest_x < 0 || dest_x >= self->max_x ||
     dest_y < 0 || dest_y >= self->max_y)
    return(FALSE);

  self->mass_update = TRUE;
  gboolean retval = FALSE;
  gchar thing = map_get_loc(self, origin_x, origin_y);
  if(map_set_loc(self, origin_x, origin_y, SPACE))
    {
      retval = map_set_loc(self, dest_x, dest_y, thing);
      if(!retval)
	{ // If we got here, the first map_set_loc succeeded, but
	  // we're now not going to be able to complete the move and
	  // emit a map-move event.  We'll emit the update signal so
	  // clients can know something happened.
	  g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
	}
    }

  if(retval)
    {
      MapMove *move = g_malloc(sizeof(MapMove));
      move->thing = thing;
      move->origin_x = origin_x;
      move->origin_y = origin_y;
      move->dest_x = dest_x;
      move->dest_y = dest_y;
      g_signal_emit(self, map_signals[MAP_MOVE], 0, move);
      g_free(move); // Assume handlers copy move
    }
  self->mass_update = FALSE;

  return(retval);
}

gchar
map_get_loc(Map *self, gint x, gint y)
{
  if(! G_IS_MAP(self))
    {
      g_printerr("map_get_loc attempted on non-map\n");
      exit(EXIT_FAILURE);
    }
  if(NULL == self)
    {
      g_printerr("map_get_loc attempted on NULL map\n");
      exit(EXIT_FAILURE);
    }

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      return(self->_map[x][y]);
    }
  else
    {
      g_printerr("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
		 x, map_get_max_x(self), y, map_get_max_y(self));
      exit(EXIT_FAILURE);
    }
}

/* fload_map - loads a map file into memory. */
static void
map_load_stream (Map *self, FILE *stream)
{
  g_return_if_fail(G_IS_MAP (self));

  gint row = 0, col = 0;

  gint max_x = map_get_max_x(self);
  gint max_y = map_get_max_y(self);

  self->mass_update = TRUE;
  /* Read the map file */
  gint ch;
  while ((ch = fgetc (stream)) != EOF)
  {
    if(ch == '\n')
      {
	++row;
	col = 0;
      }
    else if(col >= max_x)
      {
	// flush data past the max col size of the map
      }
    else if(map_set_loc(self, col, row, ch))
      {
	++col;
      }
    else if(map_set_loc(self, col, row, SPACE)) /* not a valid map char, but we'll add a space anyway */
      {
	++col;
      }

    if (row >= max_y) /* the map is filled */
      break;
  }             /* while fgetc */
  self->mass_update = FALSE;

  g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
}

static gboolean map_set_max_x(Map *self, const gint max_x)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);
  g_return_val_if_fail(NULL == self->_map, FALSE);
  g_return_val_if_fail(max_x > 0, FALSE);

  self->max_x = max_x;
  return(TRUE);
}

static gboolean map_set_max_y(Map *self, const gint max_y)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);
  g_return_val_if_fail(NULL == self->_map, FALSE);
  g_return_val_if_fail(max_y > 0, FALSE);

  self->max_y = max_y;
  return(TRUE);
}

gboolean map_get_max_x(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  return(self->max_x);
}

gboolean map_get_max_y(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  return(self->max_y);
}

Map *
map_new_blank (gint num_rows, gint num_cols)
{
  if(num_rows < 1 || num_cols < 1)
    {
      g_printerr("map_new_blank: invalid values given for num_rows and/or num_cols (%d, %d)\n", num_rows, num_cols);
      return(NULL);
    }
  
  Map *map = MAP(g_object_new (map_get_type(), NULL));
  if(map_set_max_x(map, num_cols) &&
     map_set_max_y(map, num_rows))
    map_init_map(map);
  else
    g_printerr("Failed to initialize map.\n");

  return(map);
}

gboolean
map_load_filename (Map *self, const gchar *map_file)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  if(map_get_max_x(self) == 0 || map_get_max_y(self) == 0) {
    g_error("map_load_filename: attempt to load file before initializing max_x and max_y.");
    return(FALSE);
  }

  FILE *stream;

  map_init_map(self);

  stream = fopen (map_file, "r");

  if (stream != NULL)
  {
    map_load_stream(self, stream);
    fclose (stream);

    self->map_filename = g_strdup(map_file);
    return(TRUE);
  }
  else /* else, no file to open */
  {
    g_warning ("Could not open map file: %s\n", map_file);
    return(FALSE);
  }
}

gchar* map_get_filename(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), NULL);

  return(g_strdup(self->map_filename));
}
