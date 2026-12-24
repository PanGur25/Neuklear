/*
 * neuklear_system_card_textures.h - the letters and the pictures of
 * neuklear_software.h on the graphics card. neuklear_system_card.h includes this
 * file itself, it is not meant to be included by programs.
 */

struct nkp_texture {
    struct nkp_texture *next;
    const struct rfb_picture *picture; /* 0: it was released */
    unsigned number; /* of the picture when it was copied */
    int has_smaller; /* the smaller copies belong to these pixels too */
    nk_handle name; /* its pointer is 0 if the card cannot hold it */
};

/* The letters again if the font is another one than in the last frame. */
static void
nkp_update_letters(struct nkp_card *card, const struct rfb_atlas *atlas)
{
    const nk_size count = (nk_size)atlas->width * (nk_size)atlas->height;
    nk_byte *rgba;
    nk_size i;
    if (card->letters.ptr && card->letters_number == atlas->number) return;
    rgba = (nk_byte*)malloc(count * 4);
    if (!rgba) return; /* once more in the next frame */
    for (i = 0; i < count; ++i) memset(rgba + i * 4, atlas->cover[i], 4);
    if (card->letters.ptr) card->call->remove_texture(card, card->letters);
    card->letters = card->call->add_texture(card, rgba, atlas->width,
        atlas->height, 0);
    card->letters_number = atlas->number;
    free(rgba);
}

/* Colours are multiplied by their opacity, otherwise the invisible pixels at
 * the edge of a picture would shine through when it is stretched. Returns NULL
 * without memory. */
static const nk_byte*
nkp_get_pixels(struct nkp_card *card, const struct rfb_picture *p)
{
    const nk_size size = (nk_size)p->width * (nk_size)p->height * 4;
    const nk_byte *from = p->pixels;
    unsigned all = 255;
    nk_byte *to;
    nk_size i;
    for (i = 3; i < size; i += 4) all &= from[i];
    if (all == 255) return from; /* as is usual for a picture that changes */
    if (card->pixels_room < size) {
        free(card->pixels);
        card->pixels = (nk_byte*)malloc(size);
        card->pixels_room = card->pixels ? size : 0;
    }
    to = card->pixels;
    if (!to) return 0;
    for (i = 0; i < size; i += 4) {
        const unsigned opacity = from[i+3];
        to[i] = (nk_byte)rfb_mix(from[i], 0, opacity);
        to[i+1] = (nk_byte)rfb_mix(from[i+1], 0, opacity);
        to[i+2] = (nk_byte)rfb_mix(from[i+2], 0, opacity);
        to[i+3] = (nk_byte)opacity;
    }
    return to;
}

/* Whether something of the part has fewer pixels than the picture there. */
static int
nkp_is_reduced(const struct nkp_card *card, const struct nkp_part *part,
    int width, int height)
{
    const struct nkp_vertex *corners =
        (const struct nkp_vertex*)nk_buffer_memory_const(&card->corners);
    const nk_draw_index *order =
        (const nk_draw_index*)nk_buffer_memory_const(&card->order) + part->first;
    unsigned i;
    int side;
    for (i = 0; i + 2 < part->count; i += 3) {
        for (side = 0; side < 3; ++side) {
            const struct nkp_vertex *a = corners + order[i + (unsigned)side];
            const struct nkp_vertex *b = corners + order[i + (unsigned)(side + 1) % 3];
            const float x = b->at[0] - a->at[0], y = b->at[1] - a->at[1];
            const float u = (b->uv[0] - a->uv[0]) * (float)width;
            const float v = (b->uv[1] - a->uv[1]) * (float)height;
            if (u * u + v * v > (x * x + y * y) * 1.0001f) return 1;
        }
    }
    return 0;
}

/* Another picture may get the same address later, so the texture has to be told
 * apart from it at once. It is deleted when the next view is drawn. */
static void
nkp_card_remove_image(struct nkp_renderer *r, struct nk_software_context *gui,
    struct nk_image image)
{
    struct nkp_card *card = (struct nkp_card*)r;
    struct nkp_texture *t;
    for (t = card->textures; t; t = t->next)
        if (t->picture == image.handle.ptr) t->picture = 0;
    nk_software_remove_image(gui, image);
}

static void
nkp_delete_forgotten(struct nkp_card *card)
{
    struct nkp_texture **link = &card->textures;
    while (*link) {
        struct nkp_texture *t = *link;
        if (t->picture) {
            link = &t->next;
            continue;
        }
        *link = t->next;
        if (t->name.ptr) card->call->remove_texture(card, t->name);
        free(t);
    }
}

static void
nkp_delete_textures(struct nkp_card *card)
{
    struct nkp_texture *t;
    for (t = card->textures; t; t = t->next) t->picture = 0;
    nkp_delete_forgotten(card);
    if (card->letters.ptr) card->call->remove_texture(card, card->letters);
    card->letters = nk_handle_ptr(0);
    free(card->pixels);
    card->pixels = 0;
    card->pixels_room = 0;
}

/* The copy of a picture on the card. Its pointer is 0 if there is none. Pictures
 * that change in every frame get new pixels at the same place, and smaller copies
 * only where they are needed. */
static nk_handle
nkp_find_copy(struct nkp_card *card, const struct rfb_picture *p, int is_reduced)
{
    struct nkp_texture *t = card->textures;
    const nk_byte *pixels;
    while (t && t->picture != p) t = t->next;
    if (t && t->number == p->number && (t->has_smaller || !is_reduced || !t->name.ptr))
        return t->name;
    pixels = nkp_get_pixels(card, p);
    if (!pixels) return t ? t->name : nk_handle_ptr(0); /* once more in the next frame */
    if (!t) {
        t = (struct nkp_texture*)calloc(1, sizeof(*t));
        if (!t) return nk_handle_ptr(0);
        t->picture = p;
        t->next = card->textures;
        card->textures = t;
    }
    if (!t->name.ptr) {
        t->name = card->call->add_texture(card, pixels, p->width, p->height, 1);
        is_reduced = 1; /* it has all of them */
    } else if (!card->call->update_texture(card, t->name, pixels, p->width, p->height,
        is_reduced)) return t->name; /* the old view stays */
    t->number = p->number;
    t->has_smaller = is_reduced;
    return t->name;
}

/* The texture that an image of the interface means and how it is drawn. */
static void
nkp_find_texture(struct nkp_card *card, const struct nk_software_context *gui,
    nk_handle image, struct nkp_part *part)
{
    const struct rfb_picture *p = image.ptr ? rfb_find_picture(gui, image.ptr) : 0;
    part->straight = image.ptr && !p; /* one of the program */
    part->sharp = p && p->sharp;
    if (!image.ptr) part->texture = card->letters;
    else if (p) part->texture = nkp_find_copy(card, p,
        nkp_is_reduced(card, part, p->width, p->height));
    else part->texture = card->call->find_texture(card, image);
}
