#ifndef DIGI_PAYLOAD_H
#define DIGI_PAYLOAD_H
#include <stddef.h>

struct digi_file {
    const char *path;
    const unsigned char *bytes;
    size_t size;
};

extern const struct digi_file digi_payload[];
extern const size_t digi_payload_count;

#endif
