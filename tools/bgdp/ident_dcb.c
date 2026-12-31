#include "bgdp.h"

#include <string.h>

#define DCB_MAGIC "dcb\x0d\x0a\x1f\x00\x00"
#define DCL_MAGIC "dcl\x0d\x0a\x1f\x00\x00"
#define DC3_MAGIC "dc3\x0d\x0a\x1f\x00\x00"
#define DL3_MAGIC "dl3\x0d\x0a\x1f\x00\x00"
#define DCB_STUB_MAGIC "DCB Stub\x1a\x0d\x0a"
#define DC3_STUB_MAGIC "DC3 Stub\x1a\x0d\x0a"

enum { DCB_MAGIC_SIZE = 8 };

static const struct {
    const char *magic;
    const char *engine;
    unsigned int version;
    size_t version_size;
} engines[] = {
    { DCB_MAGIC, "Fenix",    0x0000, 4 },
    { DCB_MAGIC, "Fenix",    0x0100, 4 },
    { DCB_MAGIC, "Fenix",    0x0200, 4 },
    { DCB_MAGIC, "Fenix",    0x0300, 4 },
    { DCB_MAGIC, "Fenix",    0x0400, 4 },
    { DCB_MAGIC, "Fenix",    0x0500, 4 },
    { DCB_MAGIC, "Fenix",    0x0600, 4 },
    { DCB_MAGIC, "BennuGD",  0x0700, 4 },
    { DCB_MAGIC, "BennuGD",  0x0710, 4 },
    { DCL_MAGIC, "BennuGD",  0x0710, 4 },
    { DCB_MAGIC, "PixTudio", 0x0710, 4 },
    { DCL_MAGIC, "PixTudio", 0x0710, 4 },
    { DCB_MAGIC, "PixTudio", 0x0800, 4 },
    { DCL_MAGIC, "PixTudio", 0x0800, 4 },
    { DCB_MAGIC, "BennuGD2", 0x0800, 8 },
    { DCL_MAGIC, "BennuGD2", 0x0800, 8 },
    { DCB_MAGIC, "BennuGD2", 0x0801, 8 },
    { DCL_MAGIC, "BennuGD2", 0x0801, 8 },
    { DC3_MAGIC, "BennuGD3", 0x0801, 8 },
    { DL3_MAGIC, "BennuGD3", 0x0801, 8 },
};

void print_dcb_headers(void)
{
    printf("%-23s  %-10s  %-11s  %s\n",
           "Signature (hex)", "Engine", "DCB version", "Version bytes");

    for (size_t i = 0; i < sizeof engines / sizeof engines[0]; ++i) {
        const unsigned char *magic = (const unsigned char *)engines[i].magic;

        printf("%02x", (unsigned int)magic[0]);
        for (size_t j = 1; j < DCB_MAGIC_SIZE; ++j)
            printf(" %02x", (unsigned int)magic[j]);

        printf("  %-10s  0x%04X       %zu\n",
               engines[i].engine, engines[i].version, engines[i].version_size);
    }
}

void print_dcb_stub_headers(void)
{
    printf("%-10s  DCB Stub trailer with a 4-byte offset to DCB bytecode\n", "BennuGD");
    printf("%-10s  DCB Stub trailer with an 8-byte offset to DCB bytecode\n", "BennuGD2");
    printf("%-10s  DC3 Stub trailer with an 8-byte offset to DC3 bytecode\n", "BennuGD3");
}

static void print_bytecode(const char *format, const unsigned char *header,
                           const unsigned char *raw, size_t size, int embedded,
                           const char *runtime_engine)
{
    const char *separator = "";
    uint32_t version = (uint32_t)read_le(raw, sizeof version);

    puts(embedded ? "EXE" : format);
    if (embedded)
        printf("bytecode: %s\n", format);
    printf("version: %u.%02u  (0x%04X)\n",
           (version >> 8) & 0xFF, version & 0xFF, version);
    printf("engine: ");
    if (runtime_engine != NULL) {
        puts(runtime_engine);
        return;
    }

    for (size_t i = 0; i < sizeof engines / sizeof engines[0]; ++i) {
        size_t version_size = engines[i].version_size;
        if ((embedded ? size == version_size : size >= version_size) &&
            memcmp(header, engines[i].magic, DCB_MAGIC_SIZE) == 0 &&
            read_le(raw, version_size) == engines[i].version) {
            printf("%s%s", separator, engines[i].engine);
            separator = " or ";
        }
    }

    if (*separator == '\0')
        printf("Unknown");
    putchar('\n');
}

static const char *dcb_format(const unsigned char *header)
{
    if (memcmp(header, DCB_MAGIC, DCB_MAGIC_SIZE) == 0)
        return "DCB";
    if (memcmp(header, DCL_MAGIC, DCB_MAGIC_SIZE) == 0)
        return "DCL";
    if (memcmp(header, DC3_MAGIC, DCB_MAGIC_SIZE) == 0)
        return "DC3";
    if (memcmp(header, DL3_MAGIC, DCB_MAGIC_SIZE) == 0)
        return "DL3";
    return NULL;
}

int print_dcb_embedded(FILE *fp, long size)
{
    static const struct {
        const char *magic;
        const char *bytecode_magic;
        size_t offset_size;
    } layouts[] = {
        { DCB_STUB_MAGIC, DCB_MAGIC, 4 },
        { DCB_STUB_MAGIC, DCB_MAGIC, 8 },
        { DC3_STUB_MAGIC, DC3_MAGIC, 8 },
    };
    unsigned char trailer[sizeof DCB_STUB_MAGIC + 8];
    unsigned char bytecode[DCB_MAGIC_SIZE + 8];

    for (size_t i = 0; i < sizeof layouts / sizeof layouts[0]; ++i) {
        size_t offset_size = layouts[i].offset_size;
        size_t trailer_size = sizeof DCB_STUB_MAGIC + offset_size;
        size_t header_size = DCB_MAGIC_SIZE + offset_size;
        long trailer_offset = size - (long)trailer_size;

        if (trailer_offset <= (long)header_size ||
            !read_at(fp, trailer_offset, trailer, trailer_size) ||
            memcmp(trailer, layouts[i].magic, sizeof DCB_STUB_MAGIC) != 0)
            continue;

        /* These stub layouts use the same width for the offset and version. */
        uint64_t offset = read_le(trailer + sizeof DCB_STUB_MAGIC, offset_size);
        if (offset == 0 || offset > (uint64_t)trailer_offset - header_size ||
            (offset_size == 4 && offset > INT32_MAX) ||
            !read_at(fp, (long)offset, bytecode, header_size) ||
            memcmp(bytecode, layouts[i].bytecode_magic, DCB_MAGIC_SIZE) != 0)
            continue;

        const char *runtime_engine = NULL;
        if (offset_size == 4 && read_le(bytecode + DCB_MAGIC_SIZE, offset_size) == 0x0710) {
            int bennu = contains_marker(fp, (long)offset, "Bennu Game Development Interpreter\n");
            int pixtudio = contains_marker(fp, (long)offset, "Pixtudio comes with ABSOLUTELY NO WARRANTY;");

            if (bennu != pixtudio)
                runtime_engine = bennu ? "BennuGD" : "PixTudio";
        }

        print_bytecode(dcb_format(bytecode), bytecode, bytecode + DCB_MAGIC_SIZE, offset_size, 1,
                       runtime_engine);
        return 1;
    }

    return 0;
}

int print_dcb_file(const unsigned char *header, const unsigned char *raw, size_t size)
{
    const char *format = dcb_format(header);
    if (format == NULL)
        return 0;

    print_bytecode(format, header, raw, size, 0, NULL);
    return 1;
}
