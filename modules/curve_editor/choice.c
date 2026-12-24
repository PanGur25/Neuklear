/* The chosen points and what is done with all of them. */

static int
nkce_find(const struct nk_curve_editor *e, int curve, int point)
{
    int i;
    for (i = 0; i < e->chosen_count; ++i)
        if (e->chosen[i].curve == curve && e->chosen[i].point == point) return i;
    return -1;
}

static void
nkce_choose(struct nk_curve_editor *e, int curve, int point)
{
    struct nkce_choice *choice;
    if (nkce_find(e, curve, point) >= 0 || e->chosen_count >= NK_CURVE_EDITOR_CHOSEN) return;
    choice = &e->chosen[e->chosen_count++];
    choice->curve = curve;
    choice->point = point;
    choice->from = nk_vec2(0, 0);
}

static void
nkce_forget(struct nk_curve_editor *e, int index)
{
    if (index >= 0) e->chosen[index] = e->chosen[--e->chosen_count];
}

/* The program may have changed the curves since the last frame. */
static void
nkce_check(struct nk_curve_editor *e, const struct nk_curve *curves, int count)
{
    int i;
    for (i = e->chosen_count - 1; i >= 0; --i) {
        const struct nkce_choice *choice = &e->chosen[i];
        if (choice->curve >= count || choice->point >= curves[choice->curve].count ||
            curves[choice->curve].hidden) {
            nkce_forget(e, i);
            e->held = 0;
        }
    }
}

static nk_bool
nkce_remove_chosen(struct nk_curve_editor *e, struct nk_curve *curves)
{
    const nk_bool any = e->chosen_count > 0;
    while (e->chosen_count) { /* from the last one, so that the numbers stay right */
        int i, last = 0;
        for (i = 1; i < e->chosen_count; ++i)
            if (e->chosen[i].point > e->chosen[last].point) last = i;
        nk_curve_remove(&curves[e->chosen[last].curve], e->chosen[last].point);
        nkce_forget(e, last);
    }
    e->held = 0;
    return any;
}

static void
nkce_remember_places(struct nk_curve_editor *e, const struct nk_curve *curves)
{
    int i;
    for (i = 0; i < e->chosen_count; ++i)
        e->chosen[i].from = curves[e->chosen[i].curve].points[e->chosen[i].point];
}

/* Moves all from where they were. No point passes a neighbour that stays. */
static nk_bool
nkce_move_chosen(struct nk_curve_editor *e, struct nk_curve *curves, struct nk_vec2 by)
{
    nk_bool changed = nk_false;
    int i, round;
    for (round = 0; round < 2; ++round) for (i = 0; i < e->chosen_count; ++i) {
        const struct nkce_choice *choice = &e->chosen[i];
        const struct nk_curve *curve = &curves[choice->curve];
        const int k = choice->point;
        if (k > 0 && nkce_find(e, choice->curve, k - 1) < 0)
            by.x = NK_MAX(by.x, curve->points[k - 1].x - choice->from.x);
        if (k + 1 < curve->count && nkce_find(e, choice->curve, k + 1) < 0)
            by.x = NK_MIN(by.x, curve->points[k + 1].x - choice->from.x);
        if (e->most.x > e->least.x)
            by.x = NK_CLAMP(e->least.x - choice->from.x, by.x, e->most.x - choice->from.x);
        if (e->most.y > e->least.y)
            by.y = NK_CLAMP(e->least.y - choice->from.y, by.y, e->most.y - choice->from.y);
    }
    for (i = 0; i < e->chosen_count; ++i) {
        const struct nkce_choice *choice = &e->chosen[i];
        struct nk_vec2 *at = &curves[choice->curve].points[choice->point];
        const struct nk_vec2 now = nk_vec2(choice->from.x + by.x, choice->from.y + by.y);
        changed |= now.x != at->x || now.y != at->y;
        *at = now;
    }
    return changed;
}

/* The next point to the right or left, over the end into the next curve. */
static void
nkce_choose_next(struct nk_curve_editor *e, const struct nk_curve *curves, int count, int step)
{
    int curve = 0, point = -1, i;
    if (e->chosen_count) {
        curve = e->chosen[0].curve;
        point = e->chosen[0].point + step;
    } else point = 0;
    for (i = 0; i <= count; ++i) {
        if (!curves[curve].hidden && point >= 0 && point < curves[curve].count) {
            e->chosen_count = 0;
            nkce_choose(e, curve, point);
            return;
        }
        curve = (curve + (step < 0 ? count - 1 : 1)) % count;
        point = step < 0 ? curves[curve].count - 1 : 0;
    }
}
