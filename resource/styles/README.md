# Style sheets

A file `name.nks` describes the look of the interface. It has only what differs from its
base, so it stays short and can be changed by hand or with the module `style_editor`.

Three things to know first:

- **States.** `background`, `text` and `selected` are for all states at once. A single
  state is changed by `normal`, `hover`, `active` or `text_normal`, `text_hover`,
  `text_active`.
- **Groups.** `scrollbars`, `buttons` and `panels` set several parts at once. The single
  parts, such as `scrollbar_vertical`, `button_less` or `popup`, change one of them.
- **Border.** `border` is written the same everywhere: a width, a color or both, as in
  `border 1 line`, `border 0`, `border accent`.

## An example

```
// Space at night
style "Space dark"
base  renaissance

colors {
    accent  #3f6fb5
    panel   #282828
    line    lighter(panel, 8%)
}

button {
    background  panel       // all states ...
    hover       accent      // ... but this one
    border      1 line
    rounding    4
    padding     6 3
}

menu_button like button {   // a button with one difference
    border  0
}

scrollbars {
    handle {
        background  alpha(accent, 60%)
    }
}

program space {             // values of a program
    axis_x  #e05050
}
```

`style_editor` shows everything that can stand in a sheet and writes it back. A change
touches one line; comments, the order and lines that nobody knows stay.

## The rules

- The first line is `style "Name"`; only comments may stand above it.
- One line for each value: name, blanks, value. `{` ends a line, `}` stands alone.
- A comment begins with `//`, at the start of a line or behind a blank.
- `base` is another style: `classic`, the look that is built into the library, or a file
  beside this one. Without the line it is `classic`.
- The order of the lines has no meaning. When several lines are for the same thing,
  - a sheet is stronger than its base;
  - a single part is stronger than a group: `scrollbar_vertical` than `scrollbars`,
    `button_less` than `buttons`;
  - a name for one thing is stronger than one for several: `hover` than `background`;
  - a value is stronger than `like`.
- The same line twice in one block is an error.

| Value | Written as |
|---|---|
| color | `#rrggbb`, `#rrggbbaa` with the opacity, `transparent`, a name from `colors`, or the color of an element: `button.hover` |
| shade | `lighter(color, 10%)`, `darker(color, 10%)`: a part of the way to white or black; `alpha(color, 50%)` sets the opacity |
| number | `4`, `1.5` |
| pair | `6 3` for width and height; `4` is the same as `4 4` |
| choice | a word: `on`, `off`, `left`, `centered`, `right`, `chevron-down` |

There are no conditions, loops or functions of your own, and shades are not nested: give
the first one a name in `colors`.

## Colors

A color gets its name in `colors` and can be used everywhere. If a sheet gives another
value to a name of its base, all places that the base has painted with it follow.

These names exist in every sheet. The classic look is made of them, so one line changes
all of their places:

`text` `window` `header` `border` `button` `button_hover` `button_active` `toggle`
`toggle_hover` `toggle_mark` `select` `selected` `slider` `slider_handle`
`slider_handle_hover` `slider_handle_active` `property` `edit` `caret` `combo` `chart`
`chart_color` `chart_selected` `scrollbar` `scrollbar_handle` `scrollbar_handle_hover`
`scrollbar_handle_active` `tree` `knob` `knob_mark` `knob_mark_hover` `knob_mark_active`

## like

`menu_button like button` takes all values of the other element; the block behind it has
only the differences. It works for parts of the same kind, for example all buttons:
`contextual_button`, `combo.button`, `slider.button_less`. When the other element changes,
this one follows.

## Elements

The same thing has the same name everywhere: `handle` is what one drags, `mark` shows that
something is on, `filled` is the part that is reached, `caret` is the place in a text.

| Block | Blocks inside |
|---|---|
| `text`, `link`, `button`, `contextual_button`, `menu_button`, `checkbox`, `option`, `selectable`, `chart`, `focus` | |
| `scrollbars`: `scrollbar_horizontal`, `scrollbar_vertical` | `handle`; `buttons`: `button_less`, `button_more` |
| `slider` | `bar`, `handle`; `buttons`: `button_less`, `button_more` |
| `knob` | `dial`, `mark` |
| `progress` | `filled` |
| `edit` | `scrollbar`, with the blocks of a scrollbar |
| `property` | `buttons`: `button_less`, `button_more`; `edit` |
| `tree` | `buttons`: `tab_buttons` (`tab_button_open`, `tab_button_closed`), `node_buttons` (`node_button_open`, `node_button_closed`) |
| `combo` | `button` |
| `window` | `header` with `buttons`: `close_button`, `minimize_button`; `panels`: `popup`, `combo`, `contextual`, `menu`, `group`, `tooltip` |
| `dock` | `tab`, `splitter`, `float`, `guide`, `preview` |

All names of a block are in `src/ui/style/sheet/neuklear_sheet_names.c`, and `style_editor`
shows them with their values.

## Programs and modules

`program NAME { }` and `module NAME { }` have values that belong to a program or to a
module such as `file_browser`. What is not written there gets a standard value, which
usually follows the colors of the interface. How a program adds its own is described at
`nk_style_own()` in `src/api/ui/style/neuklear_style_sheet.h`.

| Module | Values |
|---|---|
| `file_browser` | `window` `card` `inset` `row` `row_odd` `hover` `line` `field` `button` `button_hover` `accent` `accent_hover` `text` `dim` `off` `error` `folder`; the symbols `file` `text_file` `sound` `picture` `movie` `font` `archive` `program`; the sizes `rounding` `gap` `bar_height` `row_height` `tile_size` |
| `node_editor` | `background` `grid` `selected_node_border` `node_border` `selection` `selection_border` `slot` `focus_border`; `line_thickness` `rounding` `selected_border_thickness` `border_thickness` `slot_radius` |
| `vector_editor` | `background` `grid` `border` `line` `anchor` `anchor_border` `selected` `handle`; `line_thickness` `anchor_size` `handle_size` |
| `curve_editor` | `point` `point_border` `chosen_point` `chosen_border` |
| `sequencer` | `point` `frame` |

## Mistakes

A sheet with a mistake is not loaded, the look stays as it was, and the report tells the
line: `Line 12: there is no color "pannel"`. Colors, bases or `like` that go round in a
ring are such a mistake too. A name that nobody knows is none, because the sheet may be
made for a newer version: the line is left out, the report tells about the first one.

## Old files

Texts that begin with `neuklear-style 1` are read as before, by programs and by
`style_editor`, which saves them as a sheet. A program converts them with
`nk_style_convert()`.

`test_sheet`, built from `debug/test_sheet.c`, prints an old file as a sheet on the base
you choose, `classic` or `renaissance`:

```
debug/bin/test_sheet old.txt renaissance > new.nks
```
