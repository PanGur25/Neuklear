/* The section "Popup". Its menu shows the menubar and the window "About". */

static void
overview_popup(struct nk_context *ctx, nk_bool *show_menu, nk_bool *show_app_about)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Popup", NK_MINIMIZED))
    {
        static struct nk_color color = {255,0,0, 255};
        static nk_bool select[4];
        static nk_bool popup_active;
        const struct nk_input *in = &ctx->input;
        struct nk_rect bounds;

        /* seconds */
        static float delay_timer = 0.0;
        static nk_bool clicked = nk_false;

        /* menu contextual */
        nk_layout_row_static(ctx, 30, 160, 1);
        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Right click me for menu", NK_TEXT_LEFT);

        if (nk_contextual_begin(ctx, 0, nk_vec2(100, 300), bounds)) {
            static size_t prog = 40;
            static int slider = 10;

            nk_layout_row_dynamic(ctx, 25, 1);
            nk_checkbox_label(ctx, "Menu", show_menu);
            nk_progress(ctx, &prog, 100, NK_MODIFIABLE);
            nk_slider_int(ctx, 0, &slider, 16, 1);
            if (nk_contextual_item_label(ctx, "About", NK_TEXT_CENTERED))
                *show_app_about = nk_true;
            nk_selectable_label(ctx, select[0]?"Unselect":"Select", NK_TEXT_LEFT, &select[0]);
            nk_selectable_label(ctx, select[1]?"Unselect":"Select", NK_TEXT_LEFT, &select[1]);
            nk_selectable_label(ctx, select[2]?"Unselect":"Select", NK_TEXT_LEFT, &select[2]);
            nk_selectable_label(ctx, select[3]?"Unselect":"Select", NK_TEXT_LEFT, &select[3]);
            nk_contextual_end(ctx);
        }

        /* color contextual */
        nk_layout_row_begin(ctx, NK_STATIC, 30, 2);
        nk_layout_row_push(ctx, 120);
        nk_label(ctx, "Right Click here:", NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 50);
        bounds = nk_widget_bounds(ctx);
        nk_button_color(ctx, color);
        nk_layout_row_end(ctx);

        if (nk_contextual_begin(ctx, 0, nk_vec2(350, 60), bounds)) {
            nk_layout_row_dynamic(ctx, 30, 4);
            color.r = (nk_byte)nk_propertyi(ctx, "#r", 0, color.r, 255, 1, 1);
            color.g = (nk_byte)nk_propertyi(ctx, "#g", 0, color.g, 255, 1, 1);
            color.b = (nk_byte)nk_propertyi(ctx, "#b", 0, color.b, 255, 1, 1);
            color.a = (nk_byte)nk_propertyi(ctx, "#a", 0, color.a, 255, 1, 1);
            nk_contextual_end(ctx);
        }

        /* popup */
        nk_layout_row_begin(ctx, NK_STATIC, 30, 2);
        nk_layout_row_push(ctx, 120);
        nk_label(ctx, "Popup:", NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 50);
        if (nk_button_label(ctx, "Popup"))
            popup_active = 1;
        nk_layout_row_end(ctx);

        if (popup_active)
        {
            static struct nk_rect s = {20, 100, 220, 90};
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Error", 0, s))
            {
                nk_layout_row_dynamic(ctx, 25, 1);
                nk_label(ctx, "A terrible error as occurred", NK_TEXT_LEFT);
                nk_layout_row_dynamic(ctx, 25, 2);
                if (nk_button_label(ctx, "OK")) {
                    popup_active = 0;
                    nk_popup_close(ctx);
                }
                if (nk_button_label(ctx, "Cancel") || nk_cancel(ctx)) {
                    popup_active = 0;
                    nk_popup_close(ctx);
                }
                nk_popup_end(ctx);
            } else popup_active = nk_false;
        }

        /* tooltips */
        nk_layout_row_static(ctx, 30, 400, 1);
        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover for default tooltip", NK_TEXT_LEFT);
        if (nk_input_is_mouse_hovering_rect(in, bounds)) {
            nk_tooltip(ctx, "This is a default tooltip");
        }

        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover motionless for a default delayed tooltip", NK_TEXT_LEFT);
        nk_do_tooltip_delay(ctx, "This is a delayed tooltip", bounds, &delay_timer);

        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover motionless longer a custom delayed tooltip", NK_TEXT_LEFT);
        if (nk_input_is_mouse_hovering_still_delay_rect(ctx, bounds, &delay_timer, 1.5)) {
            nk_tooltip(ctx, "This is a custom delayed tooltip");
        }

        bounds = nk_widget_bounds(ctx);
        if (nk_button_label(ctx, "Delayed tooltip with click sensitivity")) {
            clicked = nk_true;
        }
        nk_do_tooltip_delay_clicked(ctx, "disappears when clicked, timer starts when you move again", bounds, &delay_timer, &clicked);


        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover for Gnome-like tooltip", NK_TEXT_LEFT);
        if (nk_input_is_mouse_hovering_rect(in, bounds)) {
            struct nk_vec2 offset = { 0, -15 };
            nk_tooltip_offset(ctx, "Gnome bottom centers plus a -y offset", NK_BOTTOM_CENTER, offset);
        }
        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover for a bottom left tooltip", NK_TEXT_LEFT);
        if (nk_input_is_mouse_hovering_rect(in, bounds)) {
            struct nk_vec2 offset = { 0, 0 };
            nk_tooltip_offset(ctx, "Bottom left positioning", NK_BOTTOM_LEFT, offset);
        }
        bounds = nk_widget_bounds(ctx);
        nk_label(ctx, "Hover for MAGIC!", NK_TEXT_LEFT);
        if (nk_input_is_mouse_hovering_rect(in, bounds)) {
            static double accum_time_seconds = 0.0;
            const double speed = 3.0, radius = 50.0;
            struct nk_vec2 offset;
            offset.x = (float)(radius * cos(accum_time_seconds * speed));
            offset.y = (float)(radius * sin(accum_time_seconds * speed));
            nk_tooltip_offset(ctx, "WOW!", NK_MIDDLE_CENTER, offset);
            accum_time_seconds += (double)(ctx->delta_time_seconds);
        }

        /* editor for custom tooltip */
        {
            static char text_buf[64] = {0};
            static int text_initialized = 0;
            static struct nk_vec2 offset = {0};
            static const char* tooltip_positions[] =
            {
                "TOP_LEFT",
                "TOP_CENTER",
                "TOP_RIGHT",

                "MIDDLE_LEFT",
                "MIDDLE_CENTER",
                "MIDDLE_RIGHT",

                "BOTTOM_LEFT",
                "BOTTOM_CENTER",
                "BOTTOM_RIGHT"
            };
            static int cur_pos = NK_TOP_LEFT;

            if (!text_initialized) {
                const char text_default[] = "you can customize this!";
                NK_ASSERT(sizeof(text_default) < sizeof(text_buf));
                memcpy(text_buf, text_default, sizeof(text_default));
                text_initialized = 1;
            }
            bounds = nk_widget_bounds(ctx);
            nk_label(ctx, "Hover for custom tooltip (you can customize it below)", NK_TEXT_LEFT);
            if (nk_input_is_mouse_hovering_rect(in, bounds)) {
                nk_tooltip_offset(ctx, text_buf, (enum nk_tooltip_pos)cur_pos, offset);
            }
            nk_layout_row_dynamic(ctx, 1, 1);
            nk_rule_horizontal(ctx, nk_white, nk_true);
            nk_layout_row_dynamic(ctx, 30, 2);
            nk_label(ctx, "custom tooltip text:", NK_TEXT_LEFT);
            nk_edit_string_zero_terminated(ctx, NK_EDIT_SIMPLE, text_buf, sizeof(text_buf), nk_filter_default);
            nk_layout_row_dynamic(ctx, 30, 1);
            cur_pos = nk_combo(ctx, tooltip_positions, NK_LEN(tooltip_positions), cur_pos, 25, nk_vec2(200, 200));


            nk_layout_row_dynamic(ctx, 30, 2);
            nk_label(ctx, "custom tooltip offset", NK_TEXT_LEFT);
            nk_property_float(ctx, "#x", -100.0f, &offset.x, 100.0f, 5.0f, 0.5f);
            nk_label(ctx, "custom tooltip offset", NK_TEXT_LEFT);
            nk_property_float(ctx, "#y", -100.0f, &offset.y, 100.0f, 5.0f, 0.5f);
        }

        nk_tree_pop(ctx);
    }
}
