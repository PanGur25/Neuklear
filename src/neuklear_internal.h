#ifndef NK_INTERNAL_H
#define NK_INTERNAL_H

#ifndef NK_POOL_DEFAULT_CAPACITY
#define NK_POOL_DEFAULT_CAPACITY 16
#endif

#ifndef NK_DEFAULT_COMMAND_BUFFER_SIZE
#define NK_DEFAULT_COMMAND_BUFFER_SIZE (4*1024)
#endif

#ifndef NK_BUFFER_DEFAULT_INITIAL_SIZE
#define NK_BUFFER_DEFAULT_INITIAL_SIZE (4*1024)
#endif

/* standard library headers */
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
#include <stdlib.h> /* malloc, free */
#endif
#ifdef NK_INCLUDE_STANDARD_IO
#include <stdio.h> /* fopen, fclose,... */
#endif
#ifdef NK_INCLUDE_STANDARD_VARARGS
#include <stdarg.h> /* valist, va_start, va_end, ... */
#endif
#ifndef NK_ASSERT
#include <assert.h>
#define NK_ASSERT(expr) assert(expr)
#endif

#define NK_DEFAULT (-1)

#ifndef NK_VSNPRINTF
/* If your compiler does support `vsnprintf` I would highly recommend
 * defining this to vsnprintf instead since `vsprintf` is basically
 * unbelievable unsafe and should *NEVER* be used. But I have to support
 * it since C89 only provides this unsafe version. */
  #if (defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)) ||\
      (defined(__cplusplus) && (__cplusplus >= 201103L)) || \
      (defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 200112L)) ||\
      (defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 500)) ||\
       defined(_ISOC99_SOURCE) || defined(_BSD_SOURCE)
      #define NK_VSNPRINTF(s,n,f,a) vsnprintf(s,n,f,a)
  #else
    #define NK_VSNPRINTF(s,n,f,a) vsprintf(s,f,a)
  #endif
#endif

#define NK_SCHAR_MIN (-127)
#define NK_SCHAR_MAX 127
#define NK_UCHAR_MIN 0
#define NK_UCHAR_MAX 255
#define NK_SSHORT_MIN (-32767)
#define NK_SSHORT_MAX 32767
#define NK_USHORT_MIN 0
#define NK_USHORT_MAX 65535
#define NK_SINT_MIN (-2147483647)
#define NK_SINT_MAX 2147483647
#define NK_UINT_MIN 0
#define NK_UINT_MAX 4294967295u

/* Make sure correct type size:
 * This will fire with a negative subscript error if the type sizes
 * are set incorrectly by the compiler, and compile out if not */
NK_STATIC_ASSERT(sizeof(nk_size) >= sizeof(void*));
NK_STATIC_ASSERT(sizeof(nk_ptr) == sizeof(void*));
NK_STATIC_ASSERT(sizeof(nk_flags) >= 4);
NK_STATIC_ASSERT(sizeof(nk_rune) >= 4);
NK_STATIC_ASSERT(sizeof(nk_ushort) == 2);
NK_STATIC_ASSERT(sizeof(nk_short) == 2);
NK_STATIC_ASSERT(sizeof(nk_uint) == 4);
NK_STATIC_ASSERT(sizeof(nk_int) == 4);
NK_STATIC_ASSERT(sizeof(nk_byte) == 1);
NK_STATIC_ASSERT(sizeof(nk_bool) <= sizeof(int));

NK_GLOBAL const struct nk_rect nk_null_rect = {-8192.0f, -8192.0f, 16384, 16384};
#define NK_FLOAT_PRECISION 0.00000000000001

NK_GLOBAL const struct nk_color nk_red = {255,0,0,255};
NK_GLOBAL const struct nk_color nk_green = {0,255,0,255};
NK_GLOBAL const struct nk_color nk_blue = {0,0,255,255};
NK_GLOBAL const struct nk_color nk_white = {255,255,255,255};
NK_GLOBAL const struct nk_color nk_black = {0,0,0,255};
NK_GLOBAL const struct nk_color nk_yellow = {255,255,0,255};

/* widget */
#define nk_widget_state_reset(s)\
    if ((*(s)) & NK_WIDGET_STATE_MODIFIED)\
        (*(s)) = NK_WIDGET_STATE_INACTIVE|NK_WIDGET_STATE_MODIFIED;\
    else (*(s)) = NK_WIDGET_STATE_INACTIVE;

/* math */
#ifndef NK_INV_SQRT
#define NK_INV_SQRT nk_inv_sqrt
#define NK_INV_SQRT_NEEDED
NK_LIB float nk_inv_sqrt(float n);
#endif
#ifndef NK_SIN
#define NK_SIN nk_sin
#define NK_SIN_NEEDED
NK_LIB float nk_sin(float x);
#endif
#ifndef NK_COS
#define NK_COS nk_cos
#define NK_COS_NEEDED
NK_LIB float nk_cos(float x);
#endif
#ifndef NK_ATAN
#define NK_ATAN nk_atan
#define NK_ATAN_NEEDED
NK_LIB float nk_atan(float x);
#endif
#ifndef NK_ATAN2
#define NK_ATAN2 nk_atan2
#define NK_ATAN2_NEEDED
NK_LIB float nk_atan2(float y, float x);
#endif
NK_LIB nk_uint nk_round_up_pow2(nk_uint v);
NK_LIB struct nk_rect nk_shrink_rect(struct nk_rect r, float amount);
NK_LIB struct nk_rect nk_pad_rect(struct nk_rect r, struct nk_vec2 pad);
NK_LIB void nk_unify(struct nk_rect *clip, const struct nk_rect *a, float x0, float y0, float x1, float y1);
NK_LIB int nk_ifloorf(float x);
NK_LIB int nk_iceilf(float x);
NK_LIB float nk_roundf(float x);

/* util */
enum {NK_DO_NOT_STOP_ON_NEW_LINE, NK_STOP_ON_NEW_LINE};
NK_LIB nk_bool nk_is_lower(int c);
NK_LIB nk_bool nk_is_upper(int c);
NK_LIB int nk_to_upper(int c);
NK_LIB int nk_to_lower(int c);

#ifndef NK_MEMCPY
#define NK_MEMCPY nk_memcopy
#define NK_MEMCPY_NEEDED
NK_LIB void* nk_memcopy(void *dst, const void *src, nk_size n);
#endif
#ifndef NK_MEMSET
#define NK_MEMSET nk_memset
#define NK_MEMSET_NEEDED
NK_LIB void nk_memset(void *ptr, int c0, nk_size size);
#endif
NK_LIB void nk_zero(void *ptr, nk_size size);
NK_LIB char *nk_itoa(char *s, long n);
/* Text of any length: what does not fit is only counted, so that a first run
 * without memory tells the size. */
struct nk_text_writer {char *text; nk_size size, len;};
NK_LIB void nk_write_begin(struct nk_text_writer *out, char *text, nk_size size);
NK_LIB void nk_write_char(struct nk_text_writer *out, char c);
NK_LIB void nk_write_text(struct nk_text_writer *out, const char *text);
NK_LIB nk_size nk_write_end(struct nk_text_writer *out);
NK_LIB nk_bool nk_is_blank(char c);
NK_LIB int nk_string_float_limit(char *string, int prec);
NK_LIB int nk_property_text(char *string, double value);
#ifndef NK_DTOA
#define NK_DTOA nk_dtoa
#define NK_DTOA_NEEDED
NK_LIB char *nk_dtoa(char *s, double n);
#endif
NK_LIB int nk_text_clamp(const struct nk_user_font *font, const char *text, int text_len, float space, int *glyphs, float *text_width, nk_rune *sep_list, int sep_count);
NK_LIB struct nk_vec2 nk_text_calculate_text_bounds(const struct nk_user_font *font, const char *begin, int byte_len, float row_height, const char **remaining, struct nk_vec2 *out_offset, int *glyphs, int op);
#ifdef NK_INCLUDE_STANDARD_VARARGS
NK_LIB int nk_strfmt(char *buf, int buf_size, const char *fmt, va_list args);
#endif

/* math helpers that are only used by nk_dtoa */
#ifdef NK_DTOA_NEEDED
NK_LIB double nk_pow(double x, int n);
NK_LIB int nk_ifloord(double x);
NK_LIB int nk_log10(double n);
#endif

/* buffer */
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_LIB void* nk_malloc(nk_handle unused, void *old,nk_size size);
NK_LIB void nk_mfree(nk_handle unused, void *ptr);
#endif
NK_LIB void* nk_buffer_align(void *unaligned, nk_size align, nk_size *alignment, enum nk_buffer_allocation_type type);
NK_LIB void* nk_buffer_alloc(struct nk_buffer *b, enum nk_buffer_allocation_type type, nk_size size, nk_size align);
NK_LIB void* nk_buffer_realloc(struct nk_buffer *b, nk_size capacity, nk_size *size);

/* draw */
NK_LIB void nk_command_buffer_init(struct nk_command_buffer *cb, struct nk_buffer *b, enum nk_command_clipping clip);
NK_LIB void nk_command_buffer_reset(struct nk_command_buffer *b);
NK_LIB void* nk_command_buffer_push(struct nk_command_buffer* b, enum nk_command_type t, nk_size size);
NK_LIB void nk_soft_line(struct nk_command_buffer *out, float x0, float y0, float x1, float y1, float width, struct nk_color color);
NK_LIB void nk_soft_polygon(struct nk_command_buffer *out, const struct nk_vec2 *corners, int count, float radius, struct nk_color color);
NK_LIB void nk_soft_rect(struct nk_command_buffer *out, struct nk_rect r, float radius, struct nk_color color);
NK_LIB nk_bool nk_draw_icon(struct nk_command_buffer *out, enum nk_symbol_type type, struct nk_rect r, float line_width, struct nk_color color);
NK_LIB void nk_draw_symbol(struct nk_command_buffer *out, enum nk_symbol_type type, struct nk_rect content, struct nk_color background, struct nk_color foreground, float border_width, const struct nk_user_font *font);

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
/* draw list */
NK_LIB void nk_draw_list_add_clip(struct nk_draw_list *list, struct nk_rect rect);
#endif

/* buffering */
NK_LIB void nk_start_buffer(struct nk_context *ctx, struct nk_command_buffer *b);
NK_LIB void nk_start(struct nk_context *ctx, struct nk_window *win);
NK_LIB void nk_start_popup(struct nk_context *ctx, struct nk_window *win);
NK_LIB void nk_finish_popup(struct nk_context *ctx, struct nk_window*);
NK_LIB void nk_finish_buffer(struct nk_context *ctx, struct nk_command_buffer *b);
NK_LIB void nk_finish(struct nk_context *ctx, struct nk_window *w);
NK_LIB int nk_popup_surface(const struct nk_window *win);
NK_LIB void nk_build(struct nk_context *ctx);

/* text editor */
NK_LIB void nk_textedit_clear_state(struct nk_text_edit *state, enum nk_text_edit_type type, nk_plugin_filter filter);
NK_LIB void nk_textedit_click(struct nk_text_edit *state, float x, float y, const struct nk_user_font *font, float row_height);
NK_LIB void nk_textedit_drag(struct nk_text_edit *state, float x, float y, const struct nk_user_font *font, float row_height);
NK_LIB void nk_textedit_key(struct nk_text_edit *state, enum nk_keys key, int shift_mod, const struct nk_user_font *font, float row_height);

/* window */
enum nk_window_insert_location {
    NK_INSERT_BACK, /* inserts window into the back of list (front of screen) */
    NK_INSERT_FRONT /* inserts window into the front of list (back of screen) */
};
NK_LIB void *nk_create_window(struct nk_context *ctx);
NK_LIB void nk_remove_window(struct nk_context*, struct nk_window*);
NK_LIB nk_bool nk_window_is_under_mouse(const struct nk_context *ctx, const struct nk_window *win);
NK_LIB nk_bool nk_popup_is_under_mouse(const struct nk_context*, const struct nk_window*);
NK_LIB void nk_free_window(struct nk_context *ctx, struct nk_window *win);
NK_LIB struct nk_window *nk_find_window(const struct nk_context *ctx, nk_hash hash, const char *name);
NK_LIB void nk_insert_window(struct nk_context *ctx, struct nk_window *win, enum nk_window_insert_location loc);

/* numbers of the elements */
NK_LIB nk_hash nk_item_data(struct nk_context *ctx, const void *data, int len);
NK_LIB nk_hash nk_item_address(struct nk_context *ctx, const void *address);
NK_LIB nk_hash nk_item_image(struct nk_context *ctx, const struct nk_image *img);
NK_LIB void nk_id_push_hash(struct nk_context *ctx, nk_hash part);
NK_LIB nk_bool nk_item_find(struct nk_item *item, nk_hash id);
NK_LIB void nk_item_pick(struct nk_item *item, nk_hash id, unsigned int order, nk_bool named);
NK_LIB nk_bool nk_item_end(struct nk_item *item);

/* focus */
NK_LIB void nk_focus_read_input(struct nk_context *ctx);
NK_LIB void nk_focus_forget(struct nk_context *ctx);
NK_LIB void nk_focus_consider(struct nk_context *ctx, struct nk_window *win, const struct nk_focus_target *item, nk_bool visible, nk_bool usable, nk_bool mine);
NK_LIB void nk_focus_finish_move(struct nk_context *ctx, struct nk_window *win);
NK_LIB void nk_focus_reveal(struct nk_panel *layout, struct nk_rect bounds);
NK_LIB void nk_focus_scroll(struct nk_panel *layout, float by);
NK_LIB nk_bool nk_focus_item(struct nk_context *ctx, nk_hash id, struct nk_rect bounds, enum nk_widget_layout_states state);
NK_LIB nk_bool nk_focus_fixed_item(struct nk_context *ctx, nk_hash id, struct nk_rect bounds, struct nk_rect clip);
NK_LIB int nk_focus_step(struct nk_context *ctx);
NK_LIB float nk_focus_step_value(struct nk_context *ctx, float min, float value, float max, float step);
NK_LIB nk_bool nk_focus_begins(struct nk_context *ctx);
NK_LIB nk_bool nk_focus_leaves(struct nk_context *ctx);
NK_LIB nk_bool nk_focus_menu(struct nk_context *ctx, struct nk_rect area);
NK_LIB void nk_focus_end(struct nk_context *ctx, struct nk_window *win);
NK_LIB void nk_hotkey_end(struct nk_context *ctx);

/* style */
struct nk_style_word {const char *text; int len;};
NK_LIB struct nk_color nk_style_table_color(enum nk_style_colors color);
NK_LIB void nk_style_take_look(struct nk_style *style, const struct nk_style *look);
NK_LIB void nk_style_fill(struct nk_style *style, const struct nk_color *table);
NK_LIB int nk_style_find_member(struct nk_style *style, const char *name, int len, struct nk_style_value *value);
NK_LIB void nk_style_write_number(struct nk_text_writer *out, float value);
NK_LIB void nk_style_write_color(struct nk_text_writer *out, struct nk_color color);
NK_LIB struct nk_style_word nk_style_next_word(const char **at, const char *end);
NK_LIB nk_bool nk_style_word_is(struct nk_style_word word, const char *text);
NK_LIB nk_bool nk_style_read_number(struct nk_style_word word, float *value);
NK_LIB nk_bool nk_style_read_color(struct nk_style_word word, struct nk_color *color);
NK_LIB nk_bool nk_style_read_value(const struct nk_style_value *value, const char **at, const char *end);
NK_LIB nk_bool nk_style_is_old(const char **at, const char *end, int *line);
NK_LIB nk_bool nk_style_read_old(struct nk_style *style, const char *at, const char *end, struct nk_style_report *report);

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

/* values of programs */
#define NK_STYLE_OWN_MEMORY 256 /* grows when a sheet has more to say */
NK_LIB void nk_style_forget_own(struct nk_context *ctx);
NK_LIB void nk_style_free_own(struct nk_context *ctx);
NK_LIB void nk_style_add_own(struct nk_context *ctx, struct nk_style_word owner, struct nk_style_word name, struct nk_style_word value);
NK_LIB const struct nk_style_own_value *nk_style_find_own(const struct nk_context *ctx, struct nk_style_word owner, struct nk_style_word name);
NK_LIB nk_bool nk_style_read_own(struct nk_sheet *sheet, struct nk_style *style, enum nk_style_value_type type, struct nk_style_word text, void *data);

/* dock */
NK_LIB nk_bool nk_dock_is_split(const struct nk_dock *dock, int index);
NK_LIB nk_bool nk_dock_float_is_visible(const struct nk_dock *dock, int index);
NK_LIB struct nk_rect nk_dock_float_title(const struct nk_dock *dock, const struct nk_style *style, int index);
NK_LIB void nk_dock_arrange_float(struct nk_dock *dock, const struct nk_style *style, int index);
NK_LIB int nk_dock_undock(struct nk_context *ctx, struct nk_dock *dock, int panel, nk_bool whole_group);
NK_LIB nk_flags nk_dock_edges_at(const struct nk_dock *dock, int index, struct nk_vec2 pos);
NK_LIB enum nk_style_cursor nk_dock_edge_cursor(nk_flags edges);
NK_LIB void nk_dock_resize_float(struct nk_dock *dock, const struct nk_style *style, int index, struct nk_vec2 mouse);
NK_LIB void nk_dock_float_name(const struct nk_dock *dock, int index, char *name);
NK_LIB struct nk_window *nk_dock_float_window(const struct nk_context *ctx, const struct nk_dock *dock, int index);
NK_LIB const char *nk_dock_float_caption(const struct nk_dock *dock, int index);
NK_LIB void nk_dock_draw_float_title(const struct nk_dock *dock, const struct nk_style *style, struct nk_command_buffer *out, int index);
NK_LIB int nk_dock_surface(const struct nk_dock *dock, int home);
NK_LIB void nk_dock_order_floats(struct nk_context *ctx, struct nk_dock *dock);
NK_LIB void nk_dock_unlink_node(struct nk_dock *dock, int node);
NK_LIB int nk_dock_home(const struct nk_dock *dock, int node);
NK_LIB int nk_dock_new_group(struct nk_dock *dock, int panel);
NK_LIB nk_bool nk_dock_reserve_float(struct nk_dock *dock);
NK_LIB int nk_dock_new_float(struct nk_dock *dock, int root, struct nk_rect bounds);
NK_LIB void nk_dock_raise_float(struct nk_dock *dock, int index);
NK_LIB int nk_dock_next_float(const struct nk_dock *dock, nk_uint stack);
NK_LIB nk_bool nk_dock_float_panel(struct nk_dock *dock, int panel);
NK_LIB void nk_dock_find_target(struct nk_dock *dock, const struct nk_style *style, struct nk_vec2 mouse);
NK_LIB void nk_dock_drop(struct nk_dock *dock, const struct nk_style *style);
NK_LIB void nk_dock_draw_guides(struct nk_context *ctx, const struct nk_dock *dock);
NK_LIB nk_bool nk_dock_is_upright(enum nk_dock_side edge);
NK_LIB void nk_dock_toggle_pin(struct nk_dock *dock, int node);
NK_LIB void nk_dock_arrange_strips(struct nk_dock *dock, const struct nk_style *style);
NK_LIB void nk_dock_draw_strips(const struct nk_dock *dock, const struct nk_style *style, struct nk_command_buffer *out);
NK_LIB struct nk_rect nk_dock_flyout_bounds(const struct nk_dock *dock, const struct nk_style *style);
NK_LIB void nk_dock_update_flyout(struct nk_context *ctx, struct nk_dock *dock, const struct nk_window *over);
NK_LIB struct nk_rect nk_dock_bar(const struct nk_style *style, const struct nk_dock_node *group);
NK_LIB struct nk_rect nk_dock_pin(struct nk_rect bar);
NK_LIB void nk_dock_arrange_tabs(struct nk_dock *dock, const struct nk_style *style, int node);
NK_LIB int nk_dock_tab_at(const struct nk_dock *dock, int node, struct nk_vec2 pos);
NK_LIB void nk_dock_slide_tab(struct nk_dock *dock, const struct nk_style *style, int panel, float mouse_x);
NK_LIB void nk_dock_draw_pin(struct nk_command_buffer *out, struct nk_rect r, nk_bool lying, struct nk_color color);
NK_LIB void nk_dock_draw_tabs(const struct nk_dock *dock, const struct nk_style *style, struct nk_command_buffer *out, int node, struct nk_vec2 mouse);
NK_LIB nk_bool nk_dock_reserve_nodes(struct nk_dock *dock, int count);
NK_LIB int nk_dock_new_node(struct nk_dock *dock);
NK_LIB int nk_dock_name_length(const char *name);
NK_LIB int nk_dock_find_panel(const struct nk_dock *dock, const char *name, int len);
NK_LIB int nk_dock_add_panel(struct nk_dock *dock, const char *name, int len);
NK_LIB int nk_dock_shown_tab(const struct nk_dock *dock, int node);
NK_LIB void nk_dock_add_tab(struct nk_dock *dock, int node, int panel);
NK_LIB void nk_dock_detach(struct nk_dock *dock, int panel);
NK_LIB void nk_dock_attach(struct nk_dock *dock, int group, int node, enum nk_dock_side side, float share);
NK_LIB float nk_dock_tab_height(const struct nk_style *style);
NK_LIB float nk_dock_divide(float space, float ratio, float min_first, float min_second);
NK_LIB struct nk_rect nk_dock_cut(const struct nk_style *style, struct nk_rect whole, struct nk_vec2 min_rest, enum nk_dock_side side, float share);
NK_LIB void nk_dock_measure(struct nk_dock *dock, const struct nk_style *style, int index);
NK_LIB void nk_dock_arrange(struct nk_dock *dock, const struct nk_style *style, int index, struct nk_rect bounds);
NK_LIB float nk_dock_title_height(const struct nk_style *style);
NK_LIB void nk_dock_focus_items(struct nk_context *ctx, struct nk_dock *dock, int home);
NK_LIB void nk_dock_fulfil(struct nk_context *ctx, struct nk_dock *dock);
NK_LIB void nk_dock_focus_window(struct nk_context *ctx, struct nk_dock *dock, int home);
NK_LIB void nk_dock_enter_panel(struct nk_context *ctx, struct nk_dock *dock);
NK_LIB void nk_dock_leave_flyout(struct nk_context *ctx, struct nk_dock *dock);
NK_LIB nk_bool nk_dock_flyout_pressed(struct nk_context *ctx, struct nk_dock *dock);
NK_LIB nk_bool nk_dock_mouse_rests(const struct nk_context *ctx);
NK_LIB void nk_dock_set_split(struct nk_context *ctx, struct nk_dock *dock, int index, float first);
NK_LIB int nk_dock_get_panel(struct nk_dock *dock, const char *name);

/* pool */
NK_LIB void nk_pool_init(struct nk_pool *pool, const struct nk_allocator *alloc, unsigned int capacity);
NK_LIB void nk_pool_free(struct nk_pool *pool);
NK_LIB void nk_pool_init_fixed(struct nk_pool *pool, void *memory, nk_size size);
NK_LIB struct nk_page_element *nk_pool_alloc(struct nk_pool *pool);

/* page-element */
NK_LIB struct nk_page_element* nk_create_page_element(struct nk_context *ctx);
NK_LIB void nk_link_page_element_into_freelist(struct nk_context *ctx, struct nk_page_element *elem);
NK_LIB void nk_free_page_element(struct nk_context *ctx, struct nk_page_element *elem);

/* table */
NK_LIB struct nk_table* nk_create_table(struct nk_context *ctx);
NK_LIB void nk_remove_table(struct nk_window *win, struct nk_table *tbl);
NK_LIB void nk_free_table(struct nk_context *ctx, struct nk_table *tbl);
NK_LIB void nk_push_table(struct nk_window *win, struct nk_table *tbl);
NK_LIB nk_uint *nk_add_value(struct nk_context *ctx, struct nk_window *win, nk_hash name, nk_uint value);
NK_LIB nk_uint *nk_find_value(const struct nk_window *win, nk_hash name);

/* panel */
NK_LIB void *nk_create_panel(struct nk_context *ctx);
NK_LIB void nk_free_panel(struct nk_context*, struct nk_panel *pan);
NK_LIB nk_bool nk_panel_has_header(nk_flags flags, const char *title);
NK_LIB struct nk_vec2 nk_panel_get_padding(const struct nk_style *style, enum nk_panel_type type);
NK_LIB float nk_panel_get_border(const struct nk_style *style, nk_flags flags, enum nk_panel_type type);
NK_LIB struct nk_color nk_panel_get_border_color(const struct nk_style *style, enum nk_panel_type type);
NK_LIB nk_bool nk_panel_is_sub(enum nk_panel_type type);
NK_LIB nk_bool nk_panel_is_nonblock(enum nk_panel_type type);
NK_LIB nk_bool nk_panel_begin(struct nk_context *ctx, const char *title, enum nk_panel_type panel_type);
NK_LIB void nk_panel_end(struct nk_context *ctx);

/* layout */
NK_LIB float nk_layout_row_calculate_usable_space(const struct nk_style *style, enum nk_panel_type type, float total_space, int columns);
NK_LIB void nk_panel_layout(const struct nk_context *ctx, struct nk_window *win, float height, int cols);
NK_LIB void nk_row_layout(struct nk_context *ctx, enum nk_layout_format fmt, float height, int cols, int width);
NK_LIB void nk_panel_alloc_row(const struct nk_context *ctx, struct nk_window *win);
NK_LIB void nk_layout_widget_space(struct nk_rect *bounds, const struct nk_context *ctx, struct nk_window *win, int modify);
NK_LIB void nk_panel_alloc_space(struct nk_rect *bounds, const struct nk_context *ctx);
NK_LIB void nk_layout_peek(struct nk_rect *bounds, const struct nk_context *ctx);

/* popup */
enum nk_popup_fit {
    NK_POPUP_FIT_FLIP,    /* combo, menu: flip around the trigger */
    NK_POPUP_FIT_SLIDE,   /* contextual: slide to stay on-screen */
    NK_POPUP_FIT_TOOLTIP  /* tooltip: flip around cursor, then slide */
};
NK_LIB struct nk_rect nk_fit_popup_rect(const struct nk_context *ctx, struct nk_rect body, struct nk_rect anchor, enum nk_popup_fit fit, float known_h, nk_bool stay_up);
NK_LIB nk_bool nk_nonblock_begin(struct nk_context *ctx, nk_flags flags, struct nk_rect body, struct nk_rect header, enum nk_panel_type panel_type);

/* text */
struct nk_text {
    struct nk_vec2 padding;
    struct nk_color background;
    struct nk_color text;
};
NK_LIB void nk_widget_text(struct nk_command_buffer *o, struct nk_rect b, const char *string, int len, const struct nk_text *t, nk_flags a, const struct nk_user_font *f);
NK_LIB void nk_widget_text_wrap(struct nk_command_buffer *o, struct nk_rect b, const char *string, int len, const struct nk_text *t, const struct nk_user_font *f);

/* link */
NK_LIB void nk_draw_link(struct nk_command_buffer *out, const struct nk_rect *bounds, nk_flags state, const struct nk_style_link *style, const char *str, int len, nk_flags align, const struct nk_user_font *font, struct nk_color background);
NK_LIB nk_bool nk_do_link(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, const char *str, int len, nk_flags align, const struct nk_style_link *style, const struct nk_input *in, const struct nk_user_font *font, struct nk_color background);

/* button */
NK_LIB nk_bool nk_button_behavior(nk_flags *state, struct nk_rect r, const struct nk_input *i, enum nk_button_behavior behavior);
NK_LIB const struct nk_style_item* nk_draw_button(struct nk_command_buffer *out, const struct nk_rect *bounds, nk_flags state, const struct nk_style_button *style);
NK_LIB nk_bool nk_do_button(nk_flags *state, struct nk_command_buffer *out, struct nk_rect r, const struct nk_style_button *style, const struct nk_input *in, enum nk_button_behavior behavior, struct nk_rect *content);
NK_LIB void nk_draw_button_text(struct nk_command_buffer *out, const struct nk_rect *bounds, const struct nk_rect *content, nk_flags state, const struct nk_style_button *style, const char *txt, int len, nk_flags text_alignment, const struct nk_user_font *font);
NK_LIB nk_bool nk_do_button_text(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, const char *string, int len, nk_flags align, enum nk_button_behavior behavior, const struct nk_style_button *style, const struct nk_input *in, const struct nk_user_font *font);
NK_LIB void nk_draw_button_symbol(struct nk_command_buffer *out, const struct nk_rect *bounds, const struct nk_rect *content, nk_flags state, const struct nk_style_button *style, enum nk_symbol_type type, const struct nk_user_font *font);
NK_LIB nk_bool nk_do_button_symbol(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, enum nk_symbol_type symbol, enum nk_button_behavior behavior, const struct nk_style_button *style, const struct nk_input *in, const struct nk_user_font *font);
NK_LIB void nk_draw_button_image(struct nk_command_buffer *out, const struct nk_rect *bounds, const struct nk_rect *content, nk_flags state, const struct nk_style_button *style, const struct nk_image *img);
NK_LIB nk_bool nk_do_button_image(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, struct nk_image img, enum nk_button_behavior b, const struct nk_style_button *style, const struct nk_input *in);
NK_LIB void nk_draw_button_text_symbol(struct nk_command_buffer *out, const struct nk_rect *bounds, const struct nk_rect *label, const struct nk_rect *symbol, nk_flags state, const struct nk_style_button *style, const char *str, int len, enum nk_symbol_type type, const struct nk_user_font *font);
NK_LIB nk_bool nk_do_button_text_symbol(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, enum nk_symbol_type symbol, const char *str, int len, nk_flags align, enum nk_button_behavior behavior, const struct nk_style_button *style, const struct nk_user_font *font, const struct nk_input *in);
NK_LIB void nk_draw_button_text_image(struct nk_command_buffer *out, const struct nk_rect *bounds, const struct nk_rect *label, const struct nk_rect *image, nk_flags state, const struct nk_style_button *style, const char *str, int len, const struct nk_user_font *font, const struct nk_image *img);
NK_LIB nk_bool nk_do_button_text_image(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, struct nk_image img, const char* str, int len, nk_flags align, enum nk_button_behavior behavior, const struct nk_style_button *style, const struct nk_user_font *font, const struct nk_input *in);

/* toggle */
enum nk_toggle_type {
    NK_TOGGLE_CHECK,
    NK_TOGGLE_OPTION
};
NK_LIB nk_bool nk_toggle_behavior(const struct nk_input *in, struct nk_rect select, nk_flags *state, nk_bool active);
NK_LIB void nk_draw_checkbox(struct nk_command_buffer *out, nk_flags state, const struct nk_style_toggle *style, nk_bool active, const struct nk_rect *label, const struct nk_rect *selector, const struct nk_rect *cursors, const char *string, int len, const struct nk_user_font *font, nk_flags text_alignment);
NK_LIB void nk_draw_option(struct nk_command_buffer *out, nk_flags state, const struct nk_style_toggle *style, nk_bool active, const struct nk_rect *label, const struct nk_rect *selector, const struct nk_rect *cursors, const char *string, int len, const struct nk_user_font *font, nk_flags text_alignment);
NK_LIB nk_bool nk_do_toggle(nk_flags *state, struct nk_command_buffer *out, struct nk_rect r, nk_bool *active, const char *str, int len, enum nk_toggle_type type, const struct nk_style_toggle *style, const struct nk_input *in, const struct nk_user_font *font, nk_flags widget_alignment, nk_flags text_alignment);

/* progress */
NK_LIB nk_size nk_progress_behavior(nk_flags *state, struct nk_input *in, struct nk_rect r, struct nk_rect cursor, nk_size max, nk_size value, nk_bool modifiable);
NK_LIB void nk_draw_progress(struct nk_command_buffer *out, nk_flags state, const struct nk_style_progress *style, const struct nk_rect *bounds, const struct nk_rect *scursor, nk_size value, nk_size max);
NK_LIB nk_size nk_do_progress(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, nk_size value, nk_size max, nk_bool modifiable, const struct nk_style_progress *style, struct nk_input *in);

/* slider */
NK_LIB float nk_slider_behavior(nk_flags *state, struct nk_rect *logical_cursor, struct nk_rect *visual_cursor, struct nk_input *in, struct nk_rect bounds, float slider_min, float slider_max, float slider_value, float slider_step, float slider_steps);
NK_LIB void nk_draw_slider(struct nk_command_buffer *out, nk_flags state, const struct nk_style_slider *style, const struct nk_rect *bounds, const struct nk_rect *visual_cursor, float min, float value, float max);
NK_LIB float nk_do_slider(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, float min, float val, float max, float step, const struct nk_style_slider *style, struct nk_input *in, const struct nk_user_font *font);

/* scrollbar */
NK_LIB float nk_scrollbar_behavior(nk_flags *state, struct nk_input *in, int has_scrolling, const struct nk_rect *scroll, const struct nk_rect *cursor, const struct nk_rect *empty0, const struct nk_rect *empty1, float scroll_offset, float target, float scroll_step, enum nk_orientation o);
NK_LIB void nk_draw_scrollbar(struct nk_command_buffer *out, nk_flags state, const struct nk_style_scrollbar *style, const struct nk_rect *bounds, const struct nk_rect *scroll);
NK_LIB float nk_do_scrollbarv(nk_flags *state, struct nk_command_buffer *out, struct nk_rect scroll, int has_scrolling, float offset, float target, float step, float button_pixel_inc, const struct nk_style_scrollbar *style, struct nk_input *in, const struct nk_user_font *font);
NK_LIB float nk_do_scrollbarh(nk_flags *state, struct nk_command_buffer *out, struct nk_rect scroll, int has_scrolling, float offset, float target, float step, float button_pixel_inc, const struct nk_style_scrollbar *style, struct nk_input *in, const struct nk_user_font *font);

/* selectable */
NK_LIB void nk_draw_selectable(struct nk_command_buffer *out, nk_flags state, const struct nk_style_selectable *style, nk_bool active, const struct nk_rect *bounds, const struct nk_rect *icon, const struct nk_image *img, enum nk_symbol_type sym, const char *string, int len, nk_flags align, const struct nk_user_font *font);
NK_LIB nk_bool nk_do_selectable(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, const char *str, int len, nk_flags align, nk_bool *value, const struct nk_style_selectable *style, const struct nk_input *in, const struct nk_user_font *font);
NK_LIB nk_bool nk_do_selectable_image(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, const char *str, int len, nk_flags align, nk_bool *value, const struct nk_image *img, const struct nk_style_selectable *style, const struct nk_input *in, const struct nk_user_font *font);

/* edit */
NK_LIB void nk_edit_draw_text(struct nk_command_buffer *out, const struct nk_style_edit *style, float pos_x, float pos_y, float x_offset, const char *text, int byte_len, float row_height, const struct nk_user_font *font, struct nk_color background, struct nk_color foreground, nk_bool is_selected);
NK_LIB nk_flags nk_do_edit(nk_flags *state, struct nk_command_buffer *out, struct nk_rect bounds, nk_flags flags, nk_plugin_filter filter, struct nk_text_edit *edit, const struct nk_style_edit *style, struct nk_input *in, const struct nk_user_font *font);

/* color-picker */
NK_LIB nk_bool nk_color_picker_behavior(nk_flags *state, const struct nk_rect *bounds, const struct nk_rect *matrix, const struct nk_rect *hue_bar, const struct nk_rect *alpha_bar, struct nk_colorf *color, const struct nk_input *in);
NK_LIB void nk_draw_color_picker(struct nk_command_buffer *o, const struct nk_rect *matrix, const struct nk_rect *hue_bar, const struct nk_rect *alpha_bar, struct nk_colorf col);
NK_LIB nk_bool nk_do_color_picker(nk_flags *state, struct nk_command_buffer *out, struct nk_colorf *col, enum nk_color_format fmt, struct nk_rect bounds, struct nk_vec2 padding, const struct nk_input *in, const struct nk_user_font *font);

/* property */
enum nk_property_status {
    NK_PROPERTY_DEFAULT,
    NK_PROPERTY_EDIT,
    NK_PROPERTY_BEGIN, /* starts typing, only within one call */
    NK_PROPERTY_DRAG
};
enum nk_property_filter {
    NK_FILTER_INT,
    NK_FILTER_FLOAT
};
enum nk_property_kind {
    NK_PROPERTY_INT,
    NK_PROPERTY_FLOAT,
    NK_PROPERTY_DOUBLE
};
union nk_property {
    int i;
    float f;
    double d;
};
struct nk_property_variant {
    enum nk_property_kind kind;
    union nk_property value;
    union nk_property min_value;
    union nk_property max_value;
    union nk_property step;
};
NK_LIB struct nk_property_variant nk_property_variant_int(int value, int min_value, int max_value, int step);
NK_LIB struct nk_property_variant nk_property_variant_float(float value, float min_value, float max_value, float step);
NK_LIB struct nk_property_variant nk_property_variant_double(double value, double min_value, double max_value, double step);

NK_LIB void nk_drag_behavior(nk_flags *state, const struct nk_input *in, struct nk_rect drag, struct nk_property_variant *variant, float inc_per_pixel);
NK_LIB void nk_property_behavior(nk_flags *ws, const struct nk_input *in, struct nk_rect property,  struct nk_rect label, struct nk_rect edit, struct nk_rect empty, int *state, struct nk_property_variant *variant, float inc_per_pixel);
NK_LIB void nk_draw_property(struct nk_command_buffer *out, const struct nk_style_property *style, const struct nk_rect *bounds, const struct nk_rect *label, nk_flags state, const char *name, int len, const struct nk_user_font *font);
NK_LIB void nk_do_property(nk_flags *ws, struct nk_command_buffer *out, struct nk_rect property, const char *name, struct nk_property_variant *variant, float inc_per_pixel, char *buffer, int *len, int *state, int *cursor, int *select_begin, int *select_end, const struct nk_style_property *style, enum nk_property_filter filter, struct nk_input *in, const struct nk_user_font *font, struct nk_text_edit *text_edit, enum nk_button_behavior behavior);
NK_LIB void nk_property(struct nk_context *ctx, const char *name, struct nk_property_variant *variant, float inc_per_pixel, const enum nk_property_filter filter);

#ifdef NK_INCLUDE_FONT_BAKING
#ifdef NK_INCLUDE_STANDARD_IO
NK_LIB char *nk_file_load(const char* path, nk_size* siz, const struct nk_allocator *alloc);
#endif
/* font */
struct nk_font_baker;
NK_LIB void nk_font_init(struct nk_font *font, float pixel_height, nk_rune fallback_codepoint, struct nk_font_glyph *glyphs, const struct nk_baked_font *baked_font, nk_handle atlas);
NK_LIB int nk_range_count(const nk_rune *range);
NK_LIB void nk_font_baker_memory(nk_size *temp, int *glyph_count, struct nk_font_config *config_list, int count);
NK_LIB struct nk_font_baker* nk_font_baker(void *memory, int glyph_count, int count, const struct nk_allocator *alloc);
NK_LIB int nk_font_bake_pack(struct nk_font_baker *baker, nk_size *image_memory, int *width, int *height, struct nk_recti *custom, const struct nk_font_config *config_list, int count, const struct nk_allocator *alloc);
NK_LIB void nk_font_bake_cancel(struct nk_font_baker *baker);
NK_LIB void nk_font_bake(struct nk_font_baker *baker, void *image_memory, int width, int height, struct nk_font_glyph *glyphs, int glyphs_count, const struct nk_font_config *config_list, int font_count);
NK_LIB void nk_font_bake_custom_data(void *img_memory, int img_width, int img_height, struct nk_recti img_dst, const char *texture_data_mask, int tex_width, int tex_height, char white, char black);
NK_LIB void nk_font_bake_convert(void *out_memory, int img_width, int img_height, const void *in_memory);
NK_LIB unsigned int nk_decompress_length(unsigned char *input);
NK_LIB unsigned int nk_decompress(unsigned char *output, unsigned char *i, unsigned int length);
NK_LIB void nk_decode_85(unsigned char* dst, const unsigned char* src);

/**
 * @def NK_NO_STB_RECT_PACK_IMPLEMENTATION
 *
 * When defined, will avoid enabling STB_RECT_PACK_IMPLEMENTATION for when stb_rect_pack.h is already implemented elsewhere.
 */
#ifndef NK_NO_STB_RECT_PACK_IMPLEMENTATION
#define STB_RECT_PACK_IMPLEMENTATION
#endif /* NK_NO_STB_RECT_PACK_IMPLEMENTATION */

/**
 * @def NK_NO_STB_TRUETYPE_IMPLEMENTATION
 *
 * When defined, will avoid enabling STB_TRUETYPE_IMPLEMENTATION for when stb_truetype.h is already implemented elsewhere.
 */
#ifndef NK_NO_STB_TRUETYPE_IMPLEMENTATION
#define STB_TRUETYPE_IMPLEMENTATION
#endif /* NK_NO_STB_TRUETYPE_IMPLEMENTATION */

/* NK_ASSERT is the only one that a program has to know */
#ifndef STBTT_assert
#define STBTT_assert(x) NK_ASSERT(x)
#endif

/* Allow consumer to define own STBTT_malloc/STBTT_free, and use the font atlas' allocator otherwise */
#ifndef STBTT_malloc
static void*
nk_stbtt_malloc(nk_size size, void *user_data) {
    struct nk_allocator *alloc = (struct nk_allocator *) user_data;
    return alloc->alloc(alloc->userdata, 0, size);
}

static void
nk_stbtt_free(void *ptr, void *user_data) {
    struct nk_allocator *alloc = (struct nk_allocator *) user_data;
    alloc->free(alloc->userdata, ptr);
}

#define STBTT_malloc(x,u)  nk_stbtt_malloc(x,u)
#define STBTT_free(x,u)    nk_stbtt_free(x,u)

#endif /* STBTT_malloc */

#endif /* NK_INCLUDE_FONT_BAKING */

#endif
