/* The section "Layout". */

static void
overview_layout_widget(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Widget", NK_MINIMIZED))
    {
        float ratio_two[] = {0.2f, 0.6f, 0.2f};
        float width_two[] = {100, 200, 50};

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Dynamic fixed column layout with generated position and size:", NK_TEXT_LEFT);
        nk_layout_row_dynamic(ctx, 30, 3);
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "static fixed column layout with generated position and size:", NK_TEXT_LEFT);
        nk_layout_row_static(ctx, 30, 100, 3);
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Dynamic array-based custom column layout with generated position and custom size:",NK_TEXT_LEFT);
        nk_layout_row(ctx, NK_DYNAMIC, 30, 3, ratio_two);
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Static array-based custom column layout with generated position and custom size:",NK_TEXT_LEFT );
        nk_layout_row(ctx, NK_STATIC, 30, 3, width_two);
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Dynamic immediate mode custom column layout with generated position and custom size:",NK_TEXT_LEFT);
        nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 3);
        nk_layout_row_push(ctx, 0.2f);
        nk_button_label(ctx, "button");
        nk_layout_row_push(ctx, 0.6f);
        nk_button_label(ctx, "button");
        nk_layout_row_push(ctx, 0.2f);
        nk_button_label(ctx, "button");
        nk_layout_row_end(ctx);

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Static immediate mode custom column layout with generated position and custom size:", NK_TEXT_LEFT);
        nk_layout_row_begin(ctx, NK_STATIC, 30, 3);
        nk_layout_row_push(ctx, 100);
        nk_button_label(ctx, "button");
        nk_layout_row_push(ctx, 200);
        nk_button_label(ctx, "button");
        nk_layout_row_push(ctx, 50);
        nk_button_label(ctx, "button");
        nk_layout_row_end(ctx);

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Static free space with custom position and custom size:", NK_TEXT_LEFT);
        nk_layout_space_begin(ctx, NK_STATIC, 60, 4);
        nk_layout_space_push(ctx, nk_rect(100, 0, 100, 30));
        nk_button_label(ctx, "button");
        nk_layout_space_push(ctx, nk_rect(0, 15, 100, 30));
        nk_button_label(ctx, "button");
        nk_layout_space_push(ctx, nk_rect(200, 15, 100, 30));
        nk_button_label(ctx, "button");
        nk_layout_space_push(ctx, nk_rect(100, 30, 100, 30));
        nk_button_label(ctx, "button");
        nk_layout_space_end(ctx);

        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Row template:", NK_TEXT_LEFT);
        nk_layout_row_template_begin(ctx, 30);
        nk_layout_row_template_push_dynamic(ctx);
        nk_layout_row_template_push_variable(ctx, 80);
        nk_layout_row_template_push_static(ctx, 80);
        nk_layout_row_template_end(ctx);
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");
        nk_button_label(ctx, "button");

        nk_tree_pop(ctx);
    }
}

static void
overview_layout_group(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Group", NK_MINIMIZED))
    {
        static nk_bool group_titlebar = nk_false;
        static nk_bool group_border = nk_true;
        static nk_bool group_no_scrollbar = nk_false;
        static int group_width = 320;
        static int group_height = 200;

        nk_flags group_flags = 0;
        if (group_border) group_flags |= NK_WINDOW_BORDER;
        if (group_no_scrollbar) group_flags |= NK_WINDOW_NO_SCROLLBAR;
        if (group_titlebar) group_flags |= NK_WINDOW_TITLE;

        nk_layout_row_dynamic(ctx, 30, 3);
        nk_checkbox_label(ctx, "Titlebar", &group_titlebar);
        nk_checkbox_label(ctx, "Border", &group_border);
        nk_checkbox_label(ctx, "No Scrollbar", &group_no_scrollbar);

        nk_layout_row_begin(ctx, NK_STATIC, 22, 3);
        nk_layout_row_push(ctx, 50);
        nk_label(ctx, "size:", NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 130);
        nk_property_int(ctx, "#Width:", 100, &group_width, 500, 10, 1);
        nk_layout_row_push(ctx, 130);
        nk_property_int(ctx, "#Height:", 100, &group_height, 500, 10, 1);
        nk_layout_row_end(ctx);

        nk_layout_row_static(ctx, (float)group_height, group_width, 2);
        if (nk_group_begin(ctx, "Group", group_flags)) {
            int i = 0;
            static nk_bool selected[16];
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 0; i < 16; ++i)
                nk_selectable_label(ctx, (selected[i]) ? "Selected": "Unselected", NK_TEXT_CENTERED, &selected[i]);
            nk_group_end(ctx);
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_layout_tree(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Tree", NK_MINIMIZED))
    {
        static nk_bool root_selected = 0;
        nk_bool sel = root_selected;
        if (nk_tree_element_push(ctx, NK_TREE_NODE, "Root", NK_MINIMIZED, &sel)) {
            static nk_bool selected[8];
            int i = 0;
            nk_bool node_select = selected[0];
            if (sel != root_selected) {
                root_selected = sel;
                for (i = 0; i < 8; ++i)
                    selected[i] = sel;
            }
            if (nk_tree_element_push(ctx, NK_TREE_NODE, "Node", NK_MINIMIZED, &node_select)) {
                int j = 0;
                static nk_bool sel_nodes[4];
                if (node_select != selected[0]) {
                    selected[0] = node_select;
                    for (i = 0; i < 4; ++i)
                        sel_nodes[i] = node_select;
                }
                nk_layout_row_static(ctx, 18, 100, 1);
                for (j = 0; j < 4; ++j)
                    nk_selectable_symbol_label(ctx, NK_SYMBOL_CIRCLE_SOLID, (sel_nodes[j]) ? "Selected": "Unselected", NK_TEXT_RIGHT, &sel_nodes[j]);
                nk_tree_element_pop(ctx);
            }
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 1; i < 8; ++i)
                nk_selectable_symbol_label(ctx, NK_SYMBOL_CIRCLE_SOLID, (selected[i]) ? "Selected": "Unselected", NK_TEXT_RIGHT, &selected[i]);
            nk_tree_element_pop(ctx);
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_layout_notebook(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Notebook", NK_MINIMIZED))
    {
        static int current_tab = 0;
        float step = (2*3.141592654f) / 32;
        enum chart_type {CHART_LINE, CHART_HISTO, CHART_MIXED};
        const char *names[] = {"Lines", "Columns", "Mixed"};
        float id = 0;
        int i;

        /* Header */
        nk_style_push_vec2(ctx, &ctx->style.window.spacing, nk_vec2(0,0));
        nk_style_push_float(ctx, &ctx->style.button.rounding, 0);
        nk_layout_row_begin(ctx, NK_STATIC, 20, 3);
        for (i = 0; i < 3; ++i) {
            /* make sure button perfectly fits text */
            const struct nk_user_font *f = ctx->style.font;
            float text_width = f->width(f->userdata, f->height, names[i], nk_strlen(names[i]));
            float widget_width = text_width + 3 * ctx->style.button.padding.x;
            nk_layout_row_push(ctx, widget_width);
            if (current_tab == i) {
                /* active tab gets highlighted */
                struct nk_style_item button_color = ctx->style.button.normal;
                ctx->style.button.normal = ctx->style.button.active;
                current_tab = nk_button_label(ctx, names[i]) ? i: current_tab;
                ctx->style.button.normal = button_color;
            } else current_tab = nk_button_label(ctx, names[i]) ? i: current_tab;
        }
        nk_style_pop_float(ctx);

        /* Body */
        nk_layout_row_dynamic(ctx, 140, 1);
        if (nk_group_begin(ctx, "Notebook", NK_WINDOW_BORDER))
        {
            nk_style_pop_vec2(ctx);
            switch (current_tab) {
            default: break;
            case CHART_LINE:
                nk_layout_row_dynamic(ctx, 100, 1);
                if (nk_chart_begin_colored(ctx, NK_CHART_LINES, nk_rgb(255,0,0), nk_rgb(150,0,0), 32, 0.0f, 1.0f)) {
                    nk_chart_add_slot_colored(ctx, NK_CHART_LINES, nk_rgb(0,0,255), nk_rgb(0,0,150),32, -1.0f, 1.0f);
                    for (i = 0, id = 0; i < 32; ++i) {
                        nk_chart_push_slot(ctx, (float)fabs(sin(id)), 0);
                        nk_chart_push_slot(ctx, (float)cos(id), 1);
                        id += step;
                    }
                }
                nk_chart_end(ctx);
                break;
            case CHART_HISTO:
                nk_layout_row_dynamic(ctx, 100, 1);
                if (nk_chart_begin_colored(ctx, NK_CHART_COLUMN, nk_rgb(255,0,0), nk_rgb(150,0,0), 32, 0.0f, 1.0f)) {
                    for (i = 0, id = 0; i < 32; ++i) {
                        nk_chart_push_slot(ctx, (float)fabs(sin(id)), 0);
                        id += step;
                    }
                }
                nk_chart_end(ctx);
                break;
            case CHART_MIXED:
                nk_layout_row_dynamic(ctx, 100, 1);
                if (nk_chart_begin_colored(ctx, NK_CHART_LINES, nk_rgb(255,0,0), nk_rgb(150,0,0), 32, 0.0f, 1.0f)) {
                    nk_chart_add_slot_colored(ctx, NK_CHART_LINES, nk_rgb(0,0,255), nk_rgb(0,0,150),32, -1.0f, 1.0f);
                    nk_chart_add_slot_colored(ctx, NK_CHART_COLUMN, nk_rgb(0,255,0), nk_rgb(0,150,0), 32, 0.0f, 1.0f);
                    for (i = 0, id = 0; i < 32; ++i) {
                        nk_chart_push_slot(ctx, (float)fabs(sin(id)), 0);
                        nk_chart_push_slot(ctx, (float)fabs(cos(id)), 1);
                        nk_chart_push_slot(ctx, (float)fabs(sin(id)), 2);
                        id += step;
                    }
                }
                nk_chart_end(ctx);
                break;
            }
            nk_group_end(ctx);
        } else nk_style_pop_vec2(ctx);
        nk_tree_pop(ctx);
    }
}

static void
overview_layout_simple(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Simple", NK_MINIMIZED))
    {
        nk_layout_row_dynamic(ctx, 300, 2);
        if (nk_group_begin(ctx, "Group_Without_Border", 0)) {
            int i = 0;
            char buffer[64];
            nk_layout_row_static(ctx, 18, 150, 1);
            for (i = 0; i < 64; ++i) {
                sprintf(buffer, "0x%02x", i);
                nk_labelf(ctx, NK_TEXT_LEFT, "%s: scrollable region", buffer);
            }
            nk_group_end(ctx);
        }
        if (nk_group_begin(ctx, "Group_With_Border", NK_WINDOW_BORDER)) {
            int i = 0;
            char buffer[64];
            nk_layout_row_dynamic(ctx, 25, 2);
            for (i = 0; i < 64; ++i) {
                sprintf(buffer, "%08d", ((((i%7)*10)^32))+(64+(i%2)*2));
                nk_button_label(ctx, buffer);
            }
            nk_group_end(ctx);
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_layout_complex(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Complex", NK_MINIMIZED))
    {
        int i;
        nk_layout_space_begin(ctx, NK_STATIC, 500, 64);
        nk_layout_space_push(ctx, nk_rect(0,0,150,500));
        if (nk_group_begin(ctx, "Group_left", NK_WINDOW_BORDER)) {
            static nk_bool selected[32];
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 0; i < 32; ++i)
                nk_selectable_label(ctx, (selected[i]) ? "Selected": "Unselected", NK_TEXT_CENTERED, &selected[i]);
            nk_group_end(ctx);
        }

        nk_layout_space_push(ctx, nk_rect(160,0,150,240));
        if (nk_group_begin(ctx, "Group_top", NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        nk_layout_space_push(ctx, nk_rect(160,250,150,250));
        if (nk_group_begin(ctx, "Group_buttom", NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        nk_layout_space_push(ctx, nk_rect(320,0,150,150));
        if (nk_group_begin(ctx, "Group_right_top", NK_WINDOW_BORDER)) {
            static nk_bool selected[4];
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 0; i < 4; ++i)
                nk_selectable_label(ctx, (selected[i]) ? "Selected": "Unselected", NK_TEXT_CENTERED, &selected[i]);
            nk_group_end(ctx);
        }

        nk_layout_space_push(ctx, nk_rect(320,160,150,150));
        if (nk_group_begin(ctx, "Group_right_center", NK_WINDOW_BORDER)) {
            static nk_bool selected[4];
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 0; i < 4; ++i)
                nk_selectable_label(ctx, (selected[i]) ? "Selected": "Unselected", NK_TEXT_CENTERED, &selected[i]);
            nk_group_end(ctx);
        }

        nk_layout_space_push(ctx, nk_rect(320,320,150,150));
        if (nk_group_begin(ctx, "Group_right_bottom", NK_WINDOW_BORDER)) {
            static nk_bool selected[4];
            nk_layout_row_static(ctx, 18, 100, 1);
            for (i = 0; i < 4; ++i)
                nk_selectable_label(ctx, (selected[i]) ? "Selected": "Unselected", NK_TEXT_CENTERED, &selected[i]);
            nk_group_end(ctx);
        }
        nk_layout_space_end(ctx);
        nk_tree_pop(ctx);
    }
}

static void
overview_splitter_vertical(struct nk_context *ctx)
{
    const struct nk_input *in = &ctx->input;
    if (nk_tree_push(ctx, NK_TREE_NODE, "Vertical", NK_MINIMIZED))
    {
        static float a = 100, b = 100, c = 100;
        struct nk_rect bounds;

        float row_layout[5];
        row_layout[0] = a;
        row_layout[1] = 8;
        row_layout[2] = b;
        row_layout[3] = 8;
        row_layout[4] = c;

        /* header */
        nk_layout_row_static(ctx, 30, 100, 2);
        nk_label(ctx, "left:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &a, 200.0f, 10.0f);

        nk_label(ctx, "middle:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &b, 200.0f, 10.0f);

        nk_label(ctx, "right:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &c, 200.0f, 10.0f);

        /* tiles */
        nk_layout_row(ctx, NK_STATIC, 200, 5, row_layout);

        /* left space */
        if (nk_group_begin(ctx, "left", NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER|NK_WINDOW_NO_SCROLLBAR)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        /* scaler */
        bounds = nk_widget_bounds(ctx);
        nk_spacing(ctx, 1);
        if ((nk_input_is_mouse_hovering_rect(in, bounds) ||
            nk_input_is_mouse_prev_hovering_rect(in, bounds)) &&
            nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
        {
            a = row_layout[0] + in->mouse.delta.x;
            b = row_layout[2] - in->mouse.delta.x;
        }

        /* middle space */
        if (nk_group_begin(ctx, "center", NK_WINDOW_BORDER|NK_WINDOW_NO_SCROLLBAR)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        /* scaler */
        bounds = nk_widget_bounds(ctx);
        nk_spacing(ctx, 1);
        if ((nk_input_is_mouse_hovering_rect(in, bounds) ||
            nk_input_is_mouse_prev_hovering_rect(in, bounds)) &&
            nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
        {
            b = (row_layout[2] + in->mouse.delta.x);
            c = (row_layout[4] - in->mouse.delta.x);
        }

        /* right space */
        if (nk_group_begin(ctx, "right", NK_WINDOW_BORDER|NK_WINDOW_NO_SCROLLBAR)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        nk_tree_pop(ctx);
    }
}

static void
overview_splitter_horizontal(struct nk_context *ctx)
{
    const struct nk_input *in = &ctx->input;
    if (nk_tree_push(ctx, NK_TREE_NODE, "Horizontal", NK_MINIMIZED))
    {
        static float a = 100, b = 100, c = 100;
        struct nk_rect bounds;

        /* header */
        nk_layout_row_static(ctx, 30, 100, 2);
        nk_label(ctx, "top:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &a, 200.0f, 10.0f);

        nk_label(ctx, "middle:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &b, 200.0f, 10.0f);

        nk_label(ctx, "bottom:", NK_TEXT_LEFT);
        nk_slider_float(ctx, 10.0f, &c, 200.0f, 10.0f);

        /* top space */
        nk_layout_row_dynamic(ctx, a, 1);
        if (nk_group_begin(ctx, "top", NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 25, 3);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        /* scaler */
        nk_layout_row_dynamic(ctx, 8, 1);
        bounds = nk_widget_bounds(ctx);
        nk_spacing(ctx, 1);
        if ((nk_input_is_mouse_hovering_rect(in, bounds) ||
            nk_input_is_mouse_prev_hovering_rect(in, bounds)) &&
            nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
        {
            a = a + in->mouse.delta.y;
            b = b - in->mouse.delta.y;
        }

        /* middle space */
        nk_layout_row_dynamic(ctx, b, 1);
        if (nk_group_begin(ctx, "middle", NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 25, 3);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }

        {
            /* scaler */
            nk_layout_row_dynamic(ctx, 8, 1);
            bounds = nk_widget_bounds(ctx);
            if ((nk_input_is_mouse_hovering_rect(in, bounds) ||
                nk_input_is_mouse_prev_hovering_rect(in, bounds)) &&
                nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
            {
                b = b + in->mouse.delta.y;
                c = c - in->mouse.delta.y;
            }
        }

        /* bottom space */
        nk_layout_row_dynamic(ctx, c, 1);
        if (nk_group_begin(ctx, "bottom", NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 25, 3);
            nk_button_label(ctx, "#FFAA");
            nk_button_label(ctx, "#FFBB");
            nk_button_label(ctx, "#FFCC");
            nk_button_label(ctx, "#FFDD");
            nk_button_label(ctx, "#FFEE");
            nk_button_label(ctx, "#FFFF");
            nk_group_end(ctx);
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_layout_splitter(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Splitter", NK_MINIMIZED))
    {
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label_wrap(ctx, "Adjust the tile sizes with the sliders or by dragging the space between tiles");
        overview_splitter_vertical(ctx);
        overview_splitter_horizontal(ctx);
        nk_tree_pop(ctx);
    }
}

static void
overview_layout(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Layout", NK_MINIMIZED))
    {
        overview_layout_widget(ctx);
        overview_layout_group(ctx);
        overview_layout_tree(ctx);
        overview_layout_notebook(ctx);
        overview_layout_simple(ctx);
        overview_layout_complex(ctx);
        overview_layout_splitter(ctx);
        nk_tree_pop(ctx);
    }
}
