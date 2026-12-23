/*
 * neuklear_objc.h - calls Objective-C methods from plain C, for the macOS part
 * of neuklear_system.h. That part includes this file itself, it is not meant
 * to be included by programs.
 *
 * With this a program for macOS stays an ordinary .c file. A method call is a
 * call of objc_msgSend() with the object and the name of the method in front of
 * the arguments; it has to be converted to the exact type of the method first.
 */
#include <objc/message.h>
#include <objc/runtime.h>

/* The start and the end of an autorelease pool; exported by the runtime, but
 * not declared in its headers. */
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);

#define NKP_CLASS(name) ((id)objc_getClass(name))
#define NKP_SEL(name) sel_registerName(name)

/* A method with this result and these types of arguments. */
#define NKP_CALL(result, arguments) ((result (*)arguments)objc_msgSend)

static id
nkp_send(id object, const char *method)
{
    return NKP_CALL(id, (id, SEL))(object, NKP_SEL(method));
}

static id
nkp_send_id(id object, const char *method, id a)
{
    return NKP_CALL(id, (id, SEL, id))(object, NKP_SEL(method), a);
}

static void
nkp_send_bool(id object, const char *method, BOOL a)
{
    NKP_CALL(void, (id, SEL, BOOL))(object, NKP_SEL(method), a);
}

static long
nkp_get_long(id object, const char *method)
{
    return NKP_CALL(long, (id, SEL))(object, NKP_SEL(method));
}

static BOOL
nkp_get_bool(id object, const char *method)
{
    return NKP_CALL(BOOL, (id, SEL))(object, NKP_SEL(method));
}

static double
nkp_get_double(id object, const char *method)
{
    return NKP_CALL(CGFloat, (id, SEL))(object, NKP_SEL(method));
}

static CGRect
nkp_get_rect(id object, const char *method)
{
#if defined(__x86_64__)
    /* large results have a function of their own there */
    return ((CGRect (*)(id, SEL))objc_msgSend_stret)(object, NKP_SEL(method));
#else
    return NKP_CALL(CGRect, (id, SEL))(object, NKP_SEL(method));
#endif
}

/* A method that turns a rectangle into another one. */
static CGRect
nkp_move_rect(id object, const char *method, CGRect r)
{
#if defined(__x86_64__)
    return ((CGRect (*)(id, SEL, CGRect))objc_msgSend_stret)(object,
        NKP_SEL(method), r);
#else
    return NKP_CALL(CGRect, (id, SEL, CGRect))(object, NKP_SEL(method), r);
#endif
}

/* An element of an NSArray. */
static id
nkp_at_index(id array, long index)
{
    return NKP_CALL(id, (id, SEL, unsigned long))(array,
        NKP_SEL("objectAtIndex:"), (unsigned long)index);
}

/* An NSString; release it. Returns NULL if the text is not UTF-8. */
static id
nkp_string(const char *text, size_t length)
{
    return NKP_CALL(id, (id, SEL, const void*, unsigned long, unsigned long))(
        nkp_send(NKP_CLASS("NSString"), "alloc"),
        NKP_SEL("initWithBytes:length:encoding:"), text, (unsigned long)length,
        4ul /* NSUTF8StringEncoding */);
}

/* The text of an NSString; lives as long as the autorelease pool. */
static const char*
nkp_string_text(id string)
{
    return string ? NKP_CALL(const char*, (id, SEL))(string,
        NKP_SEL("UTF8String")) : 0;
}
