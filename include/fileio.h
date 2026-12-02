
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

// Returns the directory name for a game-data version, or "unknown" if unsupported.
const char* game_version_directory(lab3dversion_t vers);

////////////////////////////////////////////////////////////////////////////////
// File IO abstractions
////////////////////////////////////////////////////////////////////////////////

// Configure asset search paths and the user-preference directory. A NULL base_dir
// searches exe_dir directly; user_pref_dir may be NULL to disable user storage.
void fileio_init(const char* exe_dir, const char* base_dir, const char* user_pref_dir);

// Create the current version's save directory under the configured user path.
void fileio_init_save_path(void);

// Returns nonzero when the game data uses version-specific directories.
int fileio_is_multiversion(void);

// Resolve filename according to fio_flags and write its path to path.
// Returns 1 if found, otherwise 0.
int fileio_get_path(char* path, int path_size, const char* filename, int fio_flags);

// Open a resolved file; returns a file descriptor, or -1 on failure.
int fileio_open(const char* filename, int flags, int mode, int fio_flags);

// Open a resolved file; returns a stream, or NULL on failure.
FILE* fileio_fopen(const char* filename, const char* mode, int fio_flags);

// As fileio_fopen(), also writing the resolved path into the caller-provided
// path buffer. The buffer must have path_size bytes.
FILE* fileio_fopen_path(char* path, int path_size, const char* filename, const char* mode, int fio_flags);

// Resolve filename and fill stat_ptr; returns 0 if found, or -1 on failure.
int fileio_stat(const char* filename, struct stat* stat_ptr, int fio_flags);

// Return nonzero if the resolved file exists.
int fileio_exists(const char* filename, int fio_flags);

// Return nonzero if the resolved file exists and is a directory.
int fileio_is_directory(const char* filename, int fio_flags);

// Remove the resolved file; returns 0 on success, or -1 on failure.
int fileio_unlink(const char* filename, int fio_flags);

////////////////////////////////////////////////////////////////////////////////
// General path utilities
////////////////////////////////////////////////////////////////////////////////

// Create a directory; failures other than "already exists" are fatal.
void create_user_directory(const char* path);

// Return nonzero if c is a directory separator on this platform.
int is_dir_separator(char c);

// Remove all trailing directory separators in place.
void strip_trailing_dir_separators(char* path);

// Return nonzero if path exists and is a directory.
int is_directory(const char* path);

// Return the separator needed between base and a following path component.
const char* path_separator_after(const char* base);

// Join two path components, allocating the result. The caller must free it.
char* path_join(const char* str1, const char* str2);

#endif
