/*
 * neuklear_system_cocoa_classes.h - the classes of the window and of the view
 * inside of it. neuklear_system_cocoa.h includes this file itself, it is not
 * meant to be included by programs.
 */

static BOOL
nkp_yes(id self, SEL method)
{
    (void)self; (void)method;
    return YES;
}

/* A window of the dock never becomes the one with the keyboard. Without this
 * the first click would only wake the program up. */
static BOOL
nkp_accepts_first_click(id view, SEL method, id event)
{
    const struct nk_system *p = nkp_of(view);
    (void)method; (void)event;
    return p && nkp_find_child(p, view) ? YES : NO;
}

/* Paints what was drawn in the last frame. */
static void
nkp_draw_view(id view, SEL method, CGRect dirty)
{
    struct nk_system *p = nkp_of(view);
    CGContextRef context;
    CGColorSpaceRef colors;
    CGDataProviderRef data;
    CGImageRef image = 0;
    const struct nkp_child *child;
    const void *pixels;
    size_t width, height;
    (void)method; (void)dirty;
    if (!p || !p->renderer) return; /* the window is just being made */
    child = nkp_find_child(p, view);
    if (!child && !p->renderer->call->uses_frame) return;
    pixels = child ? child->pane.pixels : p->pixels;
    width = (size_t)(child ? child->width : p->width);
    height = (size_t)(child ? child->height : p->height);
    if (!pixels) return;
    context = NKP_CALL(CGContextRef, (id, SEL))(nkp_send(
        NKP_CLASS("NSGraphicsContext"), "currentContext"),
        NKP_SEL("CGContext"));
    if (!context) return;
    colors = CGColorSpaceCreateDeviceRGB();
    data = CGDataProviderCreateWithData(0, pixels, width * height * 4, 0);
    if (colors && data)
        image = CGImageCreate(width, height, 8, 32, width * 4, colors,
            (CGBitmapInfo)
            ((unsigned)kCGImageAlphaNoneSkipFirst |
            (unsigned)kCGBitmapByteOrder32Host), data, 0, false,
            kCGRenderingIntentDefault);
    if (image) {
        /* y goes down in our view, but up in a picture */
        CGContextSaveGState(context);
        CGContextTranslateCTM(context, 0, (CGFloat)height);
        CGContextScaleCTM(context, 1, -1);
        CGContextSetInterpolationQuality(context, kCGInterpolationNone);
        CGContextDrawImage(context, CGRectMake(0, 0, (CGFloat)width,
            (CGFloat)height), image);
        CGContextRestoreGState(context);
        CGImageRelease(image);
    }
    if (data) CGDataProviderRelease(data);
    if (colors) CGColorSpaceRelease(colors);
}

/* The program decides whether the window closes. */
static BOOL
nkp_should_close(id delegate, SEL method, id window)
{
    struct nk_system *p = nkp_of(delegate);
    (void)method; (void)window;
    if (p && !p->family.blocked) p->closing = 1;
    return NO;
}

static void
nkp_lost_focus(id delegate, SEL method, id message)
{
    struct nk_system *p = nkp_of(delegate);
    (void)method; (void)message;
    if (p && p->gui) nkp_release_everything(p);
}

static Class
nkp_new_class(const char *name, const char *parent)
{
    Class made = objc_allocateClassPair(objc_getClass(parent), name, 0);
    /* the alignment is a power of two */
    if (made) class_addIvar(made, "system", sizeof(void*),
        sizeof(void*) == 8 ? 3 : 2, "^v");
    return made;
}

/* The classes of our view and of the delegate of our window, made once. The
 * strings describe result, object, method name and arguments. */
static int
nkp_make_classes(Class *view, Class *delegate)
{
    static const char *const mouse[] = {
        "mouseDown:", "mouseUp:", "mouseMoved:", "mouseDragged:",
        "rightMouseDown:", "rightMouseUp:", "rightMouseDragged:",
        "otherMouseDown:", "otherMouseUp:", "otherMouseDragged:",
        "mouseEntered:", "mouseExited:", "scrollWheel:"
    };
    size_t i;
    *view = objc_getClass("NeuklearSystemView");
    *delegate = objc_getClass("NeuklearSystemDelegate");
    if (!*view) {
        *view = nkp_new_class("NeuklearSystemView", "NSView");
        if (!*view) return 0;
        for (i = 0; i < sizeof(mouse) / sizeof(mouse[0]); ++i)
            class_addMethod(*view, NKP_SEL(mouse[i]), (IMP)nkp_mouse_event,
                "v@:@");
        class_addMethod(*view, NKP_SEL("drawRect:"), (IMP)nkp_draw_view,
            "v@:{CGRect={CGPoint=dd}{CGSize=dd}}");
        class_addMethod(*view, NKP_SEL("isFlipped"), (IMP)nkp_yes, "c@:");
        class_addMethod(*view, NKP_SEL("isOpaque"), (IMP)nkp_yes, "c@:");
        class_addMethod(*view, NKP_SEL("acceptsFirstResponder"), (IMP)nkp_yes,
            "c@:");
        class_addMethod(*view, NKP_SEL("acceptsFirstMouse:"),
            (IMP)nkp_accepts_first_click, "c@:@");
        nkp_add_text_methods(*view);
        objc_registerClassPair(*view);
    }
    if (!*delegate) {
        *delegate = nkp_new_class("NeuklearSystemDelegate", "NSObject");
        if (!*delegate) return 0;
        class_addMethod(*delegate, NKP_SEL("windowShouldClose:"),
            (IMP)nkp_should_close, "c@:@");
        class_addMethod(*delegate, NKP_SEL("windowDidResignKey:"),
            (IMP)nkp_lost_focus, "v@:@");
        objc_registerClassPair(*delegate);
    }
    return 1;
}
