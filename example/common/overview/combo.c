/* The section "Combo" of "Widgets". */

static void
overview_combo(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_NODE, "Combo", NK_MINIMIZED))
    {
        /* Combobox Widgets
         * In this library comboboxes are not limited to being a popup
         * list of selectable text. Instead it is a abstract concept of
         * having something that is *selected* or displayed, a popup window
         * which opens if something needs to be modified and the content
         * of the popup which causes the *selected* or displayed value to
         * change or if wanted close the combobox.
         *
         * While strange at first handling comboboxes in a abstract way
         * solves the problem of overloaded window content. For example
         * changing a color value requires 4 value modifier (slider, property,...)
         * for RGBA then you need a label and ways to display the current color.
         * If you want to go fancy you even add rgb and hsv ratio boxes.
         * While fine for one color if you have a lot of them it because
         * tedious to look at and quite wasteful in space. You could add
         * a popup which modifies the color but this does not solve the
         * fact that it still requires a lot of cluttered space to do.
         *
         * In these kind of instance abstract comboboxes are quite handy. All
         * value modifiers are hidden inside the combobox popup and only
         * the color is shown if not open. This combines the clarity of the
         * popup with the ease of use of just using the space for modifiers.
         *
         * Other instances are for example time and especially date picker,
         * which only show the currently activated time/data and hide the
         * selection logic inside the combobox popup.
         */
        static float chart_selection = 8.0f;
        static int current_weapon = 0;
        static nk_bool check_values[5];
        static float position[3];
        static struct nk_color combo_color = {130, 50, 50, 255};
        static struct nk_colorf combo_color2 = {0.509f, 0.705f, 0.2f, 1.0f};
        static size_t prog_a =  20, prog_b = 40, prog_c = 10, prog_d = 90;
        static const char *weapons[] = {"Fist","Pistol","Shotgun","Plasma","BFG"};

        char buffer[64];
        size_t sum = 0;

        /* default combobox */
        nk_layout_row_static(ctx, 25, 200, 1);
        current_weapon = nk_combo(ctx, weapons, NK_LEN(weapons), current_weapon, 25, nk_vec2(200,200));

        /* slider color combobox */
        if (nk_combo_begin_color(ctx, combo_color, nk_vec2(200,200))) {
            float ratios[] = {0.15f, 0.85f};
            nk_layout_row(ctx, NK_DYNAMIC, 30, 2, ratios);
            nk_label(ctx, "R:", NK_TEXT_LEFT);
            combo_color.r = (nk_byte)nk_slide_int(ctx, 0, combo_color.r, 255, 5);
            nk_label(ctx, "G:", NK_TEXT_LEFT);
            combo_color.g = (nk_byte)nk_slide_int(ctx, 0, combo_color.g, 255, 5);
            nk_label(ctx, "B:", NK_TEXT_LEFT);
            combo_color.b = (nk_byte)nk_slide_int(ctx, 0, combo_color.b, 255, 5);
            nk_label(ctx, "A:", NK_TEXT_LEFT);
            combo_color.a = (nk_byte)nk_slide_int(ctx, 0, combo_color.a , 255, 5);
            nk_combo_end(ctx);
        }
        /* complex color combobox */
        if (nk_combo_begin_color(ctx, nk_rgb_cf(combo_color2), nk_vec2(200,400))) {
            enum color_mode {COL_RGB, COL_HSV};
            static int col_mode = COL_RGB;
            #ifndef DEMO_DO_NOT_USE_COLOR_PICKER
            nk_layout_row_dynamic(ctx, 120, 1);
            combo_color2 = nk_color_picker(ctx, combo_color2, NK_RGBA);
            #endif

            nk_layout_row_dynamic(ctx, 25, 2);
            col_mode = nk_option_label(ctx, "RGB", col_mode == COL_RGB) ? COL_RGB : col_mode;
            col_mode = nk_option_label(ctx, "HSV", col_mode == COL_HSV) ? COL_HSV : col_mode;

            nk_layout_row_dynamic(ctx, 25, 1);
            if (col_mode == COL_RGB) {
                combo_color2.r = nk_propertyf(ctx, "#R:", 0, combo_color2.r, 1.0f, 0.01f,0.005f);
                combo_color2.g = nk_propertyf(ctx, "#G:", 0, combo_color2.g, 1.0f, 0.01f,0.005f);
                combo_color2.b = nk_propertyf(ctx, "#B:", 0, combo_color2.b, 1.0f, 0.01f,0.005f);
                combo_color2.a = nk_propertyf(ctx, "#A:", 0, combo_color2.a, 1.0f, 0.01f,0.005f);
            } else {
                float hsva[4];
                nk_colorf_hsva_fv(hsva, combo_color2);
                hsva[0] = nk_propertyf(ctx, "#H:", 0, hsva[0], 1.0f, 0.01f,0.05f);
                hsva[1] = nk_propertyf(ctx, "#S:", 0, hsva[1], 1.0f, 0.01f,0.05f);
                hsva[2] = nk_propertyf(ctx, "#V:", 0, hsva[2], 1.0f, 0.01f,0.05f);
                hsva[3] = nk_propertyf(ctx, "#A:", 0, hsva[3], 1.0f, 0.01f,0.05f);
                combo_color2 = nk_hsva_colorfv(hsva);
            }
            nk_combo_end(ctx);
        }
        /* progressbar combobox */
        sum = prog_a + prog_b + prog_c + prog_d;
        sprintf(buffer, "%lu", (unsigned long)sum);
        if (nk_combo_begin_label(ctx, buffer, nk_vec2(200,200))) {
            nk_layout_row_dynamic(ctx, 30, 1);
            nk_progress(ctx, &prog_a, 100, NK_MODIFIABLE);
            nk_progress(ctx, &prog_b, 100, NK_MODIFIABLE);
            nk_progress(ctx, &prog_c, 100, NK_MODIFIABLE);
            nk_progress(ctx, &prog_d, 100, NK_MODIFIABLE);
            nk_combo_end(ctx);
        }

        /* checkbox combobox */
        sum = (size_t)(check_values[0] + check_values[1] + check_values[2] + check_values[3] + check_values[4]);
        sprintf(buffer, "%lu", (unsigned long)sum);
        if (nk_combo_begin_label(ctx, buffer, nk_vec2(200,200))) {
            nk_layout_row_dynamic(ctx, 30, 1);
            nk_checkbox_label(ctx, weapons[0], &check_values[0]);
            nk_checkbox_label(ctx, weapons[1], &check_values[1]);
            nk_checkbox_label(ctx, weapons[2], &check_values[2]);
            nk_checkbox_label(ctx, weapons[3], &check_values[3]);
            nk_combo_end(ctx);
        }

        /* complex text combobox */
        sprintf(buffer, "%.2f, %.2f, %.2f", position[0], position[1],position[2]);
        if (nk_combo_begin_label(ctx, buffer, nk_vec2(200,200))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_property_float(ctx, "#X:", -1024.0f, &position[0], 1024.0f, 1,0.5f);
            nk_property_float(ctx, "#Y:", -1024.0f, &position[1], 1024.0f, 1,0.5f);
            nk_property_float(ctx, "#Z:", -1024.0f, &position[2], 1024.0f, 1,0.5f);
            nk_combo_end(ctx);
        }

        /* chart combobox */
        sprintf(buffer, "%.1f", chart_selection);
        if (nk_combo_begin_label(ctx, buffer, nk_vec2(200,250))) {
            size_t i = 0;
            static const float values[]={26.0f,13.0f,30.0f,15.0f,25.0f,10.0f,20.0f,40.0f, 12.0f, 8.0f, 22.0f, 28.0f, 5.0f};
            nk_layout_row_dynamic(ctx, 150, 1);
            if (nk_chart_begin(ctx, NK_CHART_COLUMN, NK_LEN(values), 0, 50)) {
                for (i = 0; i < NK_LEN(values); ++i) {
                    nk_flags res = nk_chart_push(ctx, values[i]);
                    if (res & NK_CHART_CLICKED) {
                        chart_selection = values[i];
                        nk_combo_close(ctx);
                    }
                }
                nk_chart_end(ctx);
            }
            nk_combo_end(ctx);
        }

        {
            static int time_selected = 0;
            static int date_selected = 0;
            static struct tm sel_time;
            static struct tm sel_date;
            if (!time_selected || !date_selected) {
                /* keep time and date updated if nothing is selected */
                time_t cur_time = time(0);
                struct tm *n = localtime(&cur_time);
                if (!time_selected)
                    memcpy(&sel_time, n, sizeof(struct tm));
                if (!date_selected)
                    memcpy(&sel_date, n, sizeof(struct tm));
            }

            /* time combobox */
            sprintf(buffer, "%02d:%02d:%02d", sel_time.tm_hour, sel_time.tm_min, sel_time.tm_sec);
            if (nk_combo_begin_label(ctx, buffer, nk_vec2(200,250))) {
                time_selected = 1;
                nk_layout_row_dynamic(ctx, 25, 1);
                sel_time.tm_sec = nk_propertyi(ctx, "#S:", 0, sel_time.tm_sec, 59, 1, 1);
                sel_time.tm_min = nk_propertyi(ctx, "#M:", 0, sel_time.tm_min, 59, 1, 1);
                sel_time.tm_hour = nk_propertyi(ctx, "#H:", 0, sel_time.tm_hour, 23, 1, 1);
                nk_combo_end(ctx);
            }

            /* date combobox */
            sprintf(buffer, "%02d-%02d-%02d", sel_date.tm_mday, sel_date.tm_mon+1, sel_date.tm_year+1900);
            if (nk_combo_begin_label(ctx, buffer, nk_vec2(350,400)))
            {
                int i = 0;
                const char *month[] = {"January", "February", "March",
                    "April", "May", "June", "July", "August", "September",
                    "October", "November", "December"};
                const char *week_days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
                const int month_days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
                int year = sel_date.tm_year+1900;
                int leap_year = (!(year % 4) && ((year % 100))) || !(year % 400);
                int days = (sel_date.tm_mon == 1) ?
                    month_days[sel_date.tm_mon] + leap_year:
                    month_days[sel_date.tm_mon];

                /* header with month and year */
                date_selected = 1;
                nk_layout_row_begin(ctx, NK_DYNAMIC, 20, 3);
                nk_layout_row_push(ctx, 0.05f);
                if (nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_LEFT)) {
                    if (sel_date.tm_mon == 0) {
                        sel_date.tm_mon = 11;
                        sel_date.tm_year = NK_MAX(0, sel_date.tm_year-1);
                    } else sel_date.tm_mon--;
                }
                nk_layout_row_push(ctx, 0.9f);
                sprintf(buffer, "%s %d", month[sel_date.tm_mon], year);
                nk_label(ctx, buffer, NK_TEXT_CENTERED);
                nk_layout_row_push(ctx, 0.05f);
                if (nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT)) {
                    if (sel_date.tm_mon == 11) {
                        sel_date.tm_mon = 0;
                        sel_date.tm_year++;
                    } else sel_date.tm_mon++;
                }
                nk_layout_row_end(ctx);

                /* good old week day formula (double because precision) */
                {int year_n = (sel_date.tm_mon < 2) ? year-1: year;
                int y = year_n % 100;
                int c = year_n / 100;
                int y4 = (int)((float)y / 4);
                int c4 = (int)((float)c / 4);
                int m = (int)(2.6 * (double)(((sel_date.tm_mon + 10) % 12) + 1) - 0.2);
                int week_day = (((1 + m + y + y4 + c4 - 2 * c) % 7) + 7) % 7;

                /* weekdays  */
                nk_layout_row_dynamic(ctx, 35, 7);
                for (i = 0; i < (int)NK_LEN(week_days); ++i)
                    nk_label(ctx, week_days[i], NK_TEXT_CENTERED);

                /* days  */
                if (week_day > 0) nk_spacing(ctx, week_day);
                for (i = 1; i <= days; ++i) {
                    sprintf(buffer, "%d", i);
                    if (nk_button_label(ctx, buffer)) {
                        sel_date.tm_mday = i;
                        nk_combo_close(ctx);
                    }
                }}
                nk_combo_end(ctx);
            }
        }

        nk_tree_pop(ctx);
    }
}
