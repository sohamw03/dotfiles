#define _GNU_SOURCE

#include <dlfcn.h>
#include <errno.h>
#include <freetype/freetype.h>
#include <freetype/ftlcdfil.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Per-process FreeType rendering policy.
 *
 * WINFONT_LCD_WEIGHTS accepts five comma-separated bytes in 1/256 units, for
 * example: 0,85,86,85,0. The hook validates normalization, symmetry, and
 * approximate color balance, then reapplies the selected filter whenever a
 * client changes it.
 *
 * WINFONT_TEXT_CONTRAST is a small coverage-contrast enhancement in the
 * [0,1] range. It is applied after FreeType has rendered either a grayscale
 * or LCD bitmap. This is deliberately a coverage transform, not a blur or a
 * synthetic outline: it keeps glyph edges in the same hinted positions while
 * making the interior stems clean and dark on both light and dark surfaces.
 *
 * WINFONT_FORCE_HINT=1 strips FT_LOAD_NO_HINTING from glyph loads (except
 * metrics-only FT_LOAD_NO_SCALE loads). This targets clients such as Flutter
 * that deliberately disable hinting. Off by default: forcing hints changes
 * glyph advances and can disturb fractional layouts.
 */

typedef FT_Error (*FT_Init_FreeType_Fn)(FT_Library *alibrary);
typedef FT_Error (*FT_New_Library_Fn)(FT_Memory memory, FT_Library *alibrary);
typedef FT_Error (*FT_Set_Lcd_Filter_Fn)(FT_Library library, FT_LcdFilter filter);
typedef FT_Error (*FT_Set_Lcd_Weights_Fn)(FT_Library library, unsigned char *weights);
typedef FT_Error (*FT_Load_Glyph_Fn)(FT_Face face, FT_UInt glyph_index, FT_Int32 load_flags);
typedef FT_Error (*FT_Load_Char_Fn)(FT_Face face, FT_ULong char_code, FT_Int32 load_flags);
typedef FT_Error (*FT_Render_Glyph_Fn)(FT_GlyphSlot slot, FT_Render_Mode render_mode);

static unsigned char g_weights[FT_LCD_FILTER_FIVE_TAPS];
static unsigned char g_contrast_lut[256];
static float g_text_contrast = 0.25f;
static atomic_bool g_force_hint = false;
static atomic_bool g_lcd_enabled = false;
static atomic_bool g_contrast_enabled = true;
static pthread_once_t g_config_once = PTHREAD_ONCE_INIT;
static pthread_once_t g_resolve_once = PTHREAD_ONCE_INIT;

static FT_Init_FreeType_Fn next_init_freetype;
static FT_New_Library_Fn next_new_library;
static FT_Set_Lcd_Filter_Fn next_set_lcd_filter;
static FT_Set_Lcd_Weights_Fn next_set_lcd_weights;
static FT_Load_Glyph_Fn next_load_glyph;
static FT_Load_Char_Fn next_load_char;
static FT_Render_Glyph_Fn next_render_glyph;

/* These are per-thread because FreeType faces and slots are not thread-safe. */
static __thread unsigned int t_load_depth __attribute__((tls_model("global-dynamic")));
static __thread bool t_rendered_during_load __attribute__((tls_model("global-dynamic")));

static void build_contrast_lut(void) {
    for (unsigned int value = 0; value < 256; ++value) {
        float x = (float)value / 255.0f;
        float y = x + g_text_contrast * x * (1.0f - x);
        if (y < 0.0f)
            y = 0.0f;
        else if (y > 1.0f)
            y = 1.0f;
        g_contrast_lut[value] = (unsigned char)(y * 255.0f + 0.5f);
    }
}

static void load_contrast_config(void) {
    const char *value = getenv("WINFONT_TEXT_CONTRAST");
    if (value && (strcmp(value, "off") == 0 || strcmp(value, "none") == 0)) {
        g_text_contrast = 0.0f;
    } else if (value) {
        char *end = NULL;
        errno = 0;
        float parsed = strtof(value, &end);
        if (!errno && end && *end == '\0' && parsed >= 0.0f && parsed <= 1.0f)
            g_text_contrast = parsed;
    }
    build_contrast_lut();
    atomic_store_explicit(&g_contrast_enabled, g_text_contrast > 0.0f, memory_order_release);
}

static void load_lcd_config(void) {
    const char *value = getenv("WINFONT_LCD_WEIGHTS");
    if (!value || strcmp(value, "off") == 0 || strcmp(value, "none") == 0)
        return;

    char copy[128];
    if (snprintf(copy, sizeof(copy), "%s", value) >= (int)sizeof(copy))
        return;

    unsigned int parsed[FT_LCD_FILTER_FIVE_TAPS] = {0};
    char *save = NULL;
    char *token = strtok_r(copy, ",", &save);
    for (size_t i = 0; i < FT_LCD_FILTER_FIVE_TAPS; ++i) {
        if (!token)
            return;
        errno = 0;
        char *end = NULL;
        unsigned long number = strtoul(token, &end, 10);
        if (errno || !end || *end != '\0' || number > UCHAR_MAX)
            return;
        parsed[i] = (unsigned int)number;
        token = strtok_r(NULL, ",", &save);
    }
    if (token)
        return;

    unsigned int sum = 0;
    for (size_t i = 0; i < FT_LCD_FILTER_FIVE_TAPS; ++i)
        sum += parsed[i];
    if (sum != 256)
        return;

    int left_right = (int)parsed[0] - (int)parsed[4];
    int near_far = (int)parsed[1] - (int)parsed[3];
    int color_balance = (int)(parsed[0] + parsed[1]) - (int)parsed[2];
    if (left_right < 0) left_right = -left_right;
    if (near_far < 0) near_far = -near_far;
    if (color_balance < 0) color_balance = -color_balance;
    if (left_right > 1 || near_far > 1)
        return;

    const char *allow_fringe = getenv("WINFONT_ALLOW_COLOR_FRINGE");
    if (color_balance > 2 &&
        (!allow_fringe || (strcmp(allow_fringe, "1") != 0 && strcmp(allow_fringe, "true") != 0)))
        return;

    for (size_t i = 0; i < FT_LCD_FILTER_FIVE_TAPS; ++i)
        g_weights[i] = (unsigned char)parsed[i];
    atomic_store_explicit(&g_lcd_enabled, true, memory_order_release);
}

static void load_hint_config(void) {
    const char *value = getenv("WINFONT_FORCE_HINT");
    bool enabled = value && (strcmp(value, "1") == 0 || strcmp(value, "true") == 0 ||
                             strcmp(value, "on") == 0 || strcmp(value, "yes") == 0);
    atomic_store_explicit(&g_force_hint, enabled, memory_order_release);
}

static FT_Int32 filter_load_flags(FT_Int32 load_flags) {
    if (!atomic_load_explicit(&g_force_hint, memory_order_acquire))
        return load_flags;
    /* Never distort metrics-only loads. */
    if (load_flags & FT_LOAD_NO_SCALE)
        return load_flags;
    /* Force native hinting for clients (e.g. Flutter) that disable it. */
    load_flags &= ~(FT_LOAD_NO_HINTING | FT_LOAD_FORCE_AUTOHINT);
    return load_flags;
}

static void load_config(void) {
    load_contrast_config();
    load_lcd_config();
    load_hint_config();
}

static void ensure_config(void) {
    pthread_once(&g_config_once, load_config);
}

static void resolve_symbols(void) {
    next_init_freetype = (FT_Init_FreeType_Fn)dlsym(RTLD_NEXT, "FT_Init_FreeType");
    next_new_library = (FT_New_Library_Fn)dlsym(RTLD_NEXT, "FT_New_Library");
    next_set_lcd_filter = (FT_Set_Lcd_Filter_Fn)dlsym(RTLD_NEXT, "FT_Library_SetLcdFilter");
    next_set_lcd_weights = (FT_Set_Lcd_Weights_Fn)dlsym(RTLD_NEXT, "FT_Library_SetLcdFilterWeights");
    next_load_glyph = (FT_Load_Glyph_Fn)dlsym(RTLD_NEXT, "FT_Load_Glyph");
    next_load_char = (FT_Load_Char_Fn)dlsym(RTLD_NEXT, "FT_Load_Char");
    next_render_glyph = (FT_Render_Glyph_Fn)dlsym(RTLD_NEXT, "FT_Render_Glyph");
}

static void ensure_symbols(void) {
    pthread_once(&g_resolve_once, resolve_symbols);
}

static void apply_weights(FT_Library library) {
    ensure_config();
    ensure_symbols();
    if (atomic_load_explicit(&g_lcd_enabled, memory_order_acquire) && next_set_lcd_weights)
        (void)next_set_lcd_weights(library, g_weights);
}

static void apply_text_contrast(FT_GlyphSlot slot) {
    ensure_config();
    if (!slot || slot->format != FT_GLYPH_FORMAT_BITMAP || !slot->bitmap.buffer)
        return;
    if (!atomic_load_explicit(&g_contrast_enabled, memory_order_acquire))
        return;
    if (slot->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY &&
        slot->bitmap.pixel_mode != FT_PIXEL_MODE_LCD &&
        slot->bitmap.pixel_mode != FT_PIXEL_MODE_LCD_V)
        return;
    if (slot->bitmap.num_grays != 256 || slot->bitmap.rows == 0 || slot->bitmap.pitch == 0)
        return;

    int signed_pitch = slot->bitmap.pitch;
    size_t row_bytes = (size_t)(signed_pitch < 0 ? -signed_pitch : signed_pitch);
    unsigned char *buffer = slot->bitmap.buffer;
    if (signed_pitch < 0)
        buffer += (size_t)(slot->bitmap.rows - 1) * row_bytes;

    for (unsigned int row = 0; row < slot->bitmap.rows; ++row) {
        unsigned char *line = buffer + (size_t)row * row_bytes;
        for (size_t column = 0; column < row_bytes; ++column)
            line[column] = g_contrast_lut[line[column]];
    }
}

static void begin_load(void) {
    if (t_load_depth++ == 0)
        t_rendered_during_load = false;
}

static void finish_load(FT_Face face, FT_Int32 load_flags, FT_Error error) {
    bool outermost = t_load_depth == 1;
    if (outermost && !error && (load_flags & FT_LOAD_RENDER) && !t_rendered_during_load && face)
        apply_text_contrast(face->glyph);
    if (t_load_depth > 0)
        --t_load_depth;
}

static void finish_init(FT_Error error, FT_Library library) {
    if (!error && library)
        apply_weights(library);
}

FT_Error FT_Init_FreeType(FT_Library *alibrary) {
    ensure_symbols();
    if (!next_init_freetype) {
        errno = ENOSYS;
        return -1;
    }
    FT_Library library = NULL;
    FT_Error error = next_init_freetype(&library);
    if (alibrary)
        *alibrary = library;
    finish_init(error, library);
    return error;
}

FT_Error FT_New_Library(FT_Memory memory, FT_Library *alibrary) {
    ensure_symbols();
    if (!next_new_library) {
        errno = ENOSYS;
        return -1;
    }
    FT_Library library = NULL;
    FT_Error error = next_new_library(memory, &library);
    if (alibrary)
        *alibrary = library;
    finish_init(error, library);
    return error;
}

FT_Error FT_Library_SetLcdFilter(FT_Library library, FT_LcdFilter filter) {
    ensure_symbols();
    if (!next_set_lcd_filter) {
        errno = ENOSYS;
        return -1;
    }
    FT_Error error = next_set_lcd_filter(library, filter);
    if (!error && filter != FT_LCD_FILTER_NONE)
        apply_weights(library);
    return error;
}

FT_Error FT_Library_SetLcdFilterWeights(FT_Library library, unsigned char *weights) {
    ensure_symbols();
    if (!next_set_lcd_weights) {
        errno = ENOSYS;
        return -1;
    }
    FT_Error error = next_set_lcd_weights(library, weights);
    if (!error && weights && weights[2])
        apply_weights(library);
    return error;
}

FT_Error FT_Load_Glyph(FT_Face face, FT_UInt glyph_index, FT_Int32 load_flags) {
    ensure_symbols();
    if (!next_load_glyph) {
        errno = ENOSYS;
        return -1;
    }
    begin_load();
    FT_Error error = next_load_glyph(face, glyph_index, filter_load_flags(load_flags));
    finish_load(face, load_flags, error);
    return error;
}

FT_Error FT_Load_Char(FT_Face face, FT_ULong char_code, FT_Int32 load_flags) {
    ensure_symbols();
    if (!next_load_char) {
        errno = ENOSYS;
        return -1;
    }
    begin_load();
    FT_Error error = next_load_char(face, char_code, filter_load_flags(load_flags));
    finish_load(face, load_flags, error);
    return error;
}

FT_Error FT_Render_Glyph(FT_GlyphSlot slot, FT_Render_Mode render_mode) {
    ensure_symbols();
    if (!next_render_glyph) {
        errno = ENOSYS;
        return -1;
    }
    FT_Error error = next_render_glyph(slot, render_mode);
    if (!error) {
        apply_text_contrast(slot);
        if (t_load_depth > 0)
            t_rendered_during_load = true;
    }
    return error;
}
