/* =============================================================================
 *
 *                                  LAYOUT
 *
 * =============================================================================*/
/**
 * \page Layouting
 * Layouting in general describes placing widget inside a window with position and size.
 * While in this particular implementation there are five different APIs for layouting
 * each with different trade offs between control and ease of use. <br /><br />
 *
 * All layouting methods in this library are based around the concept of a row.
 * A row has a height the window content grows by and a number of columns and each
 * layouting method specifies how each widget is placed inside the row.
 * After a row has been allocated by calling a layouting functions and then
 * filled with widgets will advance an internal pointer over the allocated row. <br /><br />
 *
 * To actually define a layout you just call the appropriate layouting function
 * and each subsequent widget call will place the widget as specified. Important
 * here is that if you define more widgets then columns defined inside the layout
 * functions it will allocate the next row without you having to make another layouting call. <br /><br />
 *
 * Biggest limitation with using all these APIs outside the `nk_layout_space_xxx` API
 * is that you have to define the row height for each. However the row height
 * often depends on the height of the font. <br /><br />
 *
 * To fix that internally neuklear uses a minimum row height that is set to the
 * height plus padding of currently active font and overwrites the row height
 * value if zero. <br /><br />
 *
 * If you manually want to change the minimum row height then
 * use nk_layout_set_min_row_height, and use nk_layout_reset_min_row_height to
 * reset it back to be derived from font height. <br /><br />
 *
 * Also if you change the font in neuklear it will automatically change the minimum
 * row height for you. This means if you change the font but still want
 * a minimum row height smaller than the font you have to repush your value. <br /><br />
 *
 * For actually more advanced UI I would even recommend using the `nk_layout_space_xxx`
 * layouting method in combination with a cassowary constraint solver (there are
 * some versions on github with permissive license model) to take over all control over widget
 * layouting yourself. However for quick and dirty layouting using all the other layouting
 * functions should be fine.
 *
 * # Usage
 * 1. __nk_layout_row_dynamic__<br /><br />
 *    The easiest layouting function is `nk_layout_row_dynamic`. It provides each
 *    widgets with same horizontal space inside the row and dynamically grows
 *    if the owning window grows in width. So the number of columns dictates
 *    the size of each widget dynamically by formula:
 *
 *    ```c
 *    widget_width = (window_width - padding - spacing) * (1/column_count)
 *    ```
 *
 *    Just like all other layouting APIs if you define more widget than columns this
 *    library will allocate a new row and keep all layouting parameters previously
 *    defined.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 30 composed of two widgets
 *        nk_layout_row_dynamic(&ctx, 30, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // second row with same parameter as defined above
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // third row uses 0 for height which will use auto layouting
 *        nk_layout_row_dynamic(&ctx, 0, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 2. __nk_layout_row_static__<br /><br />
 *    Another easy layouting function is `nk_layout_row_static`. It provides each
 *    widget with same horizontal pixel width inside the row and does not grow
 *    if the owning window scales smaller or bigger.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 30 composed of two widgets with width: 80
 *        nk_layout_row_static(&ctx, 30, 80, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // second row with same parameter as defined above
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // third row uses 0 for height which will use auto layouting
 *        nk_layout_row_static(&ctx, 0, 80, 2);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 3. __nk_layout_row_xxx__<br /><br />
 *    A little bit more advanced layouting API are functions `nk_layout_row_begin`,
 *    `nk_layout_row_push` and `nk_layout_row_end`. They allow to directly
 *    specify each column pixel or window ratio in a row. It supports either
 *    directly setting per column pixel width or widget window ratio but not
 *    both. Furthermore it is a immediate mode API so each value is directly
 *    pushed before calling a widget. Therefore the layout is not automatically
 *    repeating like the last two layouting functions.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // first row with height: 25 composed of two widgets with width 60 and 40
 *        nk_layout_row_begin(ctx, NK_STATIC, 25, 2);
 *        nk_layout_row_push(ctx, 60);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 40);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *        //
 *        // second row with height: 25 composed of two widgets with window ratio 0.25 and 0.75
 *        nk_layout_row_begin(ctx, NK_DYNAMIC, 25, 2);
 *        nk_layout_row_push(ctx, 0.25f);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 0.75f);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *        //
 *        // third row with auto generated height: composed of two widgets with window ratio 0.25 and 0.75
 *        nk_layout_row_begin(ctx, NK_DYNAMIC, 0, 2);
 *        nk_layout_row_push(ctx, 0.25f);
 *        nk_widget(...);
 *        nk_layout_row_push(ctx, 0.75f);
 *        nk_widget(...);
 *        nk_layout_row_end(ctx);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 4. __nk_layout_row__<br /><br />
 *    The array counterpart to API nk_layout_row_xxx is the single nk_layout_row
 *    functions. Instead of pushing either pixel or window ratio for every widget
 *    it allows to define it by array. The trade of for less control is that
 *    `nk_layout_row` is automatically repeating. Otherwise the behavior is the
 *    same.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // two rows with height: 30 composed of two widgets with width 60 and 40
 *        const float ratio[] = {60,40};
 *        nk_layout_row(ctx, NK_STATIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // two rows with height: 30 composed of two widgets with window ratio 0.25 and 0.75
 *        const float ratio[] = {0.25, 0.75};
 *        nk_layout_row(ctx, NK_DYNAMIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        //
 *        // two rows with auto generated height composed of two widgets with window ratio 0.25 and 0.75
 *        const float ratio[] = {0.25, 0.75};
 *        nk_layout_row(ctx, NK_DYNAMIC, 30, 2, ratio);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 5. __nk_layout_row_template_xxx__<br /><br />
 *    The most complex and second most flexible API is a simplified flexbox version without
 *    line wrapping and weights for dynamic widgets. It is an immediate mode API but
 *    unlike `nk_layout_row_xxx` it has auto repeat behavior and needs to be called
 *    before calling the templated widgets.
 *    The row template layout has three different per widget size specifier. The first
 *    one is the `nk_layout_row_template_push_static`  with fixed widget pixel width.
 *    They do not grow if the row grows and will always stay the same.
 *    The second size specifier is `nk_layout_row_template_push_variable`
 *    which defines a minimum widget size but it also can grow if more space is available
 *    not taken by other widgets.
 *    Finally there are dynamic widgets with `nk_layout_row_template_push_dynamic`
 *    which are completely flexible and unlike variable widgets can even shrink
 *    to zero if not enough space is provided.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // two rows with height: 30 composed of three widgets
 *        nk_layout_row_template_begin(ctx, 30);
 *        nk_layout_row_template_push_dynamic(ctx);
 *        nk_layout_row_template_push_variable(ctx, 80);
 *        nk_layout_row_template_push_static(ctx, 80);
 *        nk_layout_row_template_end(ctx);
 *        //
 *        // first row
 *        nk_widget(...); // dynamic widget can go to zero if not enough space
 *        nk_widget(...); // variable widget with min 80 pixel but can grow bigger if enough space
 *        nk_widget(...); // static widget with fixed 80 pixel width
 *        //
 *        // second row same layout
 *        nk_widget(...);
 *        nk_widget(...);
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * 6. __nk_layout_space_xxx__<br /><br />
 *    Finally the most flexible API directly allows you to place widgets inside the
 *    window. The space layout API is an immediate mode API which does not support
 *    row auto repeat and directly sets position and size of a widget. Position
 *    and size hereby can be either specified as ratio of allocated space or
 *    allocated space local position and pixel size. Since this API is quite
 *    powerful there are a number of utility functions to get the available space
 *    and convert between local allocated space and screen space.
 *
 *    ```c
 *    if (nk_begin_xxx(...) {
 *        // static row with height: 500 (you can set column count to INT_MAX if you don't want to be bothered)
 *        nk_layout_space_begin(ctx, NK_STATIC, 500, INT_MAX);
 *        nk_layout_space_push(ctx, nk_rect(0,0,150,200));
 *        nk_widget(...);
 *        nk_layout_space_push(ctx, nk_rect(200,200,100,200));
 *        nk_widget(...);
 *        nk_layout_space_end(ctx);
 *        //
 *        // dynamic row with height: 500 (you can set column count to INT_MAX if you don't want to be bothered)
 *        nk_layout_space_begin(ctx, NK_DYNAMIC, 500, INT_MAX);
 *        nk_layout_space_push(ctx, nk_rect(0.5,0.5,0.1,0.1));
 *        nk_widget(...);
 *        nk_layout_space_push(ctx, nk_rect(0.7,0.6,0.1,0.1));
 *        nk_widget(...);
 *    }
 *    nk_end(...);
 *    ```
 *
 * # Reference
 * Function                                     | Description
 * ---------------------------------------------|------------------------------------
 * \ref nk_layout_set_min_row_height            | Set the currently used minimum row height to a specified value
 * \ref nk_layout_reset_min_row_height          | Resets the currently used minimum row height to font height
 * \ref nk_layout_widget_bounds                 | Calculates current width a static layout row can fit inside a window
 * \ref nk_layout_ratio_from_pixel              | Utility functions to calculate window ratio from pixel size
 * \ref nk_layout_free_height                   | How much room is left down to the edge of the window, group, popup or docked panel
 * \ref nk_layout_row_dynamic                   | Current layout is divided into n same sized growing columns
 * \ref nk_layout_row_static                    | Current layout is divided into n same fixed sized columns
 * \ref nk_layout_row_begin                     | Starts a new row with given height and number of columns
 * \ref nk_layout_row_push                      | Pushes another column with given size or window ratio
 * \ref nk_layout_row_end                       | Finished previously started row
 * \ref nk_layout_row                           | Specifies row columns in array as either window ratio or size
 * \ref nk_layout_row_template_begin            | Begins the row template declaration
 * \ref nk_layout_row_template_push_dynamic     | Adds a dynamic column that dynamically grows and can go to zero if not enough space
 * \ref nk_layout_row_template_push_variable    | Adds a variable column that dynamically grows but does not shrink below specified pixel width
 * \ref nk_layout_row_template_push_static      | Adds a static column that does not grow and will always have the same size
 * \ref nk_layout_row_template_end              | Marks the end of the row template
 * \ref nk_layout_space_begin                   | Begins a new layouting space that allows to specify each widgets position and size
 * \ref nk_layout_space_push                    | Pushes position and size of the next widget in own coordinate space either as pixel or ratio
 * \ref nk_layout_space_end                     | Marks the end of the layouting space
 * \ref nk_layout_space_bounds                  | Callable after nk_layout_space_begin and returns total space allocated
 * \ref nk_layout_space_to_screen               | Converts vector from nk_layout_space coordinate space into screen space
 * \ref nk_layout_space_to_local                | Converts vector from screen space into nk_layout_space coordinates
 * \ref nk_layout_space_rect_to_screen          | Converts rectangle from nk_layout_space coordinate space into screen space
 * \ref nk_layout_space_rect_to_local           | Converts rectangle from screen space into nk_layout_space coordinates
 */



enum nk_widget_align {
    NK_WIDGET_ALIGN_LEFT        = 0x01,
    NK_WIDGET_ALIGN_CENTERED    = 0x02,
    NK_WIDGET_ALIGN_RIGHT       = 0x04,
    NK_WIDGET_ALIGN_TOP         = 0x08,
    NK_WIDGET_ALIGN_MIDDLE      = 0x10,
    NK_WIDGET_ALIGN_BOTTOM      = 0x20
};
enum nk_widget_alignment {
    NK_WIDGET_LEFT        = NK_WIDGET_ALIGN_MIDDLE|NK_WIDGET_ALIGN_LEFT,
    NK_WIDGET_CENTERED    = NK_WIDGET_ALIGN_MIDDLE|NK_WIDGET_ALIGN_CENTERED,
    NK_WIDGET_RIGHT       = NK_WIDGET_ALIGN_MIDDLE|NK_WIDGET_ALIGN_RIGHT
};

/**
 * Sets the currently used minimum row height.
 * \warning The passed height needs to include both your preferred row height
 *     as well as padding. No internal padding is added.
 *
 * ```c
 * void nk_layout_set_min_row_height(struct nk_context*, float height);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | New minimum row height to be used for auto generating the row height
 */
NK_API void nk_layout_set_min_row_height(struct nk_context*, float height);

/**
 * Reset the currently used minimum row height back to `font_height + text_padding + padding`
 * ```c
 * void nk_layout_reset_min_row_height(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void nk_layout_reset_min_row_height(struct nk_context*);

/**
 * \brief The height of a row that fills everything down to the edge
 *
 * \details
 * For the current window, group, popup or docked panel. A list that takes all the room
 * above one row of buttons:
 *
 * ```c
 * nk_layout_row_dynamic(ctx, nk_layout_free_height(ctx, 1, 30), 1);
 * if (nk_group_begin(ctx, "List", 0)) { ... nk_group_end(ctx); }
 * nk_layout_row_dynamic(ctx, 30, 2);
 * ```
 *
 * The spaces between the rows are counted, so there is no scrollbar. In a panel that
 * grows with its content it is the room up to the largest height.
 *
 * \param[in] rows    So many rows come under it, 0 if it is the last one
 * \param[in] height  The height of each of them; 0 is the standard height
 *
 * \returns 0 if there is no room. A row of that height has the standard height, then
 *          the panel can be scrolled.
 */
NK_API float nk_layout_free_height(const struct nk_context*, int rows, float height);

/**
 * \brief Returns the width of the next row allocate by one of the layouting functions
 *
 * \details
 * ```c
 * struct nk_rect nk_layout_widget_bounds(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 *
 * \return `nk_rect` with both position and size of the next row
 */
NK_API struct nk_rect nk_layout_widget_bounds(const struct nk_context *ctx);

/**
 * \brief Utility functions to calculate window ratio from pixel size
 *
 * \details
 * ```c
 * float nk_layout_ratio_from_pixel(struct nk_context*, float pixel_width);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] pixel   | Pixel_width to convert to window ratio
 *
 * \returns `nk_rect` with both position and size of the next row
 */
NK_API float nk_layout_ratio_from_pixel(const struct nk_context *ctx, float pixel_width);

/**
 * \brief Sets current row layout to share horizontal space
 * between @cols number of widgets evenly. Once called all subsequent widget
 * calls greater than @cols will allocate a new row with same layout.
 *
 * \details
 * ```c
 * void nk_layout_row_dynamic(struct nk_context *ctx, float height, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void nk_layout_row_dynamic(struct nk_context *ctx, float height, int cols);

/**
 * \brief Sets current row layout to fill @cols number of widgets
 * in row with same @item_width horizontal size. Once called all subsequent widget
 * calls greater than @cols will allocate a new row with same layout.
 *
 * \details
 * ```c
 * void nk_layout_row_static(struct nk_context *ctx, float height, int item_width, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] width   | Holds pixel width of each widget in the row
 * \param[in] columns | Number of widget inside row
 */
NK_API void nk_layout_row_static(struct nk_context *ctx, float height, int item_width, int cols);

/**
 * \brief Starts a new dynamic or fixed row with given height and columns.
 *
 * \details
 * ```c
 * void nk_layout_row_begin(struct nk_context *ctx, enum nk_layout_format fmt, float row_height, int cols);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void nk_layout_row_begin(struct nk_context *ctx, enum nk_layout_format fmt, float row_height, int cols);

/**
 * \breif Specifies either window ratio or width of a single column
 *
 * \details
 * ```c
 * void nk_layout_row_push(struct nk_context*, float value);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] value   | either a window ratio or fixed width depending on @fmt in previous `nk_layout_row_begin` call
 */
NK_API void nk_layout_row_push(struct nk_context*, float value);

/**
 * \brief Finished previously started row
 *
 * \details
 * ```c
 * void nk_layout_row_end(struct nk_context*);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void nk_layout_row_end(struct nk_context*);

/**
 * \brief Specifies row columns in array as either window ratio or size
 *
 * \details
 * ```c
 * void nk_layout_row(struct nk_context*, enum nk_layout_format, float height, int cols, const float *ratio);
 * ```
 *
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | Either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widget inside row
 */
NK_API void nk_layout_row(struct nk_context*, enum nk_layout_format, float height, int cols, const float *ratio);

/**
 * # # nk_layout_row_template_begin
 * Begins the row template declaration
 * ```c
 * void nk_layout_row_template_begin(struct nk_context*, float row_height);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 */
NK_API void nk_layout_row_template_begin(struct nk_context*, float row_height);

/**
 * # # nk_layout_row_template_push_dynamic
 * Adds a dynamic column that dynamically grows and can go to zero if not enough space
 * ```c
 * void nk_layout_row_template_push_dynamic(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 */
NK_API void nk_layout_row_template_push_dynamic(struct nk_context*);

/**
 * # # nk_layout_row_template_push_variable
 * Adds a variable column that dynamically grows but does not shrink below specified pixel width
 * ```c
 * void nk_layout_row_template_push_variable(struct nk_context*, float min_width);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] width   | Holds the minimum pixel width the next column must always be
 */
NK_API void nk_layout_row_template_push_variable(struct nk_context*, float min_width);

/**
 * # # nk_layout_row_template_push_static
 * Adds a static column that does not grow and will always have the same size
 * ```c
 * void nk_layout_row_template_push_static(struct nk_context*, float width);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] width   | Holds the absolute pixel width value the next column must be
 */
NK_API void nk_layout_row_template_push_static(struct nk_context*, float width);

/**
 * # # nk_layout_row_template_end
 * Marks the end of the row template
 * ```c
 * void nk_layout_row_template_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 */
NK_API void nk_layout_row_template_end(struct nk_context*);

/**
 * # # nk_layout_space_begin
 * Begins a new layouting space that allows to specify each widgets position and size.
 * ```c
 * void nk_layout_space_begin(struct nk_context*, enum nk_layout_format, float height, int widget_count);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_begin_xxx`
 * \param[in] fmt     | Either `NK_DYNAMIC` for window ratio or `NK_STATIC` for fixed size columns
 * \param[in] height  | Holds height of each widget in row or zero for auto layouting
 * \param[in] columns | Number of widgets inside row
 */
NK_API void nk_layout_space_begin(struct nk_context*, enum nk_layout_format, float height, int widget_count);

/**
 * # # nk_layout_space_push
 * Pushes position and size of the next widget in own coordinate space either as pixel or ratio
 * ```c
 * void nk_layout_space_push(struct nk_context *ctx, struct nk_rect bounds);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Position and size in layout space local coordinates
 */
NK_API void nk_layout_space_push(struct nk_context*, struct nk_rect bounds);

/**
 * # # nk_layout_space_end
 * Marks the end of the layout space
 * ```c
 * void nk_layout_space_end(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 */
NK_API void nk_layout_space_end(struct nk_context*);

/**
 * # # nk_layout_space_bounds
 * Utility function to calculate total space allocated for `nk_layout_space`
 * ```c
 * struct nk_rect nk_layout_space_bounds(struct nk_context*);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 *
 * \returns `nk_rect` holding the total space allocated
 */
NK_API struct nk_rect nk_layout_space_bounds(const struct nk_context *ctx);

/**
 * # # nk_layout_space_to_screen
 * Converts vector from nk_layout_space coordinate space into screen space
 * ```c
 * struct nk_vec2 nk_layout_space_to_screen(struct nk_context*, struct nk_vec2);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] vec     | Position to convert from layout space into screen coordinate space
 *
 * \returns transformed `nk_vec2` in screen space coordinates
 */
NK_API struct nk_vec2 nk_layout_space_to_screen(const struct nk_context* ctx, struct nk_vec2 vec);

/**
 * # # nk_layout_space_to_local
 * Converts vector from layout space into screen space
 * ```c
 * struct nk_vec2 nk_layout_space_to_local(struct nk_context*, struct nk_vec2);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] vec     | Position to convert from screen space into layout coordinate space
 *
 * \returns transformed `nk_vec2` in layout space coordinates
 */
NK_API struct nk_vec2 nk_layout_space_to_local(const struct nk_context *ctx, struct nk_vec2 vec);

/**
 * # # nk_layout_space_rect_to_screen
 * Converts rectangle from screen space into layout space
 * ```c
 * struct nk_rect nk_layout_space_rect_to_screen(struct nk_context*, struct nk_rect);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Rectangle to convert from layout space into screen space
 *
 * \returns transformed `nk_rect` in screen space coordinates
 */
NK_API struct nk_rect nk_layout_space_rect_to_screen(const struct nk_context *ctx, struct nk_rect bounds);

/**
 * # # nk_layout_space_rect_to_local
 * Converts rectangle from layout space into screen space
 * ```c
 * struct nk_rect nk_layout_space_rect_to_local(struct nk_context*, struct nk_rect);
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 * \param[in] bounds  | Rectangle to convert from layout space into screen space
 *
 * \returns transformed `nk_rect` in layout space coordinates
 */
NK_API struct nk_rect nk_layout_space_rect_to_local(const struct nk_context *ctx, struct nk_rect bounds);

/**
 * # # nk_spacer
 * Spacer is a dummy widget that consumes space as usual but doesn't draw anything
 * ```c
 * void nk_spacer(struct nk_context* );
 * ```
 *
 * Parameter   | Description
 * ------------|-----------------------------------------------------------
 * \param[in] ctx     | Must point to an previously initialized `nk_context` struct after call `nk_layout_space_begin`
 *
 */
NK_API void nk_spacer(struct nk_context *ctx);
