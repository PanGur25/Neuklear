#!/bin/sh
# Compiles each .c file of src on its own and links the result, without the packed
# neuklear.h. This finds missing includes, declarations and functions.
set -e

CC=${CC:-cc}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

CFLAGS="-Wall -Wextra -pedantic"
CPPFLAGS="-DNK_INCLUDE_FIXED_TYPES -DNK_INCLUDE_DEFAULT_ALLOCATOR
 -DNK_INCLUDE_STANDARD_IO -DNK_INCLUDE_STANDARD_VARARGS
 -DNK_INCLUDE_STANDARD_BOOL -DNK_INCLUDE_VERTEX_BUFFER_OUTPUT
 -DNK_INCLUDE_FONT_BAKING -DNK_INCLUDE_DEFAULT_FONT
 -DNK_INCLUDE_COMMAND_USERDATA"

retcode=0
for i in $(find ./src -name "*.c" | sort) ; do
    printf "CC %s\n" "$i"
    # shellcheck disable=SC2086
    std=-std=c89
    # the original stb files have // comments, build.py converts them
    case $i in *font_bake.c) std=-std=c99 ;; esac
    $CC -c "$i" -o "$OUT/$(basename "$i" .c).o" $CFLAGS $std -Wno-unused-function $CPPFLAGS || retcode=1
done
[ "$retcode" = 0 ] || exit "$retcode"

cat > "$OUT/main.c" <<'EOF'
#include "neuklear.h"
int main(void)
{
    static struct nk_context ctx;
    static struct nk_font_atlas atlas;
    int w, h;
    struct nk_font *font;
    nk_font_atlas_init_default(&atlas);
    nk_font_atlas_begin(&atlas);
    font = nk_font_atlas_add_default(&atlas, 13, 0);
    if (!nk_font_atlas_bake(&atlas, &w, &h, NK_FONT_ATLAS_ALPHA8)) return 1;
    nk_font_atlas_end(&atlas, nk_handle_id(0), 0);
    if (!nk_init_default(&ctx, &font->handle)) return 1;
    nk_free(&ctx);
    nk_font_atlas_clear(&atlas);
    return 0;
}
EOF
printf "LINK\n"
# shellcheck disable=SC2086
$CC -std=c89 $CFLAGS $CPPFLAGS -I src "$OUT/main.c" "$OUT"/neuklear*.o -o "$OUT/main" -lm
"$OUT/main"
