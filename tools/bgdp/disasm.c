#include "bgdp.h"
#include "pslang.h"

#include <stdlib.h>
#include <string.h>

/*
 * bgdp -c and --dump: list the bytecode of a BennuGD DCB or DCL (versions
 * 0x0700 and 0x0710), one process at a time. -c reads like "javap -c", with
 * the source lines of a DCB compiled with bgdc -g; --dump prints each
 * instruction as bgdi's trace does (core/common/debug.c, mnemonic_dump). The
 * layout is core/include/dcb.h's, read field by field so that the byte order
 * of the machine does not matter; the opcodes are core/include/pslang.h's.
 * From dcbver (github.com/humbertodias/dcbver).
 */

#define DCB_MAGIC "dcb\x0d\x0a\x1f\x00\x00"
#define DCL_MAGIC "dcl\x0d\x0a\x1f\x00\x00"
#define DCB_STUB_MAGIC "DCB Stub\x1a\x0d\x0a"

enum {
    MAGIC_SIZE = 8,
    ID_SIZE = 64,       /* Name[60], Code */
    ID_NAME_SIZE = 60,
    PROC_SIZE = 84,     /* 21 uint32 fields */
    VAR_SIZE = 56,      /* typedef (8 + 8 * 4 + 4), ID, Offset, Varspace */
    SYSPROC_SIZE = 16,  /* Id, Type, Params, Code, then Params type bytes */
    PROC_FUNCTION = 0x04
};

/* Header fields, as uint32 indexes after the magic */
enum {
    H_VERSION, H_NPROCS, H_NFILES, H_NID, H_NSTRINGS, H_NLOCSTRINGS, H_NLOCVARS,
    H_NGLOVARS, H_NVARSPACES, H_SGLOBAL, H_SLOCAL, H_STEXT, H_NIMPORTS,
    H_NSOURCEFILES, H_NSYSPROCSCODES, H_RESERVED1, H_RESERVED1B, H_OPROCSTAB,
    H_OID, H_OSTRINGS, H_OTEXT, H_OGLOBAL, H_OGLOVARS, H_OLOCAL, H_OLOCVARS,
    H_OLOCSTRINGS, H_OVARSPACES, H_OFILESTAB, H_OIMPORTS, H_OSOURCEFILES,
    H_OSYSPROCSCODES, H_RESERVED2, H_RESERVED2B, H_COUNT
};

/* Process record fields */
enum {
    P_ID, P_FLAGS, P_NPARAMS, P_NPRIVARS, P_NPRISTRINGS, P_NPUBVARS,
    P_NPUBSTRINGS, P_NSENTENCES, P_SPRIVATE, P_SPUBLIC, P_SCODE, P_OPRIVATE,
    P_OPRIVARS, P_OPRISTRINGS, P_OPUBLIC, P_OPUBVARS, P_OPUBSTRINGS, P_OCODE,
    P_OSENTENCES, P_OEXITCODE, P_OERRORCODE
};

static const struct {
    int code;
    const char *name;
} mnemonics[] = {
    { MN_END, "END" },
    { MN_RETURN, "RETURN" },
    { MN_FRAME, "FRAME" },
    { MN_DUP, "DUP" },
    { MN_PUSH, "PUSH" },
    { MN_POP, "POP" },
    { MN_SWITCH, "SWITCH" },
    { MN_CASE, "CASE" },
    { MN_CASE_R, "CASE_R" },
    { MN_CALL, "CALL" },
    { MN_SYSCALL, "SYSCALL" },
    { MN_PROC, "PROCESS" },
    { MN_SYSPROC, "SYSPROC" },
    { MN_CLONE, "CLONE" },
    { MN_TYPE, "TYPE" },
    { MN_DEBUG, "DEBUG" },
    { MN_INDEX, "INDEX" },
    { MN_ARRAY, "ARRAY" },
    { MN_PRIVATE, "PRIVATE" },
    { MN_LOCAL, "LOCAL" },
    { MN_GLOBAL, "GLOBAL" },
    { MN_REMOTE, "REMOTE" },
    { MN_PTR, "PTR" },
    { MN_GET_PRIV, "GET_PRIVATE" },
    { MN_GET_LOCAL, "GET_LOCAL" },
    { MN_GET_GLOBAL, "GET_GLOBAL" },
    { MN_GET_REMOTE, "GET_REMOTE" },
    { MN_JUMP, "JUMP" },
    { MN_JFALSE, "JFALSE" },
    { MN_JTRUE, "JTRUE" },
    { MN_JTFALSE, "JTFALSE" },
    { MN_JTTRUE, "JTTRUE" },
    { MN_JNOCASE, "JNOCASE" },
    { MN_NEG, "NEG" },
    { MN_NOT, "NOT" },
    { MN_MUL, "MUL" },
    { MN_DIV, "DIV" },
    { MN_ADD, "ADD" },
    { MN_SUB, "SUB" },
    { MN_MOD, "MOD" },
    { MN_ROR, "ROR" },
    { MN_ROL, "ROL" },
    { MN_AND, "AND" },
    { MN_OR, "OR" },
    { MN_XOR, "XOR" },
    { MN_EQ, "EQ" },
    { MN_NE, "NE" },
    { MN_GT, "GT" },
    { MN_LT, "LT" },
    { MN_GTE, "GTE" },
    { MN_LTE, "LTE" },
    { MN_POSTINC, "POSTINC" },
    { MN_POSTDEC, "POSTDEC" },
    { MN_INC, "INC" },
    { MN_DEC, "DEC" },
    { MN_LET, "LET" },
    { MN_VARADD, "VARADD" },
    { MN_VARSUB, "VARSUB" },
    { MN_VARMUL, "VARMUL" },
    { MN_VARDIV, "VARDIV" },
    { MN_VARMOD, "VARMOD" },
    { MN_VARXOR, "VARXOR" },
    { MN_VARAND, "VARAND" },
    { MN_VAROR, "VAROR" },
    { MN_VARROR, "VARROR" },
    { MN_VARROL, "VARROL" },
    { MN_SUBSTR, "SUBSTR" },
    { MN_STRI2CHR, "STRI2CHR" },
    { MN_INT2STR, "INT2STR" },
    { MN_FLOAT2STR, "FLOAT2STR" },
    { MN_CHR2STR, "CHR2STR" },
    { MN_LETNP, "LETNP" },
    { MN_BNOT, "BNOT" },
    { MN_BAND, "BAND" },
    { MN_BOR, "BOR" },
    { MN_BXOR, "BXOR" },
    { MN_INT2FLOAT, "INT2FLOAT" },
    { MN_FLOAT2INT, "FLOAT2INT" },
    { MN_A2STR, "A2STR" },
    { MN_STR2A, "STR2A" },
    { MN_STRACAT, "STRACAT" },
    { MN_INT2WORD, "INT2WORD" },
    { MN_INT2BYTE, "INT2BYTE" },
    { MN_NCALL, "NCALL" },
    { MN_EXITHNDLR, "EXITHNDLR" },
    { MN_ERRHNDLR, "ERRHNDLR" },
    { MN_RESUME, "RESUME" },
    { MN_RESUMEGOTO, "RESUMEGOTO" },
    { MN_REPEAT, "REPEAT" },
    { MN_BREAK, "BREAK" },
    { MN_BRFALSE, "BRFALSE" },
    { MN_RETRUE, "RETRUE" },
    { MN_REFALSE, "REFALSE" },
    { MN_POINTER2STR, "POINTER2STR" },
    { MN_STR2INT, "STR2INT" },
    { MN_STR2FLOAT, "STR2FLOAT" },
    { MN_STR2CHR, "STR2CHR" },
    { MN_PUBLIC, "PUBLIC" },
    { MN_GET_PUBLIC, "GET_PUBLIC" },
    { MN_REMOTE_PUBLIC, "REMOTE_PUBLIC" },
    { MN_GET_REMOTE_PUBLIC, "GET_REMOTE_PUBLIC" },
};

struct dcb {
    const unsigned char *data;
    size_t size;
    uint32_t h[H_COUNT];
    int bad;            /* set when a read falls outside the file */
    const char *path;   /* for the source files next to the DCB */
    char **source_names;
    char **source_texts;
    char ***source_lines;
    size_t *source_counts;
};

/* ---------------------------------------------------------------------- */

static uint32_t u32(struct dcb *d, uint64_t offset)
{
    if (offset + 4 > d->size) {
        d->bad = 1;
        return 0;
    }
    return (uint32_t)read_le(d->data + offset, 4);
}

static const char *mnemonic_name(int code)
{
    for (size_t i = 0; i < sizeof mnemonics / sizeof mnemonics[0]; ++i) {
        if (mnemonics[i].code == (code & MN_MASK))
            return mnemonics[i].name;
    }
    return NULL;
}

static const char *type_suffix(int code)
{
    switch (MN_TYPEOF(code)) {
    case MN_UNSIGNED:            return ".UNSIGNED";
    case MN_WORD:                return ".SHORT";
    case MN_WORD | MN_UNSIGNED:  return ".WORD";
    case MN_BYTE:                return ".CHAR";
    case MN_BYTE | MN_UNSIGNED:  return ".BYTE";
    case MN_FLOAT:               return ".FLOAT";
    case MN_STRING:              return ".STRING";
    default:                     return "";
    }
}

/* A NUL-terminated string inside the file, or NULL */
static const char *text_at(struct dcb *d, uint64_t offset, size_t max)
{
    if (offset >= d->size)
        return NULL;
    if (max > d->size - offset)
        max = d->size - (size_t)offset;
    if (memchr(d->data + offset, '\0', max) == NULL)
        return NULL;
    return (const char *)d->data + offset;
}

static const char *id_name(struct dcb *d, uint32_t code)
{
    for (uint32_t n = 0; n < d->h[H_NID]; ++n) {
        uint64_t record = (uint64_t)d->h[H_OID] + (uint64_t)n * ID_SIZE;
        if (u32(d, record + ID_NAME_SIZE) == code && !d->bad) {
            const char *name = text_at(d, record, ID_NAME_SIZE);
            return name ? name : "(?)";
        }
        if (d->bad)
            break;
    }
    return "(?)";
}

static const char *string_at(struct dcb *d, int32_t n)
{
    if (n < 0 || (uint32_t)n >= d->h[H_NSTRINGS])
        return NULL;
    uint32_t offset = u32(d, (uint64_t)d->h[H_OSTRINGS] + (uint64_t)n * 4);
    if (d->bad || offset >= d->h[H_STEXT])
        return NULL;
    return text_at(d, (uint64_t)d->h[H_OTEXT] + offset, d->h[H_STEXT] - offset);
}

/* Name of the variable that starts at this offset (top level only) */
static const char *var_at(struct dcb *d, uint32_t table, uint32_t count, int32_t offset)
{
    for (uint32_t n = 0; n < count; ++n) {
        uint64_t record = (uint64_t)table + (uint64_t)n * VAR_SIZE;
        uint32_t var_offset = u32(d, record + 48);
        if (d->bad)
            return NULL;
        if ((int32_t)var_offset == offset)
            return id_name(d, u32(d, record + 44));
    }
    return NULL;
}

/* Name and parameter types of a module function */
static int sysproc_at(struct dcb *d, int32_t code, const char **name, const char **types, uint32_t *ntypes)
{
    uint64_t record = d->h[H_OSYSPROCSCODES];

    for (uint32_t n = 0; n < d->h[H_NSYSPROCSCODES]; ++n) {
        uint32_t params = u32(d, record + 8);
        if (d->bad || record + SYSPROC_SIZE + params > d->size)
            return 0;
        if ((int32_t)u32(d, record + 12) == code) {
            *name = id_name(d, u32(d, record));
            *types = (const char *)d->data + record + SYSPROC_SIZE;
            *ntypes = params;
            return 1;
        }
        record += SYSPROC_SIZE + params;
    }
    return 0;
}

static void print_escaped(const char *s)
{
    putchar('"');
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\')
            printf("\\%c", c);
        else if (c == '\n')
            fputs("\\n", stdout);
        else if (c == '\r')
            fputs("\\r", stdout);
        else if (c == '\t')
            fputs("\\t", stdout);
        else if (c < 0x20)
            printf("\\x%02X", c);
        else
            putchar(c);
    }
    putchar('"');
}

/* ---------------------------------------------------------------------- */
/* Source files: their path is in the DCB (bgdc -g), their text on disk   */

static char *read_text_file(const char *path)
{
    FILE *fp = fopen(path, "rb");
    char *text = NULL;
    long size;

    if (!fp)
        return NULL;
    if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) >= 0 && fseek(fp, 0, SEEK_SET) == 0 &&
        (text = malloc((size_t)size + 1)) != NULL) {
        if (fread(text, 1, (size_t)size, fp) != (size_t)size) {
            free(text);
            text = NULL;
        } else {
            text[size] = '\0';
        }
    }
    fclose(fp);
    return text;
}

static const char *base_name(const char *path)
{
    const char *base = path;
    for (const char *p = path; *p; ++p) {
        if (*p == '/' || *p == '\\')
            base = p + 1;
    }
    return base;
}

/* The stored path, or a file of the same name next to the DCB */
static char *read_source(struct dcb *d, const char *stored)
{
    char *text = read_text_file(stored);
    if (text)
        return text;

    const char *dir_end = base_name(d->path);
    size_t dir_size = (size_t)(dir_end - d->path);
    const char *base = base_name(stored);
    char *candidate = malloc(dir_size + strlen(base) + 1);
    if (!candidate)
        return NULL;
    memcpy(candidate, d->path, dir_size);
    strcpy(candidate + dir_size, base);
    text = read_text_file(candidate);
    free(candidate);
    return text;
}

/* Split into lines, trimmed like the BennuGD runtime does */
static char **split_lines(char *text, size_t *count)
{
    size_t allocated = 64;
    char **lines = malloc(allocated * sizeof *lines);
    char *p = text;

    *count = 0;
    while (lines && *p) {
        char *end = strchr(p, '\n');
        char *next = end ? end + 1 : p + strlen(p);
        char *last = end ? end : next;

        while (*p == ' ' || *p == '\t' || *p == '\r')
            ++p;
        while (last > p && (last[-1] == ' ' || last[-1] == '\t' || last[-1] == '\r'))
            --last;
        *last = '\0';

        if (*count == allocated) {
            char **grown = realloc(lines, (allocated *= 2) * sizeof *lines);
            if (!grown)
                break;
            lines = grown;
        }
        lines[(*count)++] = p;
        p = next;
    }
    return lines;
}

static void load_sources(struct dcb *d)
{
    uint32_t count = d->h[H_NSOURCEFILES];
    uint64_t offset = d->h[H_OSOURCEFILES];

    if (count == 0 || count > d->size)
        return;
    d->source_names = calloc(count, sizeof *d->source_names);
    d->source_texts = calloc(count, sizeof *d->source_texts);
    d->source_lines = calloc(count, sizeof *d->source_lines);
    d->source_counts = calloc(count, sizeof *d->source_counts);
    if (!d->source_names || !d->source_texts || !d->source_lines || !d->source_counts)
        return;

    for (uint32_t n = 0; n < count; ++n) {
        uint32_t size = u32(d, offset);
        if (d->bad || offset + 4 + size > d->size)
            return;

        char *name = malloc((size_t)size + 1);
        if (!name)
            return;
        memcpy(name, d->data + offset + 4, size);
        name[size] = '\0';
        d->source_names[n] = name;
        offset += 4 + (uint64_t)size;

        d->source_texts[n] = read_source(d, name);
        if (d->source_texts[n])
            d->source_lines[n] = split_lines(d->source_texts[n], &d->source_counts[n]);
    }
}

static void print_sentence(struct dcb *d, int ip, uint32_t param)
{
    uint32_t file, line;

    if (d->h[H_VERSION] == 0x0700) {
        file = param >> 24;
        line = param & 0xFFFFFF;
    } else {
        file = param >> 20;
        line = param & 0xFFFFF;
    }
    if (file >= d->h[H_NSOURCEFILES] || !d->source_names || !d->source_names[file])
        return;

    /* With its offset: the jumps of loops and IFs land on these lines */
    printf("  %5d: // %s:%u", ip, d->source_names[file], line);
    if (d->source_lines[file] && line >= 1 && line <= d->source_counts[file])
        printf(": %s", d->source_lines[file][line - 1]);
    putchar('\n');
}

/* ---------------------------------------------------------------------- */

static int is_jump(int op)
{
    switch (op & MN_MASK) {
    case MN_JUMP: case MN_JTRUE: case MN_JFALSE: case MN_JTTRUE:
    case MN_JTFALSE: case MN_JNOCASE: case MN_NCALL: case MN_CLONE:
        return 1;
    }
    return 0;
}

/* The comment after an operand: what the number stands for */
static void print_operand_note(struct dcb *d, uint64_t proc, int code, int32_t param)
{
    const char *name = NULL;

    switch (code & MN_MASK) {
    case MN_PUSH:
        if (MN_TYPEOF(code) == MN_STRING && (name = string_at(d, param)) != NULL) {
            fputs("  // ", stdout);
            print_escaped(name);
        } else if (MN_TYPEOF(code) == MN_FLOAT) {
            float f;
            memcpy(&f, &param, sizeof f);
            printf("  // %g", f);
        }
        return;

    case MN_SYSCALL:
    case MN_SYSPROC: {
        const char *types;
        uint32_t ntypes;
        if (sysproc_at(d, param, &name, &types, &ntypes))
            printf("  // %s(%.*s)", name, (int)ntypes, types);
        return;
    }

    case MN_CALL:
    case MN_PROC:
    case MN_TYPE:
        if (param >= 0 && (uint32_t)param < d->h[H_NPROCS])
            printf("  // %s", id_name(d, u32(d, (uint64_t)d->h[H_OPROCSTAB] + (uint64_t)param * PROC_SIZE)));
        return;

    case MN_GLOBAL:
    case MN_GET_GLOBAL:
        name = var_at(d, d->h[H_OGLOVARS], d->h[H_NGLOVARS], param);
        break;

    case MN_LOCAL:
    case MN_GET_LOCAL:
    case MN_REMOTE:
    case MN_GET_REMOTE:
        name = var_at(d, d->h[H_OLOCVARS], d->h[H_NLOCVARS], param);
        break;

    case MN_PRIVATE:
    case MN_GET_PRIV:
        name = var_at(d, u32(d, proc + 4 * P_OPRIVARS), u32(d, proc + 4 * P_NPRIVARS), param);
        break;

    case MN_PUBLIC:
    case MN_GET_PUBLIC:
        name = var_at(d, u32(d, proc + 4 * P_OPUBVARS), u32(d, proc + 4 * P_NPUBVARS), param);
        break;
    }

    if (name)
        printf("  // %s", name);
}

static void disasm_proc(struct dcb *d, uint32_t n)
{
    uint64_t proc = (uint64_t)d->h[H_OPROCSTAB] + (uint64_t)n * PROC_SIZE;
    uint32_t flags = u32(d, proc + 4 * P_FLAGS);
    uint32_t params = u32(d, proc + 4 * P_NPARAMS);
    uint32_t exit_code = u32(d, proc + 4 * P_OEXITCODE);
    uint32_t error_code = u32(d, proc + 4 * P_OERRORCODE);
    uint64_t code = u32(d, proc + 4 * P_OCODE);
    int words = (int)(u32(d, proc + 4 * P_SCODE) / 4);

    if (d->bad)
        return;
    if (code + (uint64_t)words * 4 > d->size) {
        d->bad = 1;
        return;
    }

    printf("%s %s(", (flags & PROC_FUNCTION) ? "FUNCTION" : "PROCESS", id_name(d, u32(d, proc + 4 * P_ID)));
    /* MAIN may store -1 here */
    if ((int32_t)params > 0)
        printf("%u param%s", params, params == 1 ? "" : "s");
    puts(")");
    if (exit_code)
        printf("  OnExit: %u\n", exit_code);
    if (error_code)
        printf("  OnError: %u\n", error_code);
    puts("  Code:");

    for (int ip = 0; ip < words;) {
        int op = (int)u32(d, code + (uint64_t)ip * 4);
        int has_param = MN_PARAMS(op);
        int32_t param = (has_param && ip + 1 < words) ? (int32_t)u32(d, code + (uint64_t)(ip + 1) * 4) : 0;
        const char *name = mnemonic_name(op);

        if ((op & MN_MASK) == MN_SENTENCE) {
            print_sentence(d, ip, (uint32_t)param);
            ip += 2;
            continue;
        }
        if (name == NULL) {
            printf("  %5d: .word 0x%08X\n", ip, (unsigned int)op);
            ++ip;
            continue;
        }
        if (has_param && ip + 1 >= words) {
            printf("  %5d: %s%s  (truncated)\n", ip, name, type_suffix(op));
            break;
        }

        char mnemonic[48];
        snprintf(mnemonic, sizeof mnemonic, "%s%s", name, type_suffix(op));
        if (has_param) {
            printf("  %5d: %-20s %d", ip, mnemonic, param);
            if (!is_jump(op))
                print_operand_note(d, proc, op, param);
        } else {
            printf("  %5d: %s", ip, mnemonic);
        }
        putchar('\n');
        ip += 1 + has_param;
    }
    putchar('\n');
}

/* ---------------------------------------------------------------------- */
/* --dump: each instruction as bgdi prints it while it traces (debug.c)   */

static const char *dump_type(int code)
{
    switch (MN_TYPEOF(code)) {
    case MN_UNSIGNED:            return "UNSIGNED ";
    case MN_WORD:                return "SHORT    ";
    case MN_WORD | MN_UNSIGNED:  return "WORD     ";
    case MN_BYTE:                return "CHAR     ";
    case MN_BYTE | MN_UNSIGNED:  return "BYTE     ";
    case MN_FLOAT:               return "FLOAT    ";
    case MN_STRING:              return "STRING   ";
    default:                     return "         ";
    }
}

static void dump_sentence(struct dcb *d, uint32_t param)
{
    uint32_t file, line;

    if (d->h[H_VERSION] == 0x0700) {
        file = param >> 24;
        line = param & 0xFFFFFF;
    } else {
        file = param >> 20;
        line = param & 0xFFFFF;
    }
    if (file < d->h[H_NSOURCEFILES] && d->source_names && d->source_names[file]) {
        printf("%s:%-10u", d->source_names[file], line);
        if (d->source_lines[file] && line >= 1 && line <= d->source_counts[file])
            printf(" %s", d->source_lines[file][line - 1]);
    }
    putchar('\n');
}

static void dump_proc(struct dcb *d, uint32_t n)
{
    uint64_t proc = (uint64_t)d->h[H_OPROCSTAB] + (uint64_t)n * PROC_SIZE;
    uint32_t flags = u32(d, proc + 4 * P_FLAGS);
    uint64_t code = u32(d, proc + 4 * P_OCODE);
    int words = (int)(u32(d, proc + 4 * P_SCODE) / 4);

    if (d->bad)
        return;
    printf("%s %s (%u)\n", (flags & PROC_FUNCTION) ? "FUNCTION" : "PROCESS",
           id_name(d, u32(d, proc + 4 * P_ID)), n);

    for (int ip = 0; ip < words;) {
        int op = (int)u32(d, code + (uint64_t)ip * 4);
        int has_param = MN_PARAMS(op) && ip + 1 < words;
        int32_t param = has_param ? (int32_t)u32(d, code + (uint64_t)(ip + 1) * 4) : 0;
        const char *name = (op & MN_MASK) == MN_SENTENCE ? "" : mnemonic_name(op);

        printf("[%4d] ", ip);
        if (has_param)
            printf("%08X %08X ", (unsigned int)op, (unsigned int)param);
        else
            printf("%08X          ", (unsigned int)op);
        ip += 1 + has_param;

        if (name == NULL) {
            putchar('\n');
            continue;
        }
        printf("%s%-20s", dump_type(op), name);

        if (op == MN_SYSCALL || op == MN_SYSPROC) {
            const char *sysname = "(?)", *types;
            uint32_t ntypes;
            sysproc_at(d, param, &sysname, &types, &ntypes);
            printf("%s (%d)\n", sysname, param);
        } else if (op == MN_CALL || op == MN_PROC || op == MN_TYPE) {
            const char *procname = "(?)";
            if (param >= 0 && (uint32_t)param < d->h[H_NPROCS])
                procname = id_name(d, u32(d, (uint64_t)d->h[H_OPROCSTAB] + (uint64_t)param * PROC_SIZE));
            printf("%s (%d)\n", procname, param);
        } else if ((op & MN_MASK) == MN_SENTENCE) {
            dump_sentence(d, (uint32_t)param);
        } else {
            if (MN_PARAMS(op))
                printf("%d", param);
            putchar('\n');
        }
    }
    putchar('\n');
}

/* ---------------------------------------------------------------------- */

/* Where the bytecode starts: 0 for a DCB or DCL, or the DCB Stub offset */
static long find_bytecode(FILE *fp, long size)
{
    unsigned char magic[MAGIC_SIZE];
    unsigned char trailer[sizeof DCB_STUB_MAGIC + 4];
    long trailer_offset = size - (long)sizeof trailer;

    if (read_at(fp, 0, magic, sizeof magic) &&
        (memcmp(magic, DCB_MAGIC, MAGIC_SIZE) == 0 || memcmp(magic, DCL_MAGIC, MAGIC_SIZE) == 0))
        return 0;

    if (trailer_offset > MAGIC_SIZE && read_at(fp, trailer_offset, trailer, sizeof trailer) &&
        memcmp(trailer, DCB_STUB_MAGIC, sizeof DCB_STUB_MAGIC) == 0) {
        uint64_t offset = read_le(trailer + sizeof DCB_STUB_MAGIC, 4);
        if (offset > 0 && offset < (uint64_t)trailer_offset &&
            read_at(fp, (long)offset, magic, sizeof magic) && memcmp(magic, DCB_MAGIC, MAGIC_SIZE) == 0)
            return (long)offset;
    }
    return -1;
}

/* Every process record and its code must be inside the file */
static int procs_fit(struct dcb *d)
{
    for (uint32_t n = 0; n < d->h[H_NPROCS]; ++n) {
        uint64_t proc = (uint64_t)d->h[H_OPROCSTAB] + (uint64_t)n * PROC_SIZE;
        if (proc + PROC_SIZE > d->size)
            return 0;
        uint64_t code = u32(d, proc + 4 * P_OCODE);
        if (code + u32(d, proc + 4 * P_SCODE) > d->size)
            return 0;
    }
    return 1;
}

static void free_sources(struct dcb *d)
{
    for (uint32_t n = 0; d->source_names && d->source_texts && d->source_lines && n < d->h[H_NSOURCEFILES]; ++n) {
        free(d->source_names[n]);
        free(d->source_texts[n]);
        free(d->source_lines[n]);
    }
    free(d->source_names);
    free(d->source_texts);
    free(d->source_lines);
    free(d->source_counts);
}

int disasm_file(FILE *fp, const char *filename, int dump)
{
    struct dcb d = { 0 };
    long size, base;
    unsigned char *data;

    if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0 || (base = find_bytecode(fp, size)) < 0) {
        fprintf(stderr, "%s: no BennuGD DCB or DCL bytecode found\n", filename);
        return 1;
    }

    d.size = (size_t)(size - base);
    data = malloc(d.size ? d.size : 1);
    if (!data || !read_at(fp, base, data, d.size)) {
        fprintf(stderr, "%s: cannot read the bytecode\n", filename);
        free(data);
        return 1;
    }
    d.data = data;
    d.path = filename;

    for (int i = 0; i < H_COUNT; ++i)
        d.h[i] = u32(&d, MAGIC_SIZE + 4 * (uint64_t)i);

    /* Four version bytes: BennuGD2 and BennuGD3 read here 0x0800 or 0x0801 */
    if (d.bad || (d.h[H_VERSION] != 0x0700 && d.h[H_VERSION] != 0x0710)) {
        fprintf(stderr, "%s: -c and --dump read BennuGD DCB and DCL versions 0x0700 and 0x0710 (this one: 0x%04X)\n",
                filename, d.h[H_VERSION]);
        free(data);
        return 1;
    }

    if (!procs_fit(&d)) {
        fprintf(stderr, "%s: the bytecode is truncated or damaged\n", filename);
        free(data);
        return 1;
    }

    /* -c reads with the source lines; without them, --dump lists the code */
    if (!dump && d.h[H_NSOURCEFILES] == 0) {
        fprintf(stderr, "%s: compiled without bgdc -g, so it has no source lines for -c.\n"
                        "Compile it with bgdc -g, or list its instructions as bgdi traces them:\n"
                        "  bgdp --dump %s\n", filename, filename);
        free(data);
        return 1;
    }

    load_sources(&d);
    d.bad = 0;

    if (dump) {
        printf("Dump of \"%s\"%s\n", filename,
               d.source_names && d.source_names[0] ? "" : " (compiled without bgdc -g: no source lines)");
        printf("DCB version 0x%04X, %u process%s\n\n", d.h[H_VERSION], d.h[H_NPROCS], d.h[H_NPROCS] == 1 ? "" : "es");
        for (uint32_t n = 0; n < d.h[H_NPROCS] && !d.bad; ++n)
            dump_proc(&d, n);
    } else if (d.source_names && d.source_names[0])
        printf("Compiled from \"%s\"\n", d.source_names[0]);
    else
        printf("Disassembled from \"%s\"\n", filename);
    if (!dump)
        printf("DCB version 0x%04X, %u process%s\n\n", d.h[H_VERSION], d.h[H_NPROCS], d.h[H_NPROCS] == 1 ? "" : "es");

    for (uint32_t n = 0; !dump && n < d.h[H_NPROCS] && !d.bad; ++n)
        disasm_proc(&d, n);

    free_sources(&d);
    free(data);

    if (d.bad) {
        fprintf(stderr, "%s: the bytecode is truncated or damaged\n", filename);
        return 1;
    }
    return 0;
}
