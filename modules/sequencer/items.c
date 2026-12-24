/* The items, without anything that is seen. */

NK_API void
nk_sequence_item_init(struct nk_sequence_item *item, const char *name, int start, int end)
{
    memset(item, 0, sizeof(*item));
    strncpy(item->name, name, sizeof(item->name) - 1);
    item->start = start;
    item->end = NK_MAX(end, start + 1);
    item->color = nk_rgb(130, 126, 172);
    nk_curve_editor_init(&item->editor);
    item->editor.fixed_x = nk_true;
    item->editor.step.x = 1; /* whole frames */
    item->editor.grid = 0;   /* the rows have one */
}

NK_API struct nk_curve*
nk_sequence_item_curve(struct nk_sequence_item *item, const char *name, struct nk_color color)
{
    struct nk_curve *curve;
    if (item->curve_count >= NK_SEQUENCER_CURVES) return 0;
    curve = &item->curves[item->curve_count++];
    nk_curve_init(curve, name, color, NK_CURVE_SMOOTH);
    return curve;
}

NK_API void
nk_sequencer_init(struct nk_sequencer *s, int frame_min, int frame_max)
{
    memset(s, 0, sizeof(*s));
    s->frame = s->frame_min = frame_min;
    s->frame_max = NK_MAX(frame_max, frame_min + 1);
    s->selected = -1;
    s->names_width = 200;
    s->row_height = 20;
    s->curves_height = 300;
    nk_zoom_slider_init(&s->view);
}

NK_API struct nk_sequence_item*
nk_sequencer_insert(struct nk_sequencer *s, int index, const struct nk_sequence_item *item)
{
    struct nk_sequence_item copy;
    int i;
    if (s->count >= NK_SEQUENCER_ITEMS) return 0;
    copy = *item; /* it might be one of ours */
    index = NK_CLAMP(0, index, s->count);
    for (i = s->count; i > index; --i) s->items[i] = s->items[i - 1];
    s->items[index] = copy;
    s->items[index].editor.held = 0;
    s->items[index].editor.chosen_count = 0;
    s->count++;
    if (s->selected >= index) s->selected++;
    return &s->items[index];
}

NK_API struct nk_sequence_item*
nk_sequencer_add(struct nk_sequencer *s, const struct nk_sequence_item *item)
{
    return nk_sequencer_insert(s, s->count, item);
}

NK_API void
nk_sequencer_remove(struct nk_sequencer *s, int index)
{
    int i;
    if (index < 0 || index >= s->count) return;
    s->count--;
    for (i = index; i < s->count; ++i) s->items[i] = s->items[i + 1];
    if (s->selected == index) s->selected = -1;
    else if (s->selected > index) s->selected--;
    s->held = 0;
}

NK_API void
nk_sequencer_look_at(struct nk_sequencer *s, float first, float last)
{
    const float low = (float)s->frame_min, all = (float)NK_MAX(s->frame_max - s->frame_min, 1);
    s->view.begin = NK_CLAMP(0.0f, (first - low) / all, 1.0f);
    s->view.end = NK_CLAMP(s->view.begin, (last - low) / all, 1.0f);
}
