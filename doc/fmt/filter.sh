#!/bin/sh
VERSION=$(git describe)
DATE=$(date "+%d %b %Y")

if [ "$1" = "HTML" ]; then
    sed -e "s/!VERSION/$VERSION/g" \
        -e "s/!DATE/$DATE/g" \
        -e 's/<`/<span class=shaded>`/g' \
        -e 's/`>/`<\/span>/g'
fi

if [ "$1" = "TEX" ]; then
    sed -e "s/!VERSION/$VERSION/g" \
        -e "s/!DATE/$DATE/g" \
        -e 's/<`/[`/g' \
        -e 's/`>/`]{bgcolor="Light"}/g'
fi
