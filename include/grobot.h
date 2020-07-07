/* Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * Robot object for GNU Robots Game.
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

#ifndef __G_ROBOT_H__
#define __G_ROBOT_H__

#include <glib-object.h>
#include <glib.h>
#include "map.h"

G_BEGIN_DECLS

/** Normal GObject function to get the type (makes G_TYPE_ROBOT work,
 * for instance).
 */
GType g_robot_get_type(void) G_GNUC_CONST;

#define G_TYPE_ROBOT            g_robot_get_type()
/** Use to test whether you have a valid GRobot*.
 */
#define G_IS_ROBOT(obj)         G_TYPE_CHECK_INSTANCE_TYPE ((obj),\
                                  G_TYPE_ROBOT)
#define G_IS_ROBOT_CLASS(klass) G_TYPE_CHECK_CLASS_TYPE ((klass),\
                                  G_TYPE_ROBOT)
#define G_ROBOT_GET_CLASS(obj)  G_TYPE_INSTANCE_GET_CLASS ((obj),\
                                  G_TYPE_ROBOT, GRobotClass)
/** Use to cast to GRobot*.
 */
#define G_ROBOT(obj)            G_TYPE_CHECK_INSTANCE_CAST ((obj),\
                                  G_TYPE_ROBOT, GRobot)
#define G_ROBOT_CLASS(klass)    G_TYPE_CHECK_CLASS_CAST ((klass),\
                                  G_TYPE_ROBOT, GRobotClass)

/** Main type for robots in GNU Robots.
 */
typedef struct _GRobot GRobot;
typedef struct _GRobotClass GRobotClass;
typedef struct _GRobotPrivate GRobotPrivate;

/** GRobot_stats is used to communicate the statistics of the robot at
 * a point in time.
 */
typedef struct _GRobot_stats GRobot_stats;
/** GRobot_change is used to communicate the statistics of the robot at
 * across a change.  
 *
 * It includes both before- and after-change GRobot_stats so the
 * consumer can calcaulate deltas.  
 * It also includes a status_message indicating what caused the change
 * (e.g. robot-move will be passed if the robot changes are the result
 * of a move).
 */
typedef struct _GRobot_change GRobot_change;

/** _GRobot_stats is used to communicate the statistics of the robot at
 * a point in time.
 */
struct _GRobot_stats {
  gint      x;       /*!< The robot's x-position. */
  gint      y;       /*!< The robot's y-position. */
  gint      dir;     /*!< The direction the robot is facing as defined in configs.h (NORTH, SOUTH, EAST, WEST). */
  glong     turn;    /*!< Counter of the number of robot-actions the robot has taken. */
  glong     score;   /*!< The robot's score. Score increases as the robot grabs prizes. */
  glong     energy;  /*!< The robot's current energy. Energy is decreased when the robot takes actions. */
  glong     shields; /*!< The robot's current shields.  Shields are depleted when the robot touches baddies or when the robot bumps into baddies or into walls. */
  glong     shots;   /*!< The number of shots the robot has taken. */
  glong     units;   /*!< Count of the number of times the robot has moved. */
};

/** _GRobot is used to hold the robot's instance data.
 */
struct _GRobot {
  GObject   object;    /*!< Pointer to the robot's parent instance. */

  GRobotPrivate *priv; /*!< Pointer to the robot's private data. */
};

/** _GRobotClass is used to hold the robot's class data.
 */
struct _GRobotClass {
  GObjectClass parent_class; /*!< Pointer to the robot's parent class. */

  void (*death) (GRobot *robot);
};

/** Max length for a _GRobot_change.status_message.
 */
#define ROBOT_STATUS_MESSAGE_LEN 20

/** _GRobot_change is produced by the "robot-stats" signal containing
 * data describing the robot's stats before and after the change.
 */
struct _GRobot_change {
  gchar status_message[ROBOT_STATUS_MESSAGE_LEN]; /*!< Text description describing the source of the change (e.g. "robot-move", "robot-turn", ...). */
  GRobot_stats before_change; /*!< Stats of the robot before the change. */
  GRobot_stats after_change;  /*!< Stats of the robot after the change. */
};

/** \defgroup RConstructor Robot Constructor
 * @{
 */

/**
 * Creates a new GRobot.
 *
 * \param[in] energy is the robot's starting energy (should be a number > 0).  DEFAULT_ENERGY is a typical starting setting.
 * \param[in] shield is the robot's starting shields (should be a number > 0).  DEFAULT_SHIELDS is a typical starting setting.
 * \param[in] units is the starting value for units (typically 0).
 * \param[in] shots is the starting value for shots (typically 0).
 * \param[in] map is the map the robot will be moving around on.
 * \returns a new GRobot*.
 */
GRobot* g_robot_new(long energy, long shield, long units, long shots,
		    Map *map);

/** @} */

/** \defgroup RActions Robot Actions
 * @{
 *
 * Robot actions are how the robot is moved around and takes action in
 * GNU Robots.  Robot Actions consume energy.
 */

/** Turn the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot to turn.
 * \param[in] num_turns the number of quarter turns to take.  Positive
 * numbers turn clockwise; negative numbers turn counter-clockwise.
 *
 * \returns TRUE if the turn succeeds.  Note that it is possible for a
 * turn to partially succeed (e.g. robot runs out of energy part way
 * through a 5 num_turns turn).  In a partial move scenario, it returns
 * FALSE, but the robot may have rotated from its original position.
 */
gboolean    g_robot_turn            (GRobot *robot, gint num_turns);
/** Move the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot to move.
 * \param[in] steps the number of spaces to move.
 *
 * \returns TRUE if the move succeeds.  Note that it is possible for a
 * move to partially succeed (e.g. robot runs out of energy part way
 * through a 5 step move).  In a partial move scenario, it returns
 * FALSE, but the robot may have moved from its original position.
 */
gboolean    g_robot_move            (GRobot *robot, gint steps);
/** Smell the spaces around the robot (NORTH, SOUTH, EAST, WEST and
 * NORTH-EAST, NORTH-WEST and SOUTH-EAST and SOUTH-WEST).
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot doing the smelling.
 * \param[in] str a string representing the item being smelled for.  This
 *      is one of the things[] items in grobot.c ("space", "food",
 *      "prize", "wall", "baddie", "robot").
 *
 * \returns TRUE if the thing is smelled.
 */
gboolean    g_robot_smell           (GRobot *robot, gchar *str);
/** Feel the location in front of the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot doing the feeling.
 * \param[in] str a string representing the item being felt for.  This
 *      is one of the things[] items in grobot.c ("space", "food",
 *      "prize", "wall", "baddie", "robot").
 *
 * \returns TRUE if the thing is felt.
 */
gboolean    g_robot_feel            (GRobot *robot, gchar *str);
/** Look at the locations in front of the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot doing the looking.
 * \param[in] str a string representing the item being looked for.  This
 *      is one of the things[] items in grobot.c ("space", "food",
 *      "prize", "wall", "baddie", "robot").
 *
 * \returns TRUE if the thing is seen.
 */
gboolean    g_robot_look            (GRobot *robot, gchar *str);
/** Grab the item in the location in front of the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot doing the grabbing.
 *
 * \returns TRUE if the grab is successful.  FALSE if unsuccessful
 * (e.g. no item, item is wall, item can't be grabbed).
 */
gboolean    g_robot_grab            (GRobot *robot);
/** Zap the location in front of the robot.
 *
 * This action consumes energy.
 *
 * \param[in, out] robot A pointer to the robot doing the zapping.
 *
 * \returns TRUE if the zap is successful. Success only means the
 * robot performed the zap; there may not have been anything in the
 * location that was zappable.
 */
gboolean    g_robot_zap             (GRobot *robot);
/** Stop the robot.  
 *
 * Usually indicates that the robot is done taking actions.  No more
 * actions will succeed after the robot stops.
 *
 * \param[in, out] robot A pointer to the robot doing the stopping.
 *
 * \returns TRUE
 */
gboolean    g_robot_stop            (GRobot *robot);

/** @} */

/** \defgroup RStats Robot Statistics
 * @{
 *
 * The statistics functions give infromation about the robot's current
 * statistics, e.g. energy, shields, score...
 */

/** Return the number of turns (actions) the robot has performed.
 *
 * \param[in] robot A pointer to the robot.
 *
 * \returns the number of turns (actions) the robot has performed.
 */
glong       g_robot_get_turn        (GRobot *robot);
/** Return the amount of shields the robot has.
 *
 * \param[in] robot A pointer to the robot.
 *
 * \returns the amount of shields robot has has.
 */
glong       g_robot_get_shields     (GRobot *robot);
/** Return the amount of energy the robot has.
 *
 * \param[in] robot A pointer to the robot.
 *
 * \returns the amount of energy robot has has.
 */
glong       g_robot_get_energy      (GRobot *robot);
/** Return the score the robot achieved.
 *
 * Score indicates the number of prizes the robot has collected.
 *
 * \param[in] robot A pointer to the robot.
 *
 * \returns the score robot has has achieved.
 */
glong       g_robot_get_score       (GRobot *robot);
/** Return the amount of shots the robot has taken.
 *
 * \param[in] self A pointer to the robot.
 *
 * \returns the amount of shots the robot has taken.
 */
glong       g_robot_get_shots       (GRobot *self);

/** @} */

/** \defgroup RCosts Robot Action Energy Costs
 * @{
 *
 * These functions return information on the normal costs of taking
 * various Robot Actions.  They can be used by robot control programs
 * to plan their energy budget.
 */

/** Get the energy cost for moving.
 *
 * \return the energy cost for moving.
 */
glong       g_robot_get_move_energy_cost();
/** Get the energy cost for turning.
 *
 * \return the energy cost for turning.
 */
glong       g_robot_get_turn_energy_cost();
/** Get the energy cost for feeling.
 *
 * \return the energy cost for feeling.
 */
glong       g_robot_get_feel_energy_cost();
/** Get the energy cost for smelling.
 *
 * \return the energy cost for smelling.
 */
glong       g_robot_get_smell_energy_cost();
/** Get the energy cost for looking.
 *
 * \return the energy cost for looking.
 */
glong       g_robot_get_look_energy_cost();
/** Get the energy cost for grabbing.
 *
 * \return the energy cost for grabbing.
 */
glong       g_robot_get_grab_energy_cost();
/** Get the energy cost for zapping.
 *
 * \return the energy cost for zapping.
 */
glong       g_robot_get_zap_energy_cost();

/** @} */

/**
 * \defgroup RStatus Robot Status
 * @{
 */

/** Determine if the robot is alive.
 *
 * The robot is alive it its energy and shields are both greater than
 * zero and the robot has not been stopped.
 * \sa g_robot_stop
 *
 * \param[in] self A pointer to the robot.
 *
 * \returns TRUE if the robot is alive; FALSE otherwise.
 */
gboolean    g_robot_is_alive        (GRobot *self);

/** @} */

G_END_DECLS

#endif /* __G_ROBOT_H__ */
