#include <errno.h>
#include <freetype/freetype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s FONT_FILE [lcd|gray]\n", argv[0]);
        return EXIT_FAILURE;
    }
    int lcd = argc == 2 || strcmp(argv[2], "lcd") == 0;
    if (!lcd && strcmp(argv[2], "gray") != 0) {
        fprintf(stderr, "usage: %s FONT_FILE [lcd|gray]\n", argv[0]);
        return EXIT_FAILURE;
    }

    FT_Library library = NULL;
    FT_Face face = NULL;
    FT_Error error = FT_Init_FreeType(&library);
    if (error) {
        fprintf(stderr, "FT_Init_FreeType failed: %d\n", error);
        return EXIT_FAILURE;
    }

    error = FT_New_Face(library, argv[1], 0, &face);
    if (error) {
        fprintf(stderr, "FT_New_Face failed: %d\n", error);
        FT_Done_FreeType(library);
        return EXIT_FAILURE;
    }

    error = FT_Set_Pixel_Sizes(face, 0, 12);
    if (error) {
        fprintf(stderr, "FT_Set_Pixel_Sizes failed: %d\n", error);
        FT_Done_Face(face);
        FT_Done_FreeType(library);
        return EXIT_FAILURE;
    }

    FT_UInt glyph = FT_Get_Char_Index(face, 'M');
    FT_Int32 load_flags = FT_LOAD_DEFAULT | FT_LOAD_RENDER;
    load_flags |= lcd ? FT_LOAD_TARGET_LCD : FT_LOAD_TARGET_NORMAL;
    error = FT_Load_Glyph(face, glyph, load_flags);
    if (error) {
        fprintf(stderr, "FT_Load_Glyph failed: %d\n", error);
        FT_Done_Face(face);
        FT_Done_FreeType(library);
        return EXIT_FAILURE;
    }

    unsigned long checksum = 0;
    const unsigned char *buffer = face->glyph->bitmap.buffer;
    int pitch = face->glyph->bitmap.pitch;
    if (pitch < 0) {
        buffer += (long)(face->glyph->bitmap.rows - 1) * (long)(-pitch);
        pitch = -pitch;
    }
    for (unsigned int row = 0; row < face->glyph->bitmap.rows; ++row) {
        for (unsigned int column = 0; column < face->glyph->bitmap.width; ++column)
            checksum = checksum * 33u + buffer[(long)row * pitch + column];
    }

    printf("pixel_mode=%u width=%u rows=%u checksum=%08lx\n",
           face->glyph->bitmap.pixel_mode,
           face->glyph->bitmap.width,
           face->glyph->bitmap.rows,
           checksum & 0xffffffffUL);

    FT_Done_Face(face);
    FT_Done_FreeType(library);
    return EXIT_SUCCESS;
}
