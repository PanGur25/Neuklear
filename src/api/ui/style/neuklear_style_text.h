/* ===============================================================
 *
 *                          STYLE AS TEXT
 *
 * ===============================================================*/
/* The whole look of the interface as text, one line for every member of
 * struct nk_style, that a person can read and change:
 *
 *     neuklear-style 1
 *     # a comment
 *     button.normal #303030
 *     button.rounding 4
 *     button.padding 4 4
 *     combo.sym_normal chevron-down
 *
 * Colors are #rrggbb or #rrggbbaa. Font, cursors and callbacks are not part of
 * it, neither are images: they belong to the program. */

/* Writes the style and returns its length without the zero at the end. If that
 * is not smaller than "size" the text is empty: call it with 0, 0 first to ask
 * for the length. */
NK_API nk_size nk_style_save(const struct nk_style*, char *text, nk_size size);

/* Replaces the whole style. What the text does not mention gets the look of
 * nk_style_default(), unknown names are left out. If something in the text is
 * damaged the style stays as it is and nk_false is returned. Call it between
 * two frames. */
NK_API nk_bool nk_style_load(struct nk_context*, const char *text, nk_size len);

/* ---------------------------------------------------------------- members */
/* The members one by one, for a window that changes the style. */
#define NK_STYLE_NAME_SIZE 64

enum nk_style_value_type {
    NK_STYLE_VALUE_NONE,
    NK_STYLE_VALUE_COLOR,           /* struct nk_color */
    NK_STYLE_VALUE_ITEM,            /* struct nk_style_item */
    NK_STYLE_VALUE_NUMBER,          /* float, a size in pixels */
    NK_STYLE_VALUE_FACTOR,          /* float that is no size: a factor or seconds */
    NK_STYLE_VALUE_PAIR,            /* struct nk_vec2 */
    /* one of several choices, see nk_style_choice_name() */
    NK_STYLE_VALUE_INT,             /* int, off or on */
    NK_STYLE_VALUE_BOOL,            /* nk_bool, off or on */
    NK_STYLE_VALUE_SYMBOL,          /* enum nk_symbol_type */
    NK_STYLE_VALUE_TEXT_ALIGN,      /* nk_flags */
    NK_STYLE_VALUE_UNDERLINE,       /* enum nk_link_underline */
    NK_STYLE_VALUE_HEADER_ALIGN,    /* enum nk_style_header_align */
    NK_STYLE_VALUE_TOOLTIP_POS      /* enum nk_tooltip_pos */
};

struct nk_style_value {
    char name[NK_STYLE_NAME_SIZE];  /* "button.padding" */
    enum nk_style_value_type type;
    void *data;                     /* inside of the style */
};

/* Makes all sizes of the style larger or smaller, but not the font. */
NK_API void nk_style_scale(struct nk_style*, float scale);

/* The members in a fixed order; nk_false behind the last one. */
NK_API nk_bool nk_style_get_value(struct nk_style*, int index, struct nk_style_value*);
NK_API nk_bool nk_style_find_value(struct nk_style*, const char *name, int len, struct nk_style_value*);
/* The color of a color or an item; NULL for everything else and for images. */
NK_API struct nk_color *nk_style_value_color(const struct nk_style_value*);
/* NULL when there is no such choice, so that one can count up from 0. */
NK_API const char *nk_style_choice_name(enum nk_style_value_type, int choice);
NK_API int nk_style_get_choice(const struct nk_style_value*); /* -1: none of them */
NK_API void nk_style_set_choice(const struct nk_style_value*, int choice);
