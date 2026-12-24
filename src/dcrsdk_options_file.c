/* Tongara's DCRSDK Extras: an options store for frontends that have stdio, a
 * small text file, normally s3k-options.ini beside s3k-save.bin. A frontend
 * without files (the Dreamcast's VMU, say) attaches its own store instead with
 * dcrsdk_options_attach, and can leave this file out. */
#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS

#include <stdio.h>
#include <string.h>

static char options_path[1100];

static int file_load(void *user, uint8_t *data, size_t capacity)
{
    FILE *file = fopen(options_path, "rb");
    (void)user;
    if (!file)
        return -1;
    size_t size = fread(data, 1, capacity, file);
    fclose(file);
    return (int)size;
}

static int file_save(void *user, const uint8_t *data, size_t size)
{
    FILE *file = fopen(options_path, "wb");
    (void)user;
    if (!file)
        return -1;
    size_t written = fwrite(data, 1, size, file);
    return fclose(file) == 0 && written == size ? 0 : -1;
}

void dcrsdk_options_attach_file(const char *path)
{
    static const DcrsdkOptionsStore file_store = { file_load, file_save, NULL };
    if (strlen(path) >= sizeof options_path)
        return;                          /* the defaults, unsaved */
    strcpy(options_path, path);
    dcrsdk_options_attach(&file_store);
}

#else
typedef int dcrsdk_options_file_unused;
#endif
