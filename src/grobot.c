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

G_DEFINE_TYPE(GRobot, g_robot, G_TYPE_OBJECT)

enum robot_signals
{
 DEATH,
 STATS_UPDATE,
 LAST_SIGNAL
};

enum robot_stats
{
	ARG_0,
	ARG_POS_X,
	ARG_POS_Y,
	ARG_DIRECTION,
	ARG_SCORE,
	ARG_ENERGY,
	ARG_SHIELDS,
	ARG_UNITS,
	ARG_SHOTS,
	ARG_MAP
};

static gchar *things[] = { "space", "food", "prize", "wall", "baddie",
	"robot"
};
static gint cthings[] = { SPACE, FOOD, PRIZE, WALL, BADDIE, ROBOT };

static guint g_robot_signals[LAST_SIGNAL] = { 0 };

static void g_robot_dispose(GObject *object);
static void g_robot_finalize(GObject *object);

static void g_robot_set_property(GObject *object, guint prop_id,
	const GValue *value, GParamSpec *pspec);

static void g_robot_get_property(GObject *object, guint prop_id,
	GValue *value, GParamSpec * pspec);

static GObjectClass *parent_class = NULL;

static gint what_thing(const gchar *th);

static void g_robot_init(GRobot *robot)
{
  robot->priv = g_malloc0(sizeof(GRobot_stats));
}

static void g_robot_class_init(GRobotClass *klass)
{
	GObjectClass *gobject_class;

	gobject_class = (GObjectClass *) klass;

	parent_class = g_type_class_ref(G_TYPE_OBJECT);

	gobject_class->dispose = g_robot_dispose;
	gobject_class->finalize = g_robot_finalize;
	gobject_class->set_property = g_robot_set_property;
	gobject_class->get_property = g_robot_get_property;

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_POS_X,
		g_param_spec_int("x",
			"x",
			"X co-ordinate of current Position of the Robot",
			G_MININT, G_MAXINT, 0, G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_POS_Y,
		g_param_spec_int("y",
			"y",
			"y co-ordinate of current Position of the Robot",
			G_MININT, G_MAXINT, 0, G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_DIRECTION,
		g_param_spec_int("direction",
			"direction",
			"current Direction of the Robot",
			G_MININT, G_MAXINT, 0, G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_SCORE,
		g_param_spec_long("score",
			"Score",
			"current Score of the Robot",
			G_MINLONG, G_MAXLONG, 0,
			G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_ENERGY,
		g_param_spec_long("energy",
			"Energy",
			"current Energy-level of the Robot",
			G_MINLONG, G_MAXLONG, 0,
			G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_SHIELDS,
		g_param_spec_long("shields",
			"Shields",
			"current Shield-level of the Robot",
			G_MINLONG, G_MAXLONG, 0,
			G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_UNITS,
		g_param_spec_long("units",
			"Units",
			"Units walked by the Robot so far",
			G_MINLONG, G_MAXLONG, 0,
			G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_SHOTS,
		g_param_spec_long("shots",
			"Shots",
			"Number of Shots fired by the Robot",
			G_MINLONG, G_MAXLONG, 0,
			G_PARAM_READWRITE | G_PARAM_CONSTRUCT));

	g_object_class_install_property(G_OBJECT_CLASS(klass), ARG_MAP,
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
	case ARG_POS_X:
		robot->priv->x = g_value_get_int(value);
		break;
	case ARG_POS_Y:
		robot->priv->y = g_value_get_int(value);
		break;
	case ARG_DIRECTION:
		robot->priv->dir = g_value_get_int(value);
		break;
	case ARG_SCORE:
		robot->priv->score = g_value_get_long(value);
		break;
	case ARG_ENERGY:
		robot->priv->energy = g_value_get_long(value);
		break;
	case ARG_SHIELDS:
		robot->priv->shields = g_value_get_long(value);
		break;
	case ARG_SHOTS:
		robot->priv->shots = g_value_get_long(value);
		break;
	case ARG_UNITS:
		robot->priv->units = g_value_get_long(value);
		break;
	case ARG_MAP:
		if (robot->map != NULL)
		{
			g_object_unref(robot->map);
		}

		obj = g_value_get_object(value);
		if (obj != NULL)
		{
		  robot->map = (Map *) g_object_ref(obj);
		}

		else
		{
			robot->map = NULL;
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
	case ARG_POS_X:
		g_value_set_int(value, robot->priv->x);
		break;
	case ARG_POS_Y:
		g_value_set_int(value, robot->priv->y);
		break;
	case ARG_DIRECTION:
		g_value_set_int(value, robot->priv->dir);
		break;
	case ARG_SCORE:
		g_value_set_long(value, robot->priv->score);
		break;
	case ARG_ENERGY:
		g_value_set_long(value, robot->priv->energy);
		break;
	case ARG_SHIELDS:
		g_value_set_long(value, robot->priv->shields);
		break;
	case ARG_SHOTS:
		g_value_set_long(value, robot->priv->shots);
		break;
	case ARG_UNITS:
		g_value_set_long(value, robot->priv->units);
		break;
	case ARG_MAP:
		g_value_set_object(value, g_object_ref(G_OBJECT(robot->map)));
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
		break;
	}
}

GRobot *g_robot_new(gint x, gint y, gint dir, glong score, glong energy,
	glong shields, glong units, glong shots, Map *map)
{

	return G_ROBOT(g_object_new(g_robot_get_type(),
			"x", x,
			"y", y,
			"direction", dir,
			"score", score,
			"energy", energy,
			"shields", shields,
			"units", units,
			"shots", shots, "map", map, NULL));
}

static void g_robot_dispose(GObject *object)
{
	GRobot *robot = G_ROBOT(object);

	g_free(robot->priv);
	if (robot->map != NULL)
	{
		g_object_unref(G_OBJECT(robot->map));
	}

	parent_class->dispose(object);
}

static void g_robot_finalize(GObject *object)
{
	parent_class->finalize(object);
}

gboolean
g_robot_is_alive(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), FALSE);

  return(self->priv->energy > 0 && self->priv->shields > 0);
}

gint
g_robot_get_dir(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -1);

  return(self->priv->dir);
}

gint
g_robot_get_position_x(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -1);

  return(self->priv->x);
}

gint
g_robot_get_position_y(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -1);

  return(self->priv->y);
}

glong
g_robot_get_turn(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->turn);
}

glong
g_robot_get_shields(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->shields);
}

glong
g_robot_get_score(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->score);
}

glong
g_robot_get_shots(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->shots);
}

glong
g_robot_get_energy(GRobot *self)
{
  g_return_val_if_fail(G_IS_ROBOT(self), -999);

  return(self->priv->energy);
}

static gboolean
g_robot_stats_update(GRobot *self,
		     gchar *status_message,
		     gint num_args,
		     ...)
{
  g_return_val_if_fail(num_args % 2 == 0, FALSE);

  /* Always update turn. */
  self->priv->turn = self->priv->turn + 1;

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
	case ARG_POS_X:
	  self->priv->x = arg_value;
	  break;
	case ARG_POS_Y:
	  self->priv->y = arg_value;
	  break;
	case ARG_DIRECTION:
	  self->priv->dir = arg_value;
	  break;
	case ARG_SCORE:
	  self->priv->score = arg_value;
	  break;
	case ARG_ENERGY:
	  self->priv->energy = arg_value;
	  break;
	case ARG_SHIELDS:
	  self->priv->shields = arg_value;
	  break;
	case ARG_SHOTS:
	  self->priv->shots = arg_value;
	  break;
	case ARG_UNITS:
	  self->priv->units = arg_value;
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

gboolean g_robot_turn(GRobot *self, gint num_turns)
{
  g_return_val_if_fail(G_IS_ROBOT(self), FALSE);

  if(!g_robot_is_alive(self))
    return FALSE;

  if(num_turns == 0)
    return TRUE;

  gint turn = 1;
  if(num_turns < 0)
    turn = turn * -1;

  gint new_dir;
  if (num_turns < 0)
    {
      /* Turning 1 counter-clockwise way is equivalent to 3 turns clockwise */
      new_dir = (self->priv->dir + 3) % 4; 
    }
  else
    {
      new_dir = (self->priv->dir + 1) % 4; 
    }
  g_assert(new_dir >= 0 && new_dir < 4);

  g_robot_stats_update(self, "robot-turn", 4,
		       ARG_DIRECTION, new_dir,
		       ARG_ENERGY, self->priv->energy - 1);

  return(g_robot_turn(self, num_turns - turn));
}

gboolean g_robot_move(GRobot *robot, gint steps)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;
  if(steps == 0)
    return TRUE;

  gboolean retval = FALSE;
  gint x_to, y_to;
  gint dx = 0, dy = 0;

  /* determine changes to x,y */

  switch (robot->priv->dir)
    {
    case NORTH:				/* N */
      dx = 0;
      dy = -1 * sign(steps);
      break;
    case EAST:					/* E */
      dx = sign(steps);
      dy = 0;
      break;
    case SOUTH:				/* S */
      dx = 0;
      dy = sign(steps);
      break;
    case WEST:					/* W */
      dx = -1 * sign(steps);
      dy = 0;
      break;
    }

  /* Move the robot */
  /* Arguably this should use energy even if steps=0, but it doesn't... */

  /* check for a space */
  x_to = robot->priv->x + dx;
  y_to = robot->priv->y + dy;

  gint energy_delta = 0;
  gint shields_delta = 0;
  /* no matter what, this took energy */
  energy_delta = energy_delta - 2;

  switch (map_get_loc(robot->map, x_to, y_to))
    {
    case SPACE:
      /* move the robot there */
      retval = map_move(robot->map, robot->priv->x, robot->priv->y, x_to, y_to);
      if(retval)
	{
	  robot->priv->x = x_to;
	  robot->priv->y = y_to;
	}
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

  // TODO: Emit a move signal so the move animation can be used instead of just map-update

  g_robot_stats_update(robot, "robot-move", 6,
		       ARG_ENERGY, robot->priv->energy + energy_delta,
		       ARG_SHIELDS, robot->priv->shields + shields_delta,
		       ARG_UNITS, robot->priv->units + 1);

  if(!retval) // Bail out if we failed
    return(retval);

  gint step_adj = 1;
  if(steps < 0)
    step_adj = step_adj * -1;

  // take more steps
  return(g_robot_move(robot, steps - step_adj));
}

gboolean g_robot_smell(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  gint th;
  gint i, j;

  th = what_thing(str);

  /* Smell for the thing */
  for (i = robot->priv->x - 1; i <= robot->priv->x + 1; i++)
    {
      for (j = robot->priv->y - 1; j <= robot->priv->y + 1; j++)
	{
	  if (!(i == robot->priv->x && j == robot->priv->y)
	      && map_get_loc(robot->map, i, j) == th)
	    {
	      /* Found it */
	      retval = TRUE;
	    }
	} /* for j */
    } /* for i */

  g_robot_stats_update(robot, "robot-smell", 2,
		       ARG_ENERGY, robot->priv->energy - 1);

  return retval;
}

gboolean g_robot_feel(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;

  gint th;
  gint x_to, y_to;
  gint dx = 0, dy = 0;

  th = what_thing(str);

  /* determine changes to x,y */
  switch (robot->priv->dir)
    {
    case NORTH:				/* N */
      dx = 0;
      dy = -1;
      break;
    case EAST:					/* E */
      dx = 1;
      dy = 0;
      break;
    case SOUTH:				/* S */
      dx = 0;
      dy = 1;
      break;
    case WEST:					/* W */
      dx = -1;
      dy = 0;
      break;
    }

  /* Feel for the thing */
  x_to = robot->priv->x + dx;
  y_to = robot->priv->y + dy;

  if (map_get_loc(robot->map, x_to, y_to) == th)
    {
      retval = TRUE;
    }

  /* touching a baddie is hurtful */
  gint shields_delta = 0;
  if (map_get_loc(robot->map, x_to, y_to) == BADDIE)
    {
      shields_delta = -10;
    }

  g_robot_stats_update(robot, "robot-feel", 4,
		       ARG_ENERGY, robot->priv->energy - 1,
		       ARG_SHIELDS, robot->priv->shields - shields_delta);

  return retval;
}

gboolean g_robot_look(GRobot *robot, gchar *str)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  gint th;
  gint x_to, y_to;
  gint dx = 0, dy = 0;

  th = what_thing(str);

  /* determine changes to x,y */
  switch (robot->priv->dir)
    {
    case NORTH:
      dx = 0;
      dy = -1;
      break;
    case EAST:
      dx = 1;
      dy = 0;
      break;
    case SOUTH:
      dx = 0;
      dy = 1;
      break;
    case WEST:
      dx = -1;
      dy = 0;
      break;
    }

  /* Look for the thing */
  x_to = robot->priv->x + dx;
  y_to = robot->priv->y + dy;

  while (map_get_loc(robot->map, x_to, y_to) == SPACE)
    {
      /* move the focus */
      x_to += dx;
      y_to += dy;
    }

  /* Outside the loop, we have found something */
  if (map_get_loc(robot->map, x_to, y_to) == th)
    {
      retval = TRUE;
    }

  g_robot_stats_update(robot, "robot-look", 2,
		       ARG_ENERGY, robot->priv->energy - 1);

  return retval;
}

gboolean g_robot_grab(GRobot *robot)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  const gint grab_energy_cost = 5;
  const gint food_energy_gain = 15;
  const gint baddie_shield_cost = 10;
  const gint prize_score_gain = 1;
  gint x_to, y_to;
  gint dx = 0, dy = 0;

  /* determine changes to x,y */

  switch (robot->priv->dir)
    {
    case NORTH:				/* N */
      dx = 0;
      dy = -1;
      break;
    case EAST:					/* E */
      dx = 1;
      dy = 0;
      break;
    case SOUTH:				/* S */
      dx = 0;
      dy = 1;
      break;
    case WEST:					/* W */
      dx = -1;
      dy = 0;
      break;
    }

  /* Try to grab the thing */

  x_to = robot->priv->x + dx;
  y_to = robot->priv->y + dy;

  gint energy_delta = - grab_energy_cost;
  gint shields_delta = 0;
  gint score_delta = 0;

  switch (map_get_loc(robot->map, x_to, y_to))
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
    map_set_loc(robot->map, x_to, y_to, SPACE);

  g_robot_stats_update(robot, "robot-grab", 6,
		       ARG_ENERGY, robot->priv->energy + energy_delta,
		       ARG_SHIELDS, robot->priv->shields + shields_delta,
		       ARG_SCORE, robot->priv->score + score_delta);

  return retval;
}

gboolean g_robot_zap(GRobot *robot)
{
  g_return_val_if_fail(G_IS_ROBOT(robot), FALSE);
  g_return_val_if_fail(robot->map != NULL, FALSE);

  if(!g_robot_is_alive(robot))
    return FALSE;

  gboolean retval = FALSE;
  gint x_to, y_to;
  gint dx = 0, dy = 0;

  /* determine changes to x,y */

  switch (robot->priv->dir)
    {
    case NORTH:				/* N */
      dx = 0;
      dy = -1;
      break;
    case EAST:					/* E */
      dx = 1;
      dy = 0;
      break;
    case SOUTH:				/* S */
      dx = 0;
      dy = 1;
      break;
    case WEST:					/* W */
      dx = -1;
      dy = 0;
      break;
    }

  /* Try to zap the thing */

  x_to = robot->priv->x + dx;
  y_to = robot->priv->y + dy;

  /* Did we destroy it? */
  switch (map_get_loc(robot->map, x_to, y_to))
    {
    case SPACE:
    case WALL:
    case ROBOT:				/* what to w/ robots? */
      retval = FALSE;
      break;
    case BADDIE:
    case FOOD:
    case PRIZE:
      retval = TRUE;
      map_set_loc(robot->map, x_to, y_to, SPACE);
      break;
    }

  g_robot_stats_update(robot, "robot-zap", 4,
		       ARG_ENERGY, robot->priv->energy - 10,
		       ARG_SHOTS, robot->priv->shots + 1);

  return retval;
}

gboolean g_robot_stop(GRobot *robot)
{
	/* Must be a SCM function, even though it returns no value */
	/* Stop the robot immediately */

	g_signal_emit(robot, g_robot_signals[DEATH], 0);

	return TRUE;				/* never gets here */
}

static gint what_thing(const gchar *th)
{
	/* what_thing - this function scans the list of possible things
	   (strings) and returns a cthing.  Returns -1 if not found in the
	   list. */

	/* My idea here is that by return -1 on error, this won't match
	   anything in the list of cthings.  That way, the function that
	   uses what_thing to determine the cthing doesn't have to care if
	   the call failed or not.  This helps me keep the code simple,
	   since now I don't have to add a branch for failure, but which
	   also decrements energy. */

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
