#!/bin/sh
# A windowed session someone plays with their own pad, which another process can watch and steer:
#   runs/<name>/capture.txt  append a line -> the next frame's draws go to the log and the frame to a BMP
#   runs/<name>/pad.txt      append a line (RECOMP_PAD_LIVE syntax: a, left, start:400, ...) -> pressed
#                            on top of the real pad
#   runs/<name>/stderr.log   the run's log (captured draws, PAD lines)
# Usage (from the project root): tools/live-run.sh <run name> [VAR=value...]
# Shaders are dumped to runs/<name>/shaders as they are made.
set -e
name=$1; shift || true
[ -n "$name" ] || { echo "usage: $0 <run name> [VAR=value...]"; exit 1; }
[ -e "runs/$name" ] && { echo "runs/$name exists"; exit 1; }
mkdir -p "runs/$name/shaders"
: > "runs/$name/capture.txt"
: > "runs/$name/pad.txt"
env XD3D_RENDERER=vk XD3D_VK_CAPTURE="runs/$name/capture.txt" RECOMP_PAD_LIVE="runs/$name/pad.txt" \
    XD3D_VK_SHADERDUMP="runs/$name/shaders" "$@" ./bin/bo3.exe > "runs/$name/stdout.log" 2> "runs/$name/stderr.log"
# A title that relaunches itself (Splinter Cell, at each level) runs on in a new process: wait for it too.
while tasklist //FI "IMAGENAME eq bo3.exe" 2>/dev/null | grep -qi bo3.exe; do sleep 2; done
echo "runs/$name: session over"
