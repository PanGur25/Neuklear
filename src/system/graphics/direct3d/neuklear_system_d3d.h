/*
 * neuklear_system_d3d.h - what all versions of Direct3D have in common.
 * neuklear_system_graphics.h includes this file itself, it is not meant to be
 * included by programs.
 */
#include "neuklear_system_d3d_shaders.h"

/* Calls a method of an object, in C and in C++. */
#ifdef __cplusplus
#define NKP_COM0(object, method) (object)->method()
#define NKP_COM(object, method, ...) (object)->method(__VA_ARGS__)
#define NKP_ID(id) (id)
#else
#define NKP_COM0(object, method) (object)->lpVtbl->method(object)
#define NKP_COM(object, method, ...) \
    (object)->lpVtbl->method(object, __VA_ARGS__)
#define NKP_ID(id) (&(id))
#endif

#define NKP_RELEASE(object) do { \
    if (object) NKP_COM0(object, Release); \
    (object) = 0; } while (0)

/* A function of a library that only programs with Direct3D load. It stays
 * loaded as long as the program runs. */
static FARPROC
nkp_d3d_function(const char *library, const char *name)
{
    HMODULE module = LoadLibraryA(library);
    return module ? GetProcAddress(module, name) : 0;
}

/* Room for growing data: at least as much as needed, and never less than
 * before. */
static UINT
nkp_d3d_room(UINT has, nk_size needed)
{
    UINT room = has ? has : 65536;
    while (room < needed) room *= 2;
    return room;
}

#ifdef NK_SYSTEM_D3D9
#include "d3d9/neuklear_system_d3d9.h"
#endif
#ifdef NK_SYSTEM_D3D11
#include "d3d11/neuklear_system_d3d11.h"
#endif
#ifdef NK_SYSTEM_D3D12
#include "d3d12/neuklear_system_d3d12.h"
#endif

#include "neuklear_system_d3d_win32.h"
