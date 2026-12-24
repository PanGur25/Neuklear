/*
 * neuklear_system_card_textures.h - the letters and the pictures of
 * neuklear_software.h on the graphics card. neuklear_system_card.h includes this
 * file itself, it is not meant to be included by programs.
 */

struct nkp_texture {
    struct nkp_texture *next;
    const struct rfb_picture *picture; /* 0: it was released */
    unsigned number; /* of the picture when it was copied */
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
 * the edge of a picture would shine through when it is stretched. */
static nk_handle
nkp_add_picture(struct nkp_card *card, const struct rfb_picture *p)
{
    const nk_size size = (nk_size)p->width * (nk_size)p->height * 4;
    nk_byte *rgba = (nk_byte*)malloc(size);
    nk_handle name = nk_handle_ptr(0);
    nk_size i;
    if (!rgba) return name;
    for (i = 0; i < size; i += 4) {
        const unsigned opacity = p->pixels[i+3];
        if (opacity == 255) { /* often all of them */
            memcpy(rgba + i, p->pixels + i, 4);
            continue;
        }
        rgba[i] = (nk_byte)rfb_mix(p->pixels[i], 0, opacity);
        rgba[i+1] = (nk_byte)rfb_mix(p->pixels[i+1], 0, opacity);
        rgba[i+2] = (nk_byte)rfb_mix(p->pixels[i+2], 0, opacity);
        rgba[i+3] = (nk_byte)opacity;
    }
    name = card->call->add_texture(card, rgba, p->width, p->height, 1);
    free(rgba);
    return name;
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
}

/* The copy of a picture on the card. Its pointer is 0 if there is none. */
static nk_handle
nkp_find_copy(struct nkp_card *card, const struct rfb_picture *p)
{
    struct nkp_texture *t, *old;
    for (old = card->textures; old && old->picture != p;) old = old->next;
    if (old && old->number == p->number) return old->name;
    t = (struct nkp_texture*)calloc(1, sizeof(*t));
    if (!t) return old ? old->name : nk_handle_ptr(0);
    t->picture = p;
    t->number = p->number;
    t->name = nkp_add_picture(card, p);
    if (old && !t->name.ptr) { /* the old view stays, once more in the next frame */
        free(t);
        return old->name;
    }
    if (old) old->picture = 0; /* the card may still draw with it */
    t->next = card->textures;
    card->textures = t;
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
    else if (p) part->texture = nkp_find_copy(card, p);
    else part->texture = card->call->find_texture(card, image);
}
