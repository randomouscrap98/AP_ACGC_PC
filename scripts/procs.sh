#!/bin/sh
# List processes whose command line matches a pattern (grep -E), excluding this script and its caller.
# Use instead of pgrep -f, which matches the shell running it (a wait loop on it never ends).
# Usage: procs.sh PATTERN          -> "pid start cmdline" per match, exit 1 if none
#        while procs.sh PATTERN >/dev/null; do ...; done   (wait until gone)
[ -n "$1" ] || { echo "usage: $0 PATTERN" >&2; exit 2; }
found=1
for d in /proc/[0-9]*; do
  pid=${d#/proc/}
  [ "$pid" = "$$" ] || [ "$pid" = "$PPID" ] && continue
  cmd=$(tr '\0\n' '  ' < "$d/cmdline" 2>/dev/null) || continue
  [ -n "$cmd" ] || continue
  case "$cmd" in *procs.sh*) continue ;; esac
  if printf '%s\n' "$cmd" | grep -Eq -- "$1"; then
    echo "$pid $(stat -c %y "$d" 2>/dev/null | cut -c12-19) $(printf '%s' "$cmd" | cut -c1-160)"
    found=0
  fi
done
exit $found
