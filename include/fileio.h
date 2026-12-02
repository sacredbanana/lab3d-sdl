
#ifndef _FILEIO_H
#define _FILEIO_H

#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

typedef enum {
    KENS_LABYRINTH_1_0,
    KENS_LABYRINTH_1_1,
    KENS_LABYRINTH_2_0,
    KENS_LABYRINTH_2_1,
    WALKEN,
    NUM_VERSIONS
} lab3dversion_t;

// FIO_ASSET: Search for the file in game assets (potentially on read-only storage). Do
// not pass when opening for writing.
#define FIO_ASSET 1

// FIO_USER: Search for the file in user preferences (i.e. %APPDATA%/lab3d-sdl,
// $HOME/.local/share/lab3d-sdl, or the path specified on the command line).
#define FIO_USER 2

// Passing FIO_USER | FIO_ASSET means to search for a file in user preferences, then fall
// back to searching game assets.

// FIO_GLOBAL: This flag means the file to be searched for is not version-specific. If
// passed with FIO_USER, the file will be stored directly in the user preferences
// directory instead of a version-specific directory. If passed with FIO_ASSET, it will
// not search version-specific subdirectories (even "shared").
#define FIO_GLOBAL 4

// FIO_ALTCASE: Setting this flag will try to invert the case of the filename if the open
// fails. For example, if `filename` is "songs.kzp", it will try "SONGS.KZP".
#define FIO_ALTCASE 8

const char* game_version_directory(lab3dversion_t vers);

void fileio_init(const char* exe_dir, const char* base_dir, const char* user_pref_dir);
void fileio_init_save_path(void);
int fileio_is_multiversion(void);

int fileio_get_path(char* path, int path_size, const char* filename, int fio_flags);
int fileio_open(const char* filename, int flags, int mode, int fio_flags);
FILE* fileio_fopen(const char* filename, const char* mode, int fio_flags);
FILE* fileio_fopen_path(char* path, int path_size, const char* filename, const char* mode, int fio_flags);
int fileio_stat(const char* filename, struct stat* stat_ptr, int fio_flags);
int fileio_exists(const char* filename, int fio_flags);
int fileio_is_directory(const char* filename, int fio_flags);
int fileio_unlink(const char* filename, int fio_flags);

// General path utilities
void create_user_directory(const char* path);
int is_dir_separator(char c);
void strip_trailing_dir_separators(char* path);
int is_directory(const char* path);
const char* path_separator_after(const char* base);
char* path_join(const char* str1, const char* str2);

#endif
