/* Copyright (C) 2020 Matt Henry <mcthenry+gnu@gmail.com>
 *
 * GNU Robots, ui-status.c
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

#include "ui-status.h"
#include "configs.h"
#include "grobot.h"

#include <glib.h>

enum conn_signals
{
 ROBOT_UPDATE,
 LAST_CONN_SIGNAL
};

enum status_headings
{
 TURN,
 ACTION,
 ENERGY,
 SHIELDS,
 SHOTS,
 SCORE,
 LAST_HEADING
};

struct _UIStatusPrivate
{
  GRobot   *robot;

  gchar    *last_status;
  gint      status_count;
  GtkLabel *status_labels[LAST_HEADING];
  gulong    connected_signals[LAST_CONN_SIGNAL];
};

static const gchar *status_heading[] =				\
  {"Turn", "Action", "Energy", "Shields", "Shots", "Score"};

G_DEFINE_TYPE(UIStatus, ui_status, GTK_TYPE_TABLE)

GtkWidget *ui_status_new()
{
  return GTK_WIDGET(g_object_new(UI_TYPE_STATUS, NULL));
}

static void
ui_status_class_init (UIStatusClass *klass)
{
  // TODO: Do we need to chain to the parent?
}

static void
ui_status_init(UIStatus *self)
{
  self->priv = g_malloc(sizeof(UIStatusPrivate));
  self->priv->last_status = g_strdup("");
  self->priv->status_count = 0;

  gtk_table_resize(GTK_TABLE(self), 2, 6);

  for(gint i = 0; i < 6; i++)
    {
      GtkWidget *lab = gtk_label_new(status_heading[i]);
      gtk_table_attach_defaults(GTK_TABLE(self), GTK_WIDGET(lab), i, i + 1, 0, 1);
      gtk_widget_show(lab);
    }
}

static gchar*
ui_status_num_delta_markup(glong before_num, glong after_num)
{
  gchar *retval;
  if(before_num == after_num)
    {
      retval = g_strdup_printf("%ld", after_num);
    }
  else if (before_num < after_num)
    {
      retval = g_markup_printf_escaped ("%ld <span font-weight=\"bold\" foreground=\"blue\">+%ld</span>",
			       after_num,
			       after_num - before_num);
    }
  else
    {
      retval = g_markup_printf_escaped ("%ld <span font-weight=\"bold\" foreground=\"red\">%ld</span>",
			       after_num,
			       after_num - before_num);
    }
  return retval;
}

static void
ui_status_update_status(UIStatus *self, GRobot_change *change)
{
  for(gint i = 0; i < LAST_HEADING; i++)
    {
      gchar *value = NULL;
      switch(i)
	{
	case TURN:
	  value = g_strdup_printf("%ld", change->after_change.turn);
	  break;
	case ACTION:
	  if(strcmp(change->status_message, self->priv->last_status) == 0)
	    self->priv->status_count++;
	  else
	    {
	      g_free(self->priv->last_status);
	      self->priv->status_count = 1;
	      self->priv->last_status = g_strdup(change->status_message);
	    }

	  if(self->priv->status_count > 1)
	    value = g_markup_printf_escaped("%s <span font-weight=\"bold\" foreground=\"blue\">x%d</span>",
					    change->status_message,
					    self->priv->status_count);
	  else
	    value = g_strdup(change->status_message);
	  break;
	case SHIELDS:
	  value = ui_status_num_delta_markup(change->before_change.shields,
					     change->after_change.shields);
	  break;
	case ENERGY:
	  value = ui_status_num_delta_markup(change->before_change.energy,
					     change->after_change.energy);
	  break;
	case SCORE:
	  value = ui_status_num_delta_markup(change->before_change.score,
					     change->after_change.score);
	  break;
	case SHOTS:
	  value = ui_status_num_delta_markup(change->before_change.shots,
					     change->after_change.shots);
	  break;
	default:
	  if(NULL != self->priv->status_labels[i])
	    g_warning("ui_status_update_status: don't know how to update %d", i);
	}
      if(NULL != value && NULL != self->priv->status_labels[i])
	{
	  gtk_label_set_markup(self->priv->status_labels[i], value);
	}
      g_free(value); // Free the memory since it was never used
    }
}

static void
ui_status_update_status_unmarshal(gpointer data_wrapper[])
{
  GRobot_change *change = data_wrapper[1];
  ui_status_update_status(UI_STATUS(data_wrapper[0]), change);

  g_free(change);
  g_free(data_wrapper);
}

static void
ui_status_on_stats_update(GRobot *robot, gpointer param, gpointer data)
{
  g_return_if_fail(IS_UI_STATUS(data));
  /* TODO: this check currently won't work because G_IS_ROBOT isn't fully defined in grobot.h
  g_return_if_fail(G_IS_ROBOT(robot)); */

  gpointer* data_wrapper;
  data_wrapper = g_malloc(sizeof(gpointer) * 2);
  data_wrapper[0] = data;
  data_wrapper[1] = g_memdup(param, sizeof(GRobot_change));

  gdk_threads_add_idle(G_SOURCE_FUNC(ui_status_update_status_unmarshal), data_wrapper);
}

void
ui_status_set_robot(UIStatus *self, GRobot *robot)
{
  g_return_if_fail(IS_UI_STATUS(self));
  g_return_if_fail(G_IS_ROBOT(robot));

  self->priv->robot = g_object_ref(robot);

  for(gint i = 0; i < LAST_HEADING; i++)
    {
      gchar *value = NULL;
      switch(i)
	{
	case TURN:
	  value = g_strdup_printf("%ld", g_robot_get_turn(robot));
	  break;
	case ACTION:
	  value = "Startup";
	  break;
	case SHIELDS:
	  value = g_strdup_printf("%ld", g_robot_get_shields(robot));
	  break;
	case ENERGY:
	  value = g_strdup_printf("%ld", g_robot_get_energy(robot));
	  break;
	case SCORE:
	  value = g_strdup_printf("%ld", g_robot_get_score(robot));
	  break;
	case SHOTS:
	  value = g_strdup_printf("%ld", g_robot_get_shots(robot));
	  break;
	  /* default: */
	  /* Don't add in the default case. */
	}
      if(NULL != value)
	{
	  GtkLabel *lab = GTK_LABEL(gtk_label_new(value));
	  gtk_label_set_use_markup(lab, TRUE);
	  gtk_table_attach_defaults(GTK_TABLE(self), GTK_WIDGET(lab), i, i + 1, 1, 2);
	  gtk_widget_show(GTK_WIDGET(lab));
	  self->priv->status_labels[i] = lab; /* Hang on the labels so that status
				     update can use them. */
	}
    }

  self->priv->connected_signals[ROBOT_UPDATE] =
    g_signal_connect(robot,
		     "robot-stats-update",
		     G_CALLBACK(ui_status_on_stats_update),
		     self);
}

GRobot*
ui_status_get_robot(UIStatus *self)
{
  g_return_val_if_fail(IS_UI_STATUS(self), NULL);

  return(self->priv->robot);
}
