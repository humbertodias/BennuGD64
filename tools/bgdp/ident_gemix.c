#include "bgdp.h"

#include <ctype.h>
#include <string.h>

void print_gemix_headers(void)
{
    printf("%-10s  PE with Gemix runtime markers and appended bytecode\n", "Gemix");
    printf("%-10s  GBC program and source names followed by GMX_mod_stdmain\n", "Gemix");
}

static int read_gemix_executable(FILE *fp, long size)
{
    unsigned char dos[64];
    unsigned char pe[24];
    unsigned char section[40];
    unsigned char trailer[4];

    if (size < (long)sizeof dos ||
        !read_at(fp, 0, dos, sizeof dos) || memcmp(dos, "MZ", 2) != 0 ||
        !read_at(fp, size - (long)sizeof trailer, trailer, sizeof trailer))
        return 0;

    uint64_t pe_offset = read_le(dos + 0x3c, 4);
    uint64_t bytecode = read_le(trailer, sizeof trailer);
    if (bytecode >= (uint64_t)size - sizeof trailer ||
        pe_offset + sizeof pe > bytecode ||
        !read_at(fp, (long)pe_offset, pe, sizeof pe) || memcmp(pe, "PE\0\0", 4) != 0)
        return 0;

    uint64_t section_table = pe_offset + sizeof pe + read_le(pe + 20, 2);
    uint64_t sections = read_le(pe + 6, 2);
    if (section_table + sections * sizeof section > bytecode ||
        fseek(fp, (long)section_table, SEEK_SET) != 0)
        return 0;

    uint64_t runtime_end = 0;
    for (uint64_t i = 0; i < sections; ++i) {
        if (fread(section, 1, sizeof section, fp) != sizeof section)
            return 0;
        uint64_t end = read_le(section + 16, 4) + read_le(section + 20, 4);
        if (end > runtime_end)
            runtime_end = end;
    }

    return runtime_end == bytecode &&
           contains_marker(fp, (long)bytecode, "GemixApp") &&
           contains_marker(fp, (long)bytecode, "Erroneous bytecode format");
}

static int read_gemix_bytecode(FILE *fp, long size)
{
    unsigned char field[4];
    unsigned char module[15];
    int ch;

    if (fseek(fp, 0, SEEK_SET) != 0)
        return 0;
    ch = fgetc(fp);
    if (!isalpha(ch) && ch != '_')
        return 0;
    do {
        ch = fgetc(fp);
    } while (isalnum(ch) || ch == '_');
    if (ch != '\0' || fread(field, 1, sizeof field, fp) != sizeof field)
        return 0;

    /* GBC starts with a program name, then length-prefixed source names. */
    uint64_t sources = read_le(field, sizeof field);
    if (sources == 0)
        return 0;
    for (uint64_t i = 0; i < sources; ++i) {
        if (fread(field, 1, sizeof field, fp) != sizeof field)
            return 0;
        uint64_t length = read_le(field, sizeof field);
        long position = ftell(fp);
        if (position < 0 || position > size || length == 0 ||
            length > (uint64_t)(size - position) ||
            fseek(fp, (long)length, SEEK_CUR) != 0)
            return 0;
    }

    return fread(field, 1, sizeof field, fp) == sizeof field && read_le(field, 4) > 0 &&
           fread(field, 1, sizeof field, fp) == sizeof field && read_le(field, 4) == sizeof module &&
           fread(module, 1, sizeof module, fp) == sizeof module &&
           memcmp(module, "GMX_mod_stdmain", sizeof module) == 0 && fgetc(fp) != EOF;
}

int print_gemix(FILE *fp, long size)
{
    if (read_gemix_executable(fp, size)) {
        printf("EXE\nengine: Gemix\n");
        return 1;
    }
    if (read_gemix_bytecode(fp, size)) {
        printf("GBC\nengine: Gemix\n");
        return 1;
    }
    return 0;
}
