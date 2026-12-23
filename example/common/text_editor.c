/* modules/text_editor with a text to begin with and the fonts beside the program. */
#define NK_TEXT_EDITOR_IMPLEMENTATION
#include "../../modules/text_editor/nk_text_editor.h"

struct text_editor_font {
    const char *name;
    const char *file; /* in the folder with the fonts */
};

static const struct text_editor_font text_editor_fonts[] = {
    {"Dzvin Sans", "DzvinSans-Regular.ttf"},
    {"Dzvin Sans SemiBold", "DzvinSans-SemiBold.ttf"},
    {"Dzvin Sans Bold", "DzvinSans-Bold.ttf"},
    {"Bedstead", "bedstead.ttf"},
    {"Bedstead Bold", "bedstead-bold.ttf"},
    {"Delta Block", "DeltaBlock-Regular.ttf"},
    {"Delta Block Italic", "DeltaBlock-Italic.ttf"},
    {"Jupiteroid", "Jupiteroid-Regular.ttf"},
    {"Jupiteroid Italic", "Jupiteroid-Italic.ttf"},
    {"Jupiteroid Light", "Jupiteroid-Light.ttf"},
    {"Jupiteroid Light Italic", "Jupiteroid-LightItalic.ttf"},
    {"Jupiteroid Bold", "Jupiteroid-Bold.ttf"},
    {"Jupiteroid Bold Italic", "Jupiteroid-BoldItalic.ttf"},
    {"Liber Struct", "Liber-Struct.ttf"},
    {"Neuropol", "Neuropol.ttf"},
    {"Sexsmith", "Sexsmith.ttf"},
    {"Synthax", "Synthax-Regular.ttf"}
};

static char text_demo[16 * 1024] =
    "Привіт! Це текстовий редактор.\n"
    "АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ\n"
    "абвгґдеєжзиіїйклмнопрстуфхцчшщьюя\n"
    "Ціна: 100 ₴, № 5, «лапки» — тире…\n"
    "\n"
    "The quick brown fox jumps over the lazy dog.\n"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789\n"
    "Zwölf Boxkämpfer jagen Viktor quer über den großen Sylter Deich.\n";

static void
text_demo_init(struct nk_text_editor *editor)
{
    static const char *names[NK_LEN(text_editor_fonts)];
    int i;
    for (i = 0; i < (int)NK_LEN(names); ++i)
        names[i] = text_editor_fonts[i].name;
    nk_text_editor_init(editor, text_demo, (int)sizeof(text_demo));
    editor->fonts = names;
    editor->font_count = (int)NK_LEN(names);
}
