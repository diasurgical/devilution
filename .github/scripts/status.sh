#!/bin/sh
# status.sh ORIG.asm COMPARE.asm: write the accuracy line (changed instruction lines against the original
# listing) to accuracy.txt and print it.
set -e
diff -u "$1" "$2" > /tmp/asm.diff || true
insertions=$(grep -v "asm" /tmp/asm.diff | grep "^+" | grep -vc ';' || true)
deletions=$(grep -v "asm" /tmp/asm.diff | grep "^-" | grep -vc ';' || true)
total=$(grep -v ^$ "$1" | grep -vc ';')
accuracy="$(((insertions + deletions) / (total * 2 / 100)))% change, $((insertions)) insertions(+), $((deletions)) deletions(-)"
echo "$accuracy" > accuracy.txt
echo "$accuracy"
