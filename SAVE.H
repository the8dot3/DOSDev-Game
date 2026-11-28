/* SAVE.H - the best score, kept in a small file. SAVE.C says how. */
#ifndef SAVE_H
#define SAVE_H
#include <stddef.h>

/* The file's name: STARLANE.SAV in the folder argv0 (the program's own
 * path, argv[0]) names, or in the current folder when argv0 names none
 * or is 0. Written into out, which holds size bytes. */
void save_path(char *out, size_t size, const char *argv0);

/* The best score in the file at path; 0 when it is missing, can't be
 * read, or is damaged. */
long save_load(const char *path);

/* Keep best in the file at path: 0 when it was written, -1 when it could
 * not be. The old file is replaced only by a whole new one. */
int save_store(const char *path, long best);

/* Only in the Linux test build: when not -1, the "disk" has room for
 * only this many bytes, so a write past them fails, as on a full disk. */
#if !defined(__DJGPP__)
extern long save_room;
#endif

#endif
