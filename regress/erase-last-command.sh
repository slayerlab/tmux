#!/bin/sh

# Erase the most recent command (prompt, command and output) using the OSC 133
# prompt marks. Commands are removed newest-first, one block per call, whether
# or not the command produced any output.

PATH=/bin:/usr/bin
. ./input-common.inc

# Two completed commands (each with output) then the live prompt P3.
SEQ='\033]133;A\aP1$ cmd1\r\n\033]133;C\aout1a\r\nout1b\r\n\033]133;D\a'
SEQ=$SEQ'\033]133;A\aP2$ cmd2\r\n\033]133;C\aout2\r\n\033]133;D\a'
SEQ=$SEQ'\033]133;A\aP3$ '

start_pane elc 40 12 "$SEQ"
check_capture elc 'P1$ cmd1
out1a
out1b
P2$ cmd2
out2
P3$'

# First erase removes the newest command block (P2 and its output).
$TMUX erase-last-command -t elc:
check_capture elc 'P1$ cmd1
out1a
out1b
P3$'
check_cursor elc '4,3'

# Second erase removes the remaining command block (P1 and its output).
$TMUX erase-last-command -t elc:
check_capture elc 'P3$'
check_cursor elc '4,0'

# Nothing above the live prompt: erase is a no-op.
$TMUX erase-last-command -t elc:
check_capture elc 'P3$'

# A command that produced no output (no OSC 133;C) is still erased, because the
# block is anchored on the prompt mark and not on the output mark.
NOOUT='\033]133;A\aP1$ cd /tmp\r\n\033]133;D\a'
NOOUT=$NOOUT'\033]133;A\aP2$ ls\r\n\033]133;C\afile1\r\n\033]133;D\a'
NOOUT=$NOOUT'\033]133;A\aP3$ '

start_pane elc 40 12 "$NOOUT"
$TMUX erase-last-command -t elc:
check_capture elc 'P1$ cd /tmp
P3$'
$TMUX erase-last-command -t elc:
check_capture elc 'P3$'

# While a command is still running (OSC 133;C with no closing D) there is no
# completed block to erase, so erase is a no-op.
RUNNING='\033]133;A\aP1$ done1\r\n\033]133;C\aoutA\r\n\033]133;D\a'
RUNNING=$RUNNING'\033]133;A\aP2$ longcmd\r\n\033]133;C\arunning'

start_pane elc 40 10 "$RUNNING"
$TMUX erase-last-command -t elc:
check_capture elc 'P1$ done1
outA
P2$ longcmd
running'

# A multi-line command marks its continuation lines with OSC 133;A;k=s (a
# secondary prompt). Those lines are not command starts, so the whole multi-line
# command is erased as one block, not just its last continuation line.
MULTI='\033]133;A\aP1$ done0\r\n\033]133;C\aoutA\r\n\033]133;D\a'
MULTI=$MULTI'\033]133;A\aP2$ for i in a b; do\r\n'
MULTI=$MULTI'\033]133;A;k=s\a> echo $i\r\n'
MULTI=$MULTI'\033]133;A;k=s\a> done\r\n'
MULTI=$MULTI'\033]133;C\aa\r\nb\r\n\033]133;D\a'
MULTI=$MULTI'\033]133;A\aP3$ '

start_pane elc 40 14 "$MULTI"
$TMUX erase-last-command -t elc:
check_capture elc 'P1$ done0
outA
P3$'

exit $exit_status
