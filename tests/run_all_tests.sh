#!/bin/sh
# Bien dich (0 canh bao) va chay moi tests/test_*.c, bao tong ket.
# Cach chay: sh tests/run_all_tests.sh   (tu thu muc goc cua project)
cd "$(dirname "$0")/.." || exit 1
mkdir -p build
CFLAGS="-Iinclude -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -g"
SRCS=$(ls src/*.c | grep -v '/main.c$')
total=0
failed=0
for f in tests/test_*.c; do
    name=$(basename "$f" .c)
    total=$((total + 1))
    if gcc $CFLAGS "$f" $SRCS -o "build/$name" && "./build/$name"; then
        :
    else
        echo "FAILED: $name"
        failed=$((failed + 1))
    fi
done
echo "----"
echo "Tests: $total, failed: $failed"
[ "$failed" -eq 0 ]
