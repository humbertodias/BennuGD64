#include "bgdp.h"

void print_divgo_headers(void)
{
    printf("%-10s  Generated DivGO process code in HTML or JavaScript\n", "DIV Go");
}

static const char *read_divgo(FILE *fp, long size)
{
    if (!contains_marker(fp, size, "DivGO.functions.process(") ||
        !contains_marker(fp, size, "DivGO_padre") ||
        !contains_marker(fp, size, "this.process"))
        return NULL;

    if (contains_marker(fp, size, "<script")) {
        if (contains_marker(fp, size, "divGO-min.js") &&
            contains_marker(fp, size, "DivGO.app.start("))
            return "HTML";
        return NULL;
    }

    return "JS";
}

int print_divgo(FILE *fp, long size)
{
    const char *format = read_divgo(fp, size);
    if (format == NULL)
        return 0;

    printf("%s\nengine: DIV Go\n", format);
    return 1;
}
