#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          THEMES
 *
 * ===============================================================*/
/* One color for each entry of enum nk_style_colors, in the same order. */
NK_GLOBAL const struct nk_color nk_theme_white[NK_COLOR_COUNT] = {
    {70,70,70,255},       /* TEXT */
    {175,175,175,255},    /* WINDOW */
    {175,175,175,255},    /* HEADER */
    {0,0,0,255},          /* BORDER */
    {185,185,185,255},    /* BUTTON */
    {170,170,170,255},    /* BUTTON_HOVER */
    {160,160,160,255},    /* BUTTON_ACTIVE */
    {150,150,150,255},    /* TOGGLE */
    {120,120,120,255},    /* TOGGLE_HOVER */
    {175,175,175,255},    /* TOGGLE_CURSOR */
    {190,190,190,255},    /* SELECT */
    {175,175,175,255},    /* SELECT_ACTIVE */
    {190,190,190,255},    /* SLIDER */
    {80,80,80,255},       /* SLIDER_CURSOR */
    {70,70,70,255},       /* SLIDER_CURSOR_HOVER */
    {60,60,60,255},       /* SLIDER_CURSOR_ACTIVE */
    {175,175,175,255},    /* PROPERTY */
    {150,150,150,255},    /* EDIT */
    {0,0,0,255},          /* EDIT_CURSOR */
    {175,175,175,255},    /* COMBO */
    {160,160,160,255},    /* CHART */
    {45,45,45,255},       /* CHART_COLOR */
    {255,0,0,255},        /* CHART_COLOR_HIGHLIGHT */
    {180,180,180,255},    /* SCROLLBAR */
    {140,140,140,255},    /* SCROLLBAR_CURSOR */
    {150,150,150,255},    /* SCROLLBAR_CURSOR_HOVER */
    {160,160,160,255},    /* SCROLLBAR_CURSOR_ACTIVE */
    {180,180,180,255},    /* TAB_HEADER */
    {190,190,190,255},    /* KNOB */
    {80,80,80,255},       /* KNOB_CURSOR */
    {70,70,70,255},       /* KNOB_CURSOR_HOVER */
    {60,60,60,255}        /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_red[NK_COLOR_COUNT] = {
    {190,190,190,255},    /* TEXT */
    {30,33,40,215},       /* WINDOW */
    {181,45,69,220},      /* HEADER */
    {51,55,67,255},       /* BORDER */
    {181,45,69,255},      /* BUTTON */
    {190,50,70,255},      /* BUTTON_HOVER */
    {195,55,75,255},      /* BUTTON_ACTIVE */
    {51,55,67,255},       /* TOGGLE */
    {45,60,60,255},       /* TOGGLE_HOVER */
    {181,45,69,255},      /* TOGGLE_CURSOR */
    {51,55,67,255},       /* SELECT */
    {181,45,69,255},      /* SELECT_ACTIVE */
    {51,55,67,255},       /* SLIDER */
    {181,45,69,255},      /* SLIDER_CURSOR */
    {186,50,74,255},      /* SLIDER_CURSOR_HOVER */
    {191,55,79,255},      /* SLIDER_CURSOR_ACTIVE */
    {51,55,67,255},       /* PROPERTY */
    {51,55,67,225},       /* EDIT */
    {190,190,190,255},    /* EDIT_CURSOR */
    {51,55,67,255},       /* COMBO */
    {51,55,67,255},       /* CHART */
    {170,40,60,255},      /* CHART_COLOR */
    {255,0,0,255},        /* CHART_COLOR_HIGHLIGHT */
    {30,33,40,255},       /* SCROLLBAR */
    {64,84,95,255},       /* SCROLLBAR_CURSOR */
    {70,90,100,255},      /* SCROLLBAR_CURSOR_HOVER */
    {75,95,105,255},      /* SCROLLBAR_CURSOR_ACTIVE */
    {181,45,69,220},      /* TAB_HEADER */
    {51,55,67,255},       /* KNOB */
    {181,45,69,255},      /* KNOB_CURSOR */
    {186,50,74,255},      /* KNOB_CURSOR_HOVER */
    {191,55,79,255}       /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_blue[NK_COLOR_COUNT] = {
    {20,20,20,255},       /* TEXT */
    {202,212,214,215},    /* WINDOW */
    {137,182,224,220},    /* HEADER */
    {140,159,173,255},    /* BORDER */
    {137,182,224,255},    /* BUTTON */
    {142,187,229,255},    /* BUTTON_HOVER */
    {147,192,234,255},    /* BUTTON_ACTIVE */
    {177,210,210,255},    /* TOGGLE */
    {182,215,215,255},    /* TOGGLE_HOVER */
    {137,182,224,255},    /* TOGGLE_CURSOR */
    {177,210,210,255},    /* SELECT */
    {137,182,224,255},    /* SELECT_ACTIVE */
    {177,210,210,255},    /* SLIDER */
    {137,182,224,245},    /* SLIDER_CURSOR */
    {142,188,229,255},    /* SLIDER_CURSOR_HOVER */
    {147,193,234,255},    /* SLIDER_CURSOR_ACTIVE */
    {210,210,210,255},    /* PROPERTY */
    {210,210,210,225},    /* EDIT */
    {20,20,20,255},       /* EDIT_CURSOR */
    {210,210,210,255},    /* COMBO */
    {210,210,210,255},    /* CHART */
    {137,182,224,255},    /* CHART_COLOR */
    {255,0,0,255},        /* CHART_COLOR_HIGHLIGHT */
    {190,200,200,255},    /* SCROLLBAR */
    {64,84,95,255},       /* SCROLLBAR_CURSOR */
    {70,90,100,255},      /* SCROLLBAR_CURSOR_HOVER */
    {75,95,105,255},      /* SCROLLBAR_CURSOR_ACTIVE */
    {156,193,220,255},    /* TAB_HEADER */
    {177,210,210,255},    /* KNOB */
    {137,182,224,245},    /* KNOB_CURSOR */
    {142,188,229,255},    /* KNOB_CURSOR_HOVER */
    {147,193,234,255}     /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_dark[NK_COLOR_COUNT] = {
    {210,210,210,255},    /* TEXT */
    {57,67,71,215},       /* WINDOW */
    {51,51,56,220},       /* HEADER */
    {46,46,46,255},       /* BORDER */
    {48,83,111,255},      /* BUTTON */
    {58,93,121,255},      /* BUTTON_HOVER */
    {63,98,126,255},      /* BUTTON_ACTIVE */
    {50,58,61,255},       /* TOGGLE */
    {45,53,56,255},       /* TOGGLE_HOVER */
    {48,83,111,255},      /* TOGGLE_CURSOR */
    {57,67,61,255},       /* SELECT */
    {48,83,111,255},      /* SELECT_ACTIVE */
    {50,58,61,255},       /* SLIDER */
    {48,83,111,245},      /* SLIDER_CURSOR */
    {53,88,116,255},      /* SLIDER_CURSOR_HOVER */
    {58,93,121,255},      /* SLIDER_CURSOR_ACTIVE */
    {50,58,61,255},       /* PROPERTY */
    {50,58,61,225},       /* EDIT */
    {210,210,210,255},    /* EDIT_CURSOR */
    {50,58,61,255},       /* COMBO */
    {50,58,61,255},       /* CHART */
    {48,83,111,255},      /* CHART_COLOR */
    {255,0,0,255},        /* CHART_COLOR_HIGHLIGHT */
    {50,58,61,255},       /* SCROLLBAR */
    {48,83,111,255},      /* SCROLLBAR_CURSOR */
    {53,88,116,255},      /* SCROLLBAR_CURSOR_HOVER */
    {58,93,121,255},      /* SCROLLBAR_CURSOR_ACTIVE */
    {48,83,111,255},      /* TAB_HEADER */
    {50,58,61,255},       /* KNOB */
    {48,83,111,245},      /* KNOB_CURSOR */
    {53,88,116,255},      /* KNOB_CURSOR_HOVER */
    {58,93,121,255}       /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_dracula[NK_COLOR_COUNT] = {
    {248,248,242,255},    /* TEXT */
    {40,42,54,255},       /* WINDOW */
    {68,71,90,255},       /* HEADER */
    {68,71,90,255},       /* BORDER */
    {68,71,90,255},       /* BUTTON */
    {98,114,164,255},     /* BUTTON_HOVER */
    {189,147,249,255},    /* BUTTON_ACTIVE */
    {68,71,90,255},       /* TOGGLE */
    {98,114,164,255},     /* TOGGLE_HOVER */
    {255,121,198,255},    /* TOGGLE_CURSOR */
    {68,71,90,255},       /* SELECT */
    {98,114,164,255},     /* SELECT_ACTIVE */
    {40,42,54,255},       /* SLIDER */
    {68,71,90,255},       /* SLIDER_CURSOR */
    {98,114,164,255},     /* SLIDER_CURSOR_HOVER */
    {98,114,164,255},     /* SLIDER_CURSOR_ACTIVE */
    {68,71,90,255},       /* PROPERTY */
    {68,71,90,255},       /* EDIT */
    {248,248,242,255},    /* EDIT_CURSOR */
    {68,71,90,255},       /* COMBO */
    {68,71,90,255},       /* CHART */
    {98,114,164,255},     /* CHART_COLOR */
    {189,147,249,255},    /* CHART_COLOR_HIGHLIGHT */
    {40,42,54,255},       /* SCROLLBAR */
    {68,71,90,255},       /* SCROLLBAR_CURSOR */
    {98,114,164,255},     /* SCROLLBAR_CURSOR_HOVER */
    {189,147,249,255},    /* SCROLLBAR_CURSOR_ACTIVE */
    {68,71,90,255},       /* TAB_HEADER */
    {40,42,54,255},       /* KNOB */
    {68,71,90,255},       /* KNOB_CURSOR */
    {98,114,164,255},     /* KNOB_CURSOR_HOVER */
    {98,114,164,255}      /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_catppuccin_latte[NK_COLOR_COUNT] = {
    {76,79,105,255},      /* TEXT */
    {239,241,245,255},    /* WINDOW */
    {230,233,239,255},    /* HEADER */
    {230,233,239,255},    /* BORDER */
    {204,208,218,255},    /* BUTTON */
    {124,127,147,55},     /* BUTTON_HOVER */
    {156,160,176,255},    /* BUTTON_ACTIVE */
    {172,176,190,255},    /* TOGGLE */
    {124,127,147,55},     /* TOGGLE_HOVER */
    {223,142,29,255},     /* TOGGLE_CURSOR */
    {204,208,218,255},    /* SELECT */
    {156,160,176,255},    /* SELECT_ACTIVE */
    {188,192,204,255},    /* SLIDER */
    {23,146,153,255},     /* SLIDER_CURSOR */
    {23,146,153,255},     /* SLIDER_CURSOR_HOVER */
    {23,146,153,255},     /* SLIDER_CURSOR_ACTIVE */
    {204,208,218,255},    /* PROPERTY */
    {204,208,218,255},    /* EDIT */
    {136,57,239,255},     /* EDIT_CURSOR */
    {204,208,218,255},    /* COMBO */
    {204,208,218,255},    /* CHART */
    {23,146,153,255},     /* CHART_COLOR */
    {136,57,239,255},     /* CHART_COLOR_HIGHLIGHT */
    {204,208,218,255},    /* SCROLLBAR */
    {156,160,176,255},    /* SCROLLBAR_CURSOR */
    {136,57,239,255},     /* SCROLLBAR_CURSOR_HOVER */
    {136,57,239,255},     /* SCROLLBAR_CURSOR_ACTIVE */
    {204,208,218,255},    /* TAB_HEADER */
    {188,192,204,255},    /* KNOB */
    {234,118,203,255},    /* KNOB_CURSOR */
    {234,118,203,255},    /* KNOB_CURSOR_HOVER */
    {234,118,203,255}     /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_catppuccin_frappe[NK_COLOR_COUNT] = {
    {198,208,245,255},    /* TEXT */
    {48,52,70,255},       /* WINDOW */
    {41,44,60,255},       /* HEADER */
    {41,44,60,255},       /* BORDER */
    {65,69,89,255},       /* BUTTON */
    {131,139,167,255},    /* BUTTON_HOVER */
    {115,121,148,255},    /* BUTTON_ACTIVE */
    {98,104,128,255},     /* TOGGLE */
    {148,156,187,255},    /* TOGGLE_HOVER */
    {244,184,228,255},    /* TOGGLE_CURSOR */
    {65,69,89,255},       /* SELECT */
    {115,121,148,255},    /* SELECT_ACTIVE */
    {81,87,109,255},      /* SLIDER */
    {166,209,137,255},    /* SLIDER_CURSOR */
    {166,209,137,255},    /* SLIDER_CURSOR_HOVER */
    {166,209,137,255},    /* SLIDER_CURSOR_ACTIVE */
    {65,69,89,255},       /* PROPERTY */
    {65,69,89,255},       /* EDIT */
    {244,184,228,255},    /* EDIT_CURSOR */
    {65,69,89,255},       /* COMBO */
    {65,69,89,255},       /* CHART */
    {186,187,241,255},    /* CHART_COLOR */
    {244,184,228,255},    /* CHART_COLOR_HIGHLIGHT */
    {65,69,89,255},       /* SCROLLBAR */
    {115,121,148,255},    /* SCROLLBAR_CURSOR */
    {186,187,241,255},    /* SCROLLBAR_CURSOR_HOVER */
    {186,187,241,255},    /* SCROLLBAR_CURSOR_ACTIVE */
    {65,69,89,255},       /* TAB_HEADER */
    {81,87,109,255},      /* KNOB */
    {244,184,228,255},    /* KNOB_CURSOR */
    {244,184,228,255},    /* KNOB_CURSOR_HOVER */
    {244,184,228,255}     /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_catppuccin_macchiato[NK_COLOR_COUNT] = {
    {202,211,245,255},    /* TEXT */
    {36,39,58,255},       /* WINDOW */
    {30,32,48,255},       /* HEADER */
    {30,32,48,255},       /* BORDER */
    {54,58,79,255},       /* BUTTON */
    {128,135,162,255},    /* BUTTON_HOVER */
    {110,115,141,255},    /* BUTTON_ACTIVE */
    {91,96,120,255},      /* TOGGLE */
    {147,154,183,255},    /* TOGGLE_HOVER */
    {238,212,159,255},    /* TOGGLE_CURSOR */
    {54,58,79,255},       /* SELECT */
    {110,115,141,255},    /* SELECT_ACTIVE */
    {73,77,100,255},      /* SLIDER */
    {166,218,149,255},    /* SLIDER_CURSOR */
    {166,218,149,255},    /* SLIDER_CURSOR_HOVER */
    {166,218,149,255},    /* SLIDER_CURSOR_ACTIVE */
    {54,58,79,255},       /* PROPERTY */
    {54,58,79,255},       /* EDIT */
    {245,189,230,255},    /* EDIT_CURSOR */
    {54,58,79,255},       /* COMBO */
    {54,58,79,255},       /* CHART */
    {183,189,248,255},    /* CHART_COLOR */
    {238,212,159,255},    /* CHART_COLOR_HIGHLIGHT */
    {54,58,79,255},       /* SCROLLBAR */
    {110,115,141,255},    /* SCROLLBAR_CURSOR */
    {183,189,248,255},    /* SCROLLBAR_CURSOR_HOVER */
    {183,189,248,255},    /* SCROLLBAR_CURSOR_ACTIVE */
    {54,58,79,255},       /* TAB_HEADER */
    {73,77,100,255},      /* KNOB */
    {245,189,230,255},    /* KNOB_CURSOR */
    {245,189,230,255},    /* KNOB_CURSOR_HOVER */
    {245,189,230,255}     /* KNOB_CURSOR_ACTIVE */
};

NK_GLOBAL const struct nk_color nk_theme_catppuccin_mocha[NK_COLOR_COUNT] = {
    {205,214,244,255},    /* TEXT */
    {30,30,46,255},       /* WINDOW */
    {24,24,37,255},       /* HEADER */
    {24,24,37,255},       /* BORDER */
    {49,50,68,255},       /* BUTTON */
    {127,132,156,255},    /* BUTTON_HOVER */
    {108,112,134,255},    /* BUTTON_ACTIVE */
    {88,91,112,255},      /* TOGGLE */
    {147,153,178,255},    /* TOGGLE_HOVER */
    {180,190,254,255},    /* TOGGLE_CURSOR */
    {49,50,68,255},       /* SELECT */
    {108,112,134,255},    /* SELECT_ACTIVE */
    {69,71,90,255},       /* SLIDER */
    {166,227,161,255},    /* SLIDER_CURSOR */
    {166,227,161,255},    /* SLIDER_CURSOR_HOVER */
    {166,227,161,255},    /* SLIDER_CURSOR_ACTIVE */
    {49,50,68,255},       /* PROPERTY */
    {49,50,68,255},       /* EDIT */
    {180,190,254,255},    /* EDIT_CURSOR */
    {49,50,68,255},       /* COMBO */
    {49,50,68,255},       /* CHART */
    {180,190,254,255},    /* CHART_COLOR */
    {245,194,231,255},    /* CHART_COLOR_HIGHLIGHT */
    {49,50,68,255},       /* SCROLLBAR */
    {108,112,134,255},    /* SCROLLBAR_CURSOR */
    {180,190,254,255},    /* SCROLLBAR_CURSOR_HOVER */
    {245,194,231,255},    /* SCROLLBAR_CURSOR_ACTIVE */
    {49,50,68,255},       /* TAB_HEADER */
    {69,71,90,255},       /* KNOB */
    {245,194,231,255},    /* KNOB_CURSOR */
    {245,194,231,255},    /* KNOB_CURSOR_HOVER */
    {245,194,231,255}     /* KNOB_CURSOR_ACTIVE */
};

NK_API void
nk_style_set_theme(struct nk_context *ctx, enum nk_theme theme)
{
    const struct nk_color *table = 0; /* the default colors */
    switch (theme) {
    case NK_THEME_WHITE: table = nk_theme_white; break;
    case NK_THEME_RED: table = nk_theme_red; break;
    case NK_THEME_BLUE: table = nk_theme_blue; break;
    case NK_THEME_DARK: table = nk_theme_dark; break;
    case NK_THEME_DRACULA: table = nk_theme_dracula; break;
    case NK_THEME_CATPPUCCIN_LATTE: table = nk_theme_catppuccin_latte; break;
    case NK_THEME_CATPPUCCIN_FRAPPE: table = nk_theme_catppuccin_frappe; break;
    case NK_THEME_CATPPUCCIN_MACCHIATO: table = nk_theme_catppuccin_macchiato; break;
    case NK_THEME_CATPPUCCIN_MOCHA: table = nk_theme_catppuccin_mocha; break;
    case NK_THEME_DEFAULT:
    case NK_THEME_COUNT:
    default: break;
    }
    nk_style_from_table(ctx, table);
    if (ctx) nk_style_forget_own(ctx);
}
NK_API const char*
nk_style_get_theme_name(enum nk_theme theme)
{
    static const char *const names[NK_THEME_COUNT] = {"Default", "White",
        "Red", "Blue", "Dark", "Dracula", "Catppuccin Latte",
        "Catppuccin Frappe", "Catppuccin Macchiato", "Catppuccin Mocha"};
    if ((int)theme < 0 || theme >= NK_THEME_COUNT) return "";
    return names[theme];
}
