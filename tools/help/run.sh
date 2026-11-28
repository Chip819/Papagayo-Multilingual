#!/bin/bash
# run.sh <lang> : screenshots of one language into /home/claude/helpshots/out/<lang>
L=$1; O=/home/claude/helpshots/out/$L
rm -rf /tmp/h /tmp/hh_$L && mkdir -p /tmp/h/moved /tmp/hh_$L $O
S="/home/claude/src/Papagayo-master/installer/Papagayo/Tutorial Files"
cp "$S"/lame.* "$S"/scared.* /tmp/h/
sed '2s#.*#C:\\Users\\Me\\Old songs\\lame.wav#' /tmp/h/lame.pgo > /tmp/h/moved/proj.pgo; cp /tmp/h/lame.wav /tmp/h/moved/lame.wav
export GST_PLUGIN_FEATURE_RANK=kmssink:NONE
DISPLAY=:79 HOME=/tmp/hh_$L timeout 200 /home/claude/helpshots/build/shots $L $O 2>&1 | grep -E "^  "
