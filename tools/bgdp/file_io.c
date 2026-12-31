#include "bgdp.h"

#include <string.h>

uint64_t read_le(const unsigned char *raw, size_t size)
{
    uint64_t value = 0;

    for (size_t i = 0; i < size; ++i)
        value |= (uint64_t)raw[i] << (8 * i);

    return value;
}

int read_at(FILE *fp, long offset, unsigned char *buffer, size_t size)
{
    return fseek(fp, offset, SEEK_SET) == 0 && fread(buffer, 1, size, fp) == size;
}

int contains_marker(FILE *fp, long limit, const char *marker)
{
    unsigned char buffer[4096];
    size_t length = strlen(marker);
    size_t kept = 0;

    if (fseek(fp, 0, SEEK_SET) != 0)
        return 0;

    while (limit > 0) {
        size_t available = sizeof buffer - kept;
        size_t wanted = limit < (long)available ? (size_t)limit : available;
        size_t count = fread(buffer + kept, 1, wanted, fp);
        size_t total = kept + count;

        if (count == 0)
            return 0;
        for (size_t i = 0; i + length <= total; ++i) {
            if (memcmp(buffer + i, marker, length) == 0)
                return 1;
        }

        /* Keep enough bytes to match a marker split across two reads. */
        kept = total < length ? total : length - 1;
        memmove(buffer, buffer + total - kept, kept);
        limit -= (long)count;
    }

    return 0;
}
