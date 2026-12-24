#!/bin/bash
# Operates a window_probe in its own X server and checks what it reports.
# Usage: window_check.sh <display number> <xlib|xcb> <Xvfb options> -- <probe>
# RAW is the path of the raw_keys program.
# Needs Xvfb, xdotool, raw_keys, setxkbmap, openbox, xev, xprop.
N=$1; KIND=$2; shift 2
OPTIONS=(); while [ "$1" != -- ]; do OPTIONS+=("$1"); shift; done; shift
# Two runs must not share a server: each would type into the window of the other. A number
# that is taken is left out, the lock ends together with this run.
for N in $N $((N + 100)) $((N + 200)) $((N + 300)) none; do
  [ $N = none ] && { echo "BAD: no free number for the X server"; exit 1; }
  exec 9>"/tmp/neuklear-window-check-$N"
  flock -n 9 && ! DISPLAY=:$N xdotool getdisplaygeometry >/dev/null 2>&1 && break
done
export DISPLAY=:$N
DIR=$(mktemp -d); LOG=$DIR/log; ERR=$DIR/err; MARK=0; BAD=0
PATIENCE=${PATIENCE:-40} # tenths of a second

Xvfb :$N -noreset -nolisten tcp "${OPTIONS[@]}" >$DIR/xvfb 2>&1 & SERVER=$!
for i in $(seq 50); do xdotool getdisplaygeometry >/dev/null 2>&1 && break; sleep .1; done
openbox >$DIR/openbox 2>&1 & WM=$!
xev -geometry 100x100+600+400 >/dev/null 2>&1 & OTHER=$!
setxkbmap -layout us,ua -option grp:caps_toggle
PROBE_SCANS=1 "$@" >$LOG 2>$ERR & PROBE=$!
WID=$(xdotool search --sync --onlyvisible --name '^Probe' | head -1)
xdotool windowfocus --sync $WID

mark() { MARK=$(wc -l <$LOG); }
fresh() { tail -n +$((MARK + 1)) $LOG; }
# expect <what> <line>...: all lines appear after the mark, in this order
expect() {
  local what=$1 i; shift
  for i in $(seq $PATIENCE); do
    if fresh | awk -v want="$(printf '%s\n' "$@")" 'BEGIN{n=split(want,w,"\n");i=1}
       i<=n && $0==w[i]{i++} END{exit i<=n}'; then echo "  ok      $what"; return; fi
    sleep .1
  done
  echo "  FAILED  $what: wanted: $(printf '%s; ' "$@") got: $(fresh | tr '\n' ';')"; BAD=1
}
never() { # never <what> <pattern>
  sleep .3
  if fresh | grep -qE "$2"; then echo "  FAILED  $1: $(fresh | tr '\n' ';')"; BAD=1
  else echo "  ok      $1"; fi
}
K() { xdotool "$@"; }

mark; for k in a b c; do K key $k; done
expect "Latin text" "text [abc]"
if [ $KIND = xlib ]; then # keys by their place, in both layouts
  mark; $RAW d25; sleep .1; $RAW d40; sleep .1; $RAW u25; sleep .1; $RAW u40
  expect "W and D held together" "scan w down" "scan d down" "scan w up" "scan d up"
  mark; $RAW k66; $RAW k25 k10; $RAW k66
  expect "W and 1 in the Ukrainian layout" "scan w up" "scan 1 up"
  mark; $RAW d25; sleep .1
  xdotool windowfocus --sync $(xdotool search --name 'Event Tester' | head -1)
  expect "released with the focus" "scan w down" "scan w up"
  $RAW u25; xdotool windowfocus --sync $WID; sleep .2
fi
sleep 1; mark; $RAW d37 k54 u37
expect "Ctrl+C" "key ctrl down" "key copy down" "key copy up" "key ctrl up"
mark; K keydown 37; K keydown 55; K keyup 37; sleep .1; K keyup 55
expect "Ctrl released before the letter" "key paste down" "key ctrl up" "key paste up"
for pair in 53:cut 52:undo 27:redo 38:select_all 56:line_start 26:line_end 113:word_left 114:word_right; do
  mark; K keydown 37 key ${pair%%:*} keyup 37; sleep .05
  fresh | grep -q "key ${pair#*:} " || sleep .5
  if fresh | grep -q "key ${pair#*:} "; then echo "  ok      Ctrl: ${pair#*:}"
  else echo "  FAILED  Ctrl: ${pair#*:}: $(fresh | tr '\n' ';')"; BAD=1; fi
done
never "Ctrl types nothing, arrows with Ctrl are words" "text|key (left|right) "
mark; for k in 118 118 118; do K keydown $k; sleep .06; K keyup $k; sleep .06; done
expect "Insert alternates" "key insert_mode down" "key replace_mode down" "key insert_mode down"
mark; K keydown 110; sleep .1; K keyup 110
expect "Home" "key text_start down" "key scroll_start down" "key text_start up"
for pair in 119:del 36:enter 104:enter 23:tab 22:backspace 111:up 116:down 113:left 114:right 115:text_end 112:scroll_up 117:scroll_down Escape:reset_mode 67:f1 95:f11 96:f12 62:shift 105:ctrl 64:alt 108:alt; do
  mark; K keydown ${pair%%:*}; sleep .1; K keyup ${pair%%:*}
  expect "key ${pair#*:}" "key ${pair#*:} down" "key ${pair#*:} up"
done
mark; K keydown 50; sleep .1; K keydown 62; sleep .1; K keyup 62; sleep .1
never "one of two Shift keys released" "key shift up"
K keyup 50; expect "both Shift keys released" "key shift up"

# empty the field; layout changes while another window has the focus
K keydown 37 key 38 keyup 37 key 119; sleep .3
xdotool windowfocus --sync $(xdotool search --name 'Event Tester' | head -1)
$RAW k66; xdotool windowfocus --sync $WID; sleep .2
mark
$RAW d50 k42 u50 k43 k56 k40 k39 k57 d50 k61 u50 k65
$RAW k35 k47 k41 k27 k65 d108 k30 u108 k41 k29 k44 k27
sleep 1; T=$(fresh | grep '^text' | tail -1)
echo "          typed: $T"
[ "$T" = "text [Привіт, їжак ґанок]" ] && echo "  ok      Ukrainian text" || { echo "  FAILED  Ukrainian text"; BAD=1; }
sleep 1; mark; $RAW d37 k54 u37
expect "Ctrl+C in the Ukrainian layout" "key copy down" "key copy up"
never "Ctrl+C types nothing" "text"
# a completely new keymap without any Latin layout
setxkbmap -layout ua -option; sleep .5
mark; $RAW d37 k55 u37
expect "Ctrl+V with only the Ukrainian layout" "key paste down" "key paste up"
setxkbmap -layout de; sleep .5
mark; K keydown 37 key 38 keyup 37 key 119; K key 29 key 47; sleep .4
fresh | grep -q 'text \[zö\]' && echo "  ok      new keymap is used" || { echo "  FAILED  new keymap: $(fresh | tr '\n' ';')"; BAD=1; }
setxkbmap -layout us; sleep .3

mark; K mousemove --window $WID 200 200 click 4
expect "wheel up" "scroll 0 1"; never "wheel counts once" "scroll 0 [^1]"
mark; K click 5; expect "wheel down" "scroll 0 -1"
mark; K click 6; K click 7; expect "wheel sideways" "scroll 1 0" "scroll -1 0"
for pair in 1:0 2:1 3:2 8:4 9:5; do
  mark; K mousedown ${pair%%:*}; sleep .1; K mouseup ${pair%%:*}
  expect "button ${pair%%:*}" "button ${pair#*:} down 200 200" "button ${pair#*:} up 200 200"
done

# drag the number field: 10 steps to the right, 3 to the left
K mousemove --window $WID 150 52; sleep .2; mark
FROM=$(xdotool getmouselocation | cut -d' ' -f1,2)
K mousedown 1; sleep .2
for i in $(seq 10); do K mousemove_relative 10 0; sleep .04; done
[ $KIND = xlib ] && { sleep .2; [ "$(xdotool getmouselocation | cut -d' ' -f1,2)" = "$FROM" ] && echo "  ok      pointer is held" || { echo "  FAILED  pointer is not held"; BAD=1; }; }
for i in 1 2 3; do K mousemove_relative -- -10 0; sleep .04; done
for i in $(seq 40); do K mousemove_relative 1 0; done
sleep .2; K mouseup 1; sleep .2
[ $KIND = xcb ] && K mousemove_relative 1 0 # it reports only on events
expect "dragging" "grab 1" "grab 0"
V=$(fresh | grep '^value' | tail -1)
[ "$V" = "value 110" ] && echo "  ok      dragged by exactly 110" || { echo "  FAILED  dragged: $V, wanted 110"; BAD=1; }
if [ $KIND = xlib ]; then
  [ "$(xdotool getmouselocation | cut -d' ' -f1,2)" = "$FROM" ] && echo "  ok      pointer is back" || { echo "  FAILED  pointer: $FROM, now $(xdotool getmouselocation)"; BAD=1; }
fi

mark; xdotool windowsize $WID 520 410; expect "larger" "size 520 410"
mark; xdotool windowsize $WID 90 70; expect "smaller" "size 90 70"
mark; xdotool windowmove $WID 77 88; never "moving is not resizing" "size"
for i in $(seq 30); do xdotool windowsize $WID $((100 + i * 9)) $((90 + i * 5)); done
expect "many sizes in a row" "size 370 240"
xprop -id $WID _NET_WM_NAME WM_NAME WM_PROTOCOLS | sed 's/^/          /'
xdotool windowfocus --sync $WID; mark; K key alt+F4
expect "closed by the window manager" "stop"
wait $PROBE; CODE=$?
[ $CODE = 0 ] && echo "  ok      exit code" || { echo "  FAILED  exit code $CODE"; BAD=1; }
head -1 $LOG | grep frame | sed 's/^/          /'
[ -s $ERR ] && { echo "          stderr:"; grep -vE '^==[0-9]+== *$' $ERR | tail -${ERRLINES:-15}; }
kill $OTHER $WM $SERVER 2>/dev/null; wait 2>/dev/null
rm -r "$DIR"
[ $BAD = 0 ] && echo "PASSED :$N" || echo "BAD :$N"
exit $BAD
