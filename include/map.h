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

/** Use to test whether you have a valid Map*.
 */
#define G_IS_MAP(obj)		  G_TYPE_CHECK_INSTANCE_TYPE((obj), G_TYPE_MAP)
#define G_IS_MAP_CLASS(klass) G_TYPE_CHECK_CLASS_TYPE((klass), G_TYPE_MAP)
#define MAP_GET_CLASS(obj)	  G_TYPE_INSTANCE_GET_CLASS((obj), \
                                  G_TYPE_MAP, MapClass)
/** Use to cast to Map*.
 */
#define MAP(obj)		  G_TYPE_CHECK_INSTANCE_CAST((obj), G_TYPE_MAP, Map)
#define MAP_CLASS(klass)	  G_TYPE_CHECK_CLASS_CAST((klass), \
                                  G_TYPE_MAP, MapClass)

/** Main type for Maps in GNU Robots.
 */
typedef struct _Map Map;
typedef struct _MapClass MapClass;

typedef struct _MapLoc MapLoc;
typedef struct _MapPrivate MapPrivate;

struct _Map {
  GObject 	object; /*!< the Map's parent instance */

  MapPrivate    *priv; /*!< All values should be treated as private. */
};

struct _MapClass {
  GObjectClass	parent_class; /*!< the Map's parent class */
};

/** MapMove is used in the map-move signal to communicate information
 *  about a move on the map.
 */
typedef struct _MapMove MapMove;

/** MapMove is used in the map-move signal to communicate information
 *  about a move on the map.
 */
struct _MapMove {
  gchar thing;   /*!< The character reference describing the thing moved (usually it's the ROBOT). */
  gint origin_x; /*!< Origin x-value for the move. */
  gint origin_y; /*!< Origin y-value for the move. */
  gint dest_x;   /*!< Destination x-value for the move. */
  gint dest_y;   /*!< Destination y-value for the move. */
};

/** Struct to be used to pass around coordinates.
 */
typedef struct _MapCoords MapCoords;

/** Struct to be used to pass around coordinates.
 */
struct _MapCoords {
  gint x; /*!< x-coordinate */
  gint y; /*!< y-coordinate */
};

/** \defgroup MConstructor Map Constructor
 * @{
 */

/** Helper function to generate a new map.
 *
 * \param[in] max_x the maximum x value for the map.  max_x must be
 *            positive.
 * \param[in] max_y the maximum y value for the map.  max_y must be
 *            positive.
 *
 * \returns A new *Map initialized to all walls.
 */
Map *    map_new_blank (gint max_x, gint max_y);

/** @} */

/** \defgroup MMassUpdate Map Mass Update Methods
 * @{
 */

/** Initialize the map to all walls.
 *
 * Resets all the locations in self to be walls with no things in
 * them.
 *
 * \param[in, out] self the map to update
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_init_map(Map *self);
/** Load a new map from a file.
 *
 * Loads a new map from the given filename.  Uses the map's dimensions
 * from when the map was constructed.
 *
 * Initially all locations are set to be walls, so the load will add
 * itself into a map the size of map_get_max_x and map_get_max_y.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update
 * \param[in] filename the path and name of the file to save to.  It is
 *            safe to free this after the function completes.
 * \param[out] error a GError object representing details about errors
 *             encountered. error is set to NULL if the function is
 *             successful.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_load_filename(Map *self, const gchar *filename, GError **error);
/** Saves the map to filename.
 *
 * Saves the map to the given filename.
 *
 * Initially all locations are set to be walls, so the load will add
 * itself into a map the size of map_get_max_x and map_get_max_y.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update
 * \param[in] filename the path and name of the file to load.  It is
 *            safe to free this after the function completes.
 * \param[out] error a GError object representing details about errors
 *             encountered. error is set to NULL if the function is
 *             successful.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_save_filename(Map *self, const gchar *filename, GError **error);
/** Saves the map.
 *
 * Saves the map to the previously set filename.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update
 * \param[out] error a GError object representing details about errors
 *             encountered. error is set to NULL if the function is
 *             successful.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_save(Map *self, GError **error);

/** @} */

/** \defgroup MModify Map Update Methods
 * @{
 */

/** Set Location as walls or spaces.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update.
 * \param[in] x the x portion of the coordinate to update.
 * \param[in] y the y portion of the coordinate to update.
 * \param[in] is_wall supply TRUE to set the location to be a wall;
 *            FALSE to set it to be a space.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_set_loc(Map *self, gint x, gint y, gboolean is_wall);

/** Manipulating Things in Locations **/

/** Remove the thing in the location (e.g. baddie, prize, food, ...).
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update.
 * \param[in] x the x portion of the coordinate to update.
 * \param[in] y the y portion of the coordinate to update.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_remove_thing(Map *self, gint x, gint y);
/** Place the thing in the location (e.g. baddie, prize, food, ...).
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update.
 * \param[in] x the x portion of the coordinate to update.
 * \param[in] y the y portion of the coordinate to update.
 * \param[in] thing_type thing's identifier as defined in configs.h
 *            (e.g. ROBOT, BADDIE, PRIZE, FOOD).
 * \param[in] orientation the direction the thing is facing (NORTH,
 *            SOUTH, EAST, WEST as defined in configs.h).
 * \param[in] thing usually supplied only for GRobots. Allows the
 *            map_find_thing function to find the thing again even
 *            after it has moved. For untracked things (baddies, food,
 *            prizes), set this to NULL.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_place_thing(Map *self, gint x, gint y, gint thing_type,
			 gint orientation, gpointer thing);
/** Automatically place the thing on the map.
 *
 * Can be useful to automatically place objects like robots on maps
 * that did not assign robot starting locations.
 *
 * This method will search the map from the top left to the bottom
 * right looking for a location matching on_loc_thing_char on which to
 * place thing_char.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update.
 * \param[in] thing_char thing's identifier as defined in configs.h
 *            (e.g. ROBOT, BADDIE, PRIZE, FOOD).
 * \param[in] orientation the direction the thing is facing (NORTH,
 *            SOUTH, EAST, WEST as defined in configs.h).
 * \param[in] thing usually supplied only for GRobots. Allows the
 *            map_find_thing function to find the thing again even
 *            after it has moved. For untracked things (baddies, food,
 *            prizes), set this to NULL.
 * \param[in] on_loc_thing_char the location/thing's identifier for
 *            locations eligible to hold the thing_char being placed.
 *            Most often this will be SPACE.  Defined in configs.h
 *            (e.g. SPACE, ROBOT, BADDIE, PRIZE, FOOD, WALL).
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_auto_place_thing_on(Map *self, gint thing_char,
				 gint orientation, gpointer thing,
				 gchar on_loc_thing_char);
/** Automatically place the robot on the map.
 *
 * If the map assigned one or more starting locations for the robot,
 * this will assign the robot to one of them from top to bottom,
 * left to right (typewriter style).
 *
 * If no starting locations are available either because they have all
 * been used or they were not assigned, calls map_auto_place_thing_on
 * with on_loc_thing_char set to SPACE.
 *
 * If map_auto_place_thing_on fails, this will set location (1, 1) to be
 * an empty space and will put the robot there.
 *
 * The robot will always be facing EAST.
 *
 * This will emit a map-update signal.
 *
 * \sa map_auto_place_thing_on
 *
 * \param[in, out] self the map to update.
 * \param[in] robot the robot to place (should not be NULL).
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_auto_place_robot(Map *self, gpointer robot);
/** Rotate the thing in the location (e.g. robot, baddie, prize, food, ...).
 *
 * Normally only used for the robot, but is capable of tracking the
 * orientation of any object on the map.
 *
 * This will emit a map-update signal.
 *
 * \param[in, out] self the map to update.
 * \param[in] x the x portion of the coordinate to update.
 * \param[in] y the y portion of the coordinate to update.
 * \param[in] num_turns the number of quarter turns to take.  Positive
 *            numbers turn clockwise; negative numbers turn
 *            counter-clockwise.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_thing_turn_clockwise(Map *self, gint x, gint y, gint num_turns);
/** Move the thing in the location (e.g. robot, baddie, prize, food, ...).
 *
 * Normally only used for the robot, but is capable of tracking the
 * movement of any object on the map.
 *
 * map_move does not require that the two locations be adjacent.
 *
 * This will emit a map-move signal (there will be no map-update
 * signal emitted).
 *
 * \param[in, out] self the map to update.
 * \param[in] origin_x the x portion of the origin coordinate to update.
 * \param[in] origin_y the y portion of the origin coordinate to update.
 * \param[in] dest_x the x portion of the destination coordinate to update.
 * \param[in] dest_y the y portion of the destination coordinate to update.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_move(Map *self, gint origin_x, gint origin_y,
		  gint dest_x, gint dest_y);
/** @} */

/** \defgroup MGet Map Inquiry Methods
 * @{
 */

/** Get the maximum allowed value of x for the given map (self).
 *
 * \param[in] self the map to inquire on.
 *
 * \returns the maximum x-value allowed on the map (the minimum value
 *          is always 0).
 */
gint     map_get_max_x(Map *self);
/** Get the maximum allowed value of y for the given map (self).
 *
 * \param[in] self the map to inquire on.
 *
 * \returns the maximum y-value allowed on the map (the minimum value
 *          is always 0).
 */
gint     map_get_max_y(Map *self);

/** Determine whether location (x, y) is a wall.
 *
 * \param[in] self the map to inquire on.
 * \param[in] x the x portion of the coordinate to inquire.
 * \param[in] y the y portion of the coordinate to inquire.
 *
 * \returns TRUE if the location is a wall; FALSE otherwise.
 */
gboolean map_get_loc(Map *self, gint x, gint y);

/** Determine the orientation of the thing at location (x, y).
 *
 * \param[in] self the map to inquire on.
 * \param[in] x the x portion of the coordinate to inquire.
 * \param[in] y the y portion of the coordinate to inquire.
 *
 * \returns NORTH, SOUTH, EAST or WEST (as defined in configs.h).
 *          Returns -1 on failure.
 */
gint     map_get_thing_orientation(Map *self, gint x, gint y);
/** Determine the loc/thing char of the thing at location (x, y).
 *
 * \param[in] self the map to inquire on.
 * \param[in] x the x portion of the coordinate to inquire.
 * \param[in] y the y portion of the coordinate to inquire.
 *
 * \returns SPACE, WALL, ROBOT, BADDIE, PRIZE, FOOD (as defined in
 *          configs.h).  Returns -1 on failure.
 */
gchar    map_get_loc_thing_char(Map *self, gint x, gint y);
/** Determine whether thing is on the map and return its map
 * information if it is.
 *
 * Searches the map (self) for the pointer thing.  Returns the value
 * associated with the first thing it finds (it's possible to add the
 * same thing multiple times, though this is not recommended).
 *
 * The parameters x, y and orientation are optional.  Supply NULL if
 * you are not interested in any of those parameters.
 *
 * \param[in] self the map to inquire on.
 * \param[in] thing the thing to inquire on---thing should not be NULL.
 * \param[out] x the x portion of the coordinate found.  Set to NULL
 *             if you do not need this information.
 * \param[out] y the y portion of the coordinate found.  Set to NULL
 *             if you do not need this information.
 * \param[out] orientation the orientation of the thing found (NORTH,
 *             SOUTH, EAST, WEST as defined in configs.h).  Set to
 *             NULL if you do not need this information.
 *
 * \returns TRUE if the thing is found; FALSE otherwise.
 */
gboolean map_find_thing(Map *self, gpointer thing,
			gint* x, gint* y, gint* orientation);
/** Return the filename that was used to load the map.
 *
 * \param[in] self the map to inquire on.
 *
 * \returns the file name loaded or NULL.  If a filename is returned,
 *          the caller is responsible for calling g_free on it when it
 *          does not need it any longer.
 */
gchar*   map_get_filename(Map *self);

/** @} */

/** \defgroup MUtil Map Coordinate Utility Methods
 * @{
 *
 * Helper functions for dealing with direction logic.
 */

/** Given an orientation and a number of turns, calculate the new
 * orientation if those turns were performed.
 *
 * \param[in] orientation the orientation (NORTH, SOUTH, EAST, WEST as
 *            defined in configs.h).
 * \param[in] num_turns the number of quarter turns to take.  Positive
 *            numbers turn clockwise; negative numbers turn
 *            counter-clockwise.
 *
 * \returns orientation the orientation (NORTH, SOUTH, EAST, WEST as
 *          defined in configs.h).
 */
gint map_compute_clockwise_turn(gint orientation, gint num_turns);
/** Calculate the coordinates of the location one away in the
 * direction given by orientation.
 *
 * \param[in] from_x the x portion of the origin coordinates.
 * \param[in] from_y the y portion of the origin coordinates.
 * \param[in] orientation the orientation (NORTH, SOUTH, EAST, WEST as
 *            defined in configs.h).
 * \param[out] facing_x the x portion of the facing coordinates.
 * \param[out] facing_y the y portion of the facing coordinates.
 *
 * \returns TRUE if successful; FALSE otherwise.
 */
gboolean map_compute_facing_coords(gint from_x, gint from_y, gint orientation,
				   gint* facing_x, gint* facing_y);

/** @} */

G_END_DECLS

#endif /* __MAP_H__ */
