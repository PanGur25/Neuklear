/*
 * neuklear_software_x11_frame.h - shows the frame, if possible with memory
 * shared with the X server. neuklear_software_x11.h includes this file itself,
 * it is not meant to be included by programs.
 */

/* Xlib has no user data for error handlers, so this has to be static. It is
 * only used within xl_attach(). */
static int xl_attach_failed;
static int xl_attach_opcode;
static int (*xl_previous_handler)(Display*, XErrorEvent*);

static int
xl_catch_attach_error(Display *display, XErrorEvent *error)
{
    if (error->request_code == xl_attach_opcode) {
        xl_attach_failed = 1;
        return 0;
    }
    return xl_previous_handler ? xl_previous_handler(display, error) : 0;
}

static int
xl_attach(Display *display, XShmSegmentInfo *segment)
{
    int event, error, sent;
    if (!XQueryExtension(display, "MIT-SHM", &xl_attach_opcode, &event, &error))
        return 0;
    XSync(display, False); /* older errors belong to the old handler */
    xl_attach_failed = 0;
    xl_previous_handler = XSetErrorHandler(xl_catch_attach_error);
    sent = XShmAttach(display, segment);
    XSync(display, False); /* the answer has arrived after this */
    XSetErrorHandler(xl_previous_handler);
    return sent && !xl_attach_failed;
}

static int
xl_host_byte_order(void)
{
    const int one = 1;
    return *(const char*)&one ? LSBFirst : MSBFirst;
}

static int
xl_usable(const XImage *i)
{
    return i->bits_per_pixel == 16 || i->bits_per_pixel == 32;
}

static int
xl_create_shared(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    size_t size;
    int attached;
    memset(i, 0, sizeof(*i));
    i->segment = (XShmSegmentInfo*)calloc(1, sizeof(*i->segment));
    if (!i->segment) return 0;
    i->ximage = XShmCreateImage(x->display, x->visual, (unsigned)x->depth,
        ZPixmap, 0, i->segment, w, h);
    if (!i->ximage) goto no_image;
    if (!xl_usable(i->ximage) || i->ximage->byte_order != xl_host_byte_order())
        goto no_segment;
    size = (size_t)i->ximage->bytes_per_line * h;
    i->segment->shmid = shmget(IPC_PRIVATE, size, IPC_CREAT | 0600);
    if (i->segment->shmid < 0) goto no_segment;
    i->segment->shmaddr = (char*)shmat(i->segment->shmid, 0, 0);
    i->segment->readOnly = False;
    attached = i->segment->shmaddr != (char*)-1 &&
        xl_attach(x->display, i->segment);
    /* From now on the segment lives only as long as somebody is attached, so
     * nothing stays behind, not even after a crash. */
    shmctl(i->segment->shmid, IPC_RMID, 0);
    if (!attached) {
        if (i->segment->shmaddr != (char*)-1) shmdt(i->segment->shmaddr);
        goto no_segment;
    }
    i->ximage->data = i->segment->shmaddr;
    return 1;

no_segment:
    i->ximage->data = 0;
    XDestroyImage(i->ximage);
no_image:
    free(i->segment);
    memset(i, 0, sizeof(*i));
    return 0;
}

static int
xl_create_plain(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    memset(i, 0, sizeof(*i));
    i->ximage = XCreateImage(x->display, x->visual, (unsigned)x->depth,
        ZPixmap, 0, 0, w, h, 32, 0);
    if (!i->ximage) return 0;
    if (xl_usable(i->ximage))
        i->ximage->data = (char*)malloc(
            (size_t)i->ximage->bytes_per_line * h);
    if (!i->ximage->data) {
        XDestroyImage(i->ximage);
        i->ximage = 0;
        return 0;
    }
    /* we write in our own byte order, XPutImage() swaps if need be */
    i->ximage->byte_order = xl_host_byte_order();
    return 1;
}

static int
xl_create_image(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    if (x->try_shared) {
        if (xl_create_shared(x, i, w, h)) return 1;
        x->try_shared = 0;
    }
    return xl_create_plain(x, i, w, h);
}

static void
xl_destroy_image(struct nk_software_x11 *x, struct xl_image *i)
{
    if (!i->ximage) return;
    if (i->segment) {
        XShmDetach(x->display, i->segment);
        XSync(x->display, False);
        i->ximage->data = 0;
        XDestroyImage(i->ximage);
        shmdt(i->segment->shmaddr);
        free(i->segment);
    } else {
        XDestroyImage(i->ximage); /* frees the pixels as well */
    }
    memset(i, 0, sizeof(*i));
}

/* Position and size of a channel mask, in the terms of nk_software_pl. */
static int
xl_channel(unsigned long mask, unsigned char *shift, unsigned char *loss)
{
    int low = 0, bits = 0;
    if (!mask) return 0;
    while (!(mask & 1)) { mask >>= 1; ++low; }
    while (mask & 1) { mask >>= 1; ++bits; }
    if (mask) return 0; /* not one contiguous group */
    if (bits > 8) { /* deep colour: use the upper 8 bits */
        low += bits - 8;
        bits = 8;
    }
    *shift = (unsigned char)low;
    *loss = (unsigned char)(8 - bits);
    return 1;
}

NK_API struct nk_software_x11_frame
nk_software_x11_get_frame(const struct nk_software_x11 *x)
{
    struct nk_software_x11_frame f;
    const XImage *i = x->image.ximage;
    f.pixels = i->data;
    f.width = (unsigned)i->width;
    f.height = (unsigned)i->height;
    f.pitch = (unsigned)i->bytes_per_line;
    f.format = x->format;
    return f;
}

static enum nk_software_x11_result
xl_resize(struct nk_software_x11 *x, struct nk_software_context *r,
    int w, int h)
{
    struct xl_image next;
    struct nk_software_x11_frame f;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w == x->image.ximage->width && h == x->image.ximage->height)
        return NK_SOFTWARE_X11_USED;
    /* The renderer always has a valid frame: the old one goes last. */
    if (!xl_create_image(x, &next, (unsigned)w, (unsigned)h))
        return NK_SOFTWARE_X11_FAILED;
    xl_destroy_image(x, &x->image);
    x->image = next;
    f = nk_software_x11_get_frame(x);
    nk_software_resize_fb(r, f.pixels, f.width, f.height, f.pitch, f.format);
    return NK_SOFTWARE_X11_USED;
}

/* The pixels may not be changed before the next XSync(). */
static void
xl_put_image(struct nk_software_x11 *x, Window window,
    const struct xl_image *image)
{
    XImage *i = image->ximage;
    if (image->segment)
        XShmPutImage(x->display, window, x->gc, i, 0, 0, 0, 0,
            (unsigned)i->width, (unsigned)i->height, False);
    else
        XPutImage(x->display, window, x->gc, i, 0, 0, 0, 0,
            (unsigned)i->width, (unsigned)i->height);
}

NK_API void
nk_software_x11_present(struct nk_software_x11 *x)
{
    xl_put_image(x, x->window, &x->image);
    /* requests are carried out in order, hence the server has finished
     * reading the shared memory once it answers this */
    XSync(x->display, False);
}
