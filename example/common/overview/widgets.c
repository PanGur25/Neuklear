/* The section "Widgets". The comboboxes are in combo.c. */

static void
overview_text(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Text", NK_MINIMIZED))
    {
        /* Text Widgets */
        nk_layout_row_dynamic(ctx, 20, 1);
        nk_label(ctx, "Label aligned left", NK_TEXT_LEFT);
        nk_label(ctx, "Label aligned centered", NK_TEXT_CENTERED);
        nk_label(ctx, "Label aligned right", NK_TEXT_RIGHT);
        nk_label_colored(ctx, "Blue text", NK_TEXT_LEFT, nk_rgb(0,0,255));
        nk_label_colored(ctx, "Yellow text", NK_TEXT_LEFT, nk_rgb(255,255,0));
        nk_text(ctx, "Text without /0", 15, NK_TEXT_RIGHT);

        nk_layout_row_static(ctx, 100, 200, 1);
        nk_label_wrap(ctx, "This is a very long line to hopefully get this text to be wrapped into multiple lines to show line wrapping");
        nk_layout_row_dynamic(ctx, 100, 1);
        nk_label_wrap(ctx, "This is another long text to show dynamic window changes on multiline text");
        nk_tree_pop(ctx);
    }
}

static void
overview_link(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Link", NK_MINIMIZED))
    {
        nk_layout_row_dynamic(ctx, 20, 1);
        if (nk_link_label(ctx, "Default underlined link", NK_TEXT_LEFT))
            fprintf(stdout, "Link pressed!\n");
        if (nk_link_label_hover_underline(ctx, "Underline on hover", NK_TEXT_LEFT))
            fprintf(stdout, "Hover-underline link pressed!\n");
        if (nk_link_label_no_underline(ctx, "No underline", NK_TEXT_LEFT))
            fprintf(stdout, "No-underline link pressed!\n");
        if (nk_link_label_colored(ctx, "Colored link", NK_TEXT_LEFT, nk_rgb(100,160,255)))
            fprintf(stdout, "Colored link pressed!\n");

        nk_link_label(ctx, "Left aligned link", NK_TEXT_LEFT);
        nk_link_label(ctx, "Centered link", NK_TEXT_CENTERED);
        nk_link_label(ctx, "Right aligned link", NK_TEXT_RIGHT);

        nk_widget_disable_begin(ctx);
        nk_link_label(ctx, "Disabled link", NK_TEXT_LEFT);
        nk_widget_disable_end(ctx);
        nk_tree_pop(ctx);
    }
}

static void
overview_button(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Button", NK_MINIMIZED))
    {
        /* Buttons Widgets */
        nk_layout_row_static(ctx, 30, 100, 3);
        if (nk_button_label(ctx, "Button"))
            fprintf(stdout, "Button pressed!\n");
        nk_button_set_behavior(ctx, NK_BUTTON_REPEATER);
        if (nk_button_label(ctx, "Repeater"))
            fprintf(stdout, "Repeater is being pressed!\n");
        nk_button_set_behavior(ctx, NK_BUTTON_DEFAULT);
        nk_button_color(ctx, nk_rgb(0,0,255));

        nk_layout_row_static(ctx, 25, 25, 8);
        nk_button_symbol(ctx, NK_SYMBOL_CIRCLE_SOLID);
        nk_button_symbol(ctx, NK_SYMBOL_RECT_SOLID);
        nk_button_symbol(ctx, NK_SYMBOL_CIRCLE_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_RECT_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_UP);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_DOWN);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_LEFT);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_UP_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_DOWN_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_LEFT_OUTLINE);
        nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_UP);
        nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_RIGHT);
        nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_DOWN);
        nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_LEFT);
        nk_button_symbol(ctx, NK_SYMBOL_HAMBURGER);
        nk_button_symbol(ctx, NK_SYMBOL_X);
        nk_button_symbol(ctx, NK_SYMBOL_UNDERSCORE);
        nk_button_symbol(ctx, NK_SYMBOL_PLUS);
        nk_button_symbol(ctx, NK_SYMBOL_MINUS);

        nk_layout_row_static(ctx, 30, 100, 2);
        nk_button_symbol_label(ctx, NK_SYMBOL_TRIANGLE_LEFT, "prev", NK_TEXT_RIGHT);
        nk_button_symbol_label(ctx, NK_SYMBOL_TRIANGLE_RIGHT, "next", NK_TEXT_LEFT);

        nk_tree_pop(ctx);
    }
}

static void
overview_basic(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Basic", NK_MINIMIZED))
    {
        enum options {A,B,C};
        static nk_bool checkbox_left_text_left;
        static nk_bool checkbox_centered_text_right;
        static nk_bool checkbox_right_text_right;
        static nk_bool checkbox_right_text_left;
        static int option_left;
        static int option_right;
        /* Basic widgets */
        static int int_slider = 5;
        static float float_slider = 2.5f;
        static int int_knob = 5;
        static float float_knob = 2.5f;
        static nk_size prog_value = 40;
        static float property_float = 2;
        static int property_int = 10;
        static int property_neg = 10;

        static float range_float_min = 0;
        static float range_float_max = 100;
        static float range_float_value = 50;
        static int range_int_min = 0;
        static int range_int_value = 2048;
        static int range_int_max = 4096;
        static const float ratio[] = {120, 150};
        static int range_int_value_hidden = 2048;

        nk_layout_row_dynamic(ctx, 0, 1);
        nk_checkbox_label(ctx, "CheckLeft TextLeft", &checkbox_left_text_left);
        nk_checkbox_label_align(ctx, "CheckCenter TextRight", &checkbox_centered_text_right, NK_WIDGET_ALIGN_CENTERED | NK_WIDGET_ALIGN_MIDDLE, NK_TEXT_RIGHT);
        nk_checkbox_label_align(ctx, "CheckRight TextRight", &checkbox_right_text_right, NK_WIDGET_LEFT, NK_TEXT_RIGHT);
        nk_checkbox_label_align(ctx, "CheckRight TextLeft", &checkbox_right_text_left, NK_WIDGET_RIGHT, NK_TEXT_LEFT);

        nk_layout_row_static(ctx, 30, 80, 3);
        option_left = nk_option_label(ctx, "optionA", option_left == A) ? A : option_left;
        option_left = nk_option_label(ctx, "optionB", option_left == B) ? B : option_left;
        option_left = nk_option_label(ctx, "optionC", option_left == C) ? C : option_left;

        nk_layout_row_static(ctx, 30, 80, 3);
        option_right = nk_option_label_align(ctx, "optionA", option_right == A, NK_WIDGET_RIGHT, NK_TEXT_RIGHT) ? A : option_right;
        option_right = nk_option_label_align(ctx, "optionB", option_right == B, NK_WIDGET_RIGHT, NK_TEXT_RIGHT) ? B : option_right;
        option_right = nk_option_label_align(ctx, "optionC", option_right == C, NK_WIDGET_RIGHT, NK_TEXT_RIGHT) ? C : option_right;

        nk_layout_row(ctx, NK_STATIC, 30, 2, ratio);
        nk_labelf(ctx, NK_TEXT_LEFT, "Slider int");
        nk_slider_int(ctx, 0, &int_slider, 10, 1);

        nk_label(ctx, "Slider float", NK_TEXT_LEFT);
        nk_slider_float(ctx, 0, &float_slider, 5.0, 0.5f);
        nk_labelf(ctx, NK_TEXT_LEFT, "Progressbar: %u" , (int)prog_value);
        nk_progress(ctx, &prog_value, 100, NK_MODIFIABLE);

        nk_layout_row(ctx, NK_STATIC, 40, 2, ratio);
        nk_labelf(ctx, NK_TEXT_LEFT, "Knob int: %d", int_knob);
        nk_knob_int(ctx, 0, &int_knob, 10, 1, NK_DOWN, 60.0f);
        nk_labelf(ctx, NK_TEXT_LEFT, "Knob float: %.2f", float_knob);
        nk_knob_float(ctx, 0, &float_knob, 5.0, 0.5f, NK_DOWN, 60.0f);

        nk_layout_row(ctx, NK_STATIC, 25, 2, ratio);
        nk_label(ctx, "Property float:", NK_TEXT_LEFT);
        nk_property_float(ctx, "Float:", 0, &property_float, 64.0f, 0.1f, 0.2f);
        nk_label(ctx, "Property int:", NK_TEXT_LEFT);
        nk_property_int(ctx, "Int:", 0, &property_int, 100, 1, 1);
        nk_label(ctx, "Property neg:", NK_TEXT_LEFT);
        nk_property_int(ctx, "Neg:", -10, &property_neg, 10, 1, 1);

        nk_layout_row_dynamic(ctx, 25, 1);
        nk_label(ctx, "Range:", NK_TEXT_LEFT);
        nk_layout_row_dynamic(ctx, 25, 3);
        nk_property_float(ctx, "#min:", 0, &range_float_min, range_float_max, 1.0f, 0.2f);
        nk_property_float(ctx, "#float:", range_float_min, &range_float_value, range_float_max, 1.0f, 0.2f);
        nk_property_float(ctx, "#max:", range_float_min, &range_float_max, 100, 1.0f, 0.2f);

        nk_property_int(ctx, "#min:", INT_MIN, &range_int_min, range_int_max, 1, 10);
        nk_property_int(ctx, "#neg:", range_int_min, &range_int_value, range_int_max, 1, 10);
        nk_property_int(ctx, "#max:", range_int_min, &range_int_max, INT_MAX, 1, 10);

        nk_layout_row_dynamic(ctx, 0, 2);
        nk_label(ctx, "Hidden Label:", NK_TEXT_LEFT);
        nk_property_int(ctx, "##Hidden Label", range_int_min, &range_int_value_hidden, INT_MAX, 1, 10);

        nk_tree_pop(ctx);
    }
}

static void
overview_inactive(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Inactive", NK_MINIMIZED))
    {
        static nk_bool inactive = 1;
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_checkbox_label(ctx, "Inactive", &inactive);

        nk_layout_row_static(ctx, 30, 80, 1);
        if (inactive) {
            nk_widget_disable_begin(ctx);
        }

        if (nk_button_label(ctx, "button"))
            fprintf(stdout, "button pressed\n");

        nk_widget_disable_end(ctx);

        nk_tree_pop(ctx);
    }
}

static void
overview_selectable(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Selectable", NK_MINIMIZED))
    {
        if (nk_tree_push(ctx, NK_TREE_NODE, "List", NK_MINIMIZED))
        {
            static nk_bool selected[4] = {nk_false, nk_false, nk_true, nk_false};
            nk_layout_row_static(ctx, 18, 100, 1);
            nk_selectable_label(ctx, "Selectable", NK_TEXT_LEFT, &selected[0]);
            nk_selectable_label(ctx, "Selectable", NK_TEXT_LEFT, &selected[1]);
            nk_label(ctx, "Not Selectable", NK_TEXT_LEFT);
            nk_selectable_label(ctx, "Selectable", NK_TEXT_LEFT, &selected[2]);
            nk_selectable_label(ctx, "Selectable", NK_TEXT_LEFT, &selected[3]);
            nk_tree_pop(ctx);
        }
        if (nk_tree_push(ctx, NK_TREE_NODE, "Grid", NK_MINIMIZED))
        {
            int i;
            static nk_bool selected[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
            nk_layout_row_static(ctx, 50, 50, 4);
            for (i = 0; i < 16; ++i) {
                if (nk_selectable_label(ctx, "Z", NK_TEXT_CENTERED, &selected[i])) {
                    int x = (i % 4), y = i / 4;
                    if (x > 0) selected[i - 1] ^= 1;
                    if (x < 3) selected[i + 1] ^= 1;
                    if (y > 0) selected[i - 4] ^= 1;
                    if (y < 3) selected[i + 4] ^= 1;
                }
            }
            nk_tree_pop(ctx);
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_input(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Input", NK_MINIMIZED))
    {
        static const float ratio[] = {120, 150};
        static char field_buffer[64];
        static char field_w_overwrite_buf[64];
        static char text[9][64];
        static int text_len[9];
        static char box_buffer[512];
        static int field_len;
        static int field_ow_len;
        static int box_len;
        nk_flags active;

        nk_layout_row(ctx, NK_STATIC, 25, 2, ratio);
        nk_label(ctx, "Default:", NK_TEXT_LEFT);

        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[0], &text_len[0], 64, nk_filter_default);
        nk_label(ctx, "Int:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[1], &text_len[1], 64, nk_filter_decimal);
        nk_label(ctx, "Float:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[2], &text_len[2], 64, nk_filter_float);
        nk_label(ctx, "Hex:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[4], &text_len[4], 64, nk_filter_hex);
        nk_label(ctx, "Octal:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[5], &text_len[5], 64, nk_filter_oct);
        nk_label(ctx, "Binary:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SIMPLE, text[6], &text_len[6], 64, nk_filter_binary);

        nk_label(ctx, "Password:", NK_TEXT_LEFT);
        {
            int i = 0;
            int old_len = text_len[8];
            char buffer[64];
            for (i = 0; i < text_len[8]; ++i) buffer[i] = '*';
            nk_edit_string(ctx, NK_EDIT_FIELD, buffer, &text_len[8], 64, nk_filter_default);
            if (old_len < text_len[8])
                memcpy(&text[8][old_len], &buffer[old_len], (nk_size)(text_len[8] - old_len));
        }

        nk_label(ctx, "Field:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_FIELD, field_buffer, &field_len, 64, nk_filter_default);

        nk_label(ctx, "Field 2:", NK_TEXT_LEFT);
        nk_edit_string(ctx, NK_EDIT_SELECTABLE|NK_EDIT_CLIPBOARD, field_w_overwrite_buf, &field_ow_len, 64, nk_filter_default);

        nk_label(ctx, "Box:", NK_TEXT_LEFT);
        nk_layout_row_static(ctx, 180, 278, 1);
        nk_edit_string(ctx, NK_EDIT_BOX, box_buffer, &box_len, 512, nk_filter_default);

        nk_layout_row(ctx, NK_STATIC, 25, 2, ratio);
        active = nk_edit_string(ctx, (nk_flags)NK_EDIT_FIELD|NK_EDIT_SIG_ENTER, text[7], &text_len[7], 64,  nk_filter_ascii);
        if (nk_button_label(ctx, "Submit") ||
            (active & NK_EDIT_COMMITTED))
        {
            text[7][text_len[7]] = '\n';
            text_len[7]++;
            memcpy(&box_buffer[box_len], &text[7], (nk_size)text_len[7]);
            box_len += text_len[7];
            text_len[7] = 0;
        }
        nk_tree_pop(ctx);
    }
}

static void
overview_horizontal_rule(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Horizontal Rule", NK_MINIMIZED))
    {
        nk_layout_row_dynamic(ctx, 12, 1);
        nk_label(ctx, "Use this to subdivide spaces visually", NK_TEXT_LEFT);
        nk_layout_row_dynamic(ctx, 4, 1);
        nk_rule_horizontal(ctx, nk_white, nk_true);
        nk_layout_row_dynamic(ctx, 75, 1);
        nk_label_wrap(ctx, "Best used in 'Card'-like layouts, with a bigger title font on top. Takes on the size of the previous layout definition. Rounding optional.");
        nk_tree_pop(ctx);
    }
}

static void
overview_widgets(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Widgets", NK_MINIMIZED))
    {
        overview_text(ctx);
        overview_link(ctx);
        overview_button(ctx);
        overview_basic(ctx);
        overview_inactive(ctx);
        overview_selectable(ctx);
        overview_combo(ctx);
        overview_input(ctx);
        overview_horizontal_rule(ctx);
        nk_tree_pop(ctx);
    }
}
