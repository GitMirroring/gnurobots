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

#include <gio/gio.h>
#include <glib.h>

#include "configs.h"
#include "map.h"

struct _MapPrivate
{
  MapLoc 	**_map;
  gint          max_x;
  gint          max_y;
  gboolean      mass_update;
  gchar         *map_filename;
  GSList        *robot_starting_locs;
};

enum map_properties
  {
   MAP_PROP_ZERO,
   MAP_PROP_MAX_X,
   MAP_PROP_MAX_Y,
   MAP_PROP_LAST_PROP
  };

G_DEFINE_TYPE(Map, map, G_TYPE_OBJECT);

enum
{
 MAP_UPDATE,
 MAP_MOVE,
 LAST_SIGNAL
};

static guint map_signals[LAST_SIGNAL] = {0};
static gboolean map_update_signal_set = FALSE;

struct _MapThing
{
  gchar    thing_type;
  gint     thing_orientation;
  gpointer thing;
};
typedef struct _MapThing MapThing;

struct _MapLoc
{
  gboolean  is_wall;
  MapThing* thing;
};
typedef struct _MapLoc MapLoc;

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

  g_free (self->priv->map_filename);

  /* Free the map if any */
  if (self->priv->_map != NULL)
    {
      for (guint x = 0; x < map_get_max_x(self); x++)
	{
	  g_free (self->priv->_map[x]);
	}
      g_free (self->priv->_map);
    }

  g_slist_free_full(self->priv->robot_starting_locs, g_free);
  self->priv->robot_starting_locs = NULL;
  g_free(self->priv);
  /* Always chain up to the parent finalize function to complete object
   * destruction. */
  G_OBJECT_CLASS (map_parent_class)->finalize (obj);
}

static void
map_set_property(GObject *object, guint prop_id, const GValue *value,
	GParamSpec *pspec)
{
  Map *map;

  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(G_IS_MAP(object));

  map = MAP(object);

  switch (prop_id)
    {
    case MAP_PROP_MAX_X:
      map->priv->max_x = g_value_get_int(value);
      break;
    case MAP_PROP_MAX_Y:
      map->priv->max_y = g_value_get_int(value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
      break;
    }
}

static void
map_get_property(GObject *object, guint prop_id, GValue *value,
	GParamSpec *pspec)
{
  Map *map;

  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(G_IS_MAP(object));

  map = MAP(object);

  switch (prop_id)
    {
    case MAP_PROP_MAX_X:
      g_value_set_int(value, map->priv->max_x);
      break;
    case MAP_PROP_MAX_Y:
      g_value_set_int(value, map->priv->max_y);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
      break;
    }
}

void
map_class_init (MapClass *klass)
{
  GObjectClass *gobject_class;

  gobject_class = G_OBJECT_CLASS(klass);
  gobject_class->constructed = map_constructed;
  gobject_class->finalize = map_finalize;
  gobject_class->set_property = map_set_property;
  gobject_class->get_property = map_get_property;

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), MAP_PROP_MAX_X,
     g_param_spec_int("max_x",
		      "Maximum X",
		      "Maximum X-value for the map.",
		      0, G_MAXINT, DEFAULT_MAP_COLUMNS,
		      G_PARAM_READWRITE | G_PARAM_CONSTRUCT));
  g_object_class_install_property
    (G_OBJECT_CLASS(klass), MAP_PROP_MAX_Y,
     g_param_spec_int("max_y",
		      "Maximum Y",
		      "Maximum Y-value for the map.",
		      0, G_MAXINT, DEFAULT_MAP_ROWS,
		      G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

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

gboolean
map_init_map(Map *self)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);

  g_slist_free_full(self->priv->robot_starting_locs, g_free);
  self->priv->robot_starting_locs = NULL;
  if(NULL != self->priv->map_filename)
    {
      g_free(self->priv->map_filename);
      self->priv->map_filename = NULL;
    }

  gint max_x = map_get_max_x(self);
  gint max_y = map_get_max_y(self);
  if(max_x == 0 || max_y == 0) {
    g_error("map_init_map: attempt to initialize map before setting max_x (%d) and max_y (%d).", max_x, max_y);
    return(FALSE);
  }

  /* Free the map if any */
  if (self->priv->_map != NULL)
    {
      for (guint x = 0; x < max_x; x++)
	{
	  g_free (self->priv->_map[x]);
	}
      g_free (self->priv->_map);
    }

  /* Allocate the map structure according to the new size */
  self->priv->_map = g_malloc0 (max_x * sizeof (MapLoc **));

  for (guint x = 0; x < max_x; x++)
    {
      self->priv->_map[x] = g_malloc0 (max_y * sizeof (MapLoc));
    }

  /* Set Reasonable Starting Values (all walls) */
  self->priv->mass_update = TRUE;
  for (guint x = 0; x < max_x; x++)
    {
      for (guint y = 0; y < max_y; y++)
	{
	  map_set_loc(self, x, y, TRUE);
	}
    }
  self->priv->mass_update = FALSE;
  return(TRUE);
}

void
map_init (Map *self)
{
  self->priv = g_malloc(sizeof(MapPrivate));
  self->priv->_map = NULL;
  self->priv->max_x = 0;
  self->priv->max_y = 0;
  self->priv->mass_update = FALSE;
  self->priv->map_filename = NULL;
  self->priv->robot_starting_locs = NULL;
}

gboolean
map_remove_thing(Map *self, gint x, gint y)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);

  gboolean retval = FALSE;
  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      g_free(self->priv->_map[x][y].thing);
      self->priv->_map[x][y].thing = NULL;
      retval = TRUE;
    }
  else
    {
      g_error("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
	      x, map_get_max_x(self), y, map_get_max_y(self));
    }

  if(retval && ! self->priv->mass_update)
    g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return retval;
}

gboolean
map_place_thing(Map *self, gint x, gint y,
		gint thing_type, gint orientation, gpointer thing)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);

  gboolean retval = FALSE;
  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      if(self->priv->_map[x][y].thing == NULL)
	{
	  self->priv->_map[x][y].thing = g_malloc(sizeof(MapThing));
	}
      self->priv->_map[x][y].thing->thing_type = thing_type;
      self->priv->_map[x][y].thing->thing_orientation = orientation;
      self->priv->_map[x][y].thing->thing = thing;
      retval = TRUE;
    }
  else
    {
      g_error("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
	      x, map_get_max_x(self), y, map_get_max_y(self));
    }

  if(retval && ! self->priv->mass_update)
    g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return retval;
}

gboolean
map_set_loc(Map *self, gint x, gint y, gboolean is_wall)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);
  g_return_val_if_fail(NULL != self, FALSE);

  gboolean retval = TRUE;

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      self->priv->_map[x][y].is_wall = is_wall ? TRUE : FALSE;
    }
  else
    {
      g_error("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
	      x, map_get_max_x(self), y, map_get_max_y(self));
      retval = FALSE;
    }

  if(retval && ! self->priv->mass_update)
    g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return(retval);
}

gboolean
map_move(Map *self, gint origin_x, gint origin_y, gint dest_x, gint dest_y)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);

  if(origin_x < 0 || origin_x >= self->priv->max_x ||
     origin_y < 0 || origin_y >= self->priv->max_y ||
     dest_x < 0 || dest_x >= self->priv->max_x ||
     dest_y < 0 || dest_y >= self->priv->max_y)
    return(FALSE);

  self->priv->mass_update = TRUE;
  gboolean retval = FALSE;
  g_free(self->priv->_map[dest_x][dest_y].thing);
  self->priv->_map[dest_x][dest_y].thing = self->priv->_map[origin_x][origin_y].thing;
  self->priv->_map[origin_x][origin_y].thing = NULL;
  retval = TRUE;

  if(retval)
    {
      MapMove *move = g_malloc(sizeof(MapMove));

      move->thing = map_get_loc(self, dest_x, dest_y);
      move->origin_x = origin_x;
      move->origin_y = origin_y;
      move->dest_x = dest_x;
      move->dest_y = dest_y;
      g_signal_emit(self, map_signals[MAP_MOVE], 0, move);
      g_free(move); // Assume handlers copy move
    }
  self->priv->mass_update = FALSE;

  return(retval);
}

gboolean
map_get_loc(Map *self, gint x, gint y)
{
  g_return_val_if_fail(G_IS_MAP(self), -1);
  g_return_val_if_fail(NULL != self, -1);

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      return(self->priv->_map[x][y].is_wall);
    }
  else
    {
      g_printerr("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
		 x, map_get_max_x(self), y, map_get_max_y(self));
      exit(EXIT_FAILURE);
    }
}

gint
map_get_thing_orientation(Map *self, gint x, gint y)
{
  g_return_val_if_fail(G_IS_MAP(self), -1);
  g_return_val_if_fail(NULL != self, -1);

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      if(NULL == self->priv->_map[x][y].thing)
	{
	  g_warning("map_get_thing_orientation: orientation requested for location that does not have anything in it (%d, %d)", x, y);
	  return(-1);
	}
      else
	{
	  return(self->priv->_map[x][y].thing->thing_orientation);
	}
    }
  else
    {
      g_printerr("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
		 x, map_get_max_x(self), y, map_get_max_y(self));
      exit(EXIT_FAILURE);
    }
}

gboolean
map_find_thing(Map *self, gpointer thing, gint* x, gint *y, gint *orientation)
{
  g_return_val_if_fail(G_IS_MAP(self), -1);
  g_return_val_if_fail(NULL != self, -1);

  if(NULL == thing)
    return FALSE; // Not being asked to do anything

  gboolean found = FALSE;
  for(gint iter_x = 0; iter_x < map_get_max_x(self) && ! found; iter_x++)
    {
      for(gint iter_y = 0; iter_y < map_get_max_y(self) && ! found; iter_y++)
	{
	  if(NULL != self->priv->_map[iter_x][iter_y].thing)
	    {
	      if(thing == self->priv->_map[iter_x][iter_y].thing->thing)
		{
		  found = TRUE;
		  if(NULL != x)
		    *x = iter_x;
		  if(NULL != y)
		    *y = iter_y;
		  if(NULL != orientation)
		    *orientation =
		      map_get_thing_orientation(self, iter_x, iter_y);
		}
	    }
	}
    }
  return found;
}

gint
map_compute_clockwise_turn(gint orientation, gint num_turns)
{
  if(orientation < 0 || orientation > 3)
    g_warning("map_compute_clockwise_turn given an out of range orientation %d", orientation);

  gint new_dir = (orientation + num_turns) % 4;
  if (new_dir < 0)
    {
      /* Get a positive orientation by doing a full 4 turns clockwise */
      new_dir = new_dir + 4;
    }
  g_assert(new_dir >= 0 && new_dir < 4);

  return new_dir;
}

gboolean
map_thing_turn_clockwise(Map *self, gint x, gint y, gint num_turns)
{
  g_return_val_if_fail(G_IS_MAP(self), FALSE);

  gint orientation = map_get_thing_orientation(self, x, y);

  if(-1 == orientation)
    return FALSE; // Did not find anything to rotate in this location.

  if(num_turns == 0)
    return TRUE;

  self->priv->_map[x][y].thing->thing_orientation = map_compute_clockwise_turn(orientation, num_turns);

  // TODO: mod the update signal to say what got update to reduce map redraws
  g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);

  return TRUE;
}

gchar
map_get_loc_thing_char(Map *self, gint x, gint y)
{
  g_return_val_if_fail(G_IS_MAP(self), -1);
  g_return_val_if_fail(NULL != self, -1);

  if(x >= 0 && x < map_get_max_x(self) &&
     y >= 0 && y < map_get_max_y(self))
    {
      if(NULL == self->priv->_map[x][y].thing)
	{
	  if(map_get_loc(self, x, y))
	    return(WALL);
	  else
	    return(SPACE);
	}
      else
	{
	  return(self->priv->_map[x][y].thing->thing_type);
	}
    }
  else
    {
      g_error("Map reference out of range x: %d (max %d); y: %d (max %d)\n",
		 x, map_get_max_x(self), y, map_get_max_y(self));
      return -1;
    }
}

/* fload_map - loads a map file into memory. */
static void
map_load_stream (Map *self, GFileInputStream *stream, GError **error)
{
  g_return_if_fail(G_IS_MAP (self));

  gint row = 0, col = 0;

  gint max_x = map_get_max_x(self);
  gint max_y = map_get_max_y(self);

  self->priv->mass_update = TRUE;
  /* Read the map file */
  gssize bytesread;
  gchar buffer[1] = "\0";
  GError *inner_error = NULL;
  while ((bytesread = g_input_stream_read (G_INPUT_STREAM(stream), buffer, 1, NULL, &inner_error)) > 0)
  {
    if(NULL != inner_error)
      {
	g_error("map_load_stream: Failure to read from GFileInputStream.");
	g_propagate_error(error, inner_error);
	break;
      }
    else if(buffer[0] == '\n')
      {
	++row;
	col = 0;
      }
    else if(col >= max_x)
      {
	// flush data past the max col size of the map
      }
    else
      {
	switch(buffer[0])
	  {
	  case SPACE:
	    map_set_loc(self, col, row, FALSE);
	    map_remove_thing(self, col, row);
	    break;
	  case WALL:
	    map_set_loc(self, col, row, TRUE);
	    map_remove_thing(self, col, row);
	    break;
	  case BADDIE:
	  case PRIZE:
	  case FOOD:
	    map_set_loc(self, col, row, FALSE);
	    map_place_thing(self, col, row, buffer[0], NORTH, NULL);
	    break;
	  case ROBOT:
	    map_set_loc(self, col, row, FALSE);
	    /* Add to a list to be used by map_auto_place_robot later */
	    MapCoords *coords = g_malloc(sizeof(MapCoords));
	    coords->x = col;
	    coords->y = row;
	    self->priv->robot_starting_locs =
	      g_slist_append(self->priv->robot_starting_locs, coords);
	    break;
	  default:
	    g_error("map_load_stream: Unknown character in file: %d", buffer[0]);
	    map_set_loc(self, col, row, FALSE);
	    map_remove_thing(self, col, row);
	  }
	++col;
      }
    if (row >= max_y) /* the map is filled */
      break;
  }             /* while fgetc */
  self->priv->mass_update = FALSE;
}

gint
map_get_max_x(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), -1);

  return(self->priv->max_x);
}

gint
map_get_max_y(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), -1);

  return(self->priv->max_y);
}

Map *
map_new_blank (gint num_rows, gint num_cols)
{
  if(num_rows < 1 || num_cols < 1)
    {
      g_error("map_new_blank: invalid values given for num_rows and/or num_cols (%d, %d)\n", num_rows, num_cols);
      return(NULL);
    }
  
  Map *map = MAP(g_object_new (map_get_type(),
			       "max_x", num_cols,
			       "max_y", num_rows,
			       NULL));
  map_init_map(map);

  return(map);
}

gboolean
map_load_filename (Map *self, const gchar *map_file, GError **error)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  if(map_get_max_x(self) == 0 || map_get_max_y(self) == 0) {
    g_error("map_load_filename: attempt to load file before initializing max_x and max_y.");
    return(FALSE);
  }

  map_init_map(self);

  GFile *file = g_file_new_for_path(map_file);

  gboolean retval = FALSE;
  GError *inner_error = NULL;
  GFileInputStream *stream = g_file_read(file, NULL, &inner_error);
  if (NULL == inner_error)
  {
    map_load_stream(self, stream, &inner_error);
    g_input_stream_close (G_INPUT_STREAM(stream), NULL, NULL);
    g_object_unref(stream);

    if(NULL == inner_error)
      {
	self->priv->map_filename = g_strdup(map_file);
	retval = TRUE;
      }
    else
      {
	g_propagate_error(error, inner_error);
	retval = FALSE;
      }
  }
  else /* else, no file to open */
  {
    g_propagate_error(error, inner_error);
    retval = FALSE;
  }
  g_object_unref(file);

  g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return retval;
}

gchar*
map_get_filename(Map *self)
{
  g_return_val_if_fail(G_IS_MAP (self), NULL);

  return(g_strdup(self->priv->map_filename));
}

static gboolean
map_save_stream(Map *self, GFileOutputStream *stream, GError **error)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  GError *inner_error = NULL;

  gchar buffer[1] = "\0";
  for(gint y = 0; y < map_get_max_y(self); y++)
    {
      for(gint x = 0; x < map_get_max_x(self); x++)
	{
	  gchar loc_char = map_get_loc_thing_char(self, x, y);
	  buffer[0] = loc_char;
	  g_output_stream_write(G_OUTPUT_STREAM(stream), buffer, 1, NULL, &inner_error);
	  if(NULL != inner_error)
	    {
	      g_propagate_error(error, inner_error);
	      return FALSE;
	    }
	  buffer[0] = '\0';
	}
      buffer[0] = '\n';
      g_output_stream_write(G_OUTPUT_STREAM(stream), buffer, 1, NULL, &inner_error);
      buffer[0] = '\0';
    }

  return TRUE;
}

gboolean
map_save_filename (Map *self, const gchar *filename, GError **error)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  if(map_get_max_x(self) == 0 || map_get_max_y(self) == 0) {
    g_error("map_load_filename: attempt to save file before initializing max_x and max_y.");
    return(FALSE);
  }
  if(NULL == filename)
    {
      g_set_error (error,
                   0, // error domain
                   ERROR_MAP_FILENAME_NULL, // error code
                   "Filename not set (is NULL).");
      return FALSE;
    }

  GFile *file = g_file_new_for_path(filename);

  gboolean retval = FALSE;
  GError *inner_error = NULL;
  GFileOutputStream *stream =
    g_file_replace(file, NULL, FALSE, G_FILE_CREATE_NONE, NULL, &inner_error);
  if (NULL == inner_error)
  {
    map_save_stream(self, stream, &inner_error);
    if(NULL == inner_error)
      {
	if(filename != self->priv->map_filename)
	  self->priv->map_filename = g_strdup(filename);
	retval = TRUE;
      }
    else
      {
	g_propagate_error(error, inner_error);
	retval = FALSE;
      }
    g_output_stream_close (G_OUTPUT_STREAM(stream), NULL, NULL);
    g_object_unref(stream);
  }
  else /* else, no file to open */
  {
    g_propagate_error(error, inner_error);
    retval = FALSE;
  }
  g_object_unref(file);

  g_signal_emit(self, map_signals[MAP_UPDATE], 0 /* details */);
  return retval;
}

gboolean
map_save (Map *self, GError **error)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  if(map_get_max_x(self) == 0 || map_get_max_y(self) == 0) {
    g_error("map_load_filename: attempt to save file before initializing max_x and max_y.");
    return FALSE;
  }

  GError *inner_error = NULL;
  map_save_filename(self, self->priv->map_filename, &inner_error);
  if (NULL != inner_error)
    {
      g_propagate_error(error, inner_error);
      return FALSE;
    }
  else
    {
      return TRUE;
    }
}

/* Sequence of positive coords closest to origin given. */
static MapCoords*
map_iterate_pyramid(Map *self, gint x, gint y, gint max_x, gint max_y, gchar on_loc_thing_char)
{
  if(x > max_x && y > max_y)
    return NULL;

  if(x >= 0 && x < max_x &&
     y >= 0 && y < max_y)
    {
      if(on_loc_thing_char == map_get_loc_thing_char(self, x, y))
	{
	  MapCoords *coords = g_malloc(sizeof(MapCoords));
	  coords->x = x;
	  coords->y = y;
	  return coords;
	}
    }
  if(x == 0)
    {
      return map_iterate_pyramid(self, y + 1, 0, max_x, max_y, on_loc_thing_char);
    }
  else
    {
      return map_iterate_pyramid(self, x - 1, y + 1, max_x, max_y, on_loc_thing_char);
    }
}

gboolean
map_auto_place_thing_on(Map *self, gint thing_char, gint orientation, gpointer thing, gchar on_loc_thing_char)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  MapCoords *coords = map_iterate_pyramid(self, 0, 0,
					  map_get_max_x(self),
					  map_get_max_y(self),
					  on_loc_thing_char);

  if(NULL != coords)
    {
      return map_place_thing(self, coords->x, coords->y, thing_char, orientation, thing);
    }
  else
    {
      return FALSE;
    }
}

gboolean
map_auto_place_robot(Map *self, gpointer robot)
{
  g_return_val_if_fail(G_IS_MAP (self), FALSE);

  if(NULL == robot)
    return FALSE;

  gboolean retval = FALSE;
  if(NULL != self->priv->robot_starting_locs)
    { /* There are robot starting locs available in the map */
      MapCoords *coords = g_slist_nth_data(self->priv->robot_starting_locs, 0);
      if(ROBOT != map_get_loc_thing_char(self, 1, 1))
	{
	  self->priv->robot_starting_locs =
	    g_slist_remove(self->priv->robot_starting_locs, coords);
	  retval = map_place_thing(self, coords->x, coords->y,
				   ROBOT, EAST, robot);
	  g_free(coords);
	  return retval;
	}
      else
	{ /* There's already a robot there, so remove coords from
	     robot_starting_locs and try again */
	  self->priv->robot_starting_locs =
	    g_slist_remove(self->priv->robot_starting_locs, coords);
	  g_free(coords);
	  retval = map_auto_place_robot(self, robot);
	}
    }
  else
    {
      gchar place_priority[] = {SPACE, PRIZE, FOOD, BADDIE, '\0'};
      for(gint priority = 0; place_priority[priority] != '\0'; priority++)
	{
	  if(map_auto_place_thing_on(self, ROBOT, EAST, robot, place_priority[priority]))
	    return TRUE;
	}
    }

  /* If all else fails, just put it in 1, 1 as long as there isn't
     already a robot there */
  if(ROBOT != map_get_loc_thing_char(self, 1, 1))
    {
      map_set_loc(self, 1, 1, FALSE); /* Make sure 1, 1 isn't a wall */
      return map_place_thing(self, 1, 1, ROBOT, EAST, robot);
    }
  else
    {
      return FALSE;
    }
}

gboolean
map_compute_facing_coords(gint from_x, gint from_y, gint orientation, gint* facing_x, gint* facing_y)
{
  gboolean retval = FALSE;
  if(NULL != facing_x)
    *facing_x = -1;
  if(NULL != facing_y)
    *facing_y = -1;

  switch (orientation)
    {
    case NORTH:				/* N */
      if(NULL != facing_y)
	*facing_y = from_y - 1;
      if(NULL != facing_x)
	*facing_x = from_x;
      retval = TRUE;
      break;
    case EAST:					/* E */
      if(NULL != facing_x)
	*facing_x = from_x + 1;
      if(NULL != facing_y)
	*facing_y = from_y;
      retval = TRUE;
      break;
    case SOUTH:				/* S */
      if(NULL != facing_y)
	*facing_y = from_y + 1;
      if(NULL != facing_x)
	*facing_x = from_x;
      retval = TRUE;
      break;
    case WEST:					/* W */
      if(NULL != facing_x)
	*facing_x = from_x - 1;
      if(NULL != facing_y)
	*facing_y = from_y;
      retval = TRUE;
      break;
    }
  return retval;
}
