# Neuklear

[English](README.md) · **Українська**

Це набір інструментів для графічного інтерфейсу, написаний мовою ANSI C і
переданий у суспільне надбання. Він працює за принципом immediate mode і зберігає
мінімум стану. Його задумано як простий інтерфейс, який легко вбудувати в
програму, і він не має жодних залежностей. Ядро не має власного малювання та не
працює з вікнами й введенням системи. Натомість це бібліотека з окремих модулів:
на вході простий стан введення, на виході команди малювання, які описують прості
фігури. Тож ядро займається лише самим інтерфейсом: елементами, вікнами,
док-панелями та стилями, які зберігаються як текст. Якщо програмі потрібні ще й
вікно, введення та малювання, їх дає окремий шар для Windows, Linux і macOS, який
теж не потребує додаткових бібліотек.

## Можливості

- Графічний інтерфейс за принципом immediate mode
- Уся бібліотека в одному заголовному файлі
- Написано на C89 (ANSI C)
- Близько 38 000 рядків разом з описами
- Головне — переносність, швидкість і простота
- Жодних залежностей (за бажання навіть без стандартної бібліотеки)
- Вигляд можна змінити повністю
- Мало пам'яті, і за потреби програма сама керує нею
- Підтримка UTF-8
- Немає глобального чи прихованого стану
- Можна вмикати лише ті частини, які потрібні
- За бажанням: підготовка шрифтів і вивід у вигляді вершин для відеокарти
- Док-панелі: вкладками, поруч, плаваючі або сховані біля краю
- Працює й без миші: з клавіатури та геймпада, елемент у фокусі має рамку
- Клавіші за їхнім місцем для ігор, гарячі клавіші діють у вікні з фокусом
- Стилі в текстових файлах, які можна змінювати під час роботи програми
- Гладкі векторні значки будь-якого розміру
- Латинські літери у вбудованому шрифті, кирилиця вмикається окремо
- За бажанням: шар вікон для Windows, Linux і macOS — миша, клавіатура, буфер
  обміну, файли, картинки, методи введення, док-панелі окремими вікнами
  системи; малюють процесор, OpenGL, Direct3D 9, 11, 12 або Vulkan
- [Документація Nuklear](https://Immediate-Mode-UI.github.io/Nuklear/) (англійською)

## Швидкий початок

Хто не хоче писати вікно й малювання самостійно, може взяти готові з
[src/system](src/system/README.md): це один шар для Windows, Linux і macOS.
Ця команда створює `neuklear_all.h`, у якому є й інтерфейс, і вікно для всіх
трьох систем (потрібен Python 3):

```sh
python src/build.py --platform all
```

```c
#define NK_IMPLEMENTATION
#define NK_INCLUDE_CYRILLIC /* українські та інші кириличні літери */
#include "neuklear_all.h"

int main(void)
{
    struct nk_system *p = nk_system_open("Приклад", 800, 600);
    struct nk_context *ctx = nk_system_context(p);
    if (!p) return 1;
    while (nk_system_begin_frame(p)) {
        if (nk_begin(ctx, "Вікно", nk_rect(20, 20, 240, 120), NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 30, 1);
            if (nk_button_label(ctx, "Натисни мене")) { /* ... */ }
        }
        nk_end(ctx);
        nk_system_end_frame(p, nk_rgb(30, 30, 30));
    }
    nk_system_close(p);
    return 0;
}
```

Файл з кодом треба зберегти в UTF-8.

| Система | Збірка | Стан |
|---|---|---|
| Windows | `cl /utf-8 main.c`; іншим компіляторам потрібно `-lgdi32 -lwinmm` | перевірено |
| Linux | `cc main.c -lX11 -lXext -ldl -lm` | перевірено з X11 |
| macOS | `cc main.c -framework Cocoa -lobjc` | написано, на Mac ще не пробували |

За замовчуванням малює процесор. Може й відеокарта: через OpenGL, Direct3D 9, 11,
12 або Vulkan, дивіться
[Graphics card](src/system/README.md#graphics-card) (англійською).

Усе, що вміє цей шар, описано в [src/system/README.md](src/system/README.md)
(англійською).

## Використання

Уся бібліотека міститься в одному заголовному файлі. Якщо просто підключити
його, він дає лише оголошення, тому його можна підключати і в інших заголовних
файлах.

Сам код бібліотеки з'являється там, де *в одному* файлі .c або .cpp перед
`#include` визначено `NK_IMPLEMENTATION`:

```c
#define NK_IMPLEMENTATION
#include "neuklear.h"
```

ВАЖЛИВО: щоразу, коли підключаєте `neuklear.h`, визначайте ті самі додаткові
перемикачі `NK_INCLUDE_...`. Інакше будуть помилки компіляції або, ще гірше,
пошкоджена пам'ять.

## Як влаштовано код

`neuklear.h` у цій папці створюється автоматично, не редагуйте його. Його
збирає з `src/` команда `python src/build.py`; програмам потрібен лише цей один
файл. З `--platform НАЗВА` сценарій записує `neuklear_НАЗВА.h`, який ще й
відкриває вікно та читає мишу й клавіатуру.

| Папка | Вміст |
|---|---|
| `src/api` | публічні оголошення, розкладені так само, як код нижче; їх об'єднує `src/neuklear.h` |
| `src/core` | загальне для всіх частин: пам'ять, рядки, кольори, математика |
| `src/draw` | команди малювання, картинки, перетворення на вершини |
| `src/font` | підготовка шрифтів, атлас, вбудований шрифт |
| `src/font/stb` | stb_truetype і stb_rect_pack, потрібні лише шрифтам |
| `src/ui` | усе, що бачить і чого торкається користувач: |
| `src/ui/context` | контекст, введення, збережений стан вікон, панелей і таблиць |
| `src/ui/focus` | номери елементів, фокус і його рамка, гарячі клавіші |
| `src/ui/window` | вікна, панелі, розкладка, спливні вікна, меню, дерева |
| `src/ui/dock` | док-панелі: поділ, вкладки, перетягування, плаваючі вікна, ховання, збережена розкладка |
| `src/ui/widgets` | кнопки, поля тексту й усі інші елементи |
| `src/ui/style` | стандартний вигляд, готові теми, стеки стилів, стиль у вигляді тексту |
| `src/system` | вікно, введення й малювання на Windows, Linux і macOS, малювання через OpenGL, Direct3D і Vulkan; не входить у `neuklear.h`, дивіться [src/system/README.md](src/system/README.md) |
| `modules` | готові частини для вашої програми: файловий менеджер, редактор вузлів, секвенсор, криві, векторний редактор, текстовий редактор, редактор стилів та інші; не входять у `neuklear.h`, дивіться [modules/README.md](modules/README.md) |
| `debug` | тести `neuklear.h`: введення, поля тексту, фокус, док-панелі, стилі, вбудований шрифт, а також `neuklear_software.h` і модулів; `graphics` порівнює відеокарту з процесором; `live.py` керує програмою на прихованому робочому столі Windows |
| `example` | приклади програм, дивіться [example/README.md](example/README.md) |
| `resource` | шрифти й стилі для програм; збірка бере лише ті файли, які програма читає |
| `resource/CC0_fonts`, `resource/extra_font` | шрифти; стандартний — Dzvin Sans, у код його вставляє `src/font/embed_font.py` |
| `resource/styles` | готові стилі `classic.nks` і `renaissance.nks` та опис їхньої мови |
| `_Documents` | список завдань, картинки цієї сторінки |

Стандартний шрифт показує латинські літери. Для української та іншої кирилиці
визначте `NK_INCLUDE_CYRILLIC` поруч із `NK_IMPLEMENTATION`.

## Док-панелі

Панелі можна ділити, складати вкладками, витягувати й ховати біля краю:

```c
struct nk_dock dock; /* зберігається між кадрами */
nk_dock_init_default(&dock);
nk_dock_place(&dock, "Scene", 0, NK_DOCK_CENTER, 0);
nk_dock_place(&dock, "Files", "Scene", NK_DOCK_BOTTOM, 0.3f);
nk_dock_set_default(&dock);
nk_dock_load(&dock, text, length); /* пошкоджено або немає: стандартна розкладка */

/* щокадру */
nk_dock_begin(ctx, &dock, "Main", nk_rect(0, 0, width, height));
if (nk_dock_panel_begin(ctx, &dock, "Scene", 0)) {
    /* елементи інтерфейсу */
}
nk_dock_panel_end(ctx, &dock);
/* інші панелі */
nk_dock_end(ctx, &dock);
if (nk_dock_has_changed(&dock)) {
    /* nk_dock_save() записує розкладку текстом у буфер,
     * а програма зберігає його у файл */
}
```

В одному плаваючому вікні може бути кілька панелей, пристикованих одна до одної,
як у головному. З `nk_dock_use_windows()` воно може бути окремим вікном системи;
на Windows, Linux і macOS усе це робить `nk_system_use_dock()` із `src/system`, також для
програми, де в кожного робочого простору свій док.

Кольори й розміри лежать у `ctx->style.dock`. Повний опис є в
`src/api/ui/dock/neuklear_dock.h`, програма з док-панелями —
`example/platforms/software/native`.

## Стилі

Усе зі `struct nk_style`, крім шрифту, курсорів, функцій програми й картинок, можна
тримати у файлі із закінченням `.nks`. Він короткий, бо в ньому лише те, що відрізняється
від основи:

```
style "Space dark"
base  renaissance

colors {
    accent  #3f6fb5
}

button {
    background  #303030     // для всіх станів
    hover       accent      // і для одного з них
    border      1 lighter(accent, 20%)
}

menu_button like button {
    border  0
}

program space {             // значення вашої програми, див. nk_style_own()
    axis_x  #e05050
}
```

`nk_style_load_sheet()` читає такий текст і називає рядок із помилкою; вигляд тоді
лишається попередній. `nk_style_save_sheet()` записує. Старі файли, що починаються з
`neuklear-style 1`, читаються як раніше, а `nk_style_convert()` перетворює їх на нові.
Мову описано в [resource/styles](resource/styles/README.uk.md).

Класичний вигляд вбудовано в код (`nk_style_default()`), `renaissance.nks` — темний
із заокругленими кутами. Панель «Style» у `example/platforms/software/native`
(`modules/style_editor`) змінює всі значення під час роботи програми й
зберігає їх, зокрема й як ваш власний стиль. Якщо файлу
`classic.nks` немає, програма створює його заново з вигляду, що в коді. Функції описано в
`src/api/ui/style/neuklear_style_sheet.h`.

## Модулі

У `modules` лежать готові частини для вашої програми. Модуль малює у вікні або
док-панелі, які ви відкрили, тому підходить і для інструмента, і для редактора гри,
і для звичайної програми:

| Модуль | Що робить |
|---|---|
| `file_browser` | вибір файлу, щоб відкрити або зберегти: місця, диски, закладки, пошук, таблиця або великі значки |
| `node_editor` | вузли з вашими елементами, з'єднані лініями; масштаб, прокручування, меню, мінікарта, кольори на вибір |
| `text_editor` | поле для довгого тексту з вибором шрифту й висоти |
| `style_editor` | показує й змінює весь файл стилю під час роботи програми, зберігає стилі у файлах |
| `color_row` | колір чотирма числами зі зразком, в одному рядку |
| `curve_editor` | значення, що міняються вздовж осі: точки на кривих, сходинками, прямих або плавних |
| `sequencer` | шкала часу: рядки зі смугами, лінійка, копіювання, криві всередині рядка |
| `vector_editor` | перо для контурів із кривих Безьє: точки, ручки, скасування, прилипання до сітки |
| `zoom_slider` | смуга прокручування, кінці якої міняють, скільки видно |

```c
#define NK_FILE_BROWSER_IMPLEMENTATION /* лише в одному файлі .c */
#include "modules/file_browser/nk_file_browser.h"

struct nk_file_browser *files = nk_file_browser_create(NK_FILE_BROWSER_OPEN, 0, 0);

/* щокадру, поки користувач вибирає файл */
if (nk_begin(ctx, "Open", nk_rect(50, 50, 900, 600), NK_WINDOW_NO_SCROLLBAR))
    if (nk_file_browser_show(ctx, files) == NK_FILE_BROWSER_CHOSEN)
        puts(nk_file_browser_path(files));
nk_end(ctx);
```

Файловому менеджеру та файлам стилів потрібні функції для файлів із
`src/system/neuklear_system.h`. Програма може написати ці функції й сама, наприклад
щоб показувати архіви гри замість диска. Повний опис є в
[modules/README.md](modules/README.md).

## Тести

`make test` збирає й запускає тести з `debug`, на Windows це робить
`debug\test_windows.bat`. Кожен `test_*.c` там — окрема програма, у папках лежать
спільні частини й частини великих тестів. `debug/test_xlib.c` потребує X-сервера, як
його запустити, написано на його початку. Роботу вікон на Linux перевіряє
`make -C example/platforms/software/tests windows`. На Windows `debug/live.py`
керує програмою на прихованому робочому столі, куди миша користувача не
потрапляє.
`debug/graphics/test_graphics.c` порівнює, що малюють процесор і відеокарта,
кожним рендерером цієї системи; як його зібрати, написано на його початку.

Де немає OpenGL 3.3 Core, `test_windows.bat` пропускає лише частини з OpenGL і називає їх
наприкінці як `SKIPPED`; про це питають Windows, а не Neuklear. `NEUKLEAR_OPENGL` приймає
папку з іншою `opengl32.dll`, наприклад [Mesa](https://mesa3d.org), яка малює процесором.
Файли копіюються лише до тестових програм. Якщо `NEUKLEAR_TEST_OPENGL` містить частину
назви, запуск з іншим OpenGL завершиться збоєм. GitHub робить обидва запуски: з Mesa і
зовсім без драйвера. На Linux `debug/test_opengl_refused.c` перевіряє, що буде,
коли драйвер відмовляє в потрібній версії.

```bat
set NEUKLEAR_OPENGL=C:\mesa\x64
set NEUKLEAR_TEST_OPENGL=llvmpipe
debug\test_windows.bat test_opengl_probe test_window_size test_graphics_gl
```

```sh
python debug/live.py example/platforms/software/native/bin/demo.exe click:60,390 shot:picture.png
```

## Галерея

![огляд](_Documents/gallery/overview.png)
![червона тема](_Documents/gallery/overview_red.png)
![док-панелі](_Documents/gallery/docking.png)
![зміна стилю](_Documents/gallery/style.png)
![редактор вузлів](_Documents/gallery/nodes.png)
![скіни](_Documents/gallery/skins.png)
![файловий менеджер](_Documents/gallery/file_browser.png)

## Приклад

Сам інтерфейс описано лише у функції `show()`. Те, що навколо нього, тобто
вікно, введення й малювання, можна взяти з трьох місць; варіант обирає `VARIANT`.
Файл лежить поруч із `neuklear.h`:

```c
/* 1: neuklear_system.h, наш шар вікон для Windows, Linux і macOS
 * 2: neuklear_gdi.h, готовий бекенд: він малює, а вікно створюєте ви
 * 3: your_..., усе, крім інтерфейсу, ваше */
#define VARIANT 1

#include <stdlib.h>
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "neuklear.h"

/* Інтерфейс: однаковий для всіх трьох варіантів. */
static void show(struct nk_context *ctx)
{
    enum {EASY, HARD};
    static int op = EASY;
    static float value = 0.6f;

    if (nk_begin(ctx, "Show", nk_rect(50, 50, 220, 220),
        NK_WINDOW_BORDER|NK_WINDOW_MOVABLE|NK_WINDOW_CLOSABLE)) {
        /* стала ширина в пікселях */
        nk_layout_row_static(ctx, 30, 80, 1);
        if (nk_button_label(ctx, "button")) {
            /* що робити після натискання */
        }

        /* ширина як частка вікна */
        nk_layout_row_dynamic(ctx, 30, 2);
        if (nk_option_label(ctx, "easy", op == EASY)) op = EASY;
        if (nk_option_label(ctx, "hard", op == HARD)) op = HARD;

        /* своя ширина для кожного елемента */
        nk_layout_row_begin(ctx, NK_STATIC, 30, 2);
        nk_layout_row_push(ctx, 50);
        nk_label(ctx, "Volume:", NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 110);
        nk_slider_float(ctx, 0, &value, 1.0f, 0.1f);
        nk_layout_row_end(ctx);
    }
    nk_end(ctx);
}

#if VARIANT == 1 /* ------------------------------------ neuklear_system.h */

#define NK_SYSTEM_IMPLEMENTATION
#include "src/system/neuklear_system.h"

int main(void)
{
    struct nk_system *p = nk_system_open("Example", 800, 600);
    if (!p) return 1;
    while (nk_system_begin_frame(p)) { /* читає введення */
        show(nk_system_context(p));
        nk_system_end_frame(p, nk_rgb(30, 30, 30)); /* малює й показує кадр */
    }
    nk_system_close(p);
    return 0;
}

#elif VARIANT == 2 /* ---------------------------------------- neuklear_gdi.h */

#define NK_GDI_IMPLEMENTATION
#include "src/system/windows/neuklear_gdi.h"

static LRESULT CALLBACK
window_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (nk_gdi_handle_event(window, msg, wparam, lparam)) return 0; /* введення */
    return DefWindowProcW(window, msg, wparam, lparam);
}

int main(void)
{
    WNDCLASSW wc = {0};
    RECT r = {0, 0, 800, 600};
    HWND window;
    HDC dc;
    GdiFont *font;
    struct nk_context *ctx;
    int running = 1;

    /* вікно */
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleW(0);
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.lpszClassName = L"Example";
    RegisterClassW(&wc);
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    window = CreateWindowW(L"Example", L"Example", WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
        0, 0, wc.hInstance, 0);
    dc = GetDC(window);

    /* бекенд */
    font = nk_gdifont_create("Arial", 14);
    ctx = nk_gdi_init(font, dc, 800, 600);
    while (running) {
        MSG msg;
        nk_input_begin(ctx);
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = 0;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        nk_input_end(ctx);
        show(ctx);
        nk_gdi_render(nk_rgb(30, 30, 30));
        Sleep(10);
    }
    nk_gdi_shutdown();
    nk_gdifont_del(font);
    ReleaseDC(window, dc);
    return 0;
}

#else /* -------------------------------------------------------- your_... */

int main(void)
{
    struct nk_user_font font;
    struct nk_context ctx;
    const struct nk_command *cmd;

    /* підготовка (один раз на початку) */
    font.userdata = nk_handle_ptr(your_font_data);
    font.height = your_font_height;
    font.width = your_text_width_calculation;
    nk_init_default(&ctx, &font);

    while (your_window_is_open()) {
        /* передати стан миші та клавіатури */
        nk_input_begin(&ctx);
        nk_input_motion(&ctx, your_mouse_x, your_mouse_y);
        nk_input_button(&ctx, NK_BUTTON_LEFT, your_mouse_x, your_mouse_y,
            your_mouse_is_down);
        /* nk_input_key(&ctx, ...), nk_input_scroll(&ctx, ...), ... */
        nk_input_end(&ctx);

        show(&ctx);

        /* намалювати: віддати команди цього кадру своєму малюванню */
        nk_foreach(cmd, &ctx) {
            switch (cmd->type) {
            case NK_COMMAND_LINE:
                your_draw_line((const struct nk_command_line*)cmd);
                break;
            case NK_COMMAND_RECT:
                your_draw_rect((const struct nk_command_rect*)cmd);
                break;
            default: /* [...] */
                break;
            }
        }
        nk_clear(&ctx);
    }
    nk_free(&ctx);
    return 0;
}

#endif
```

| Варіант | Збірка |
|---|---|
| 1 | як у розділі [Швидкий початок](#швидкий-початок) |
| 2 | `cl main.c user32.lib gdi32.lib msimg32.lib` (Windows) |
| 3 | зі своїм кодом замість `your_...` |

Власне введення повідомляє й місце клавіш через `nk_input_scan()`, а геймпад через
`nk_input_pad()` і `nk_input_pad_stick()`.
Щоб у власній програмі працювали методи введення, наприклад для китайської,
використовуйте також `nk_input_caret()` і `nk_input_compose()`.

Готове малювання для X11, OpenGL, GDI та Direct3D лежить у
[src/system](src/system/), Vulkan є там у складі спільного шару. Програми з ним — в
[example/platforms](example/platforms/), кожна має `Makefile`, `build.bat` або
обидва, наприклад:

```sh
make -C example/platforms/software/native
```

### Клавіатура, геймпад та ігри

Вікна з `src/system` і кожна програма, що сама повідомляє про клавіші, мають таке:

```c
const struct nk_input *in = &ctx->input;

/* камера: за місцем клавіш, тож W, A, S, D правильні в будь-якій розкладці */
if (!nk_wants_text_input(ctx)) {
    if (nk_input_is_scan_down(in, NK_SCAN_W)) forward();
    if (nk_input_is_scan_pressed(in, NK_SCAN_SPACE)) jump();
}
if (!nk_wants_mouse(ctx)) turn_camera(in->mouse.delta);

/* між nk_begin() і nk_end() лише для цього вікна, поза ними для всіх */
if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) save();

/* Enter натискає цю кнопку й без Tab перед тим */
nk_focus_default(ctx, nk_id(ctx, "Save"));

/* один раз на все перетягування: один крок для скасування */
nk_slider_float(ctx, 0, &volume, 1, 0.01f);
if (nk_widget_edit_finished(ctx)) add_undo_step();

/* останній елемент, тут вид програми: він забирає мишу, поки тримають кнопку */
nk_image(ctx, view);
if (nk_item_is_hovered(ctx)) zoom(in->mouse.scroll_delta.y);
if (nk_item_is_pressed(ctx, NK_BUTTON_RIGHT)) {
    nk_hold_mouse(ctx);
    turn_camera(in->mouse.delta);
}

/* однакові рядки: кожен має власні номери */
nk_id_push_int(ctx, row);
if (nk_button_label(ctx, "Delete")) remove_row(row);
nk_id_pop(ctx);
```

Tab, стрілки, Enter і Escape або хрестовина й кнопки геймпада керують інтерфейсом без
миші; Ctrl+Tab або верхні кнопки геймпада переходять до наступного вікна, також до
вкладок док-панелей. `nk_focus_widget()` додає ваш власний елемент,
`nk_focus_enable(ctx, nk_false)` усе це вимикає. Одне натискання Escape робить одну дію:
закінчує набір, потім закриває список чи запитання, а далі черга програми, про що каже
`nk_cancel()`. Вікно з прапорцем `NK_WINDOW_NO_CANCEL` на Escape не відповідає.

Інші програми, серед них файловий менеджер, лежать в
[example/features](example/features/). Інтерфейс із прикладу вище виглядає так
(збільшено вдвічі):

![приклад](_Documents/gallery/example.png)

## Подяки

Neuklear створено на основі [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear).
Щиро дякуємо його автору Micha Mettke та всім, хто долучився до проєкту: без їхньої
праці не було б і Neuklear.

Автор Nuklear дякує: Omar Cornut (ocornut@github) за бібліотеку
[imgui](https://github.com/ocornut/imgui), яка надихнула на створення Nuklear;
Casey Muratori за handmade hero та саму ідею інтерфейсу immediate mode; Sean
Barrett за чудові [бібліотеки](https://github.com/nothings/stb) з одного файлу;
Apoorva Joshi за [пакувальник](http://apoorvaj.io/single-header-packer.html) в
один файл.

Усередині є `stb_textedit`, `stb_truetype` і `stb_rect_pack` від Sean Barrett
(суспільне надбання).

Стандартний шрифт Dzvin Sans — наш (CC0 1.0). Латинські літери в ньому взято з
Aileron від Sora Sagano (dot colon).

## Ліцензія

Neuklear поширюється як суспільне надбання (Unlicense) або за ліцензією Boost
Software License 1.0, на вибір. Докладно — у файлі [LICENSE](LICENSE).
