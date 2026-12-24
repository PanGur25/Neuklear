/* What a file is by its ending, see nk_file_kinds.h. */

/* Small and capital letters of Latin and Cyrillic count as the same. */
static nk_rune
nkfb_letter_small(nk_rune c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0x410 && c <= 0x42F)) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
    if (c == 0x490) return 0x491;
    return c;
}

static int
nkfb_letter_next(const char **text, nk_rune *c)
{
    const int length = nk_utf_decode(*text, c, (int)strlen(*text));
    if (!**text || length <= 0) { *c = 0; return 0; }
    *text += length;
    *c = nkfb_letter_small(*c);
    return 1;
}

static const char*
nkfb_name_ending(const char *name)
{
    const char *dot = strrchr(name, '.');
    return dot && dot != name ? dot + 1 : "";
}

static const struct nk_file_kind nkfb_standard_kinds[] = {
    {"file", 0, "", NK_FILE_SYMBOL_FILE, {0, 0, 0, 0}, 0},
    {"text", "Texts",
        "txt md c h cpp hpp cc cs py js json xml html css ini cfg log csv d src",
        NK_FILE_SYMBOL_TEXT, {0, 0, 0, 0}, 0},
    {"sound", "Sounds", "wav voc mp3 ogg flac mid midi m4a",
        NK_FILE_SYMBOL_SOUND, {92, 196, 244, 255}, 0},
    {"picture", "Pictures",
        "png jpg jpeg bmp tga pcx gif tif tiff ico psd dds webp svg",
        NK_FILE_SYMBOL_PICTURE, {140, 205, 130, 255}, 0},
    {"movie", "Movies", "mp4 avi mkv mov webm bik wmv",
        NK_FILE_SYMBOL_MOVIE, {200, 150, 230, 255}, 0},
    {"font", "Fonts", "ttf otf ttc fon woff",
        NK_FILE_SYMBOL_FONT, {240, 190, 120, 255}, 0},
    {"archive", "Archives", "zip rar 7z gz tar xz vdf jau pak iso",
        NK_FILE_SYMBOL_ARCHIVE, {236, 200, 96, 255}, 0},
    {"program", "Programs", "exe dll bat cmd sh msi so",
        NK_FILE_SYMBOL_PROGRAM, {150, 175, 215, 255}, 0}
};
#define NKFB_STANDARD_KINDS ((int)(sizeof(nkfb_standard_kinds)/sizeof(nkfb_standard_kinds[0])))

NK_API const struct nk_file_kind*
nk_file_kind_standard(int index)
{
    return index >= 0 && index < NKFB_STANDARD_KINDS ? &nkfb_standard_kinds[index] : 0;
}

/* Whether the text is the same as the first "length" bytes of the other one. */
static int
nkfb_text_is(const char *text, const char *other, size_t length)
{
    const char *end = other + length;
    nk_rune x, y;
    while (other < end) {
        nkfb_letter_next(&other, &y);
        if (!nkfb_letter_next(&text, &x) || x != y) return 0;
    }
    return !*text;
}

NK_API nk_bool
nk_file_kind_fits(const struct nk_file_kind *kind, const char *file)
{
    const char *ending = kind ? kind->endings : 0, *dot;
    if (!ending || !file) return nk_false;
    while (*ending) {
        const size_t length = strcspn(ending, " ");
        /* an ending may have dots in it, the name does not begin with its dot */
        for (dot = file; length && (dot = strchr(dot, '.')) != 0; ++dot)
            if (dot != file && nkfb_text_is(dot + 1, ending, length)) return nk_true;
        ending += length;
        while (*ending == ' ') ++ending;
    }
    return nk_false;
}

NK_API const struct nk_file_kind*
nk_file_kind_find(const char *file, const struct nk_file_kind *own, int count)
{
    int i;
    for (i = 0; own && i < count; ++i) if (nk_file_kind_fits(&own[i], file)) return &own[i];
    for (i = 1; i < NKFB_STANDARD_KINDS; ++i)
        if (nk_file_kind_fits(&nkfb_standard_kinds[i], file)) return &nkfb_standard_kinds[i];
    return &nkfb_standard_kinds[0];
}

NK_API void
nk_file_kind_text(char *text, int size, const struct nk_file_kind *kind, const char *file)
{
    const char *ending = file ? nkfb_name_ending(file) : "";
    const char *name = kind && kind->name ? kind->name : "";
    const int length = (int)strlen(ending);
    int i = 0;
    if (!text || size < 1) return;
    if (length <= 8 && length + 1 < size)
        for (; i < length; ++i) text[i] = (char)(ending[i] >= 'a' && ending[i] <= 'z' ?
            ending[i] - 32 : ending[i]);
    /* "MAP" and not "MAP map" */
    if (!i || !nkfb_text_is(name, ending, (size_t)length)) {
        if (i) text[i++] = ' ';
        while (*name && i + 1 < size) text[i++] = *name++;
        while (i && *name && ((unsigned char)*name & 0xC0) == 0x80) /* no half letter */
            if (((unsigned char)text[--i] & 0xC0) != 0x80) break;
    }
    text[i] = 0;
}

NK_API void
nk_file_kind_draw(struct nk_command_buffer *out, const struct nk_file_kind *kind,
    struct nk_rect place, struct nk_color color)
{
    static const enum nkfb_icon icons[] = {NKFB_ICON_FILE, NKFB_ICON_TEXT, NKFB_ICON_SOUND,
        NKFB_ICON_PICTURE, NKFB_ICON_MOVIE, NKFB_ICON_FONT, NKFB_ICON_ARCHIVE,
        NKFB_ICON_PROGRAM};
    if (!out || !kind) return;
    if (kind->image) {
        /* as large as possible without another shape */
        const float w = kind->image->w ? (float)kind->image->w : 1;
        const float h = kind->image->h ? (float)kind->image->h : 1;
        const float scale = NK_MIN(place.w / w, place.h / h);
        nk_draw_image(out, nk_rect(place.x + (place.w - w * scale) / 2,
            place.y + (place.h - h * scale) / 2, w * scale, h * scale), kind->image, nk_white);
        return;
    }
    nkfb_draw_icon(out, icons[(unsigned)kind->symbol < NK_LEN(icons) ? kind->symbol : 0],
        place, kind->color.a ? kind->color : color);
}
