/*
 * bgdp, the BennuGD printer: what a DCB is (engine and version, from dcbver,
 * github.com/humbertodias/dcbver) and its bytecode (-c, --dump).
 */

#include "bgdp.h"
#include "bennugd_git.h"

#include <string.h>

#ifndef BENNUGD_VERSION
#define BENNUGD_VERSION "0.0.0"
#endif
#define BGDP_VERSION "BGDP " BENNUGD_VERSION " (" __DATE__ " " __TIME__ ")"

static void print_headers(void)
{
    print_dcb_headers();
    printf("\n%-10s  %s\n", "Engine", "File marker");
    print_div_headers();
    print_dcb_stub_headers();
    print_gemix_headers();
    print_divgo_headers();
}

static int print_other_format(FILE *fp, const char *filename)
{
    long size;

    if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0)
        return 0;

    return print_dcb_embedded(fp, size) ||
           print_div(fp, size, filename) ||
           print_gemix(fp, size) ||
           print_divgo(fp, size);
}

int main(int argc, char **argv)
{
    unsigned char header[8];
    unsigned char raw[8];
    size_t version_size;
    const char *filename = NULL;
    int show_headers = 0;
    int disassemble = 0;
    int dump = 0;
    int arg;
    FILE *fp;

    if (argc == 2 && (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "--version") == 0)) {
        puts(BGDP_VERSION);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        printf("bgdp - BennuGD printer\n"
               "Usage:\n"
               "  bgdp FILE             Identify the file and show its version when available.\n"
               "  bgdp --headers        List known headers and file markers.\n"
               "  bgdp --headers FILE   List known headers, then identify the file.\n"
               "  bgdp -c FILE          Disassemble a BennuGD DCB or DCL compiled with bgdc -g,\n"
               "                        with its source lines.\n"
               "  bgdp --dump FILE      List the instructions of a BennuGD DCB or DCL as bgdi\n"
               "                        traces them; works without bgdc -g.\n"
               "  bgdp -v, --version    Show the version of bgdp.\n"
               "  bgdp --help           Show this help.\n");
        return 0;
    }

    for (arg = 1; arg < argc; ++arg) {
        if (strcmp(argv[arg], "--headers") == 0) {
            if (show_headers)
                break;
            show_headers = 1;
        } else if (strcmp(argv[arg], "-c") == 0 || strcmp(argv[arg], "-d") == 0 ||
                   strcmp(argv[arg], "--dump") == 0) {
            if (disassemble)
                break;
            disassemble = 1;
            dump = strcmp(argv[arg], "-c") != 0;
        } else {
            if (filename != NULL)
                break;
            filename = argv[arg];
        }
    }

    if (arg != argc || argc == 1 || (disassemble && (show_headers || filename == NULL))) {
        fprintf(stderr, "usage: bgdp [--headers] [file]\n       bgdp -c file\n       bgdp --dump file\n"
                        "Try 'bgdp --help' for examples.\n");
        return 1;
    }

    if (disassemble) {
        int status;

        fp = fopen(filename, "rb");
        if (!fp) {
            perror(filename);
            return 1;
        }
        status = disasm_file(fp, filename, dump);
        fclose(fp);
        return status;
    }

    if (show_headers)
        print_headers();
    if (filename == NULL)
        return 0;
    if (show_headers)
        putchar('\n');

    fp = fopen(filename, "rb");
    if (!fp) {
        perror(filename);
        return 1;
    }

    if (fread(header, 1, sizeof header, fp) != sizeof header ||
        (version_size = fread(raw, 1, sizeof raw, fp)) < sizeof(uint32_t)) {
        fprintf(stderr, "%s: file too short\n", filename);
        fclose(fp);
        return 1;
    }
    int recognized = print_dcb_file(header, raw, version_size) || print_other_format(fp, filename);
    fclose(fp);
    if (recognized)
        return 0;

    fprintf(stderr, "%s: file format not recognized\n", filename);
    return 1;
}
