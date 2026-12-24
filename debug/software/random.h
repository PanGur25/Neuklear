/*
 * random.h - random commands. Part of test_software.c.
 */

static nk_uint dice_state;
static nk_uint dice(void)
{
    /* xorshift32, G. Marsaglia, "Xorshift RNGs", 2003 */
    dice_state ^= dice_state << 13;
    dice_state ^= dice_state >> 17;
    dice_state ^= dice_state << 5;
    return dice_state;
}
static short wild(void)
{
    static const short special[] =
        {-32768, -32767, -1, 0, 1, 63, 64, 65, 32766, 32767};
    switch (dice() % 4) {
    case 0: return (short)((int)(dice() % 65536) - 32768);
    case 1: return special[dice() % 10];
    default: return (short)((int)(dice() % 120) - 30);
    }
}
static nk_ushort wild_size(void)
{
    static const nk_ushort special[] = {0, 1, 2, 63, 64, 65, 32768, 65535};
    switch (dice() % 4) {
    case 0: return (nk_ushort)(dice() % 65536);
    case 1: return special[dice() % 8];
    default: return (nk_ushort)(dice() % 90);
    }
}
static nk_ushort wild_thickness(void)
{
    return (nk_ushort)(dice() % 8 ? dice() % 12 : wild_size());
}
static struct nk_color wild_color(void)
{
    const nk_uint v = dice();
    return nk_rgba((int)(v & 255), (int)(v >> 8 & 255), (int)(v >> 16 & 255),
        (dice() % 2) ? 255 : (int)(v >> 24));
}

static void random_command(struct nk_command_buffer *b,
    const struct nk_user_font *font, struct nk_image img)
{
    /* the push functions take floats and cannot overflow a short here */
    const float x = wild(), y = wild(), w = wild_size(), h = wild_size();
    const struct nk_color c = wild_color();
    /* thickness 0 is dropped by Neuklear, 0.5 arrives as 0 */
    const float t = (float)wild_thickness() + 0.5f;
    float v[2 * 64];
    int i, n = (int)(dice() % 64) + 1;
    for (i = 0; i < 128; ++i) v[i] = wild();
    switch (dice() % 18) {
    case 0: nk_push_scissor(b, nk_rect(x, y, w, h)); break;
    case 1: nk_stroke_line(b, v[0], v[1], v[2], v[3], t, c); break;
    case 2: nk_stroke_curve(b, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], t, c); break;
    case 3: nk_stroke_rect(b, nk_rect(x, y, w, h), wild_size(), t, c); break;
    case 4: nk_fill_rect(b, nk_rect(x, y, w, h), wild_size(), c); break;
    case 5: nk_fill_rect(b, nk_rect(x, y, w, h), 0, c); break;
    case 6: nk_fill_rect_multi_color(b, nk_rect(x, y, w, h), c, wild_color(),
        wild_color(), wild_color()); break;
    case 7: nk_stroke_circle(b, nk_rect(x, y, w, h), t, c); break;
    case 8: nk_fill_circle(b, nk_rect(x, y, w, h), c); break;
    case 9: nk_stroke_arc(b, x, y, w, v[0] / 7, v[1] / 7, t, c); break;
    case 10: nk_fill_arc(b, x, y, w, v[0] / 7, v[1] / 7, c); break;
    case 11: nk_stroke_triangle(b, v[0], v[1], v[2], v[3], v[4], v[5], t, c); break;
    case 12: nk_fill_triangle(b, v[0], v[1], v[2], v[3], v[4], v[5], c); break;
    case 13: nk_stroke_polygon(b, v, n, t, c); break;
    case 14: nk_fill_polygon(b, v, n, c); break;
    case 15: nk_stroke_polyline(b, v, n, t, c); break;
    case 16: {
        char text[33];
        struct nk_user_font other = *font;
        struct nk_command_text *cmd;
        for (i = 0; i < 32; ++i)
            text[i] = (char)(dice() % 3 ? 32 + dice() % 95 : dice() % 256);
        cmd = (struct nk_command_text*)nk_command_buffer_push(b,
            NK_COMMAND_TEXT, sizeof(*cmd) + 33);
        if (!cmd) break;
        cmd->x = wild(); cmd->y = wild(); cmd->w = cmd->h = 0;
        cmd->font = font;
        cmd->background = c; cmd->foreground = c;
        cmd->height = dice() % 2 ? other.height : (float)wild_size() / 100;
        cmd->length = (int)(dice() % 33);
        memcpy(cmd->string, text, (size_t)cmd->length);
        cmd->string[cmd->length] = 0;
    } break;
    default:
        for (i = 0; i < 4; ++i)
            img.region[i] = (nk_ushort)(dice() % 2 ? wild_size() : dice() % 200);
        nk_draw_image(b, nk_rect(x, y, w, h), &img, c);
        break;
    }
}

static void test_random(unsigned long seed, long count)
{
    long done = 0;
    int round = 0;
    dice_state = (nk_uint)(seed * 2654435761u) | 1u;
    while (done < count) {
        struct nk_software_pl pl = round % 3 == 0 ? argb() :
            round % 3 == 1 ? rgb565() : rgb332();
        struct frame f = frame_new((int)(dice() % 90) + 1,
            (int)(dice() % 90) + 1, (int)(dice() % 9), pl);
        struct nk_software_context *r = open_frame(&f);
        const struct nk_image img = r->fonts->made.cursors[0].img;
        int i, k;
        for (k = 0; k < 10 && done < count; ++k) {
            struct nk_command_buffer *b = paper(r);
            for (i = 0; i < 100; ++i, ++done)
                random_command(b, r->ctx.style.font, img);
            show(r, wild_color());
            if (!guards_ok(&f)) {
                printf("  seed %lu, frame %d.%d\n", seed, round, k);
                CHECK(!"guard bytes");
                break;
            }
        }
        close_frame(r, &f);
        ++round;
    }
    printf("  seed %lu: %ld commands\n", seed, done);
}
