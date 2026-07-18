/* $OpenBSD$ */

/*
 * Copyright (c) 2026 Nicholas Marriott <nicholas.marriott@gmail.com>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF MIND, USE, DATA OR PROFITS, WHETHER
 * IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING
 * OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <sys/types.h>

#include "tmux.h"

/*
 * Erase the most recent command from the pane. The prompt, the typed command
 * and its output are removed from the screen and scrollback in one block, using
 * the OSC 133 prompt marks (GRID_LINE_START_PROMPT) recorded on the grid lines.
 * This mirrors kitty's erase_last_command: the block above the live prompt is
 * the unit erased and repeated invocations remove commands newest-first,
 * regardless of whether a command produced any output.
 */

static enum cmd_retval	cmd_erase_last_command_exec(struct cmd *,
			    struct cmdq_item *);

const struct cmd_entry cmd_erase_last_command_entry = {
	.name = "erase-last-command",
	.alias = "eraselc",

	.args = { "t:", 0, 0, NULL },
	.usage = CMD_TARGET_PANE_USAGE,

	.target = { 't', CMD_FIND_PANE, 0 },

	.flags = CMD_AFTERHOOK,
	.exec = cmd_erase_last_command_exec
};

/* Find the nearest prompt start at or before line, searching upwards. */
static int
cmd_erase_last_command_find(struct grid *gd, u_int start, u_int *found)
{
	u_int	line = start;

	for (;;) {
		if (grid_get_line(gd, line)->flags & GRID_LINE_START_PROMPT) {
			*found = line;
			return (1);
		}
		if (line == 0)
			return (0);
		line--;
	}
}

static enum cmd_retval
cmd_erase_last_command_exec(__unused struct cmd *self, struct cmdq_item *item)
{
	struct window_pane	*wp = cmdq_get_target(item)->wp;
	struct screen		*s = &wp->base;
	struct grid		*gd = s->grid;
	u_int			 cursor, live, prev, ny_vis, hsize;

	/*
	 * Prompt marks and scrollback only exist on the main screen, so refuse
	 * on the alternate screen; also refuse while a command is still running
	 * as there is no completed block to erase yet.
	 */
	if (SCREEN_IS_ALTERNATE(s) || (wp->flags & PANE_CMDRUNNING))
		return (CMD_RETURN_NORMAL);

	/* Leave copy mode so its cached offsets do not outlive the grid. */
	window_pane_reset_mode_all(wp);

	hsize = gd->hsize;
	cursor = hsize + s->cy;

	/* The live prompt is the nearest prompt start at/above the cursor. */
	if (!cmd_erase_last_command_find(gd, cursor, &live) || live == 0)
		return (CMD_RETURN_NORMAL);

	/* The previous prompt start is where the last command begins. */
	if (!cmd_erase_last_command_find(gd, live - 1, &prev))
		return (CMD_RETURN_NORMAL);

	/*
	 * The block is the half-open range [prev, live). Count how many of its
	 * lines are on the visible screen so the cursor can be re-anchored to
	 * the live prompt after the lines below shift up.
	 */
	if (live > hsize)
		ny_vis = live - (prev > hsize ? prev : hsize);
	else
		ny_vis = 0;

	grid_remove_lines(gd, prev, live - prev);
	s->cy -= ny_vis;

	server_redraw_window(wp->window);
	return (CMD_RETURN_NORMAL);
}
