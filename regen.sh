#!/usr/bin/env bash
# Regenerate Burnout 3's C from your own default.xbe (unpacked to ../extracted/bo3).
# common/tools/regen.sh does the work; its header lists the
# environment variables that move the folders.
#
# Usage: ./regen.sh [--disasm]
here="$(cd "$(dirname "$0")" && pwd)"
GAME_ID=bo3 exec "$here/common/tools/regen.sh" "$here" "$@"
