#include "lab3d.h"

#include <errno.h>

// Ridiculously big TBH. But who knows, someone might hit it.
#define PATH_SIZE 4096
#define MAX_SEARCH_PATH 8

typedef enum {
    OPEN_NOT_FOUND,
    OPEN_FOUND,
    OPEN_ERROR
} open_result_t;

typedef struct open_context open_context_t;
typedef open_result_t (*openfunc)(open_context_t* context);
struct open_context {
    char* path_buffer;
    const char* op_descr;
    openfunc func;
    int path_buffer_size;
    int flags;
};

static char* gamedata_search_path[MAX_SEARCH_PATH];
static int gamedata_search_path_count = 0;

static char* user_pref_path;
static char* resource_path;

static int fileio_debug = 0;

static int multiversion;

const char* game_version_directory(lab3dversion_t vers)
{
    switch (vers) {
        case KENS_LABYRINTH_1_0: return "Ken1.0";
        case KENS_LABYRINTH_1_1: return "Ken1.1";
        case KENS_LABYRINTH_2_0: return "Ken2.0";
        case KENS_LABYRINTH_2_1: return "Ken2.1";
        case WALKEN: return "Walken";
        default: return "unknown"; // should not happen
    }
}

const char* game_family_directory(lab3dversion_t vers)
{
    switch (vers) {
        case KENS_LABYRINTH_1_0: return "Ken1";
        case KENS_LABYRINTH_1_1: return "Ken1";
        case KENS_LABYRINTH_2_0: return "Ken2";
        case KENS_LABYRINTH_2_1: return "Ken2";
        default: return NULL;
    }
}

////////////////////////////////////////////////////////////////////////////////
// Utilities
////////////////////////////////////////////////////////////////////////////////

void create_user_directory(const char* path)
{
    #ifdef _WIN32
    int res = mkdir(path);
    #else
    int res = mkdir(path, 0700);
    #endif
    if (res != 0) {
        // If it failed for any reason other than the directory already existing, bomb out.
        if (errno != EEXIST) {
            fatal_error("Could not create %s: %s", path, strerror(errno));
        }
    }
}

int is_dir_separator(char c)
{
    #ifdef WIN32
    return c == '/' || c == '\\';
    #else
    return c == '/';
    #endif
}

static char altcase(char ch) {
    if (ch >= 'a' && ch <= 'z')
        return ch + 'A' - 'a';

    if (ch >= 'A' && ch <= 'Z')
        return ch + 'a' - 'A';

    return ch;
}

// Invert the case of the last component of `path`
static void altcase_filename(char* path) {
    int length = strlen(path);
    if (length == 0)
        return;

    char* eptr = &path[length - 1];
    do {
        char ch = *eptr;
        if (is_dir_separator(ch))
            break;
        *eptr = altcase(ch);
    } while(--eptr >= path);
}

void strip_trailing_dir_separators(char* path)
{
    size_t len = strlen(path);
    while (len > 0 && is_dir_separator(path[len - 1])) {
        path[len - 1] = '\0';
        len--;
    }
}

int is_directory(const char* path)
{
    struct stat status;
    if (stat(path, &status) != 0)
        return 0;
    return S_ISDIR(status.st_mode);
}

// Returns the separator to put between `base` and the rest of a path: "/" normally, but
// nothing if `base` is empty or already ends in a separator. On AmigaOS, nothing is
// added after a volume or assign name either ("PROGDIR:" or "Work:"), because a "/"
// right after the colon means the parent directory there.
const char* path_separator_after(const char* base)
{
    size_t len = strlen(base);
    if (len == 0 || is_dir_separator(base[len - 1]))
        return "";
#ifdef PLATFORM_AMIGA
    if (base[len - 1] == ':')
        return "";
#endif
    return "/";
}

char* path_join(const char* str1, const char* str2)
{
    const char* sep = path_separator_after(str1);
    size_t rtn_len = strlen(str1) + strlen(sep) + strlen(str2);
    char* newstr = malloc(rtn_len + 1);
    if (!newstr) {
        return NULL;
    }
    snprintf(newstr, rtn_len + 1, "%s%s%s", str1, sep, str2);
    return newstr;
}

////////////////////////////////////////////////////////////////////////////////
// Init
////////////////////////////////////////////////////////////////////////////////

static void try_add_gamedata_path(const char* path)
{
    if (path != NULL && gamedata_search_path_count < MAX_SEARCH_PATH && is_directory(path)) {
        char* dup_path = strdup(path);
        strip_trailing_dir_separators(dup_path);
        gamedata_search_path[gamedata_search_path_count++] = dup_path;
        printf("Game data search path: %s\n", dup_path);
    }
}

void fileio_init(const char* exe_dir, const char* base_dir, const char* user_pref_dir)
{
    int i;
    const char* env = getenv("KEN_FILEIO_DEBUG");

    if (env && atoi(env)) {
        fileio_debug = 1;
    }

    // Clear out and free any existing paths

    for (i = 0; i < gamedata_search_path_count; i++) {
        free(gamedata_search_path[i]);
    }
    gamedata_search_path_count = 0;

    if (user_pref_path != NULL) {
        free(user_pref_path);
        user_pref_path = NULL;
    }

    // Save new paths

    if (user_pref_dir != NULL) {
        user_pref_path = strdup(user_pref_dir);
        strip_trailing_dir_separators(user_pref_path);
        printf("User settings saved in: %s\n", user_pref_path);
    }

    if (base_dir != NULL) {
        try_add_gamedata_path(base_dir);

        if (resource_path != NULL)
            free(resource_path);

        resource_path = strdup(exe_dir);
    } else {
        try_add_gamedata_path(exe_dir);

#ifdef __APPLE__
        CFURLRef appUrlRef = CFBundleCopyResourceURL(CFBundleGetMainBundle(), CFSTR("kenfiles"), NULL, NULL);
        CFStringRef filePathRef = CFURLCopyPath(appUrlRef);
        const char* resourcePath = CFStringGetCStringPtr(filePathRef, kCFStringEncodingUTF8);
        try_add_gamedata_path(resourcePath);

        // Release references
        CFRelease(filePathRef);
        CFRelease(appUrlRef);
#endif

#if defined(__unix__) && !defined(__APPLE__)
        try_add_gamedata_path("/usr/local/share/ken");
        try_add_gamedata_path("/usr/share/ken");
#endif
    }

    multiversion = 1;
    if (!fileio_exists("tables.dat", FIO_ASSET | FIO_ALTCASE)) {
        multiversion = 0;
    }
}

void fileio_init_save_path(void)
{
    if (user_pref_path) {
        char* savegame_path = path_join(user_pref_path, game_version_directory(lab3dversion));
        if (savegame_path) {
            create_user_directory(savegame_path);
        }
        free(savegame_path);
    }
}

int fileio_is_multiversion(void)
{
    return multiversion;
}

////////////////////////////////////////////////////////////////////////////////
// File path resolution
////////////////////////////////////////////////////////////////////////////////

static open_result_t call_open_func(open_context_t* context)
{
    open_result_t res = context->func(context);
    if (fileio_debug)
        printf("%s(\"%s\") = %d\n", context->op_descr, context->path_buffer, res);

    return res;
}

static open_result_t try_open_altcase(open_context_t* context)
{
    open_result_t res;
    if ((res = call_open_func(context)) != 0)
        return res;

    if (context->flags & FIO_ALTCASE) {
        altcase_filename(context->path_buffer);

        return call_open_func(context);
    }
    return 0;
}

static open_result_t try_open_file(open_context_t* context, const char* base, const char* gamedata_part,
                         const char* version, const char* filename)
{
    int length = snprintf(
        context->path_buffer, context->path_buffer_size,
        "%s%s%s%s%s%s",
        base,
        path_separator_after(base),
        gamedata_part,
        version,
        (*version ? "/" : ""),
        filename
    );

    if (length < 0 || length >= context->path_buffer_size) {
        fprintf(stderr, "%s: path is too long! need %d, have %d\n", context->op_descr, length, context->path_buffer_size);
        return 0;
    }

    return try_open_altcase(context);
}

static open_result_t try_open_gamedata(open_context_t* context, const char* base, const char* filename)
{
    open_result_t res;
    if (!multiversion || (context->flags & FIO_GLOBAL)) {
        if ((res = try_open_file(context, base, "", "", filename)) != OPEN_NOT_FOUND)
            return res;
    } else {
        const char* version = game_version_directory(lab3dversion);
        const char* family = game_family_directory(lab3dversion);

        if ((res = try_open_file(context, base, "gamedata/", version, filename)) != OPEN_NOT_FOUND)
            return res;

        if (family) {
            if ((res = try_open_file(context, base, "gamedata/shared/", family, filename)) != OPEN_NOT_FOUND)
                return res;
        }

        if ((res = try_open_file(context, base, "gamedata/shared/", "", filename)) != OPEN_NOT_FOUND)
            return res;
    }
    return OPEN_NOT_FOUND;
}

static open_result_t try_open_searchpath(open_context_t* context, const char* filename)
{
    int i;
    open_result_t res;
    for (i = 0; i < gamedata_search_path_count; i++) {
        if ((res = try_open_gamedata(context, gamedata_search_path[i], filename)) != OPEN_NOT_FOUND)
            return res;
    }
    return OPEN_NOT_FOUND;
}

static open_result_t try_open(open_context_t* context, const char* filename)
{
    open_result_t res;

    if (context->flags & FIO_USER) {
        if (user_pref_path) {
            // Save or load from user path. If FIO_GLOBAL is set, store directly in that
            // path, otherwise store in a version-specific subdirectory
            const char* version = context->flags & FIO_GLOBAL ?  "" : game_version_directory(lab3dversion);
            if ((res = try_open_file(context, user_pref_path, "", version, filename)) != OPEN_NOT_FOUND)
                return res;
        } else {
            // No user pref path, just try to store alongside game assets
            return try_open_searchpath(context, filename);
        }
    }

    if (context->flags & FIO_ASSET) {
        if ((res = try_open_searchpath(context, filename)) != OPEN_NOT_FOUND)
            return res;

        if ((context->flags & FIO_GLOBAL) && resource_path) {
            if ((res = try_open_file(context, resource_path, "", "", filename)) != OPEN_NOT_FOUND)
                return res;
        }

    }
    return OPEN_NOT_FOUND;
}

////////////////////////////////////////////////////////////////////////////////
// Debug
////////////////////////////////////////////////////////////////////////////////

#define DUMPFLAG(flag)                          \
    if (flag && (flags & flag) == flag) {       \
        if (sep) printf(" | ");                 \
        printf(#flag);                          \
        sep = 1;                                \
        flags &= ~flag;                         \
    } else

#define DUMP_REMAIN                             \
    if (flags || !sep) {                        \
        if (sep) printf(" | ");                 \
        printf("%d", flags);                    \
    }

static void fileio_debug_print_flags(int flags) {
    int sep = 0;

    DUMPFLAG(FIO_USER);
    DUMPFLAG(FIO_ASSET);
    DUMPFLAG(FIO_GLOBAL);
    DUMPFLAG(FIO_ALTCASE);
    DUMP_REMAIN;
}

static void fileio_debug_print_posix_flags(int flags) {
    int sep = 0;
    DUMPFLAG(O_RDWR);
    DUMPFLAG(O_RDONLY);
    DUMPFLAG(O_WRONLY);
    DUMPFLAG(O_APPEND);
    DUMPFLAG(O_CREAT);
    DUMPFLAG(O_BINARY);
    DUMP_REMAIN;
}

#undef DUMPFLAG

////////////////////////////////////////////////////////////////////////////////
// Main open functions
////////////////////////////////////////////////////////////////////////////////

#define _OPEN_CONTEXT(type, funcname, descr, path, path_size)   \
    type context;                                               \
    context.base.path_buffer = path;                            \
    context.base.path_buffer_size = path_size;                  \
    context.base.op_descr = descr;                              \
    context.base.func = openfunc_ ## funcname;                  \
    context.base.flags = fio_flags

#define OPEN_CONTEXT(funcname)                                          \
    char path[PATH_SIZE];                                               \
    _OPEN_CONTEXT(funcname ## _context_t, funcname, #funcname, path, sizeof(path))

////////////////////////////////////////////////////////////////////////////////
// fileio_open
////////////////////////////////////////////////////////////////////////////////

typedef struct {
    open_context_t base;
    int openflags;
    int openmode;
    int fd_return;
} posix_open_context_t;

static open_result_t openfunc_posix_open(open_context_t* base_context)
{
    posix_open_context_t* context = (posix_open_context_t*)base_context;
    int fd = open(base_context->path_buffer, context->openflags, context->openmode);
    if (fd >= 0) {
        context->fd_return = fd;
        return OPEN_FOUND;
    } else if (errno == ENOENT) {
        return OPEN_NOT_FOUND;
    } else {
        return OPEN_ERROR;
    }
}

int fileio_open(const char* filename, int flags, int mode, int fio_flags)
{
    OPEN_CONTEXT(posix_open);

    context.openflags = flags;
    context.openmode = mode;
    context.fd_return = -1;

    if (fileio_debug) {
        printf("fileio_open(\"%s\", ", filename);
        fileio_debug_print_posix_flags(flags);
        if (mode) {
            printf(", 0%o, ", mode);
        } else {
            printf(", 0, ");
        }
        fileio_debug_print_flags(fio_flags);
        printf(") ...\n");
    }

    if (try_open(&context.base, filename) != OPEN_FOUND)
        return -1;

    return context.fd_return;
}

////////////////////////////////////////////////////////////////////////////////
// fileio_fopen
////////////////////////////////////////////////////////////////////////////////

typedef struct {
    open_context_t base;
    const char* fopen_mode;
    FILE* fp_return;
} fopen_context_t;

static open_result_t openfunc_fopen(open_context_t* base_context)
{
    fopen_context_t* context = (fopen_context_t*)base_context;

    FILE* fp = fopen(base_context->path_buffer, context->fopen_mode);
    if (fp) {
        context->fp_return = fp;
        return OPEN_FOUND;
    } else if (errno == ENOENT) {
        return OPEN_NOT_FOUND;
    } else {
        return OPEN_ERROR;
    }
}

FILE* fileio_fopen_path(char* path, int path_size, const char* filename, const char* mode, int fio_flags)
{
    _OPEN_CONTEXT(fopen_context_t, fopen, "fopen", path, path_size);

    context.fopen_mode = mode;
    context.fp_return = NULL;

    if (fileio_debug) {
        printf("fileio_fopen(\"%s\", \"%s\", ", filename, mode);
        fileio_debug_print_flags(fio_flags);
        printf(") ...\n");
    }

    if (try_open(&context.base, filename) != OPEN_FOUND)
        return NULL;

    return context.fp_return;
}

FILE* fileio_fopen(const char* filename, const char* mode, int fio_flags)
{
    char path[PATH_SIZE];
    return fileio_fopen_path(path, sizeof(path), filename, mode, fio_flags);
}


////////////////////////////////////////////////////////////////////////////////
// fileio_stat
////////////////////////////////////////////////////////////////////////////////

typedef struct {
    open_context_t base;
    struct stat* stat_ptr;
} stat_context_t;

static open_result_t openfunc_stat(open_context_t* base_context)
{
    stat_context_t* context = (stat_context_t*)base_context;
    if (stat(base_context->path_buffer, context->stat_ptr) == 0) {
        return OPEN_FOUND;
    } else if (errno == ENOENT) {
        return OPEN_NOT_FOUND;
    } else {
        return OPEN_ERROR;
    }
}

int fileio_stat(const char* filename, struct stat* stat_ptr, int fio_flags)
{
    OPEN_CONTEXT(stat);

    context.stat_ptr = stat_ptr;

    if (fileio_debug) {
        printf("fileio_stat(\"%s\", ", filename);
        fileio_debug_print_flags(fio_flags);
        printf(") ...\n");
    }

    if (try_open(&context.base, filename) != OPEN_FOUND)
        return -1;

    return 0;
}

int fileio_exists(const char* filename, int fio_flags)
{
    struct stat st;
    return fileio_stat(filename, &st, fio_flags) == 0;
}

int fileio_is_directory(const char* filename, int fio_flags)
{
    struct stat st;
    return fileio_stat(filename, &st, fio_flags) == 0 && S_ISDIR(st.st_mode);
}

int fileio_get_path(char* path, int path_size, const char* filename, int fio_flags) {
    struct stat st;
    _OPEN_CONTEXT(stat_context_t, stat, "get_path", path, path_size);

    context.stat_ptr = &st;

    if (fileio_debug) {
        printf("fileio_get_path(\"%s\", ", filename);
        fileio_debug_print_flags(context.base.flags);
        printf(") ...\n");
    }

    if (try_open(&context.base, filename) == OPEN_FOUND)
        return 1;

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
// fileio_unlink
////////////////////////////////////////////////////////////////////////////////

typedef struct {
    open_context_t base;
} unlink_context_t;

static open_result_t openfunc_unlink(open_context_t* base_context)
{
    if (unlink(base_context->path_buffer) == 0) {
        return OPEN_FOUND;
    } else if (errno == ENOENT) {
        return OPEN_NOT_FOUND;
    } else {
        return OPEN_ERROR;
    }
}

int fileio_unlink(const char* filename, int fio_flags)
{
    OPEN_CONTEXT(unlink);

    if (fileio_debug) {
        printf("fileio_unlink(\"%s\", ", filename);
        fileio_debug_print_flags(fio_flags);
        printf(") ...\n");
    }

    if (try_open(&context.base, filename) != OPEN_FOUND)
        return -1;

    return 0;
}
