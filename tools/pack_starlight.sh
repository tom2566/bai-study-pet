#!/bin/sh
# Pack only the registered rectangles from the two 1024 x 1536 source cels.
# Top: skirt without the resting forearm. Bottom: smiling eyes and mouth.
set -eu
[ "$(identify -format %wx%h "$1")" = 1024x1536 ]
[ "$(identify -format %wx%h "$2")" = 1024x1536 ]
convert \( "$1" -crop 384x384+448+544 +repage \) \
        \( "$2" -crop 192x144+432+188 +repage \) \
        -background none -gravity northwest -append -strip PNG32:assets/starlight.png
[ "$(identify -format %wx%h "$3")" = 1024x1536 ]
convert "$3" -crop 640x352+80+864 +repage -strip PNG32:assets/starlight_hem.png
