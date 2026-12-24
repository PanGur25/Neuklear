/** \file neuklear.h
 * \brief main API and documentation file
 *
 * \details
 */
#ifndef NK_NEUKLEAR_H_
#define NK_NEUKLEAR_H_

#ifdef __cplusplus
extern "C" {
#endif

/* The parts below are pieces of this one header: their order matters and
   none of them can be included on its own. */
#include "api/core/neuklear_config.h"
#include "api/core/neuklear_types.h"
#include "api/ui/context/neuklear_context.h"
#include "api/ui/context/neuklear_input.h"
#include "api/ui/context/neuklear_input_scan.h"
#include "api/ui/context/neuklear_input_pad.h"
#include "api/ui/focus/neuklear_id.h"
#include "api/draw/neuklear_drawing.h"
#include "api/ui/window/neuklear_window.h"
#include "api/ui/window/neuklear_layout.h"
#include "api/ui/window/neuklear_group.h"
#include "api/ui/window/neuklear_tree.h"
#include "api/ui/widgets/neuklear_widgets.h"
#include "api/ui/focus/neuklear_focus.h"
#include "api/ui/widgets/neuklear_property.h"
#include "api/ui/widgets/neuklear_edit.h"
#include "api/ui/widgets/neuklear_chart.h"
#include "api/ui/window/neuklear_popup.h"
#include "api/ui/widgets/neuklear_combo.h"
#include "api/ui/window/neuklear_contextual.h"
#include "api/ui/window/neuklear_tooltip.h"
#include "api/ui/window/neuklear_menu.h"
#include "api/ui/style/neuklear_style.h"
#include "api/core/neuklear_color.h"
#include "api/draw/neuklear_image.h"
#include "api/core/neuklear_math.h"
#include "api/core/neuklear_util.h"
#include "api/core/neuklear_utf8.h"
#include "api/font/neuklear_font.h"
#include "api/core/neuklear_buffer.h"
#include "api/core/neuklear_string.h"
#include "api/ui/widgets/neuklear_text_editor.h"
#include "api/draw/neuklear_command.h"
#include "api/ui/context/neuklear_input_state.h"
#include "api/draw/neuklear_draw_list.h"
#include "api/ui/style/neuklear_style_types.h"
#include "api/ui/style/neuklear_style_text.h"
#include "api/ui/style/neuklear_style_sheet.h"
#include "api/ui/focus/neuklear_focus_state.h"
#include "api/ui/context/neuklear_context_types.h"
#include "api/ui/dock/neuklear_dock.h"
#include "api/core/neuklear_macros.h"

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
template<typename T> struct nk_alignof;
template<typename T, int size_diff> struct nk_helper{enum {value = size_diff};};
template<typename T> struct nk_helper<T,0>{enum {value = nk_alignof<T>::value};};
template<typename T> struct nk_alignof{struct Big {T x; char c;}; enum {
    diff = sizeof(Big) - sizeof(T), value = nk_helper<Big, diff>::value};};
#define NK_ALIGNOF(t) (nk_alignof<t>::value)
#elif defined(_MSC_VER)
#define NK_ALIGNOF(t) __alignof(t)
#else
#define NK_ALIGNOF(t) NK_OFFSETOF(struct {char c; t _h;}, _h)
#endif

#define NK_CONTAINER_OF(ptr,type,member)\
    (type*)((void*)((char*)(1 ? (ptr): &((type*)0)->member) - NK_OFFSETOF(type, member)))



#endif /* NK_NEUKLEAR_H_ */
