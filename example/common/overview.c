#include <limits.h> /* INT_MAX */
#include <time.h> /* struct tm, localtime */

/* The window and its menu. Each section has a file of its own. */
#include "overview/combo.c"
#include "overview/widgets.c"
#include "overview/chart.c"
#include "overview/popup.c"
#include "overview/layout.c"

/* The section "Input": what the mouse does. */
static void
overview_input_state(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Input", NK_MINIMIZED))
    {
        const struct nk_input *in = &ctx->input;
        static const char *button_names[NK_BUTTON_MAX] = {
            "Left", "Middle", "Right", "Double Click", "X1", "X2"
        };
        int i;

        /* Mouse Buttons*/
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Mouse Buttons", NK_TEXT_LEFT);
        nk_layout_row_dynamic(ctx, 20, 2);
        for (i = 0; i < NK_BUTTON_MAX; i++) {
            nk_label(ctx, button_names[i], NK_TEXT_LEFT);
            if (nk_input_is_mouse_pressed(in, (enum nk_buttons)i))
                nk_label(ctx, "Pressed", NK_TEXT_LEFT);
            else if (nk_input_is_mouse_down(in, (enum nk_buttons)i))
                nk_label(ctx, "Down", NK_TEXT_LEFT);
            else if (nk_input_is_mouse_released(in, (enum nk_buttons)i))
                nk_label(ctx, "Released", NK_TEXT_LEFT);
            else
                nk_label(ctx, "Up", NK_TEXT_LEFT);
        }

        /* Mouse Wheel */
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, "Mouse Wheel", NK_TEXT_LEFT);
        nk_layout_row_dynamic(ctx, 20, 2);
        nk_labelf(ctx, NK_TEXT_LEFT, "X: %.2f", in->mouse.scroll_delta.x);
        nk_labelf(ctx, NK_TEXT_LEFT, "Y: %.2f", in->mouse.scroll_delta.y);
        nk_tree_pop(ctx);
    }
}

static int
overview(struct nk_context *ctx)
{
    /* window flags */
    static nk_bool show_menu = nk_true;
    static nk_flags window_flags = NK_WINDOW_TITLE|NK_WINDOW_BORDER|NK_WINDOW_SCALABLE|NK_WINDOW_MOVABLE|NK_WINDOW_MINIMIZABLE|NK_WINDOW_SCROLL_AUTO_HIDE;
    nk_flags actual_window_flags = 0;

    /* widget flags */
    static nk_bool disable_widgets = nk_false;

    /* popups */
    static enum nk_style_header_align header_align = NK_HEADER_RIGHT;
    static nk_bool show_app_about = nk_false;

    /* styles */
    static int current_theme = NK_THEME_DEFAULT;

    /* window flags */
    ctx->style.window.header.align = header_align;

    actual_window_flags = window_flags;
    if (!(actual_window_flags & NK_WINDOW_TITLE))
        actual_window_flags &= ~(NK_WINDOW_MINIMIZABLE|NK_WINDOW_CLOSABLE);
    if (nk_begin(ctx, "Overview", nk_rect(10, 10, 400, 600), actual_window_flags))
    {
        if (show_menu)
        {
            /* menubar */
            enum menu_states {MENU_DEFAULT, MENU_WINDOWS};
            static nk_size mprog = 60;
            static int mslider = 10;
            static nk_bool mcheck = nk_true;
            nk_menubar_begin(ctx);

            /* menu #1 */
            nk_layout_row_begin(ctx, NK_STATIC, 25, 5);
            nk_layout_row_push(ctx, 45);
            if (nk_menu_begin_label(ctx, "MENU", NK_TEXT_LEFT, nk_vec2(120, 200)))
            {
                static size_t prog = 40;
                static int slider = 10;
                static nk_bool check = nk_true;
                nk_layout_row_dynamic(ctx, 25, 1);
                if (nk_menu_item_label(ctx, "Hide", NK_TEXT_LEFT))
                    show_menu = nk_false;
                if (nk_menu_item_label(ctx, "About", NK_TEXT_LEFT))
                    show_app_about = nk_true;
                nk_progress(ctx, &prog, 100, NK_MODIFIABLE);
                nk_slider_int(ctx, 0, &slider, 16, 1);
                nk_checkbox_label(ctx, "check", &check);
                nk_menu_end(ctx);
            }
            /* menu #2 */
            nk_layout_row_push(ctx, 60);
            if (nk_menu_begin_label(ctx, "ADVANCED", NK_TEXT_LEFT, nk_vec2(200, 600)))
            {
                enum menu_state {MENU_NONE,MENU_FILE, MENU_EDIT,MENU_VIEW,MENU_CHART};
                static enum menu_state menu_state = MENU_NONE;
                enum nk_collapse_states state;

                state = (menu_state == MENU_FILE) ? NK_MAXIMIZED: NK_MINIMIZED;
                if (nk_tree_state_push(ctx, NK_TREE_TAB, "FILE", &state)) {
                    menu_state = MENU_FILE;
                    nk_menu_item_label(ctx, "New", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Open", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Save", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Close", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Exit", NK_TEXT_LEFT);
                    nk_tree_pop(ctx);
                } else menu_state = (menu_state == MENU_FILE) ? MENU_NONE: menu_state;

                state = (menu_state == MENU_EDIT) ? NK_MAXIMIZED: NK_MINIMIZED;
                if (nk_tree_state_push(ctx, NK_TREE_TAB, "EDIT", &state)) {
                    menu_state = MENU_EDIT;
                    nk_menu_item_label(ctx, "Copy", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Delete", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Cut", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Paste", NK_TEXT_LEFT);
                    nk_tree_pop(ctx);
                } else menu_state = (menu_state == MENU_EDIT) ? MENU_NONE: menu_state;

                state = (menu_state == MENU_VIEW) ? NK_MAXIMIZED: NK_MINIMIZED;
                if (nk_tree_state_push(ctx, NK_TREE_TAB, "VIEW", &state)) {
                    menu_state = MENU_VIEW;
                    nk_menu_item_label(ctx, "About", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Options", NK_TEXT_LEFT);
                    nk_menu_item_label(ctx, "Customize", NK_TEXT_LEFT);
                    nk_tree_pop(ctx);
                } else menu_state = (menu_state == MENU_VIEW) ? MENU_NONE: menu_state;

                state = (menu_state == MENU_CHART) ? NK_MAXIMIZED: NK_MINIMIZED;
                if (nk_tree_state_push(ctx, NK_TREE_TAB, "CHART", &state)) {
                    size_t i = 0;
                    const float values[]={26.0f,13.0f,30.0f,15.0f,25.0f,10.0f,20.0f,40.0f,12.0f,8.0f,22.0f,28.0f};
                    menu_state = MENU_CHART;
                    nk_layout_row_dynamic(ctx, 150, 1);
                    if (nk_chart_begin(ctx, NK_CHART_COLUMN, NK_LEN(values), 0, 50)) {
                        for (i = 0; i < NK_LEN(values); ++i)
                            nk_chart_push(ctx, values[i]);
                        nk_chart_end(ctx);
                    }
                    nk_tree_pop(ctx);
                } else menu_state = (menu_state == MENU_CHART) ? MENU_NONE: menu_state;
                nk_menu_end(ctx);
            }
            /* menu widgets */
            nk_layout_row_push(ctx, 70);
            nk_progress(ctx, &mprog, 100, NK_MODIFIABLE);
            nk_slider_int(ctx, 0, &mslider, 16, 1);
            nk_checkbox_label(ctx, "check", &mcheck);
            nk_menubar_end(ctx);
        }

        if (show_app_about)
        {
            /* about popup */
            static struct nk_rect s = {20, 100, 300, 190};
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "About", NK_WINDOW_CLOSABLE, s))
            {
                nk_layout_row_dynamic(ctx, 20, 1);
                nk_label(ctx, "Neuklear", NK_TEXT_LEFT);
                nk_label(ctx, "By Micha Mettke", NK_TEXT_LEFT);
                nk_label(ctx, "neuklear is licensed under the public domain License.",  NK_TEXT_LEFT);
                nk_popup_end(ctx);
            } else show_app_about = nk_false;
        }

        /* style selector */
        nk_layout_row_dynamic(ctx, 0, 2);
        {
            const char *themes[NK_THEME_COUNT];
            int new_theme;
            for (new_theme = 0; new_theme < NK_THEME_COUNT; ++new_theme)
                themes[new_theme] = nk_style_get_theme_name((enum nk_theme)new_theme);
            nk_label(ctx, "Style:", NK_TEXT_LEFT);
            new_theme = nk_combo(ctx, themes, NK_THEME_COUNT, current_theme, 25, nk_vec2(200, 200));
            if (new_theme != current_theme) {
                current_theme = new_theme;
                nk_style_set_theme(ctx, (enum nk_theme)current_theme);
            }
        }

        /* window flags */
        if (nk_tree_push(ctx, NK_TREE_TAB, "Window", NK_MINIMIZED)) {
            nk_layout_row_dynamic(ctx, 30, 2);
            nk_checkbox_label(ctx, "Menu", &show_menu);
            nk_checkbox_flags_label(ctx, "Titlebar", &window_flags, NK_WINDOW_TITLE);
            nk_checkbox_flags_label(ctx, "Border", &window_flags, NK_WINDOW_BORDER);
            nk_checkbox_flags_label(ctx, "Resizable", &window_flags, NK_WINDOW_SCALABLE);
            nk_checkbox_flags_label(ctx, "Movable", &window_flags, NK_WINDOW_MOVABLE);
            nk_checkbox_flags_label(ctx, "No Scrollbar", &window_flags, NK_WINDOW_NO_SCROLLBAR);
            nk_checkbox_flags_label(ctx, "Minimizable", &window_flags, NK_WINDOW_MINIMIZABLE);
            nk_checkbox_flags_label(ctx, "Scale Left", &window_flags, NK_WINDOW_SCALE_LEFT);
            nk_checkbox_label(ctx, "Disable widgets", &disable_widgets);
            nk_tree_pop(ctx);
        }

        if (disable_widgets)
            nk_widget_disable_begin(ctx);

        overview_widgets(ctx);
        overview_chart(ctx);
        overview_popup(ctx, &show_menu, &show_app_about);
        overview_layout(ctx);
        overview_input_state(ctx);

        if (disable_widgets)
            nk_widget_disable_end(ctx);
    }
    nk_end(ctx);
    return !nk_window_is_closed(ctx, "Overview");
}
