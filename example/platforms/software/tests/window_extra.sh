#!/bin/bash
# Rare situations and the demos themselves. The parts run at the same time.
# Usage: window_extra.sh <directory with the programs: raw xlib xcb rate
#        demo_xlib demo_xcb demo_all> <directory for snapshots>
B=$1; OUT=$2; T=$(mktemp -d)
server() { # server <n> [options]; ready when it answers
  local n=$1; shift
  Xvfb :$n -noreset -nolisten tcp -screen 0 1024x768x24 "$@" >/dev/null 2>&1 & XPID=$!
  export DISPLAY=:$n
  for i in $(seq 50); do xdotool getdisplaygeometry >/dev/null 2>&1 && return; sleep .1; done
}
check() { if [ "$2" = "$3" ]; then echo "  ok      $1"; else echo "  FAILED  $1: '$2', wanted '$3'"; : >$T/bad; fi; }
window() { xdotool search --sync --onlyvisible --name "$1" | head -1; }

(server 81 # the server cannot see our memory: other IPC namespace
 unshare -i $B/xlib >$T/a & sleep 1.5; W=$(window '^Probe'); xdotool windowfocus $W key a; sleep .4
 check "failed attach falls back" "$(head -1 $T/a | cut -d, -f1)" "frame plain"
 check "and the program goes on" "$(tail -1 $T/a)" "text [a]"
 kill $XPID) &
(server 82
 before=$(ipcs -m | grep -c 0x)
 $B/xlib >$T/b & P=$!; window '^Probe' >/dev/null; sleep .5
 during=$(ipcs -m | grep -c 0x)
 kill -9 $P; wait $P 2>/dev/null; sleep .5
 check "memory is shared" "$(head -1 $T/b | cut -d, -f1)" "frame shared"
 check "nothing left after kill -9 ($before, $during)" "$(ipcs -m | awk '$6==0' | grep -c 0x)" 0
 kill $XPID) &
(server 83
 $B/xcb >$T/c & P=$!; window '^Probe' >/dev/null; sleep .5
 kill $XPID; sleep .5
 check "lost connection stops the program" "$(tail -1 $T/c)" "stop"
 wait $P; check "without a crash" $? 0) &
(server 84 # without an input method
 setxkbmap ua
 PROBE_NO_INPUT_METHOD=1 $B/xlib >$T/d 2>&1 & W=$(window '^Probe'); xdotool windowfocus --sync $W; sleep .3
 $B/raw k39 k35 k48 d108 k30 u108 d50 k42 u50 k53; sleep .5
 check "state" "$(grep -o 'input method [a-z]*' $T/d)" "input method no"
 check "letters from key symbols" "$(tail -1 $T/d)" "text [іїєґПч]"
 kill $XPID) &
(server 90 # the locale without letters
 setxkbmap ua
 LC_ALL=C $B/xlib >$T/g 2>&1 & W=$(window '^Probe'); xdotool windowfocus --sync $W; sleep .3
 $B/raw k39 k35 k48 d108 k30 u108; sleep .5
 check "letters with LC_ALL=C" "$(tail -1 $T/g)" "text [іїєґ]"
 kill $XPID) &
(server 85 # without a usable keyboard description
 PROBE_NO_XKB=1 $B/xcb >$T/e 2>&1 & P=$!; W=$(window '^Probe'); sleep .3
 xdotool windowfocus --sync $W key a ctrl+c F1 mousemove --window $W 50 60 click 4; sleep .4
 check "no XKB: mouse works" "$(grep -c 'scroll 0 1' $T/e)" 1
 kill -0 $P && echo "  ok      no XKB: still running"
 kill $P $XPID) &
(server 86; $B/rate; check "frame rate" $? 0; kill $XPID) &
(DISPLAY=:77 $B/demo_xlib 2>$T/f; check "no display: exit code" $? 1; sed 's/^/          /' $T/f
 DISPLAY=:77 timeout 5 $B/demo_xcb 2>$T/f; echo "          xcb demo without display: exit code $?") &
click() { xdotool mousemove --window $W $1 $2; sleep .2; xdotool mousedown 1; sleep .2; xdotool mouseup 1; sleep .4; }
demo() { # demo <n> <program> <name> <x of the demo window>
 mkdir $T/fb$1; server $1 -fbdir $T/fb$1
 setxkbmap ua
 $B/$2 >$T/$2 2>&1 & P=$!; W=$(window '^Neuklear'); xdotool windowfocus --sync $W; sleep 1
 click 395 25 # folds the window "Overview", it may cover ours
 click $(($4 + 50)) 108
 T0=$(awk '{print $14+$15}' /proc/$P/stat); sleep 2; T1=$(awk '{print $14+$15}' /proc/$P/stat)
 echo "          $3: idle processor load $(( (T1 - T0) / 2 )) %"
 cp $T/fb$1/Xvfb_screen0 $OUT/$2.xwd
}
(demo 87 demo_xlib "X11 demo" 450
 $B/raw d37 k24 u37; sleep .5
 kill -0 $P 2>/dev/null && check "Ctrl+Q" running stopped || { wait $P; check "Ctrl+Q in the Ukrainian layout" $? 0; }
 check "X11 demo: button" "$(grep -c 'button pressed' $T/demo_xlib)" 1
 kill $XPID) &
(demo 88 demo_xcb "XCB demo" 50
 click 236 66
 kill -0 $P 2>/dev/null && check "closing with the cross" running stopped || { wait $P; check "XCB demo: cross" $? 0; }
 check "XCB demo: button" "$(grep -c 'button pressed' $T/demo_xcb)" 1
 kill $XPID) &
(server 89 # the cross of the Neuklear window
 $B/demo_xlib >/dev/null 2>&1 & P=$!; W=$(window '^Neuklear'); sleep 1
 click 655 66
 kill -0 $P 2>/dev/null && check "closing with the cross" running stopped || { wait $P; check "X11 demo: cross" $? 0; }
 kill $XPID) &
(server 79 # all demos at once, with random clicks
 $B/demo_all >/dev/null 2>$T/h & P=$!; W=$(window '^Neuklear'); sleep .5; RANDOM=7
 for i in $(seq 150); do xdotool mousemove --window $W $((RANDOM % 800)) $((45 + RANDOM % 550)) click $((1 + RANDOM % 5)); done
 kill -0 $P 2>/dev/null && xdotool windowfocus $W && $B/raw d37 k24 u37; wait $P
 check "all demos, random clicks" "$? $(grep -c ERROR $T/h)" "0 0"
 kill $XPID) &
wait
[ -e $T/bad ]; GOOD=$?
rm -r $T
[ $GOOD != 0 ]
