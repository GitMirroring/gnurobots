/* Copyright (C) 1998 Jim Hall <jhall@freedos.org>
 * Copyright (C) 2008 Bradley Smith <brad@brad-smith.co.uk>
 *
 * Robot object for the GNU Robots game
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

#include "grobot.h"
#include "configs.h"
#include <stdio.h>
#include <glib.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

enum robot_signals
{
 DEATH,
 STATS_UPDATE,
 LAST_SIGNAL
};

enum robot_stats
{
 ARG_0,
 ARG_SCORE,
 ARG_ENERGY,
 ARG_SHIELDS,
 ARG_UNITS,
 ARG_SHOTS,
 ARG_MAP
};

enum robot_actions
{
 ACTION_MOVE,
 ACTION_TURN,
 ACTION_FEEL,
 ACTION_SMELL,
 ACTION_LOOK,
 ACTION_GRAB,
 ACTION_ZAP,
 ACTION_LAST_ACTION
};

static const glong action_energy_cost[ACTION_LAST_ACTION] =
  {2, /* ACTION_MOVE */
   2, /* ACTION_TURN */
   1, /* ACTION_FEEL */
   1, /* ACTION_SMELL */
   1, /* ACTION_LOOK */
   5, /* ACTION_GRAB */
   10 /* ACTION_ZAP */
  };

static gchar *things[] = { "space", "food", "prize", "wall", "baddie",
	"robot"
};
static gint cthings[] = { SPACE, FOOD, PRIZE, WALL, BADDIE, ROBOT };

static guint g_robot_signals[LAST_SIGNAL] = { 0 };

struct _GRobotPrivate
{
  GRobot_stats stats;

  Map *map;
};

G_DEFINE_TYPE_WITH_CODE(GRobot, g_robot, G_TYPE_OBJECT, G_ADD_PRIVATE(GRobot))

static gint what_thing(const gchar *th);

static void
g_robot_set_property(GObject *object, guint prop_id, const GValue *value,
	GParamSpec *pspec)
{
  GRobot *robot;
  GObject *obj;

  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(G_IS_ROBOT(object));

  robot = G_ROBOT(object);

  switch (prop_id)
    {
    case ARG_SCORE:
      robot->priv->stats.score = g_value_get_long(value);
      break;
    case ARG_ENERGY:
      robot->priv->stats.energy = g_value_get_long(value);
      break;
    case ARG_SHIELDS:
      robot->priv->stats.shields = g_value_get_long(value);
      break;
    case ARG_SHOTS:
      robot->priv->stats.shots = g_value_get_long(value);
      break;
    case ARG_UNITS:
      robot->priv->stats.units = g_value_get_long(value);
      break;
    case ARG_MAP:
      if (robot->priv->map != NULL)
	{
	  g_object_unref(robot->priv->map);
	}

      obj = g_value_get_object(value);
      if (obj != NULL)
	{
	  robot->priv->map = MAP(g_object_ref(obj));
	}
      else
	{
	  robot->priv->map = NULL;
	}
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
      break;
    }
}

static void
g_robot_get_property(GObject *object, guint prop_id, GValue *value,
	GParamSpec *pspec)
{
  GRobot *robot;

  /* it's not null if we got it, but it might not be ours */
  g_return_if_fail(G_IS_ROBOT(object));

  robot = G_ROBOT(object);

  switch (prop_id)
    {
    case ARG_SCORE:
      g_value_set_long(value, robot->priv->stats.score);
      break;
    case ARG_ENERGY:
      g_value_set_long(value, robot->priv->stats.energy);
      break;
    case ARG_SHIELDS:
      g_value_set_long(value, robot->priv->stats.shields);
      break;
    case ARG_SHOTS:
      g_value_set_long(value, robot->priv->stats.shots);
      break;
    case ARG_UNITS:
      g_value_set_long(value, robot->priv->stats.units);
      break;
    case ARG_MAP:
      g_value_set_object(value, g_object_ref(G_OBJECT(robot->priv->map)));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
      break;
    }
}

static void
g_robot_dispose(GObject *object)
{
  if (G_ROBOT(object)->priv->map != NULL)
    {
      g_object_unref(G_OBJECT(G_ROBOT(object)->priv->map));
    }

  G_OBJECT_CLASS(g_robot_parent_class)->dispose(object);
}

static void
g_robot_finalize(GObject *object)
{
  if (G_ROBOT(object)->priv->map != NULL)
    {
      g_object_unref(G_OBJECT(G_ROBOT(object)->priv->map));
    }
  G_OBJECT_CLASS(g_robot_parent_class)->finalize(object);
}

static void
g_robot_init(GRobot *self)
{
  self->priv = g_robot_get_instance_private(self);
}

static void
g_robot_class_init(GRobotClass *klass)
{
  GObjectClass *gobject_class;

  gobject_class = (GObjectClass *) klass;

  gobject_class->dispose = g_robot_dispose;
  gobject_class->finalize = g_robot_finalize;
  gobject_class->set_property = g_robot_set_property;
  gobject_class->get_property = g_robot_get_property;

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_SCORE,
     g_param_spec_long("score",
		       "Score",
		       "current Score of the Robot",
		       0, G_MAXLONG, 0,
		       G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_ENERGY,
     g_param_spec_long("energy",
		       "Energy",
		       "current Energy-level of the Robot",
		       G_MINLONG, G_MAXLONG, DEFAULT_ENERGY,
		       G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_SHIELDS,
     g_param_spec_long("shields",
		       "Shields",
		       "current Shield-level of the Robot",
		       G_MINLONG, G_MAXLONG, DEFAULT_SHIELDS,
		       G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_UNITS,
     g_param_spec_long("units",
		       "Units",
		       "Units walked by the Robot so far",
		       0, G_MAXLONG, 0,
		       G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_SHOTS,
     g_param_spec_long("shots",
		       "Shots",
		       "Number of Shots fired by the Robot",
		       0, G_MAXLONG, 0,
		       G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_object_class_install_property
    (G_OBJECT_CLASS(klass), ARG_MAP,
     g_param_spec_object("map",
			 "Map",
			 "Reference to the Game Map object",
			 G_TYPE_OBJECT, G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

  g_robot_signals[DEATH] =
    g_signal_new("death",
		 G_TYPE_FROM_CLASS(klass),
		 G_SIGNAL_RUN_LAST,
		 G_STRUCT_OFFSET(GRobotClass, death),
		 NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0, NULL);
  g_robot_signals[STATS_UPDATE] =
    g_signal_new("robot-stats-update",
		 G_TYPE_ROBOT,
		 G_SIGNAL_ACTION,
		 0,
		 NULL /* accumulator */,
		 NULL /* accumulator data */,
		 NULL /* C marshaller */,
		 G_TYPE_NONE /* return_type */,
		 1    /* n_params */,
		 G_TYPE_POINTER  /* param_types */);
}

GRobot*
g_robot_new(glong energy, glong shields, glong units, glong shots, Map *map)
{
  return G_ROBOT(g_object_new(g_robot_get_type(),
			      "score", 0,
			      "energy", energy,
			      "shields", shields,
			      "units", units,
			      "shots", shots,
			      "map", map, NULL));
}

gboolean
g_robot_is_alive(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), FALSE);

  return(self->priv->stats.energy > 0 && self->priv->stats.shields > 0);
}

glong
g_robot_get_turn(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->stats.turn);
}

glong
g_robot_get_shields(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->stats.shields);
}

glong
g_robot_get_score(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->stats.score);
}

glong
g_robot_get_shots(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->stats.shots);
}

glong
g_robot_get_energy(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->stats.energy);
}

glong
g_robot_get_move_energy_cost()
{
  return action_energy_cost[ACTION_MOVE];
}

glong
g_robot_get_turn_energy_cost()
{
  return action_energy_cost[ACTION_TURN];
}

glong
g_robot_get_feel_energy_cost()
{
  return action_energy_cost[ACTION_FEEL];
}

glong
g_robot_get_smell_energy_cost()
{
  return action_energy_cost[ACTION_SMELL];
}

glong
g_robot_get_look_energy_cost()
{
  return action_energy_cost[ACTION_LOOK];
}

glong
g_robot_get_grab_energy_cost()
{
  return action_energy_cost[ACTION_GRAB];
}

glong
g_robot_get_zap_energy_cost()
{
  return action_energy_cost[ACTION_ZAP];
}

/** Function to perform updates to robot statistics and to emit a
 * signal on every status update.
 *
 * It's important to always use this function to modify the robot's
 * statistics because:
 *
 * 1. It ensures consistent signal emission.
 * 2. It performs testing and emits the robot-death signal if appropriate.
 * 3. It automatically increments turns.
 *
 * Call the function using the robot_stats enum along with the new
 * value to set.  
 *
 * The arguments will always come in pairs.  The following will set
 * energy to 900 and set score to 5:
 *
 *    g_robot_stats_update(robot, "robot-move", 4, ARG_ENERGY, 900, ARG_SCORE, 5);
 *
 * \note It is vital that num_args be correctly set.
 *
 * \param [in, out] self the robot to update.
 * \param [in] status_message describing the change being made
 *        (usually something like "robot-move" to indicate that the
 *        robot being moved is the reason for the stats update).  It
 *        is safe to free this after making this call.
 * \param [in] num_args the number of arguments that follow.
 * \param [in] ... pairs of robot_stats enum entries (e.g. ARG_SCORE,
 * ARG_ENERGY) along with the values to set them to.
 *
 * \returns TRUE if it succeeds; FALSE otherwise.
 */
static gboolean
g_robot_stats_update(GRobot *self,
		     gchar *status_message,
		     gint num_args,
		     ...)
{
  g_return_val_if_fail(num_args % 2 == 0, FALSE);

  /* Always update turn. */
  self->priv->stats.turn = self->priv->stats.turn + 1;

  GRobot_change *change;
  change = g_malloc(sizeof(GRobot_change));
  g_strlcpy(change->status_message, status_message, ROBOT_STATUS_MESSAGE_LEN);
  memcpy(&(change->before_change), self->priv, sizeof(GRobot_stats));

  va_list       intArgumentPointer;
  va_start( intArgumentPointer, num_args );
  gint arg_stat;
  gint arg_value;
  for(gint i = 0; i < (num_args / 2); i++ )
    {
      arg_stat = va_arg(intArgumentPointer, int);
      arg_value = va_arg(intArgumentPointer, int);

      switch (arg_stat)
	{
	case ARG_SCORE:
	  self->priv->stats.score = arg_value;
	  break;
	case ARG_ENERGY:
	  self->priv->stats.energy = arg_value;
	  break;
	case ARG_SHIELDS:
	  self->priv->stats.shields = arg_value;
	  break;
	case ARG_SHOTS:
	  self->priv->stats.shots = arg_value;
	  break;
	case ARG_UNITS:
	  self->priv->stats.units = arg_value;
	  break;
	default:
	  g_critical("g_robot_stats_update: Unknown stat type: %d; value: %d", arg_stat, arg_value);
	}
      arg_stat = 0;
    }

  va_end( intArgumentPointer );
  memcpy(&(change->after_change), self->priv, sizeof(GRobot_stats));
  g_signal_emit(self, g_robot_signals[STATS_UPDATE], 0, change);

  if(!g_robot_is_alive(self))
    g_signal_emit(self, g_robot_signals[DEATH], 0);
  g_free(change);

  return TRUE;
}

gboolean
g_robot_turn(GRobot *self, gint num_turns)
{
  g_return_val_if_fail(G_IS_ROBOT(self), FALSE);

  if(!g_robot_is_alive(self))
    return FALSE;

  if(num_turns == 0)
    return TRUE;

  gint x, y, orientation;

  if(!map_find_thing(self->priv->map, self, &x, &y, &orientation))
    {
      g_warning("g_robot_turn: robot not found on map.");
      return FALSE;
    }

  gint turn = 1; /* Compute one turn so we can check energy each time. */
  if(num_turns < 0)
    turn = turn * -1;

  if(!map_thing_turn_clockwise(self->priv->map, x, y, turn))
    return FALSE;

  g_robot_stats_update(self, "robot-turn", 2,
		       ARG_ENERGY, self->priv->stats.energy - action_energy_cost[ACTION_TURN]);

  return(g_robot_turn(self, num_turns - turn));
}

gboolean
g_robot_move(GRobot *robot, gint steps)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;
  if(steps == 0)
    return TRUE;

  gboolean retval = FALSE;

  /* determine changes to x,y */
  gint x_to, y_to, x, y, orientation;
  if(!map_find_thing(robot->priv->map, robot, &x, &y, &orientation))
    {
      g_warning("g_robot_move: robot not found on map.");
      return FALSE;
    }

  if(steps < 0) // We're going backwards, so invert the orientation
    orientation = map_compute_clockwise_turn(orientation, 2);
  map_compute_facing_coords(x, y, orientation, &x_to, &y_to);

  gint shields_delta = 0;

  switch (map_get_loc_thing_char(robot->priv->map, x_to, y_to))
    {
    case SPACE:
      /* move the robot there */
      retval = map_move(robot->priv->map, x, y, x_to, y_to);
      break;
    case BADDIE:
      /* Damage */
      shields_delta = shields_delta - 10;
      break;
    case WALL:
      /* less damage */
      shields_delta = shields_delta - 2;
      break;
    default:
      /* even less damage */
      shields_delta = shields_delta - 1;
      break;
    }

  g_robot_stats_update(robot, "robot-move", 6,
		       ARG_ENERGY, robot->priv->stats.energy - action_energy_cost[ACTION_MOVE],
		       ARG_SHIELDS, robot->priv->stats.shields + shields_delta,
		       ARG_UNITS, robot->priv->stats.units + 1);

  if(!retval) // Bail out if we failed
    return(retval);

  gint step_adj = 1;
  if(steps < 0)
    step_adj = step_adj * -1;

  // take more steps
  return(g_robot_move(robot, steps - step_adj));
}

gboolean
g_robot_smell(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  gint th;
  gint i, j;

  th = what_thing(str);
  /* Determine Robot x, y */
  gint x, y;
  map_find_thing(robot->priv->map, robot, &x, &y, NULL);

  /* Smell for the thing */
  for (i = x - 1; i <= x + 1; i++)
    {
      for (j = y - 1; j <= y + 1; j++)
	{
	  if (!(i == x && j == y)
	      && map_get_loc_thing_char(robot->priv->map, i, j) == th)
	    {
	      /* Found it */
	      retval = TRUE;
	    }
	} /* for j */
    } /* for i */

  g_robot_stats_update(robot, "robot-smell", 2,
		       ARG_ENERGY, robot->priv->stats.energy - action_energy_cost[ACTION_SMELL]);

  return retval;
}

gboolean
g_robot_feel(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;

  gint th;
  th = what_thing(str);

  /* determine changes to x,y */
  gint x_to, y_to, x, y, orientation;
  map_find_thing(robot->priv->map, robot, &x, &y, &orientation);

  map_compute_facing_coords(x, y, orientation, &x_to, &y_to);

  if (map_get_loc_thing_char(robot->priv->map, x_to, y_to) == th)
    {
      retval = TRUE;
    }

  /* touching a baddie is hurtful */
  gint shields_delta = 0;
  if (map_get_loc_thing_char(robot->priv->map, x_to, y_to) == BADDIE)
    {
      shields_delta = -2;
    }

  g_robot_stats_update(robot, "robot-feel", 4,
		       ARG_ENERGY, robot->priv->stats.energy - action_energy_cost[ACTION_FEEL],
		       ARG_SHIELDS, robot->priv->stats.shields + shields_delta);

  return retval;
}

gboolean
g_robot_look(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  gint th;

  th = what_thing(str);

  /* determine changes to x,y */
  gint x_to, y_to, x, y, orientation;
  map_find_thing(robot->priv->map, robot, &x, &y, &orientation);

  map_compute_facing_coords(x, y, orientation, &x_to, &y_to);

  while (map_get_loc_thing_char(robot->priv->map, x_to, y_to) == SPACE)
    {
      map_compute_facing_coords(x_to, y_to, orientation, &x_to, &y_to);
    }

  /* Outside the loop, we have found something */
  if (map_get_loc_thing_char(robot->priv->map, x_to, y_to) == th)
    {
      retval = TRUE;
    }

  g_robot_stats_update(robot, "robot-look", 2,
		       ARG_ENERGY, robot->priv->stats.energy - action_energy_cost[ACTION_LOOK]);

  return retval;
}

gboolean
g_robot_grab(GRobot *robot)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  const gint food_energy_gain = 15;
  const gint baddie_shield_cost = 10;
  const gint prize_score_gain = 1;

  /* determine changes to x,y */
  gint x_to, y_to, x, y, orientation;
  map_find_thing(robot->priv->map, robot, &x, &y, &orientation);

  map_compute_facing_coords(x, y, orientation, &x_to, &y_to);

  gint energy_delta = - action_energy_cost[ACTION_GRAB];
  gint shields_delta = 0;
  gint score_delta = 0;

  switch (map_get_loc_thing_char(robot->priv->map, x_to, y_to))
    {
    case SPACE:
    case WALL:
    case ROBOT:
      retval = FALSE;
      break;
    case BADDIE:
      shields_delta = - baddie_shield_cost;
      retval = FALSE;
      break;
    case FOOD:
      /* I want the net gain to be +10 */
      energy_delta = energy_delta + food_energy_gain;
      retval = TRUE;
      break;
    case PRIZE:
      score_delta = score_delta + prize_score_gain;
      retval = TRUE;
      break;
    }

  /* only successful grabs get here */
  if(retval)
    map_remove_thing(robot->priv->map, x_to, y_to);

  g_robot_stats_update(robot, "robot-grab", 6,
		       ARG_ENERGY, robot->priv->stats.energy + energy_delta,
		       ARG_SHIELDS, robot->priv->stats.shields + shields_delta,
		       ARG_SCORE, robot->priv->stats.score + score_delta);

  return retval;
}

gboolean
g_robot_zap(GRobot *robot)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->priv->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;

  /* determine changes to x,y */
  gint x_to, y_to, x, y, orientation;
  map_find_thing(robot->priv->map, robot, &x, &y, &orientation);

  map_compute_facing_coords(x, y, orientation, &x_to, &y_to);

  /* Did we destroy it? */
  switch (map_get_loc_thing_char(robot->priv->map, x_to, y_to))
    {
    case SPACE:
    case WALL:
    case ROBOT:				/* what to w/ robots? */
      retval = FALSE;
      break;
    case BADDIE:
    case FOOD:
    case PRIZE:
      retval = map_remove_thing(robot->priv->map, x_to, y_to);
      break;
    }

  g_robot_stats_update(robot, "robot-zap", 4,
		       ARG_ENERGY, robot->priv->stats.energy - action_energy_cost[ACTION_ZAP],
		       ARG_SHOTS, robot->priv->stats.shots + 1);

  return retval;
}

gboolean
g_robot_stop(GRobot *robot)
{
  g_signal_emit(robot, g_robot_signals[DEATH], 0);

  return TRUE;
}

/** Scans the list of possible things (strings) and returns a cthing
 *   (location character).
 *
 * My idea here is that by return -1 on error, this won't match
 * anything in the list of cthings.  That way, the function that uses
 * what_thing to determine the cthing doesn't have to care if the call
 * failed or not.  This helps me keep the code simple, since now I
 * don't have to add a branch for failure, but which also decrements
 * energy.
 *
 * \param[in] th string representing the location type.
 * \sa g_robot_feel g_robot_smell g_robot_look
 *
 * \returns -1 if not found in the list.
 */
static gint
what_thing(const gchar *th)
{
	gint i;

	for (i = 0; i < 6; i++)
	{
		if (strcmp(th, things[i]) == 0)
		{
			return cthings[i];
		}
	}							/* for */

	/* not found */

	return -1;
}
