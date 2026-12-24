/* The section "Chart". */

static void
overview_chart(struct nk_context *ctx)
{
    if (nk_tree_push(ctx, NK_TREE_TAB, "Chart", NK_MINIMIZED))
    {
        /* Chart Widgets
         * This library has two different rather simple charts. The line and the
         * column chart. Both provide a simple way of visualizing values and
         * have a retained mode and immediate mode API version. For the retain
         * mode version `nk_plot` and `nk_plot_function` you either provide
         * an array or a callback to call to handle drawing the graph.
         * For the immediate mode version you start by calling `nk_chart_begin`
         * and need to provide min and max values for scaling on the Y-axis.
         * and then call `nk_chart_push` to push values into the chart.
         * Finally `nk_chart_end` needs to be called to end the process. */
        float id = 0;
        static int col_index = -1;
        static int line_index = -1;
        static nk_bool show_markers = nk_true;
        float step = (2*3.141592654f) / 32;

        int i;
        int index = -1;

        /* line chart */
        id = 0;
        index = -1;
        nk_layout_row_dynamic(ctx, 15, 1);
        nk_checkbox_label(ctx, "Show markers", &show_markers);
        nk_layout_row_dynamic(ctx, 100, 1);
        ctx->style.chart.show_markers = show_markers;
        if (nk_chart_begin(ctx, NK_CHART_LINES, 32, -1.0f, 1.0f)) {
            for (i = 0; i < 32; ++i) {
                nk_flags res = nk_chart_push(ctx, (float)cos(id));
                if (res & NK_CHART_HOVERING)
                    index = (int)i;
                if (res & NK_CHART_CLICKED)
                    line_index = (int)i;
                id += step;
            }
            nk_chart_end(ctx);
        }

        if (index != -1)
            nk_tooltipf(ctx, "Value: %.2f", (float)cos((float)index*step));
        if (line_index != -1) {
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_labelf(ctx, NK_TEXT_LEFT, "Selected value: %.2f", (float)cos((float)index*step));
        }

        /* column chart */
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_chart_begin(ctx, NK_CHART_COLUMN, 32, 0.0f, 1.0f)) {
            for (i = 0; i < 32; ++i) {
                nk_flags res = nk_chart_push(ctx, (float)fabs(sin(id)));
                if (res & NK_CHART_HOVERING)
                    index = (int)i;
                if (res & NK_CHART_CLICKED)
                    col_index = (int)i;
                id += step;
            }
            nk_chart_end(ctx);
        }
        if (index != -1)
            nk_tooltipf(ctx, "Value: %.2f", (float)fabs(sin(step * (float)index)));
        if (col_index != -1) {
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_labelf(ctx, NK_TEXT_LEFT, "Selected value: %.2f", (float)fabs(sin(step * (float)col_index)));
        }

        /* mixed chart */
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_chart_begin(ctx, NK_CHART_COLUMN, 32, 0.0f, 1.0f)) {
            nk_chart_add_slot(ctx, NK_CHART_LINES, 32, -1.0f, 1.0f);
            nk_chart_add_slot(ctx, NK_CHART_LINES, 32, -1.0f, 1.0f);
            for (id = 0, i = 0; i < 32; ++i) {
                nk_chart_push_slot(ctx, (float)fabs(sin(id)), 0);
                nk_chart_push_slot(ctx, (float)cos(id), 1);
                nk_chart_push_slot(ctx, (float)sin(id), 2);
                id += step;
            }
        }
        nk_chart_end(ctx);

        /* mixed colored chart */
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_chart_begin_colored(ctx, NK_CHART_LINES, nk_rgb(255,0,0), nk_rgb(150,0,0), 32, 0.0f, 1.0f)) {
            nk_chart_add_slot_colored(ctx, NK_CHART_LINES, nk_rgb(0,0,255), nk_rgb(0,0,150),32, -1.0f, 1.0f);
            nk_chart_add_slot_colored(ctx, NK_CHART_LINES, nk_rgb(0,255,0), nk_rgb(0,150,0), 32, -1.0f, 1.0f);
            for (id = 0, i = 0; i < 32; ++i) {
                nk_chart_push_slot(ctx, (float)fabs(sin(id)), 0);
                nk_chart_push_slot(ctx, (float)cos(id), 1);
                nk_chart_push_slot(ctx, (float)sin(id), 2);
                id += step;
            }
        }
        nk_chart_end(ctx);
        nk_tree_pop(ctx);
    }
}
