#ifndef NK_SHEET_H_
#define NK_SHEET_H_
/* What the parts of the style sheets have in common: names, lines, reading, writing. */

/* style sheet: the names */
#define NK_SHEET_GROUP 8    /* parts behind one name, such as "panels" */
#define NK_SHEET_DEPTH 8    /* blocks inside of each other */
struct nk_style_name {
    const char *name;
    const char *members;    /* of a part: how the members in it begin */
    const struct nk_style_name *part;
};
struct nk_sheet_block {
    const struct nk_style_name *names;
    char at[NK_SHEET_GROUP][NK_STYLE_NAME_SIZE]; /* "slider.inc_button." */
    int count;
    int tops;   /* parts of the whole style in it: 2 in "scrollbars.handle" */
};
NK_LIB void nk_sheet_top(struct nk_sheet_block *block);
NK_LIB const struct nk_style_name *nk_sheet_find(const struct nk_sheet_block *block, struct nk_style_word word);
NK_LIB void nk_sheet_enter(const struct nk_sheet_block *owner, const struct nk_style_name *part, struct nk_sheet_block *block);
NK_LIB int nk_sheet_count_members(const struct nk_sheet_block *block, const struct nk_style_name *name);
NK_LIB int nk_sheet_member(const struct nk_sheet_block *block, const struct nk_style_name *name, int index, struct nk_style *style, struct nk_style_value *value);
NK_LIB nk_bool nk_sheet_find_path(struct nk_style_word path, struct nk_sheet_block *block, const struct nk_style_name **name);

/* its lines */
enum nk_sheet_line_type {
    NK_SHEET_EMPTY,     /* also a comment */
    NK_SHEET_VALUE,     /* name value */
    NK_SHEET_LIKE,      /* name like other */
    NK_SHEET_OPEN,      /* name { or: name like other { */
    NK_SHEET_CLOSE
};
struct nk_sheet_line {
    enum nk_sheet_line_type type;
    const char *begin, *end;    /* with the line end */
    int number;
    struct nk_style_word name;
    struct nk_style_word value; /* of "program space {": space */
    struct nk_style_word like;  /* empty: none */
    nk_bool has_comment;
    const char *wrong;          /* 0: nothing */
};
struct nk_sheet_reader {const char *at, *end; int number;};
NK_LIB struct nk_style_word nk_sheet_text_word(const char *text);
NK_LIB nk_bool nk_sheet_same_word(struct nk_style_word a, struct nk_style_word b);
NK_LIB void nk_sheet_read(struct nk_sheet_reader *reader, const char *text, nk_size len);
NK_LIB nk_bool nk_sheet_next_line(struct nk_sheet_reader *reader, struct nk_sheet_line *line);
NK_LIB struct nk_style_word nk_sheet_next_value(const char **at, const char *end);
NK_LIB void nk_sheet_write_word(struct nk_text_writer *out, struct nk_style_word word);
NK_LIB nk_bool nk_sheet_is_own(struct nk_style_word word);
NK_LIB void nk_sheet_say(struct nk_style_report *report, int line, const char *message, const char *word, int len);

/* what they mean: from the text itself down to its last base */
#define NK_SHEET_LAYERS 8
#define NK_SHEET_COLORS 256
#define NK_SHEET_MEMBERS 1024
struct nk_sheet_layer {const char *text; nk_size len; char name[NK_STYLE_NAME_SIZE];};
struct nk_sheet_color {struct nk_style_word name, value; int line, layer;};
struct nk_sheet_choice {    /* what a member gets */
    struct nk_style_word value;
    int like;               /* or the member it takes it from, -1: none */
    int rank;               /* the smallest wins; 0: nothing found */
    int line, layer;
};
struct nk_sheet {
    struct nk_sheet_layer layers[NK_SHEET_LAYERS];
    int layer_count;
    struct nk_sheet_color colors[NK_SHEET_COLORS];
    int color_count;
    struct nk_sheet_choice members[NK_SHEET_MEMBERS];
    struct nk_color table[NK_COLOR_COUNT];
    nk_bool has_start;
    struct nk_style start;  /* below all the layers */
    struct nk_style_report *report;
};
NK_LIB nk_bool nk_sheet_load_all(struct nk_sheet *sheet, struct nk_context *ctx, struct nk_style *style, const char *text, nk_size len, const struct nk_style_bases *bases, struct nk_style_report *report);
NK_LIB nk_bool nk_sheet_load(struct nk_sheet *sheet, struct nk_style *style, const char *text, nk_size len, const struct nk_style_bases *bases, struct nk_style_report *report);
NK_LIB nk_bool nk_sheet_find_base(const char *text, nk_size len, struct nk_sheet_line *line);
NK_LIB nk_bool nk_sheet_find_color(struct nk_sheet *sheet, struct nk_style *style, struct nk_style_word word, int depth, struct nk_color *color);

/* reading */
#define NK_SHEET_STEPS 64 /* more names behind one another are a ring */
/* What is read in one run over the text. */
enum nk_sheet_run {NK_SHEET_RUN_COLORS, NK_SHEET_RUN_MEMBERS, NK_SHEET_RUN_OWN};
NK_LIB struct nk_sheet_color *nk_sheet_named_color(struct nk_sheet *sheet, struct nk_style_word name);
NK_LIB nk_bool nk_sheet_is_path(struct nk_style_word word);
NK_LIB nk_bool nk_sheet_check_color(struct nk_sheet *sheet, struct nk_style_word word, int line);
NK_LIB int nk_sheet_follow(const struct nk_sheet *sheet, int member, int *depth);
NK_LIB nk_bool nk_sheet_fail(struct nk_sheet *sheet, int line, const char *message, struct nk_style_word word);
NK_LIB nk_bool nk_sheet_read_layer(struct nk_sheet *sheet, int layer, enum nk_sheet_run run, struct nk_context *ctx, struct nk_style *style, struct nk_style_report *note);
NK_LIB nk_bool nk_style_read_own(struct nk_sheet *sheet, struct nk_style *style, enum nk_style_value_type type, struct nk_style_word text, void *data);

/* writing */
#define NK_SHEET_NAMED 64       /* new names of colors */
#define NK_SHEET_OFTEN 4        /* a color in so many places gets a name */
#define NK_SHEET_SEEN 64        /* parts that others can be like */
#define NK_SHEET_TEXT 64
#define NK_SHEET_LIKE_GAIN 3    /* lines that "like" has to save */

struct nk_sheet_named {char name[NK_STYLE_NAME_SIZE]; struct nk_color color;};
struct nk_sheet_seen {const struct nk_style_name *names; char at[NK_STYLE_NAME_SIZE], path[NK_STYLE_NAME_SIZE];};
struct nk_sheet_writer {
    struct nk_text_writer *out;     /* 0: only count the lines */
    struct nk_style *wanted;
    struct nk_style now;
    struct nk_sheet base;
    struct nk_style base_style;
    struct nk_sheet_named named[NK_SHEET_NAMED];
    int named_count;
    struct nk_sheet_seen seen[NK_SHEET_SEEN];
    int seen_count;
    int liked[NK_SHEET_MEMBERS];        /* members that are like others in the base */
    int liked_count;
    nk_byte written[NK_SHEET_MEMBERS];  /* has a line in this sheet */
    nk_byte forced[NK_SHEET_MEMBERS];   /* needs one, see nk_sheet_settle() */
};
struct nk_sheet_text {char text[NK_SHEET_TEXT];};
/* To try something out and take it back. */
struct nk_sheet_state {
    struct nk_style now;
    nk_byte written[NK_SHEET_MEMBERS];
    struct nk_text_writer *out;
    int seen_count;
};
NK_LIB nk_bool nk_sheet_same_color(struct nk_color a, struct nk_color b);
NK_LIB void nk_sheet_color_text(struct nk_sheet_writer *w, struct nk_color color, struct nk_sheet_text *text);
NK_LIB nk_bool nk_sheet_is_image(const struct nk_style_value *value);
NK_LIB nk_bool nk_sheet_same_value(struct nk_sheet_writer *w, const struct nk_style_value *a, const struct nk_style_value *b);
NK_LIB void nk_sheet_change(struct nk_sheet_writer *w, int member, const struct nk_style_value *to, const struct nk_style_value *from);
NK_LIB void nk_sheet_write_blanks(struct nk_text_writer *out, int count);
NK_LIB int nk_sheet_write_value(struct nk_sheet_writer *w, const struct nk_sheet_block *block, const struct nk_style_name *name, int depth, int column);
NK_LIB void nk_sheet_begin_try(struct nk_sheet_writer *w, struct nk_sheet_state *before);
NK_LIB void nk_sheet_end_try(struct nk_sheet_writer *w, const struct nk_sheet_state *before);
NK_LIB int nk_sheet_write_parts(struct nk_sheet_writer *w, const struct nk_sheet_block *block, const char *path, int depth);
NK_LIB int nk_sheet_often(struct nk_sheet_writer *w, struct nk_style *marks, int common, struct nk_color *color);
NK_LIB void nk_sheet_find_common(struct nk_sheet_writer *w);
NK_LIB void nk_sheet_name_color(struct nk_sheet_writer *w, struct nk_color color);
NK_LIB void nk_sheet_write_colors(struct nk_sheet_writer *w);
NK_LIB void nk_sheet_write_head(struct nk_text_writer *out, const char *name, const char *base);
NK_LIB nk_bool nk_sheet_uses_member(struct nk_sheet *sheet, struct nk_style_word word);
NK_LIB void nk_sheet_write_comments(struct nk_text_writer *out, const char *at, const char *end, int indent);
NK_LIB void nk_sheet_write_own(struct nk_sheet_writer *w, const struct nk_context *ctx, const char *text, nk_size len);
NK_LIB void nk_sheet_write_own_changes(struct nk_sheet_writer *w, struct nk_context *ctx, const char *base, const struct nk_style_bases *bases);

#endif
