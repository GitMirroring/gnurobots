/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * This file is part of GNU Robots.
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

#ifndef __MAP_H__
#define __MAP_H__

#include <glib-object.h>
#include <glib.h>

G_BEGIN_DECLS

/** Normal GObject function to get the type (makes G_TYPE_MAP work,
 * for instance).
 */
GType map_get_type(void) G_GNUC_CONST;

#define G_TYPE_MAP			  map_get_type()

#define G_IS_MAP(obj)		  G_TYPE_CHECK_INSTANCE_TYPE((obj),	\
                                  G_TYPE_MAP)
#define G_IS_MAP_CLASS(klass) G_TYPE_CHECK_CLASS_TYPE((klass), G_TYPE_MAP)
#define MAP_GET_CLASS(obj)	  G_TYPE_INSTANCE_GET_CLASS((obj), \
                                  G_TYPE_MAP, MapClass)
#define MAP(obj)			  G_TYPE_CHECK_INSTANCE_CAST((obj), \
                                  G_TYPE_MAP, Map)
#define MAP_CLASS(klass)	  G_TYPE_CHECK_CLASS_CAST((klass), \
                                  G_TYPE_MAP, MapClass)

typedef struct _Map Map;
typedef struct _MapClass MapClass;

typedef struct _MapLoc MapLoc;
typedef struct _MapPrivate MapPrivate;

struct _Map {
  GObject 	object;

  /* The actual Map all values should be treated as private */
  MapPrivate    *priv;
};

struct _MapClass {
  GObjectClass	parent_class;
};

typedef struct _MapMove MapMove;

struct _MapMove {
  gchar thing;
  gint origin_x;
  gint origin_y;
  gint dest_x;
  gint dest_y;
};

typedef struct _MapCoords MapCoords;

struct _MapCoords {
  gint x;
  gint y;
};

/* Helper function to generate a new map */
Map *    map_new_blank (gint max_x, gint max_y);

/* Our object methods */

/* Methods for Mass Update and Load */
gboolean map_init_map(Map *self);
gboolean map_load_filename(Map *self, const gchar *filename);

gint     map_get_max_x(Map *self);
gint     map_get_max_y(Map *self);

/* Set and Get Locations as Walls or Spaces */

gboolean map_set_loc(Map *self, gint x, gint y, gboolean is_wall);
gboolean map_get_loc(Map *self, gint x, gint y);

/* Manipulating Things in Locations */

gboolean map_remove_thing(Map *self, gint x, gint y);
gboolean map_place_thing(Map *self, gint x, gint y, gint thing_type,
			 gint orientation, gpointer thing);
gboolean map_auto_place_thing_on(Map *self, gint thing_char,
				 gint orientation, gpointer thing,
				 gchar on_loc_thing_char);
gboolean map_auto_place_robot(Map *self, gpointer robot);
gboolean map_thing_turn_clockwise(Map *self, gint x, gint y, gint num_turns);
gboolean map_move(Map *self, gint origin_x, gint origin_y,
		  gint dest_x, gint dest_y);
gint     map_get_thing_orientation(Map *self, gint x, gint y);

/* Inquiry */

gchar    map_get_loc_thing_char(Map *self, gint x, gint y);
gboolean map_find_thing(Map *self, gpointer thing,
			gint* x, gint* y, gint* orientation);
gchar*   map_get_filename(Map *self);

/* Helper function for dealing with direction logic */
gboolean map_compute_clockwise_turn(gint orientation, gint num_turns);
gboolean map_compute_facing_coords(gint from_x, gint from_y, gint orientation,
				   gint* facing_x, gint* facing_y);

G_END_DECLS

#endif /* __MAP_H__ */
