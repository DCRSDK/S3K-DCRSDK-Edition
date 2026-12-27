/* TONGARA-EXTRAS: one look on the disc at a time.
   KallistiOS keeps the folder it is searching in a small cache, and lets go of it between reading a block and looking
   through it. Two threads searching at once (a level's song being opened, while the game looks for another file) could
   swap the block under each other, and a file that is there was then not found: a level with its effects and no song.
   The Makefile sends every fs_open here, the C library's fopen too. The memory cards are not held up by it. */
#include <kos/fs.h>
#include <kos/mutex.h>
#include <string.h>

file_t __real_fs_open(const char *path, int mode);

static mutex_t one_at_a_time = MUTEX_INITIALIZER;

__attribute__((used)) file_t __wrap_fs_open(const char *path, int mode)
{
    if (strncmp(path, "/cd/", 4) != 0)
        return __real_fs_open(path, mode);
    mutex_lock(&one_at_a_time);
    file_t file = __real_fs_open(path, mode);
    mutex_unlock(&one_at_a_time);
    return file;
}
