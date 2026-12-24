/* ===============================================================
 *
 *                          STYLE SHEET
 *
 * ===============================================================*/
/* The look of the interface in a short language for people; files with it end
 * with ".nks". A sheet has only what differs from its base:
 *
 *     style "Space dark"
 *     base  renaissance            // or classic, the look in the code
 *
 *     colors {
 *         accent  #3f6fb5
 *         line    lighter(panel, 5%)
 *     }
 *     button {
 *         background  panel        // for all states ...
 *         hover       accent       // ... and for one of them
 *         border      1 line       // width, color or both
 *         padding     2
 *     }
 *     menu_button like button {    // a button with some differences
 *         border  0
 *     }
 *     program space {              // values of the program, see nk_style_own
 *         axis_x  #e05050
 *     }
 *
 * The order of the lines has no meaning: a name for one state is stronger than
 * one for all of them, a single part stronger than a group such as "buttons",
 * "scrollbars" or "panels". A color is #rrggbb, #rrggbbaa, "transparent", a
 * name, the color of an element such as button.hover, or one of lighter(),
 * darker() and alpha() of these. The whole description is in
 * resource/styles/README.md. */

/* Where the text of a base comes from, for example from a file. It has to stay
 * where it is until the call that asked for it is over. "classic" is never asked
 * for. Return 0 if there is no such style. */
struct nk_style_bases {
    nk_handle userdata;
    const char *(*find)(nk_handle userdata, const char *name, nk_size *len);
};

/* What is wrong with a sheet. "line" is 0 when there is nothing to say. */
struct nk_style_report {
    int line;
    char file[64];      /* the base that has the line, "" for the text itself */
    char message[128];  /* such as: there is no color "pannel" */
};

/* Replaces the whole style by a sheet or by a text of nk_style_save(). If
 * something is wrong the style stays as it is, nk_false is returned and the
 * report tells the line. A name that nobody knows is no error: the line is left
 * out, and the report tells about the first one. "bases" and the report can be
 * 0. Call it between two frames. */
NK_API nk_bool nk_style_load_sheet(struct nk_context*, const char *text, nk_size len,
    const struct nk_style_bases*, struct nk_style_report*);

/* Writes the present style as a sheet: what differs from "base", which is 0 for
 * the classic look. Returns the length like nk_style_save(), 0 if the base
 * cannot be read. */
NK_API nk_size nk_style_save_sheet(struct nk_context*, const char *name,
    const char *base, const struct nk_style_bases*, char *text, nk_size size);

/* Makes a sheet out of a text of nk_style_save(). Lines of the program and the
 * comments above them are kept. */
NK_API nk_size nk_style_convert(const char *old_text, nk_size len, const char *name,
    const char *base, const struct nk_style_bases*, char *text, nk_size size);

/* The sheet of the classic look, with all colors that it is made of. */
NK_API nk_size nk_style_classic_sheet(char *text, nk_size size);

/* ------------------------------------------------------- changing a sheet */
/* One line of a text, without touching the others. The name is
 *     button.hover  slider.handle.size  colors.accent  base  style
 *     menu_button.like  program space.axis_x  module file_browser.row
 * and the value is what stands behind it in the text. */
NK_API nk_bool nk_style_sheet_get(const char *text, nk_size len, const char *name,
    const char **value, int *value_len);
/* Adds or changes the line; a value of 0 takes it away. */
NK_API nk_bool nk_style_sheet_set(struct nk_str *text, const char *name, const char *value);
/* The names in a block such as "colors" or "program space", in the order of the
 * text; nk_false behind the last one. The block "" has the names of all blocks. */
NK_API nk_bool nk_style_sheet_name(const char *text, nk_size len, const char *block,
    int index, char name[NK_STYLE_NAME_SIZE]);

/* A color that has a name. */
struct nk_style_named_color {
    char name[NK_STYLE_NAME_SIZE];
    struct nk_color color;
    int layer;  /* 0: from the sheet itself, 1: from its base, 2: from the base of
                 * that ..., -1: one of the classic colors that nobody has changed */
};
/* All of them. Returns the number, also when there is less room; 0 if the sheet is
 * wrong. */
NK_API int nk_style_sheet_colors(const char *text, nk_size len,
    const struct nk_style_bases*, struct nk_style_named_color *colors, int max);

/* All names of the language in a fixed order, a part before what is in it. */
struct nk_style_entry {
    char name[NK_STYLE_NAME_SIZE];   /* "slider.handle.hover" */
    int depth;                       /* 0 for "slider" */
    nk_bool is_part;                 /* a block with names of its own */
    int kind;                        /* parts of the same kind can be "like" */
    int count;                       /* of members it changes, 1: just one */
    enum nk_style_value_type type;   /* a border: NK_STYLE_VALUE_NONE */
};
NK_API nk_bool nk_style_get_entry(int index, struct nk_style_entry*);
/* A member that belongs to a name; a border has a width and a color. */
NK_API nk_bool nk_style_entry_value(struct nk_style*, const char *name, int index,
    struct nk_style_value*);
/* A color of a sheet taken apart: lighter(panel, 5%). Without a function "how" is
 * NK_STYLE_TINT_NONE. The result is false for a function that is written wrong. */
enum nk_style_tint_type {
    NK_STYLE_TINT_NONE, NK_STYLE_TINT_LIGHTER, NK_STYLE_TINT_DARKER, NK_STYLE_TINT_ALPHA
};
struct nk_style_tint {
    enum nk_style_tint_type how;
    float percent;
    const char *color; int color_len; /* "panel" */
};
NK_API nk_bool nk_style_read_tint(const char *text, int len, struct nk_style_tint*);
NK_API struct nk_color nk_style_tint_color(const struct nk_style_tint*, struct nk_color);
/* The colors that every sheet knows, NK_COLOR_COUNT of them: "text", "window" */
NK_API const char *nk_style_color_name(enum nk_style_colors);

/* ---------------------------------------------- values of the program */
/* Colors and sizes of a program or a module that belong to the style: a sheet
 * can change them, and the style editor shows them.
 *
 *     struct look {struct nk_color frame, axis; float line;};
 *     static const struct nk_style_own_value values[] = {
 *         {"frame", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct look, frame), "button.active"},
 *         {"axis", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct look, axis), "#ff7a73"},
 *         {"line", NK_STYLE_VALUE_NUMBER, NK_OFFSETOF(struct look, line), "2"},
 *         {0, NK_STYLE_VALUE_NONE, 0, 0}
 *     };
 *     static const struct nk_style_own own = {"space", nk_false, values};
 *     nk_style_own(ctx, &own, &look);
 *
 * "standard" is used when the sheet does not say anything: a value as in a sheet.
 * The color of an element follows the style. */
struct nk_style_own_value {
    const char *name;
    enum nk_style_value_type type;
    nk_size offset;
    const char *standard;
};
struct nk_style_own {
    const char *name;
    nk_bool is_module; /* "module" instead of "program" in the sheet */
    const struct nk_style_own_value *values; /* the last one has no name */
};
#define NK_STYLE_OWN_MAX 16

/* Fills in the values of the present style. Call it every frame, or after the
 * style has changed. "own" has to stay where it is as long as the context.
 * Without memory of its own (nk_init_fixed) a context knows only the standard
 * values. */
NK_API void nk_style_own(struct nk_context*, const struct nk_style_own *own, void *values);
/* The same for values that a program can change itself: those stay as it has set
 * them, all others follow the style. "last" has the same type as "values" and is
 * only for this function; both have to be equal at the start. */
NK_API void nk_style_own_follow(struct nk_context*, const struct nk_style_own *own,
    void *values, void *last);
/* What the calls above have made known, in this order; 0 behind the last. */
NK_API const struct nk_style_own *nk_style_get_own(const struct nk_context*, int index);

/* Gives the look, the values of programs and the font of one context to another
 * one, such as that of a second window. The cursors stay as they are. */
NK_API void nk_style_copy(struct nk_context *to, const struct nk_context *from);
