/* ===============================================================
 *
 *                      NUMBERS OF THE ELEMENTS
 *
 * ===============================================================*/
/**
 * \page Ids
 * Every element that can be used has a number. It stays the same from frame to
 * frame, also when other elements appear above it. It is made of
 *
 *  1. the name given with \ref nk_id_next, or else
 *  2. the label: buttons, checkboxes, trees, numbers and so on, or else
 *  3. the address of the value: text fields, sliders and so on, and
 *  4. the part of the interface: the window, the group, the open tree and
 *     everything between \ref nk_id_push and \ref nk_id_pop.
 *
 * Elements with the same number are told apart by their order. In a list, where
 * every row has the same button, give each row a part of its own:
 *
 * ```c
 * for (i = 0; i < count; ++i) {
 *     nk_id_push_int(ctx, items[i].number);
 *     if (nk_button_label(ctx, "Delete")) ...
 *     nk_id_pop(ctx);
 * }
 * ```
 *
 * A label that changes, "Pause" and "Continue", does no harm: if an element is gone
 * and there is another one in its place, it is taken for the same. That does not
 * hold for a name of \ref nk_id_next. A combo box made with one of the
 * `nk_combo_begin` functions has no label of its own, only a name or a part helps
 * there.
 */
#ifndef NK_ID_STACK_SIZE
#define NK_ID_STACK_SIZE 32 /**< deeper parts share the one above them */
#endif

/** \brief The number of an element with this name or label in the current part */
NK_API nk_hash nk_id(const struct nk_context*, const char *name);

/** \brief Names the next element, whatever its label is */
NK_API void nk_id_next(struct nk_context*, const char *name);

/** \brief Begins a part of the interface with numbers of its own */
NK_API void nk_id_push(struct nk_context*, const char *name);
NK_API void nk_id_push_int(struct nk_context*, int number);
NK_API void nk_id_push_ptr(struct nk_context*, const void *address);
NK_API void nk_id_pop(struct nk_context*);

/** \brief The number of the element that was built last */
NK_API nk_hash nk_widget_id(const struct nk_context*);
