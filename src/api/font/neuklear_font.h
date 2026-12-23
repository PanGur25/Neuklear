/* ===============================================================
 *
 *                          FONT
 *
 * ===============================================================*/
/**
 * \page Font
 * Font handling in this library was designed to be quite customizable and lets
 * you decide what you want to use and what you want to provide. There are three
 * different ways to use the font atlas. The first two will use your font
 * handling scheme and only requires essential data to run neuklear. The next
 * slightly more advanced features is font handling with vertex buffer output.
 * Finally the most complex API wise is using neuklear's font baking API.
 *
 * # Using your own implementation without vertex buffer output
 *
 * So first up the easiest way to do font handling is by just providing a
 * `nk_user_font` struct which only requires the height in pixel of the used
 * font and a callback to calculate the width of a string. This way of handling
 * fonts is best fitted for using the normal draw shape command API where you
 * do all the text drawing yourself and the library does not require any kind
 * of deeper knowledge about which font handling mechanism you use.
 * IMPORTANT: the `nk_user_font` pointer provided to neuklear has to persist
 * over the complete life time! I know this sucks but it is currently the only
 * way to switch between fonts.
 *
 * ```c
 *     float your_text_width_calculation(nk_handle handle, float height, const char *text, int len)
 *     {
 *         your_font_type *type = handle.ptr;
 *         float text_width = ...;
 *         return text_width;
 *     }
 *
 *     struct nk_user_font font;
 *     font.userdata.ptr = &your_font_class_or_struct;
 *     font.height = your_font_height;
 *     font.width = your_text_width_calculation;
 *
 *     struct nk_context ctx;
 *     nk_init_default(&ctx, &font);
 * ```
 * # Using your own implementation with vertex buffer output
 *
 * While the first approach works fine if you don't want to use the optional
 * vertex buffer output it is not enough if you do. To get font handling working
 * for these cases you have to provide two additional parameters inside the
 * `nk_user_font`. First a texture atlas handle used to draw text as subimages
 * of a bigger font atlas texture and a callback to query a character's glyph
 * information (offset, size, ...). So it is still possible to provide your own
 * font and use the vertex buffer output.
 *
 * ```c
 *     float your_text_width_calculation(nk_handle handle, float height, const char *text, int len)
 *     {
 *         your_font_type *type = handle.ptr;
 *         float text_width = ...;
 *         return text_width;
 *     }
 *     void query_your_font_glyph(nk_handle handle, float font_height, struct nk_user_font_glyph *glyph, nk_rune codepoint, nk_rune next_codepoint)
 *     {
 *         your_font_type *type = handle.ptr;
 *         glyph.width = ...;
 *         glyph.height = ...;
 *         glyph.xadvance = ...;
 *         glyph.uv[0].x = ...;
 *         glyph.uv[0].y = ...;
 *         glyph.uv[1].x = ...;
 *         glyph.uv[1].y = ...;
 *         glyph.offset.x = ...;
 *         glyph.offset.y = ...;
 *     }
 *
 *     struct nk_user_font font;
 *     font.userdata.ptr = &your_font_class_or_struct;
 *     font.height = your_font_height;
 *     font.width = your_text_width_calculation;
 *     font.query = query_your_font_glyph;
 *     font.texture.id = your_font_texture;
 *
 *     struct nk_context ctx;
 *     nk_init_default(&ctx, &font);
 * ```
 *
 * # Neuklear font baker
 *
 * The final approach if you do not have a font handling functionality or don't
 * want to use it in this library is by using the optional font baker.
 * The font baker APIs can be used to create a font plus font atlas texture
 * and can be used with or without the vertex buffer output.
 *
 * It still uses the `nk_user_font` struct and the two different approaches
 * previously stated still work. The font baker is not located inside
 * `nk_context` like all other systems since it can be understood as more of
 * an extension to neuklear and does not really depend on any `nk_context` state.
 *
 * Font baker need to be initialized first by one of the nk_font_atlas_init_xxx
 * functions. If you don't care about memory just call the default version
 * `nk_font_atlas_init_default` which will allocate all memory from the standard library.
 * If you want to control memory allocation but you don't care if the allocated
 * memory is temporary and therefore can be freed directly after the baking process
 * is over or permanent you can call `nk_font_atlas_init`.
 *
 * After successfully initializing the font baker you can add Truetype(.ttf) fonts from
 * different sources like memory or from file by calling one of the `nk_font_atlas_add_xxx`.
 * functions. Adding font will permanently store each font, font config and ttf memory block(!)
 * inside the font atlas and allows to reuse the font atlas. If you don't want to reuse
 * the font baker by for example adding additional fonts you can call
 * `nk_font_atlas_cleanup` after the baking process is over (after calling nk_font_atlas_end).
 *
 * As soon as you added all fonts you wanted you can now start the baking process
 * for every selected glyph to image by calling `nk_font_atlas_bake`.
 * The baking process returns image memory, width and height which can be used to
 * either create your own image object or upload it to any graphics library.
 * No matter which case you finally have to call `nk_font_atlas_end` which
 * will free all temporary memory including the font atlas image so make sure
 * you created our texture beforehand. `nk_font_atlas_end` requires a handle
 * to your font texture or object and optionally fills a `struct nk_draw_null_texture`
 * which can be used for the optional vertex output. If you don't want it just
 * set the argument to `NULL`.
 *
 * At this point you are done and if you don't want to reuse the font atlas you
 * can call `nk_font_atlas_cleanup` to free all truetype blobs and configuration
 * memory. Finally if you don't use the font atlas and any of it's fonts anymore
 * you need to call `nk_font_atlas_clear` to free all memory still being used.
 *
 * ```c
 *     struct nk_font_atlas atlas;
 *     nk_font_atlas_init_default(&atlas);
 *     nk_font_atlas_begin(&atlas);
 *     nk_font *font = nk_font_atlas_add_from_file(&atlas, "Path/To/Your/TTF_Font.ttf", 13, 0);
 *     nk_font *font2 = nk_font_atlas_add_from_file(&atlas, "Path/To/Your/TTF_Font2.ttf", 16, 0);
 *     const void* img = nk_font_atlas_bake(&atlas, &img_width, &img_height, NK_FONT_ATLAS_RGBA32);
 *     nk_font_atlas_end(&atlas, nk_handle_id(texture), 0);
 *
 *     struct nk_context ctx;
 *     nk_init_default(&ctx, &font->handle);
 *     while (1) {
 *
 *     }
 *     nk_font_atlas_clear(&atlas);
 * ```
 * The font baker API is probably the most complex API inside this library and
 * I would suggest reading some of my examples `example/` to get a grip on how
 * to use the font atlas. There are a number of details I left out. For example
 * how to merge fonts, configure a font with `nk_font_config` to use other languages,
 * use another texture coordinate format and a lot more:
 *
 * ```c
 *     struct nk_font_config cfg = nk_font_config(font_pixel_height);
 *     cfg.merge_mode = nk_false or nk_true;
 *     cfg.range = nk_font_korean_glyph_ranges();
 *     cfg.coord_type = NK_COORD_PIXEL;
 *     nk_font *font = nk_font_atlas_add_from_file(&atlas, "Path/To/Your/TTF_Font.ttf", 13, &cfg);
 * ```
 */

struct nk_user_font_glyph;
typedef float(*nk_text_width_f)(nk_handle, float h, const char*, int len);
typedef void(*nk_query_font_glyph_f)(nk_handle handle, float font_height,
                                    struct nk_user_font_glyph *glyph,
                                    nk_rune codepoint, nk_rune next_codepoint);

#if defined(NK_INCLUDE_VERTEX_BUFFER_OUTPUT) || defined(NK_INCLUDE_SOFTWARE_FONT)
struct nk_user_font_glyph {
    struct nk_vec2 uv[2];  /**!< texture coordinates */
    struct nk_vec2 offset; /**!< offset between top left and glyph */
    float width, height;   /**!< size of the glyph  */
    float xadvance;        /**!< offset to the next glyph */
};
#endif

struct nk_user_font {
    nk_handle userdata;    /**!< user provided font handle */
    float height;          /**!< max height of the font */
    nk_text_width_f width; /**!< font string width in pixel callback */
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    nk_query_font_glyph_f query; /**!< font glyph callback to query drawing info */
    nk_handle texture;           /**!< texture handle to the used font atlas or texture */
#endif
};

#ifdef NK_INCLUDE_FONT_BAKING
enum nk_font_coord_type {
    NK_COORD_UV,   /**!< texture coordinates inside font glyphs are clamped between 0-1 */
    NK_COORD_PIXEL /**!< texture coordinates inside font glyphs are in absolute pixel */
};

struct nk_font;
struct nk_baked_font {
    float height;          /**!< height of the font  */
    float ascent;          /**!< font glyphs ascent and descent  */
    float descent;         /**!< font glyphs ascent and descent  */
    nk_rune glyph_offset;  /**!< glyph array offset inside the font glyph baking output array  */
    nk_rune glyph_count;   /**!< number of glyphs of this font inside the glyph baking array output */
    const nk_rune *ranges; /**!< font codepoint ranges as pairs of (from/to) and 0 as last element */
};

struct nk_font_config {
    struct nk_font_config *next; /**!< NOTE: only used internally */
    void *ttf_blob;              /**!< pointer to loaded TTF file memory block.  * \note not needed for nk_font_atlas_add_from_memory and nk_font_atlas_add_from_file. */
    nk_size ttf_size;            /**!< size of the loaded TTF file memory block * \note not needed for nk_font_atlas_add_from_memory and nk_font_atlas_add_from_file. */

    unsigned char ttf_data_owned_by_atlas;    /**!< used inside font atlas: default to: 0*/
    unsigned char merge_mode;                 /**!< merges this font into the last font */
    unsigned char pixel_snap;                 /**!< align every character to pixel boundary (if true set oversample (1,1)) */
    unsigned char oversample_v, oversample_h; /**!< rasterize at high quality for sub-pixel position */
    unsigned char padding[3];

    float size;                         /**!< baked pixel height of the font */
    enum nk_font_coord_type coord_type; /**!< texture coordinate format with either pixel or UV coordinates */
    struct nk_vec2 spacing;             /**!< extra pixel spacing between glyphs  */
    const nk_rune *range;               /**!< list of unicode ranges (2 values per range, zero terminated) */
    struct nk_baked_font *font;         /**!< font to setup in the baking process: NOTE: not needed for font atlas */
    nk_rune fallback_glyph;             /**!< fallback glyph to use if a given rune is not found */
    struct nk_font_config *n;
    struct nk_font_config *p;
};

struct nk_font_glyph {
    nk_rune codepoint;
    float xadvance;
    float x0, y0, x1, y1, w, h;
    float u0, v0, u1, v1;
};

struct nk_font {
    struct nk_font *next;
    struct nk_user_font handle;
    struct nk_baked_font info;
    float scale;
    struct nk_font_glyph *glyphs;
    const struct nk_font_glyph *fallback;
    nk_rune fallback_codepoint;
    nk_handle texture;
    struct nk_font_config *config;
};

enum nk_font_atlas_format {
    NK_FONT_ATLAS_ALPHA8,
    NK_FONT_ATLAS_RGBA32
};

struct nk_font_atlas {
    void *pixel;
    int tex_width;
    int tex_height;

    struct nk_allocator permanent;
    struct nk_allocator temporary;

    struct nk_recti custom;
    struct nk_cursor cursors[NK_CURSOR_COUNT];

    int glyph_count;
    struct nk_font_glyph *glyphs;
    struct nk_font *default_font;
    struct nk_font *fonts;
    struct nk_font_config *config;
    int font_num;
};

/** some language glyph codepoint ranges */
NK_API const nk_rune *nk_font_default_glyph_ranges(void);
NK_API const nk_rune *nk_font_chinese_glyph_ranges(void);
NK_API const nk_rune *nk_font_cyrillic_glyph_ranges(void);
NK_API const nk_rune *nk_font_korean_glyph_ranges(void);

#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void nk_font_atlas_init_default(struct nk_font_atlas*);
#endif
NK_API void nk_font_atlas_init(struct nk_font_atlas*, const struct nk_allocator*);
NK_API void nk_font_atlas_init_custom(struct nk_font_atlas*, const struct nk_allocator *persistent, const struct nk_allocator *transient);
NK_API void nk_font_atlas_begin(struct nk_font_atlas*);
NK_API struct nk_font_config nk_font_config(float pixel_height);
NK_API struct nk_font *nk_font_atlas_add(struct nk_font_atlas*, const struct nk_font_config*);
#ifdef NK_INCLUDE_DEFAULT_FONT
NK_API struct nk_font* nk_font_atlas_add_default(struct nk_font_atlas*, float height, const struct nk_font_config*);
#endif
NK_API struct nk_font* nk_font_atlas_add_from_memory(struct nk_font_atlas *atlas, void *memory, nk_size size, float height, const struct nk_font_config *config);
#ifdef NK_INCLUDE_STANDARD_IO
NK_API struct nk_font* nk_font_atlas_add_from_file(struct nk_font_atlas *atlas, const char *file_path, float height, const struct nk_font_config*);
#endif
NK_API struct nk_font *nk_font_atlas_add_compressed(struct nk_font_atlas*, void *memory, nk_size size, float height, const struct nk_font_config*);
NK_API struct nk_font* nk_font_atlas_add_compressed_base85(struct nk_font_atlas*, const char *data, float height, const struct nk_font_config *config);
NK_API const void* nk_font_atlas_bake(struct nk_font_atlas*, int *width, int *height, enum nk_font_atlas_format);
NK_API void nk_font_atlas_end(struct nk_font_atlas*, nk_handle tex, struct nk_draw_null_texture*);
NK_API const struct nk_font_glyph* nk_font_find_glyph(const struct nk_font*, nk_rune unicode);
NK_API void nk_font_atlas_cleanup(struct nk_font_atlas *atlas);
NK_API void nk_font_atlas_clear(struct nk_font_atlas*);

#endif
