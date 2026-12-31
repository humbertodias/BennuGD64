#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#elif !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include "bgdp.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef _WIN32
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
#endif

#define DIV1_STUB_SIZE 8819
#define DIV2_STUB_SIZE 602
#define DIV2_LOADER_OFFSET 543
#define DIV2_LOADER "DIV32RUN.DLL"
#define DIV2_GAME_HEADER_SIZE 40

enum div_engine { NO_DIV, DIV_1, DIV_2, DIV_DX };

static const char *const div_names[] = {
    [DIV_1] = "DIV 1",
    [DIV_2] = "DIV 2",
    [DIV_DX] = "DIV DX",
};

void print_div_headers(void)
{
    printf("%-10s  MZ stub with DIV at 0x1c\n", div_names[DIV_1]);
    printf("%-10s  MZ stub with %s at 0x%x\n",
           div_names[DIV_2], DIV2_LOADER, (unsigned int)DIV2_LOADER_OFFSET);
    printf("%-10s  DX trailer pointing to an embedded DIV 2 executable\n",
           div_names[DIV_DX]);
    printf("%-10s  Native runtime marker with matching .dat bytecode\n", div_names[DIV_DX]);
}

static enum div_engine read_div_dos(FILE *fp, long offset, uint64_t size)
{
    unsigned char header[32];
    unsigned char loader[sizeof DIV2_LOADER];

    if (size < sizeof header || fseek(fp, offset, SEEK_SET) != 0 ||
        fread(header, 1, sizeof header, fp) != sizeof header)
        return NO_DIV;

    if (size > DIV1_STUB_SIZE &&
        memcmp(header, "MZ\x73\x00\x12\x00", 6) == 0 &&
        memcmp(header + 0x1c, "DIV", 4) == 0)
        return DIV_1;

    if (size > DIV2_STUB_SIZE + DIV2_GAME_HEADER_SIZE &&
        memcmp(header, "MZ\x6a\x00\x02\x00", 6) == 0 &&
        fseek(fp, offset + DIV2_LOADER_OFFSET, SEEK_SET) == 0 &&
        fread(loader, 1, sizeof loader, fp) == sizeof loader &&
        memcmp(loader, DIV2_LOADER, sizeof loader) == 0)
        return DIV_2;

    return NO_DIV;
}

static enum div_engine read_div_companion(const char *filename)
{
    size_t stem = strlen(filename);

    if (stem >= 4 && filename[stem - 4] == '.' &&
        tolower((unsigned char)filename[stem - 3]) == 'e' &&
        tolower((unsigned char)filename[stem - 2]) == 'x' &&
        tolower((unsigned char)filename[stem - 1]) == 'e')
        stem -= 4;

    char *path = malloc(stem + sizeof ".dat");
    if (path == NULL)
        return NO_DIV;

    memcpy(path, filename, stem);
    memcpy(path + stem, ".dat", sizeof ".dat");
    struct stat info;
    int status = stat(path, &info);
    if (status != 0) {
        memcpy(path + stem, ".DAT", sizeof ".DAT");
        status = stat(path, &info);
    }

    FILE *fp = NULL;
    if (status == 0 && S_ISREG(info.st_mode))
        fp = fopen(path, "rb");
    free(path);
    if (fp == NULL)
        return NO_DIV;

    long size;
    enum div_engine engine = NO_DIV;
    if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) >= 0)
        engine = read_div_dos(fp, 0, (uint64_t)size);
    fclose(fp);
    return engine;
}

static int matches_div_runtime(FILE *fp, long size, enum div_engine companion)
{
    if (companion == DIV_2)
        return contains_marker(fp, size, "DIV2015 Run time library - version ");

    return companion == DIV_1 &&
           contains_marker(fp, size, "DIV32RUN Run time library - version ") &&
           contains_marker(fp, size, "DIV2015");
}

#ifndef _WIN32
static int decompress_upx(const char *filename, char *output)
{
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0)
        return 0;

    char *args[] = {"upx", "-d", "-o", output, "--", (char *)filename, NULL};
    pid_t child;
    int status = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO,
                                                  "/dev/null", O_WRONLY, 0);
    if (status == 0)
        status = posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
    if (status == 0)
        status = posix_spawnp(&child, args[0], &actions, NULL, args, environ);
    posix_spawn_file_actions_destroy(&actions);

    if (status == ENOENT)
        fprintf(stderr, "%s: upx is required to inspect the packed runtime\n", filename);
    if (status != 0)
        return 0;

    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    return waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int matches_packed_div_runtime(const char *filename, enum div_engine companion)
{
    char directory[PATH_MAX];
    char output[PATH_MAX];
    const char *tmpdir = getenv("TMPDIR");
    if (tmpdir == NULL || *tmpdir == '\0')
        tmpdir = "/tmp";

    int length = snprintf(directory, sizeof directory, "%s/bgdp-upx.XXXXXX", tmpdir);
    if (length < 0 || (size_t)length + sizeof "/runtime" > sizeof output ||
        mkdtemp(directory) == NULL)
        return 0;

    memcpy(output, directory, (size_t)length);
    memcpy(output + length, "/runtime", sizeof "/runtime");
    int matches = 0;
    if (decompress_upx(filename, output)) {
        FILE *fp = fopen(output, "rb");
        if (fp != NULL) {
            long size;
            if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) >= 0)
                matches = matches_div_runtime(fp, size, companion);
            fclose(fp);
        }
    }

    unlink(output);
    rmdir(directory);
    return matches;
}
#endif

static enum div_engine read_div_executable(FILE *fp, long size, const char *filename)
{
    unsigned char trailer[10];

    /* DIV DX appends the game, its data, and their sizes to the runtime. */
    if (size > (long)sizeof trailer &&
        fseek(fp, -(long)sizeof trailer, SEEK_END) == 0 &&
        fread(trailer, 1, sizeof trailer, fp) == sizeof trailer &&
        memcmp(trailer + 8, "DX", 2) == 0) {
        uint64_t game_size = read_le(trailer, 4);
        uint64_t data_size = read_le(trailer + 4, 4);
        long trailer_offset = size - (long)sizeof trailer;

        if (game_size + data_size < (uint64_t)trailer_offset &&
            read_div_dos(fp, trailer_offset - (long)(game_size + data_size),
                         game_size) == DIV_2)
            return DIV_DX;
    }

    enum div_engine engine = read_div_dos(fp, 0, (uint64_t)size);
    if (engine != NO_DIV)
        return engine;

    unsigned char header[4];
    if (!read_at(fp, 0, header, sizeof header) ||
        (memcmp(header, "\x7f" "ELF", 4) != 0 && memcmp(header, "MZ", 2) != 0))
        return NO_DIV;

    enum div_engine companion = read_div_companion(filename);
    if (matches_div_runtime(fp, size, companion))
        return DIV_DX;

#ifndef _WIN32
    if (companion != NO_DIV && contains_marker(fp, size, "UPX!") &&
        matches_packed_div_runtime(filename, companion))
        return DIV_DX;
#endif

    return NO_DIV;
}

int print_div(FILE *fp, long size, const char *filename)
{
    enum div_engine engine = read_div_executable(fp, size, filename);
    if (engine == NO_DIV)
        return 0;

    printf("EXE\nengine: %s\n", div_names[engine]);
    return 1;
}
