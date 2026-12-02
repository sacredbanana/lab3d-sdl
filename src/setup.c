#ifdef USE_OSS
#define MUSIC_SOURCES 4
#else
#ifdef WIN32
#define MUSIC_SOURCES 4
#include "objbase.h"
#include "shlobj.h"
#else
#ifdef PLATFORM_AMIGA
#define MUSIC_SOURCES 4
#else
#define MUSIC_SOURCES 3
#endif
#endif
#endif
#include <ctype.h>
#include "lab3d.h"
#ifdef PLATFORM_AMIGA
#include "amiga/amiga_video.h"
#include "amiga/amiga_audio.h"
#include "amiga/amiga_c2p.h"
extern int amiga_cfg_modeid_i;
extern int amiga_cfg_width, amiga_cfg_height, amiga_cfg_depth;
extern int amiga_cfg_render, amiga_cfg_askmode;
void amigascreenmodemenu(void);
void setupamigarender(void);
void setupamigaviewsize(void);
void setupamigaaudio(void);
void amiga_lock_mode(unsigned long modeid, int w, int h, int d);
#endif

enum {
    FILTER_ANISO,
    FILTER_TRILINEAR,
    FILTER_NEAREST,
    FILTER_ANISO_NEAREST,
    FILTER_TRILINEAR_NEAREST
};

int selectionmenu(int alts,char *titles[], int *value, const char* menutitle);
static void draw_mainmenu(void);
static void draw_setupsetinputgroup(void);
static void draw_key_instruction(void);
static void draw_joy_instruction(void);
static void draw_ctrl_instruction(void);

#ifdef WIN32
#define HAVE_DESKTOP
HRESULT CreateLink(LPCWSTR lpszPathObj,
                   LPCWSTR lpszPathLink, LPCWSTR lpszDesc,
                   LPCWSTR lpszArgs) {
    HRESULT hres;
    IShellLinkW* psl;
    WCHAR p[MAX_PATH];

    CoInitialize(NULL);
    hres = CoCreateInstance(&CLSID_ShellLink, NULL,
                            CLSCTX_INPROC_SERVER, &IID_IShellLinkW,
                            (void *)&psl);
    if (SUCCEEDED(hres)) {
        IPersistFile* ppf;

        GetCurrentDirectoryW(MAX_PATH, p);
        psl->lpVtbl->SetWorkingDirectory(psl, p);
        hres=psl->lpVtbl->SetPath(psl, lpszPathObj);

        psl->lpVtbl->SetArguments(psl, lpszArgs);

        psl->lpVtbl->SetDescription(psl, lpszDesc);

        hres = psl->lpVtbl->QueryInterface(psl, &IID_IPersistFile,
                                           (void *)&ppf);

        if (SUCCEEDED(hres)) {
            fprintf(stderr,"Trying to save shortcut...\n");
            hres = ppf->lpVtbl->Save(ppf, lpszPathLink, TRUE);
            ppf->lpVtbl->Release(ppf);
            if (SUCCEEDED(hres))
                fprintf(stderr,"Done.\n");
        }
        psl->lpVtbl->Release(psl);
    }
    CoUninitialize();
    return hres;
}

int createshortcut(char* errbuf, int errlen) {
    ITEMIDLIST *item_id_list = NULL;

    WCHAR desktop_path[MAX_PATH];
    WCHAR exe_path[MAX_PATH];
    WCHAR link_path[MAX_PATH];
    DWORD exe_path_length;
    int i;
    int result = 0;

    exe_path_length = GetModuleFileNameW(NULL, exe_path, MAX_PATH);
    if (exe_path_length == 0 || exe_path_length >= MAX_PATH) {
        strncpy(errbuf, "Could not get executable path", errlen);
        return 0;
    }

    fprintf(stderr,"Getting desktop location.\n");
    if (SHGetSpecialFolderLocation(GetDesktopWindow(),
                                   CSIDL_DESKTOPDIRECTORY, &item_id_list) != NOERROR) {
        strncpy(errbuf, "Could not get desktop location", errlen);
        goto error;
    }

    fprintf(stderr,"Converting...\n");
    if (SHGetPathFromIDListW(item_id_list, desktop_path) != TRUE) {
        strncpy(errbuf, "Could not get desktop location", errlen);
        goto error;
    }

    fprintf(stderr,"Got desktop location.\n");
    i = swprintf(link_path, MAX_PATH, L"%ls\\Ken's Labyrinth.lnk", desktop_path);
    if (i < 0 || i >= MAX_PATH) {
        strncpy(errbuf, "Desktop path is too long", errlen);
        goto error;
    }

    fprintf(stderr,"Creating link.\n");

    if (SUCCEEDED(CreateLink(exe_path, link_path, L"Ken's Labyrinth", L""))) {
        result = 1;
    } else {
        strncpy(errbuf, "Could not create link", errlen);
    }

error:
    if (item_id_list != NULL)
        CoTaskMemFree(item_id_list);

    return result;
}
#elif defined(linux)

#define HAVE_DESKTOP

#include <unistd.h>
#include <errno.h>

int makedirs(char* path) {
    struct stat st;
    char *s = path - 1;

    while (1) {
        while (*++s != '/') { if (!*s) return 0; }
        if (s == path)
            continue;

        *s = 0;

        if (stat(path, &st) != 0) {
            if (errno == ENOENT) {

                if (mkdir(path, 0755) != 0) {
                    *s = '/';
                    return errno;
                }
                *s = '/';
                continue;
            }
        }
        *s = '/';
        if (!S_ISDIR(st.st_mode)) {
            return ENOTDIR;
        }
    }
}

int create_desktop_file(char* path, const char* basepath, const char* exepath, const char* iconpath) {
    FILE* f;
    int create_ok = 0;

    fprintf(stderr, "Creating %s\n", path);
    f = fopen(path, "w");
    if (!f) {
        if (errno == ENOENT) {
            makedirs(path);
            f = fopen(path, "w");
        }
    }

    if (f) {
        fprintf(f, "[Desktop Entry]\n");
        fprintf(f, "Categories=Game;ArcadeGame;\n");
        fprintf(f, "Encoding=UTF-8\n");
        fprintf(f, "Name=Ken's Labyrinth\n");
        fprintf(f, "Path=%s\n", basepath);
        fprintf(f, "Exec=%s\n", exepath);
        fprintf(f, "Icon=%s\n", iconpath);
        fprintf(f, "Type=Application\n");
        create_ok = !ferror(f);

        if (fclose(f) != 0)
            create_ok = 0;
    }

    if (!create_ok) {
        fprintf(stderr, "Failed to create %s: %s", path, strerror(errno));
    }

    return create_ok;
}


static void do_create_shortcuts(char* errbuf, int errlen, const char* basepath, const char* exepath, const char* iconpath) {
    char *deskpath = NULL;
    char *home = getenv("HOME");
    int any_created = 0;

    if (!home) {
        strncpy(errbuf, "Could not get home dir!", errlen);
        return;
    }

    deskpath = malloc_check(strlen(home) + 64);

    sprintf(deskpath, "%s/Desktop/Ken's Labyrinth.desktop", home);
    any_created |= create_desktop_file(deskpath, basepath, exepath, iconpath);

    sprintf(deskpath, "%s/.local/share/applications/Ken's Labyrinth.desktop", home);
    any_created |= create_desktop_file(deskpath, basepath, exepath, iconpath);

    if (!any_created) {
        strncpy(errbuf, "Could not create any shortcuts!", errlen);
    }

    free(deskpath);
}

static int copy_stream(FILE* srcf, FILE* dstf) {
    int readlen;
    unsigned char buffer[1024];
    while (1) {
        readlen = fread(buffer, 1, sizeof(buffer), srcf);
        if (!readlen)
            return !ferror(srcf);

        if (fwrite(buffer, 1, readlen, dstf) < readlen)
            return 0;
    }
}

void createshortcut(char* errbuf, int errlen) {
    char *basepath = NULL;
    char *exepath = NULL;
    char *iconpath = NULL;

    exepath = getenv("APPIMAGE");

    if (exepath && *exepath) {
        char *tptr;

        basepath = strdup_check(exepath);
        tptr = &basepath[strlen(basepath) - 1];
        while (tptr > basepath && *tptr != '/') *tptr-- = 0;

        iconpath = malloc_check(512);
        FILE *srcf = fileio_fopen("ken.png", "rb", FIO_ASSET | FIO_GLOBAL);
        FILE *dstf = NULL;
        int copy_ok = 0;

        if (srcf) {
            dstf = fileio_fopen_path(iconpath, 512, "ken.png", "wb", FIO_USER | FIO_GLOBAL);
            if (dstf)
                copy_ok = copy_stream(srcf, dstf);
        }

        if (dstf) {
            if (fclose(dstf) != 0)
                copy_ok = 0;

            // If we opened the output but the copy failed, delete the file we created.
            if (!copy_ok)
                unlink(iconpath);
        }
        if (srcf) fclose(srcf);

        if (copy_ok) {
            do_create_shortcuts(errbuf, errlen, basepath, exepath, iconpath);
        } else {
            strncpy(errbuf, "Could not copy icon", errlen);
        }

        free(basepath);
        free(iconpath);

    } else {

        int length;

        basepath = SDL_GetBasePath();
        if (!basepath) {
            strncpy(errbuf, "Could not get base path", errlen);
            return;
        }

        length = strlen(basepath);
        exepath = malloc_check(length + 20);
        iconpath = malloc_check(length + 20);

        snprintf(exepath, length + 20, "%sken", basepath);
        snprintf(iconpath, length + 20, "%sken.png", basepath);

        do_create_shortcuts(errbuf, errlen, basepath, exepath, iconpath);

        SDL_free(basepath);
        free(exepath);
        free(iconpath);
    }
}
#endif

static int inputdevice=1, window_width=640, window_height=480, filtering_selection=0;
static int music=1,sound=1,fullscr=1,cheat=0,channel=1,musicchannel=1;
static int soundblock=0, timing=0, texturedepth=1, scaling=2;
static int setup_ingame=0;
static int window_resolution_override=0, resolution_override_width, resolution_override_height;
static int virtual_resolution_override=0;
static float virtual_resolution_override_width, virtual_resolution_override_height;

static char *keynames[ACTION_LAST]={
    "Move FORWARD",
    "Move BACKWARD",
    "Turn LEFT",
    "Turn RIGHT",
    "Move LEFT (strafe)",
    "Move RIGHT (strafe)",
    "STRAFE (walk sideways)",
    "STAND HIGH",
    "STAND LOW",
    "RUN",
    "FIRE",
    "CYCLE WEAPON",
    "FIREBALLS (red)",
    "BOUNCY-BULLETS (green)",
    "HEAT-SEEKING MISSILES",
    "UNLOCK / OPEN / CLOSE / USE",
    "CHEAT for more life",
    "RAISE / LOWER STATUS BAR",
    "PAUSE GAME",
    "MUTE KEY",
    "SHOW MENU"
};

static char* action_enum_names[ACTION_LAST] = {
    "forward",
    "backward",
    "left",
    "right",
    "moveleft",
    "moveright",
    "strafe",
    "standhigh",
    "standlow",
    "run",
    "fire",
    "nextweapon",
    "fireballs",
    "bouncy",
    "heat",
    "use",
    "cheat",
    "status",
    "pause",
    "mute",
    "menu",
    "menu_up1",
    "menu_up2",
    "menu_down1",
    "menu_down2",
    "menu_left1",
    "menu_left2",
    "menu_right1",
    "menu_right2",
    "menu_select1",
    "menu_select2",
    "menu_select3",
    "menu_cancel",
    "rewind",
    "advance"
};

static int action_key_default[ACTION_LAST]={
    /* ACTION_FORWARD      */  PLK_UP,
    /* ACTION_BACKWARD     */  PLK_DOWN,
    /* ACTION_LEFT         */  PLK_LEFT,
    /* ACTION_RIGHT        */  PLK_RIGHT,
    /* ACTION_MOVELEFT     */  PLK_COMMA,
    /* ACTION_MOVERIGHT    */  PLK_PERIOD,
    /* ACTION_STRAFE       */  PLK_RCTRL,
    /* ACTION_STANDHIGH    */  PLK_a,
    /* ACTION_STANDLOW     */  PLK_z,
    /* ACTION_RUN          */  PLK_LSHIFT,
    #ifdef __APPLE__
    /* ACTION_FIRE         */  PLK_LGUI,
    #else
    /* ACTION_FIRE         */  PLK_LCTRL,
    #endif
    /* ACTION_NEXTWEAPON   */  PLK_TAB,
    /* ACTION_FIREBALLS    */  PLK_F1,
    /* ACTION_BOUNCY       */  PLK_F2,
    /* ACTION_HEAT         */  PLK_F3,
    /* ACTION_USE          */  PLK_SPACE,
    /* ACTION_CHEAT        */  PLK_BACKSPACE,
    /* ACTION_STATUS       */  PLK_RETURN,
    /* ACTION_PAUSE        */  PLK_p,
    /* ACTION_MUTE         */  PLK_m,
    /* ACTION_MENU         */  PLK_ESCAPE,
    /* ACTION_MENU_UP1     */  PLK_UP,
    /* ACTION_MENU_UP2     */  PLK_KP_8,
    /* ACTION_MENU_DOWN1   */  PLK_DOWN,
    /* ACTION_MENU_DOWN2   */  PLK_KP_2,
    /* ACTION_MENU_LEFT1   */  PLK_LEFT,
    /* ACTION_MENU_LEFT2   */  PLK_KP_2,
    /* ACTION_MENU_RIGHT1  */  PLK_RIGHT,
    /* ACTION_MENU_RIGHT2  */  PLK_KP_6,
    /* ACTION_MENU_SELECT1 */  PLK_RETURN,
    /* ACTION_MENU_SELECT2 */  PLK_KP_ENTER,
    /* ACTION_MENU_SELECT3 */  PLK_SPACE,
    /* ACTION_MENU_CANCEL  */  PLK_ESCAPE,
    /* ACTION_REWIND       */  PLK_r,
    /* ACTION_ADVANCE      */  PLK_n
};

static int action_joystick_default[ACTION_LAST]={
    /* ACTION_FORWARD      */  1 | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_BACKWARD     */  1 | JOY_FLAG_AXIS,
    /* ACTION_LEFT         */  0 | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_RIGHT        */  0 | JOY_FLAG_AXIS,
    /* ACTION_MOVELEFT     */  ACTION_UNBOUND,
    /* ACTION_MOVERIGHT    */  ACTION_UNBOUND,
    /* ACTION_STRAFE       */  ACTION_UNBOUND,
    /* ACTION_STANDHIGH    */  ACTION_UNBOUND,
    /* ACTION_STANDLOW     */  ACTION_UNBOUND,
    /* ACTION_RUN          */  ACTION_UNBOUND,
    /* ACTION_FIRE         */  0,
    /* ACTION_NEXTWEAPON   */  2,
    /* ACTION_FIREBALLS    */  ACTION_UNBOUND,
    /* ACTION_BOUNCY       */  ACTION_UNBOUND,
    /* ACTION_HEAT         */  ACTION_UNBOUND,
    /* ACTION_USE          */  1,
    /* ACTION_CHEAT        */  ACTION_UNBOUND,
    /* ACTION_STATUS       */  ACTION_UNBOUND,
    /* ACTION_PAUSE        */  ACTION_UNBOUND,
    /* ACTION_MUTE         */  ACTION_UNBOUND,
    /* ACTION_MENU         */  3,
    /* ACTION_MENU_UP1     */  1 | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_MENU_UP2     */  ACTION_UNBOUND,
    /* ACTION_MENU_DOWN1   */  1 | JOY_FLAG_AXIS,
    /* ACTION_MENU_DOWN2   */  ACTION_UNBOUND,
    /* ACTION_MENU_LEFT1   */  0 | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_MENU_LEFT2   */  ACTION_UNBOUND,
    /* ACTION_MENU_RIGHT1  */  0 | JOY_FLAG_AXIS,
    /* ACTION_MENU_RIGHT2  */  ACTION_UNBOUND,
    /* ACTION_MENU_SELECT1 */  0,
    /* ACTION_MENU_SELECT2 */  ACTION_UNBOUND,
    /* ACTION_MENU_SELECT3 */  ACTION_UNBOUND,
    /* ACTION_MENU_CANCEL  */  1,
    /* ACTION_REWIND       */  ACTION_UNBOUND,
    /* ACTION_ADVANCE      */  ACTION_UNBOUND
};

static int action_controller_default[ACTION_LAST]={
    /* ACTION_FORWARD      */  PL_CONTROLLER_AXIS_LEFTY | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_BACKWARD     */  PL_CONTROLLER_AXIS_LEFTY | JOY_FLAG_AXIS,
    /* ACTION_LEFT         */  PL_CONTROLLER_AXIS_RIGHTX | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_RIGHT        */  PL_CONTROLLER_AXIS_RIGHTX | JOY_FLAG_AXIS,
    /* ACTION_MOVELEFT     */  PL_CONTROLLER_AXIS_LEFTX | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_MOVERIGHT    */  PL_CONTROLLER_AXIS_LEFTX | JOY_FLAG_AXIS,
    /* ACTION_STRAFE       */  ACTION_UNBOUND,
    /* ACTION_STANDHIGH    */  PL_CONTROLLER_BUTTON_DPAD_UP,
    /* ACTION_STANDLOW     */  PL_CONTROLLER_BUTTON_DPAD_DOWN,
    /* ACTION_RUN          */  ACTION_UNBOUND,
    /* ACTION_FIRE         */  PL_CONTROLLER_AXIS_TRIGGERRIGHT | JOY_FLAG_AXIS,
    /* ACTION_NEXTWEAPON   */  PL_CONTROLLER_BUTTON_X,
    /* ACTION_FIREBALLS    */  ACTION_UNBOUND,
    /* ACTION_BOUNCY       */  ACTION_UNBOUND,
    /* ACTION_HEAT         */  ACTION_UNBOUND,
    /* ACTION_USE          */  PL_CONTROLLER_BUTTON_A,
    /* ACTION_CHEAT        */  ACTION_UNBOUND,
    /* ACTION_STATUS       */  PL_CONTROLLER_BUTTON_Y,
    /* ACTION_PAUSE        */  ACTION_UNBOUND,
    /* ACTION_MUTE         */  ACTION_UNBOUND,
    /* ACTION_MENU         */  PL_CONTROLLER_BUTTON_START,
    /* ACTION_MENU_UP1     */  PL_CONTROLLER_BUTTON_DPAD_UP,
    /* ACTION_MENU_UP2     */  PL_CONTROLLER_AXIS_LEFTY | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_MENU_DOWN1   */  PL_CONTROLLER_BUTTON_DPAD_DOWN,
    /* ACTION_MENU_DOWN2   */  PL_CONTROLLER_AXIS_LEFTY | JOY_FLAG_AXIS,
    /* ACTION_MENU_LEFT1   */  PL_CONTROLLER_BUTTON_DPAD_LEFT,
    /* ACTION_MENU_LEFT2   */  PL_CONTROLLER_AXIS_LEFTX | JOY_FLAG_AXIS | JOY_FLAG_NEG,
    /* ACTION_MENU_RIGHT1  */  PL_CONTROLLER_BUTTON_DPAD_RIGHT,
    /* ACTION_MENU_RIGHT2  */  PL_CONTROLLER_AXIS_LEFTX | JOY_FLAG_AXIS,
    /* ACTION_MENU_SELECT1 */  PL_CONTROLLER_BUTTON_A,
    /* ACTION_MENU_SELECT2 */  PL_CONTROLLER_AXIS_TRIGGERRIGHT | JOY_FLAG_AXIS,
    /* ACTION_MENU_SELECT3 */  ACTION_UNBOUND,
    /* ACTION_MENU_CANCEL  */  PL_CONTROLLER_BUTTON_B,
    /* ACTION_REWIND       */  PL_CONTROLLER_BUTTON_LEFTSHOULDER,
    /* ACTION_ADVANCE      */  PL_CONTROLLER_BUTTON_RIGHTSHOULDER
};

static int action_group_movement[] = {
    ACTION_FORWARD,
    ACTION_BACKWARD,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_MOVELEFT,
    ACTION_MOVERIGHT,
    ACTION_STRAFE,
    ACTION_STANDHIGH,
    ACTION_STANDLOW,
    ACTION_RUN,
    -1
};

static int action_group_weapons[] = {
    ACTION_FIRE,
    ACTION_NEXTWEAPON,
    ACTION_FIREBALLS,
    ACTION_BOUNCY,
    ACTION_HEAT,
    -1
};
static int action_group_actions[] = {
    ACTION_USE,
    ACTION_CHEAT,
    ACTION_STATUS,
    ACTION_PAUSE,
    ACTION_MUTE,
    ACTION_MENU,
    -1
};

#ifdef HAVE_DESKTOP
static char *okmenu[] = { "OK" };


#endif


#ifdef PLATFORM_AMIGA
static char *amigaokmenu[] = { "OK" };
static char *amigaaudiomenu[] = {
    "Automatic",
    "Paula (8 bit)",
    "AHI (16 bit)"
};
static char *amigaratemenu[] = {
    "11025 Hz",
    "22050 Hz",
    "28000 Hz",
    "44100 Hz",
    "48000 Hz"
};

/* Open the ASL screen mode requester from the setup menu.  The display is
   already running, so the new mode is remembered and used next time. */
void amigascreenmodemenu(void) {
    amiga_videomode pick;
    int j = 0;

    memset(&pick, 0, sizeof(pick));
    if (amiga_select_screenmode(&pick)) {
        amiga_cfg_modeid_i = (int)pick.modeid;
        amiga_cfg_width  = pick.width;
        amiga_cfg_height = pick.height;
        amiga_cfg_depth  = pick.depth;
        amiga_lock_mode(pick.modeid, pick.width, pick.height, pick.depth);
        selectionmenu(1, amigaokmenu, &j, "Mode applies next time you start.");
    }
}

/* Render size, shown as the resolution each choice gives on this screen.
   Automatic, then every divisor from full size down that the screen can
   use, then the original fixed 360x240.  A divisor that comes out the same
   size as the one before it (the screen is too small or too big for it) is
   left out. */
static char amigarendertext[AMIGA_RENDER_MAXDIV + 2][32];

/* `brief` is for the one line summary in the main setup menu. */
static void amiga_render_label(char *buf, int setting, int brief) {
    int w, h;

    amiga_render_size(setting, &w, &h);
    if (setting == AMIGA_RENDER_AUTO)
        sprintf(buf, brief ? "Auto, %dx%d" : "Automatic (%dx%d)", w, h);
    else if (setting == AMIGA_RENDER_UNSCALED)
        sprintf(buf, brief ? "Off, %dx%d" : "Off: %dx%d, not scaled", w, h);
    else if (brief)
        sprintf(buf, "%dx%d", w, h);
    else if (setting == 1)
        sprintf(buf, "%dx%d (full)", w, h);
    else
        sprintf(buf, "%dx%d (1/%d)", w, h, setting);
}

void setupamigarender(void) {
    char *items[AMIGA_RENDER_MAXDIV + 2];
    int   values[AMIGA_RENDER_MAXDIV + 2];
    int   n = 0, sel = 0, i, w, h, lastw = -1, lasth = -1;

    values[n] = AMIGA_RENDER_AUTO; n++;
    for (i = 1; i <= AMIGA_RENDER_MAXDIV; i++) {
        amiga_render_size(i, &w, &h);
        if (w == lastw && h == lasth) continue;
        lastw = w; lasth = h;
        values[n++] = i;
    }
    values[n++] = AMIGA_RENDER_UNSCALED;

    for (i = 0; i < n; i++) {
        amiga_render_label(amigarendertext[i], values[i], 0);
        items[i] = amigarendertext[i];
        if (values[i] == amiga_cfg_render) sel = i;
    }

    if (selectionmenu(n, items, &sel, "Render size") < 0)
        return;
    if (values[sel] == amiga_cfg_render)
        return;

    /* Takes effect straight away: the menus redraw every frame, so the next
       one lands in the new buffer. */
    amiga_cfg_render = values[sel];
    amiga_video_relayout();
}

/* How much of the frame the 3D view fills.  Smaller is faster on a slow
   machine: the renderer only draws the box, and only what changes is sent to
   the screen, so the black border round it costs nothing. */
void setupamigaviewsize(void) {
    static char text[(100 - AMIGA_VIEWSIZE_MIN) / AMIGA_VIEWSIZE_STEP + 1][16];
    char *items[(100 - AMIGA_VIEWSIZE_MIN) / AMIGA_VIEWSIZE_STEP + 1];
    int n = 0, sel = 0, v;

    for (v = 100; v >= AMIGA_VIEWSIZE_MIN; v -= AMIGA_VIEWSIZE_STEP) {
        sprintf(text[n], v == 100 ? "%d%% (full)" : "%d%%", v);
        items[n] = text[n];
        if (v == amiga_cfg_viewsize) sel = n;
        n++;
    }

    if (selectionmenu(n, items, &sel, "View size") < 0)
        return;
    v = 100 - sel * AMIGA_VIEWSIZE_STEP;
    if (v == amiga_cfg_viewsize)
        return;

    /* The old, bigger picture would otherwise stay in the new border. */
    amiga_cfg_viewsize = v;
    amiga_video_invalidate();
}

/* Paula or AHI.  Automatic takes AHI on an 040 or better, where the software
   mixing it costs is affordable, and Paula below that. */
void setupamigaaudio(void) {
    int old = amiga_cfg_audio;
    selectionmenu(AMIGA_AUDIO_MODES, amigaaudiomenu, &amiga_cfg_audio,
                  "Sound output");
    if ((inlauncher || setup_ingame) && amiga_cfg_audio != old) resetaudio();
}

/* Output sample rate.  Higher rates cost more CPU, mostly for the Adlib
   music emulation, and Paula plays anything above 28000Hz at 28000Hz. */
void setupamigarate(void) {
    int old = amiga_cfg_rate;
    int sel = amiga_rate_index(amiga_cfg_rate);

    if (sel < 0) sel = amiga_rate_index(AMIGA_RATE_DEFAULT);
    selectionmenu(AMIGA_RATES, amigaratemenu, &sel, "Sample rate");
    amiga_cfg_rate = amiga_rate_hz(sel);
    if ((inlauncher || setup_ingame) && amiga_cfg_rate != old) resetaudio();
}

#ifdef AMIGA_BLITTER_C2P
/* Whether the plain 68020 build shares the chunky to planar conversion with
   the blitter.  Auto times it both ways and keeps the faster, which is what
   tells a real 14MHz 020 from a JIT or a fast FPGA core. */
static char *amigablittermenu[] = { "Off", "Auto", "On" };

void setupamigablitter(void) {
    int old = amiga_cfg_blitter;
    selectionmenu(3, amigablittermenu, &amiga_cfg_blitter, "Blitter assist");
    if (amiga_cfg_blitter != old) amiga_c2p_blitter_changed();
}
#define AMIGA_BLT_ROW 1
#else
#define AMIGA_BLT_ROW 0
#endif
#endif


static char *inputdevicemenu[] = {
    "Keyboard only",
    "Keyboard + mouse",
    "Keyboard + joystick",
    "Keyboard + mouse + joystick"
};

static char *configureinputmenu[] = {
    "Configure Keyboard",
    "Configure Joystick",
    "Configure Controller",
    "Configure Mouse",
    "Return to setup menu"
};

static char *inputgroupsmenu[] = {
    "Movement",
    "Weapons",
    "Actions",
    "Return to input menu"
};

static char *mouseverticalmovementmenu[] = {
    "Off",
    "On"
};

static char *configuremousemenu[] = {
    "Vertical mouse movement",
    "Return to setup menu"
};

static char *fullscreenmenu[] = {
    "Windowed",
    "Fullscreen"
};

static char *filtermenu[] = {
    "Anisotropic filtering",
    "Trilinear filtering",
    "Nearest",
    "Anisotropic / Nearest",
    "Trilinear / Nearest"
};

static char *musicmenu[] = {
    "No music",
    "Adlib emulation",
    "Adlib random instruments",
#ifdef PLATFORM_AMIGA
    "MOD sampled music"
#else
    "General MIDI"
#endif
};

static char *soundmenu[] = {
    "No sound",
    "Digital sound effects"
};

static char *channelmenu[] = {
    "Mono",
    "Stereo"
};

static char *cheatmenu[] = {
    "No cheats",
    "LSHIFT-RSHIFT",
    "LSHIFT-LCTRL"
};

static char *soundblockmenu[] = {
    "Default (11.6 ms)",
    "1.5 ms",
    "2.9 ms",
    "5.8 ms",
    "11.6 ms",
    "23.2 ms",
    "46.4 ms",
    "92.9 ms",
    "185.8 ms",
    "371.5 ms"
};

static char *timingmenu[] = {
    "System timer",
    "Sound output"
};

static char *texturedepthmenu[] = {
    "Driver default",
    "32 bit",
    "16 bit"
};

static char *scalingtypemenu[] = {
    "Fill screen (4:3 view)",
    "Integer scale (4:3 view)",
    "Fill screen (square pixels)",
    "Integer scale (square pixels)"
};

static char *stereoscopicmenu[] = {
    "Off",
    "On"
};

static void makeupper(char* txt) {
    while (*txt) { *txt = toupper(*txt); txt++; }
}

int selectionmenu(int alts,char *titles[], int *value, const char* menutitle) {
    selectionMenuStruct.alts = alts;
    selectionMenuStruct.titles = titles;
    selectionMenuStruct.value = value;
    selectionMenuStruct.menutitle = menutitle;

    int i;
    int j=12*alts+24;
    int ofs = 0;
    if (menutitle) {
        ofs = 8;
        j += 16;
    }

    draw_ptr[++drawStackTopIndex] = drawselectionmenu;

    if (j>240)
        i=getselection(28, 97 - 6*alts + ofs, *value, alts);
    else
        i=getselection(28, 99 - 6*alts + ofs, *value, alts);

    drawStackTopIndex--;

    if (i>=0) *value=i;
    return i;
}
/*
int resolutionmenu(int alts,int start,char titles[][30],int def) {
    int i;
    int j=12*alts+24;
    char t[12];

    def-=start;
    if (def<0) def=0;
    if (def>=alts) def=0;

    drawmenu(304,j,menu);

    for(i=0;i<alts;i++) {
        strcpy(textbuf,titles[i]);
        textprint(71,120-6*alts+12*i,lab3dversion?32:34);
    }

    finalisemenu();

    i=getselection(28,99-6*alts,def,alts);

    if (i>=0) return i; else return -1;
}
*/
int getnumber(void) {
    int ch, uni;
    char buf[10];
    int i,j;

    for(j=0;j<12;j++)
        textbuf[j] = 8;
    textbuf[12] = 0;
    textprint(94,145+1,(char)0);
    j = 0;
    buf[0]=0;
    ch = 0;
    PL_StartTextInput();
    while ((ch != 13) && (ch != 27))
    {
        while ((uni=getkeypress(&ch)) == 0)
        {
            finalisemenu();
            textbuf[0] = 95;
            textbuf[1] = 0;
            textprint(94+(j<<3),145,(char)97);
            PL_SwapBuffers();
            PL_Delay(8); /* Just to avoid soaking all CPU. */
            finalisemenu();
            textbuf[0] = 8;
            textbuf[1] = 0;
            textprint(94+(j<<3),145,(char)0);
            PL_SwapBuffers();
            PL_Delay(8); /* Just to avoid soaking all CPU. */
        }
        if (uni==1) {
            if (ch == PLK_DELETE)
            {
                buf[j] = ch;
                for(j=0;j<10;j++)
                    buf[j] = 0;
                for(j=0;j<12;j++)
                    textbuf[j] = 8;
                textbuf[12] = 0;
                textprint(94,145+1,(char)0);
                j = 0;
                ch = 0;
            }
            if ((ch == PLK_BACKSPACE) && (j > 0))
            {
                j--, buf[j] = 0;
                textbuf[0] = ch;
                textbuf[1] = 0;
                textprint(94+(j<<3),145+1,(char)0);
            }
        } else if ((ch >= 48) && (ch <= 57) && (j < 4))
        {
            textbuf[0] = ch;
            textbuf[1] = 0;
            textprint(94+(j<<3),145+1,(char)97);
            buf[j] = ch;
            if ((ch != 32) || (j > 0))
                    j++;
        }
    }
    PL_StopTextInput();
    for(i=0;i<256;i++)
        keystatus[i] = 0;
    if (ch==27) return -1;
    buf[j] = 0;
    return strtol(buf,NULL,10);
}

void customresolution(void) {
    #ifdef __SWITCH__
    return;
    #endif
    int x,y;

    drawinputbox();
    finalisemenu();
    sprintf(&textbuf[0],"Enter screen width:");
    textprint(180-(strlen(textbuf)<<2),135+1,(char)161);
    x=getnumber();
    if (x>0) {
        drawinputbox();
        finalisemenu();
        sprintf(&textbuf[0],"Enter screen height:");
        textprint(180-(strlen(textbuf)<<2),135+1,(char)161);
        y=getnumber();
        if (y>0) {
            window_width = x;
            window_height = y;
        }
    }
}

void setupinputdevices(void) {
    selectionmenu(4, inputdevicemenu, &inputdevice, "Select input devices");
}

void setupsetfullscreen(void) {
    #ifdef __SWITCH__
    return;
    #endif
    selectionmenu(2, fullscreenmenu, &fullscr, NULL);

    // If the user specified a fullscreen option on the command line,
    // clear it now.
    override_fullscreen = -1;
}

void setupsetfiltering(void) {
    selectionmenu(5, filtermenu, &filtering_selection, "Filtering");
}

void setupsetstereo(void) {
    selectionmenu(2,stereoscopicmenu,&stereo, "Stereoscopic 3D");
    setup_stereo(stereo);
}

void setupsetmusic(void) {
    int oldmusic = music;
    selectionmenu(MUSIC_SOURCES,musicmenu,&music, "Music");
    if ((inlauncher || setup_ingame) && (music != oldmusic || musicsource == MUSIC_SOURCE_ADLIB_RANDOM)) resetaudio();
}

void setupsetsound(void) {
    int oldsound = sound;
    selectionmenu(2,soundmenu,&sound, "Sound");
    if ((inlauncher || setup_ingame) && sound != oldsound) resetaudio();
}

void setupcheatmenu(void) {
    selectionmenu(3,cheatmenu,&cheat, "Cheat keys");
}

void setupsetsoundchannels(void) {
    int oldchannel = channel;
    selectionmenu(2,channelmenu,&channel, "Sound channels");
    if ((inlauncher || setup_ingame) && channel != oldchannel) resetaudio();
}

void setupsetmusicchannels(void) {
    int oldmusicchannel = musicchannel;
    selectionmenu(2,channelmenu,&musicchannel, "Music channels");
    if ((inlauncher || setup_ingame) && musicchannel != oldmusicchannel) resetaudio();
}

void setupsoundblockmenu(void) {
    int oldsoundblock = soundblock;
    selectionmenu(10,soundblockmenu,&soundblock, "Sound buffer");
    if ((inlauncher || setup_ingame) && soundblock != oldsoundblock) resetaudio();
}

void setuptimingmenu(void) {
    selectionmenu(2,timingmenu,&timing, "Timing");
}

void setuptexturedepthmenu(void) {
    selectionmenu(3,texturedepthmenu,&texturedepth, "Texture depth");
}

void setupscalingmodemenu(void) {
    selectionmenu(4,scalingtypemenu,&scaling, "Scaling");
}

typedef struct {
    const char* title;
    void(*get_action_name)(char* txt, int len, int action);
    int (*select)(PL_Event* e, int action);
    void (*draw_instructions)(const char* txt);
} input_configuration_method;

int *currentgroup;
input_configuration_method *currentmeth;
const char *currentinst;

static void key_get_action_name(char* txt, int len, int action) {
    strncpy(txt, PL_GetKeyName(action_key[action]), len);
}

static int key_select(PL_Event* event, int action) {
    switch(event->type) {
        case PL_KEYDOWN:
            action_key[action] = event->key;
            return 1;
        default:
            break;
    }
    return 0;
}

static void joy_get_action_name(char* txt, int len, int action) {
    int def = action_joystick[action];
    if (def == ACTION_UNBOUND) {
        strncpy(txt, "None", len);
    } else if (def & JOY_FLAG_AXIS) {
        *txt++ = def & JOY_FLAG_NEG ? '-' : '+';
        def &= JOY_MASK;
        if (def == 0) {
            strncpy(txt, "X", len - 1);
        } else if (def == 1) {
            strncpy(txt, "Y", len - 1);
        } else {
            snprintf(txt, len-1, "A%d", def);
        }
    } else {
        snprintf(txt, len, "Button %d", def & JOY_MASK);
    }
}

static int joy_select(PL_Event* event, int action) {
    switch(event->type) {
        case PL_JOYBUTTONDOWN:
            if (event->which == cur_joystick_index) {
                action_joystick[action] = event->button;
                return 1;
            }
            break;
        case PL_JOYAXISMOTION:
            if (event->which == cur_joystick_index) {
                if (abs(event->value) > 24000) {
                    int ax = event->axis | JOY_FLAG_AXIS;
                    if (event->value < 0) {
                        ax |= JOY_FLAG_NEG;
                    }
                    action_joystick[action] = ax;
                    return 1;
                }
            }
            break;
        case PL_KEYDOWN:
            if (event->key == PLK_BACKSPACE) {
                action_joystick[action] = ACTION_UNBOUND;
            }
            return 1;
        default:
            break;
    }
    return 0;
}

static void ctrl_get_action_name(char* txt, int len, int action) {
    int def = action_controller[action];
    const char* cptext;
    if (def == ACTION_UNBOUND) {
        strncpy(txt, "None", len);
    } else if (def & JOY_FLAG_AXIS) {
        *txt++ = def & JOY_FLAG_NEG ? '-' : '+';
        def &= JOY_MASK;
        cptext = PL_ControllerAxisName(def);
        if (cptext) {
            strncpy(txt, cptext, len);
            makeupper(txt);
        } else {
            snprintf(txt, len, "Axis %d", def);
        }
    } else {
        cptext = PL_ControllerButtonName(def);
        if (cptext) {
            strncpy(txt, cptext, len);
            makeupper(txt);
        } else {
            snprintf(txt, len, "Button %d", def);
        }
    }
}

static int ctrl_select(PL_Event* event, int action) {
    switch(event->type) {
        case PL_CONTROLLERBUTTONDOWN:
            if (event->which == cur_controller_index) {
                action_controller[action] = event->button;
                return 1;
            }
            break;
        case PL_CONTROLLERAXISMOTION:
            if (event->which == cur_controller_index) {
                if (abs(event->value) > 12000) {
                    int ax = event->axis | JOY_FLAG_AXIS;
                    if (event->value < 0) {
                        ax |= JOY_FLAG_NEG;
                    }
                    action_controller[action] = ax;
                    return 1;
                }
            }
            break;
        case PL_KEYDOWN:
            if (event->key == PLK_BACKSPACE) {
                action_controller[action] = ACTION_UNBOUND;
            }
            return 1;
        default:
            break;
    }
    return 0;
}

static void draw_key_instruction() {
    drawmenu(304, 48, menu);
    strcpy(textbuf, "Press key for action:");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 48) / 2) + 12 + 0 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    strcpy(textbuf, currentinst);
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 48) / 2) + 12 + 1 * 12, 0);
    finalisemenu();
}

static void key_instruction(const char* inst) {
    currentinst = inst;
    draw_ptr[++drawStackTopIndex] = draw_key_instruction;
}

static void draw_joy_instruction() {
    drawmenu(304, 72, menu);
    strcpy(textbuf, "Select button or axis for");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 0 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    strcpy(textbuf, currentinst);
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 1 * 12, 0);
    strcpy(textbuf, "or press any key to cancel;");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 2 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);

    strcpy(textbuf, "press BACKSPACE to delete");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 3 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    finalisemenu();
}

static void joy_instruction(const char* inst) {
    currentinst = inst;
    draw_ptr[++drawStackTopIndex] = draw_joy_instruction;
}

static void draw_ctrl_instruction() {
    drawmenu(304, 72, menu);
    strcpy(textbuf, "Select button or stick for");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 0 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    strcpy(textbuf, currentinst);
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 1 * 12, 0);
    strcpy(textbuf, "or press any key to cancel;");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 2 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);

    strcpy(textbuf, "press BACKSPACE to delete");
    textprint((360 - (8 * strlen(textbuf))) / 2, ((240 - 72) / 2) + 12 + 3 * 12, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    finalisemenu();
}

static void ctrl_instruction(const char* inst) {
    currentinst = inst;
    draw_ptr[++drawStackTopIndex] = draw_ctrl_instruction;
}

input_configuration_method icm_key = { "Configure Keyboard", key_get_action_name, key_select, key_instruction };
input_configuration_method icm_joy = { "Configure Joystick", joy_get_action_name, joy_select, joy_instruction };
input_configuration_method icm_ctrl = { "Configure Controller", ctrl_get_action_name, ctrl_select, ctrl_instruction };

static void draw_setupsetinputgroup() {
    int j;
    drawmenu(360, 240, menu);
    for (j = 0; currentgroup[j] != -1; j++) {
        strcpy(textbuf, keynames[currentgroup[j]]);
        textprint(31, 13 + 12 * j, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
        currentmeth->get_action_name(textbuf, 11, currentgroup[j]);
        textbuf[11] = 0;
        textprint(261, 13 + 12 * j, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    }
    strcpy(textbuf, "Return");
    textprint(31, 13 + 12 * j, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);

    strcpy(textbuf, "Use cursor keys / left stick to select.");
    textprint(23, 208, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);

    strcpy(textbuf, "Enter/A btn to change, ESC/B to return.");
    textprint(23, 220, lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    finalisemenu();
}

void setupsetinputgroup(int *group, input_configuration_method* meth) {
    int i = 0, j, quitf = 0;
    PL_Event event;

    currentgroup = group;
    currentmeth = meth;

    while(!quitf) {
        int cnt = 0;
        draw_ptr[++drawStackTopIndex] = draw_setupsetinputgroup;
        for (j = 0; group[j] != -1; j++) {
            cnt++;
        }
        i = getselection(-12, -9, i, cnt + 1);
        drawStackTopIndex--;
        if (i<0) quitf=1;
        else if (i>=cnt) quitf=1;
        else {
            meth->draw_instructions(keynames[group[i]]);
            j = 1;
            while(j) {
                while(PL_PollEvent(&event))
                {
                    ProcessEvent(&event);
                    if (quitgame) quit();
                    if (meth->select(&event, group[i])) {
                        j = 0;
                        break;
                    }
                }
                PL_Delay(10);
            }
            drawStackTopIndex--;
        }
    }
    draw_mainmenu();
}

void setupsetinput(input_configuration_method* meth) {
    int a=0, quit=0;
    while (!quit) {
        a = selectionmenu(4,inputgroupsmenu,&a, meth->title);
        switch(a) {
            case 0:
                setupsetinputgroup(action_group_movement, meth);
                break;
            case 1:
                setupsetinputgroup(action_group_weapons, meth);
                break;
            case 2:
                setupsetinputgroup(action_group_actions, meth);
                break;
            default:
                quit=1;
                break;
        }
    }
}

void setupmouseverticalmovement() {
    selectionmenu(2, mouseverticalmovementmenu, &mouseverticalmovement, "Mouse vertical movement");
}

void configuremouse() {
    int a = 0, quit = 0;
    while (!quit) {
        a = selectionmenu(2, configuremousemenu, &a, "Configure mouse");
        switch (a) {
        case 0:
            setupmouseverticalmovement();
            break;
        default:
            quit = 1;
            break;
        }
    }
}

void setupconfigureinput(void) {
    int a=0, quit=0;
    while (!quit) {
        a = selectionmenu(5,configureinputmenu,&a, "Configure input devices");
        switch(a) {
            case 0:
                setupsetinput(&icm_key);
                break;
            case 1:
                setupsetinput(&icm_joy);
                break;
            case 2:
                setupsetinput(&icm_ctrl);
                break;
            case 3:
                configuremouse();
                break;
            default:
                quit=1;
                break;
        }
    }
}


static void draw_mainmenu(void) {
    int n = 18;
    drawmenu(360,240,menu);

    if (setup_ingame) {
        n = 6;
    } else {
        n = 18;
        strcpy(textbuf,"LAB3D/SDL setup menu");
        textprint(81,16,126);
    }

    strcpy(textbuf,"Input: ");
    strcat(textbuf,inputdevicemenu[inputdevice]);
    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    strcpy(textbuf,"Configure Input");
    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
#ifdef PLATFORM_AMIGA
    /* There is no window, no filtering and no stereo view on the Amiga; the
       rows they used to occupy carry the screen mode settings instead. */
    sprintf(textbuf,"Screen mode: %dx%d %d bit",
            amiga_cfg_width, amiga_cfg_height, amiga_cfg_depth);
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Ask for mode at startup: ");
    strcat(textbuf,amiga_cfg_askmode ? "Yes" : "No");
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Render size: ");
    amiga_render_label(textbuf + strlen(textbuf), amiga_cfg_render, 1);
    n += 12; textprint(51,n,64);
    sprintf(textbuf,"View size: %d%%", amiga_cfg_viewsize);
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Sound output: ");
    strcat(textbuf,amigaaudiomenu[(amiga_cfg_audio < 0 ||
                                   amiga_cfg_audio >= AMIGA_AUDIO_MODES)
                                  ? 0 : amiga_cfg_audio]);
    n += 12; textprint(51,n,96);
    sprintf(textbuf,"Sample rate: %d Hz", amiga_cfg_rate);
    n += 12; textprint(51,n,96);
#ifdef AMIGA_BLITTER_C2P
    strcpy(textbuf,"Blitter assist: ");
    strcat(textbuf,amiga_c2p_blitter_status());
    n += 12; textprint(51,n,64);
#endif
#else
    #ifdef __SWITCH__
    sprintf(textbuf,"Window size: %dx%d %s", screenwidth,
            screenheight, appletGetOperationMode() == AppletOperationMode_Handheld ? "Handheld" : "Dock");
    #else
    sprintf(textbuf,"Window size: %dx%d", window_width,
            window_height);
    #endif
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Display type: ");
    strcat(textbuf,fullscreenmenu[fullscr]);
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Filtering: ");
    strcat(textbuf,filtermenu[filtering_selection]);
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Stereoscopic 3D: ");
    strcat(textbuf,stereoscopicmenu[stereo]);
    n += 12; textprint(51,n,64);
#endif
    strcpy(textbuf,"Music: ");
    strcat(textbuf,musicmenu[music]);
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Effects: ");
    strcat(textbuf,soundmenu[sound]);
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Sound channels: ");
    strcat(textbuf,channelmenu[channel]);
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Music channels: ");
    strcat(textbuf,channelmenu[musicchannel]);
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Cheats: ");
    strcat(textbuf,cheatmenu[cheat]);
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Sound block size: ");
    strcat(textbuf,soundblockmenu[soundblock]);
    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
#ifndef PLATFORM_AMIGA
    strcpy(textbuf,"Texture colour depth: ");
    strcat(textbuf,texturedepthmenu[texturedepth]);
    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    strcpy(textbuf,"View: ");
    strcat(textbuf,scalingtypemenu[scaling]);
    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
#endif
#ifdef HAVE_DESKTOP
    n += 12; strcpy(textbuf,"Create desktop shortcuts");
    textprint(51,n,96);
#endif
    if (setup_ingame)
        strcpy(textbuf,"Return");
    else
        strcpy(textbuf,"Exit setup");

    n += 12; textprint(51,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 128 : 130);

    n = 220;
    if (setup_ingame) {
        strcpy(textbuf,"Some settings may require restart.");
        textprint(31,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    } else {
        strcpy(textbuf,"Use cursor keys / left stick to select.");
        textprint(31,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);
    }

    finalisemenu();
}

void setupmenu(int ingame) {
    int quit=0,sel=0;
    setup_ingame = ingame;

    draw_ptr[++drawStackTopIndex] = draw_mainmenu;

#ifdef PLATFORM_AMIGA
    /* Fifteen rows: the window, filtering, stereo, texture depth and view
       options of the desktop builds do not apply to a software renderer on a
       fixed size screen, and the screen mode, render size, view size, sound
       output and sample rate settings take their place.  The plain 68020
       build has a sixteenth, for the blitter. */
    while (!quit) {
        if ((sel = getselection(12, 7 + (ingame ? -12 : 0), sel,
                                15 + AMIGA_BLT_ROW)) < 0) {
            quit = 1;
        } else {
            switch (sel) {
            case 0:  setupinputdevices();      break;
            case 1:  setupconfigureinput();    break;
            case 2:  amigascreenmodemenu();    break;
            case 3:  amiga_cfg_askmode = !amiga_cfg_askmode; break;
            case 4:  setupamigarender();       break;
            case 5:  setupamigaviewsize();     break;
            case 6:  setupamigaaudio();        break;
            case 7:  setupamigarate();         break;
#ifdef AMIGA_BLITTER_C2P
            case 8:  setupamigablitter();      break;
#endif
            case 8 + AMIGA_BLT_ROW:  setupsetmusic();          break;
            case 9 + AMIGA_BLT_ROW:  setupsetsound();          break;
            case 10 + AMIGA_BLT_ROW: setupsetsoundchannels();  break;
            case 11 + AMIGA_BLT_ROW: setupsetmusicchannels();  break;
            case 12 + AMIGA_BLT_ROW: setupcheatmenu();         break;
            case 13 + AMIGA_BLT_ROW: setupsoundblockmenu();    break;
            case 14 + AMIGA_BLT_ROW: quit = 1;                 break;
            }
        }
    }
#else
    while(!quit) {
#ifdef HAVE_DESKTOP
        char errbuf[64] = {0};
        if ((sel = getselection(12,7 + (ingame ? -12 : 0),sel,16)) < 0)
#else
        if ((sel = getselection(12,7 + (ingame ? -12 : 0),sel,15)) < 0)
#endif
                quit=1;
            else {
                switch(sel) {
                    case 0:
                        setupinputdevices();
                        break;
                    case 1:
                        setupconfigureinput();
                        break;
                    case 2:
                        customresolution();
                        break;
                    case 3:
                        setupsetfullscreen();
                        break;
                    case 4:
                        setupsetfiltering();
                        break;
                    case 5:
                        setupsetstereo();
                        break;
                    case 6:
                        setupsetmusic();
                        break;
                    case 7:
                        setupsetsound();
                        break;
                    case 8:
                        setupsetsoundchannels();
                        break;
                    case 9:
                        setupsetmusicchannels();
                        break;
                    case 10:
                        setupcheatmenu();
                        break;
                    case 11:
                        setupsoundblockmenu();
                        break;
                    case 12:
                        setuptexturedepthmenu();
                        break;
                    case 13:
                        setupscalingmodemenu();
                        break;
                    case 14: ;
#ifdef HAVE_DESKTOP
                        errbuf[0] = 0;
                        createshortcut(errbuf, sizeof(errbuf) - 1);
                        if (!errbuf[0]) {
                            strcpy(errbuf, "Shortcuts created.");
                        }
                        // Ensure it's null terminated
                        errbuf[sizeof(errbuf) - 1] = 0;
                        int j = 0;
                        selectionmenu(1, okmenu, &j, errbuf);
                        break;
                    case 15:
#endif
                        quit=1;
                        break;
                }
            }
    }
#endif

    drawStackTopIndex--;
}

void set_window_resolution_override(int width, int height) {
    window_resolution_override = 1;
    resolution_override_width = width;
    resolution_override_height = height;
}

void set_virtual_resolution_override(float width, float height) {
    virtual_resolution_override = 1;
    virtual_resolution_override_width = width;
    virtual_resolution_override_height = height;
}

void configure(void) {
    window_in_focus = 1;

    screenwidth = window_width;
    screenheight = window_height;
    if (window_resolution_override) {
        screenwidth = resolution_override_width;
        screenheight = resolution_override_height;
    }
    fullscreen = fullscr;

    switch (filtering_selection) {
        case FILTER_ANISO:
            anisotropic = 1;
            fullfilter = GL_LINEAR_MIPMAP_LINEAR;
            partialfilter = GL_LINEAR;
            break;

        case FILTER_TRILINEAR:
            anisotropic = 0;
            fullfilter = GL_LINEAR_MIPMAP_LINEAR;
            partialfilter = GL_LINEAR;
            break;

        case FILTER_NEAREST:
            anisotropic = 0;
            fullfilter = GL_NEAREST;
            partialfilter = GL_NEAREST;
            break;

        case FILTER_ANISO_NEAREST:
            anisotropic = 1;
            fullfilter = GL_LINEAR_MIPMAP_LINEAR;
            partialfilter = GL_NEAREST;
            break;

        case FILTER_TRILINEAR_NEAREST:
            anisotropic = 0;
            fullfilter = GL_LINEAR_MIPMAP_LINEAR;
            partialfilter = GL_NEAREST;
            break;
    }

    speechstatus = sound?2:0;
    switch(music) {
        case 3:
#ifdef PLATFORM_AMIGA
            musicsource = MUSIC_SOURCE_MOD;
#else
            musicsource = MUSIC_SOURCE_MIDI;
#endif
            break;
        case 2:
            musicsource = MUSIC_SOURCE_ADLIB_RANDOM;
            break;
        case 1:
            musicsource = MUSIC_SOURCE_ADLIB;
            break;
        default:
            musicsource = MUSIC_SOURCE_NONE;
            break;
    }
    moustat = ((3-inputdevice)&1);
    joyenable = inputdevice & 2 ? 1 : 0;

    cheatenable=cheat;
    if (channel||musicchannel)
        channels=2;
    else
        channels=1;

    soundpan=channel;
    musicpan=musicchannel;

    soundblocksize=/* channels* */
        ((musicsource == MUSIC_SOURCE_ADLIB || musicsource == MUSIC_SOURCE_ADLIB_RANDOM) ? SOUNDBLOCKSIZE44KHZ : SOUNDBLOCKSIZE11KHZ);
    if (soundblock>0) {
        soundblocksize>>=4;
        soundblocksize<<=soundblock;
    }
    soundtimer=0;
    switch(texturedepth) {
        case 1:
            colourformat=GL_RGBA8;
            break;
        case 2:
            colourformat=GL_RGBA4;
            break;
        default:
            colourformat=GL_RGBA;
    }
}

void configure_screen_size(void) {
    int div1,div2;
    aspw=1.0;
    asph=1.0;

#ifdef PLATFORM_AMIGA
    /* The view's size and shape come from the screen mode the player chose,
       which the display module works out when it opens the screen. */
    amiga_apply_view();
    if (virtual_resolution_override) {
        virtualscreenwidth = virtual_resolution_override_width;
        virtualscreenheight = virtual_resolution_override_height;
    }
    return;
#endif

    switch(scaling) {
        case 1:
        case 3:
            div1=screenwidth/320;
            div2=screenheight/200;

            if (div2<div1) div1=div2;
            if (div1<1) {
                fprintf(stderr,
                        "Warning: resolution must be 320x200 or more"
                        " for integer scaling.\n");
                virtualscreenwidth=360;
                virtualscreenheight=240;
            } else {
                virtualscreenwidth=screenwidth/div1;
                virtualscreenheight=screenheight/div1;
            }
            if (scaling==3) {
                if (screenwidth*3>screenheight*4)
                    aspw=((((double)screenwidth*3.0))/(((double)screenheight)*4.0));
                else
                    asph=((((double)screenheight)*4.0))/(((double)screenwidth*3.0));
    	    }
            break;
        case 0:
            virtualscreenwidth=360;
            virtualscreenheight=240;
            break;
        default:
            if (screenwidth*3>screenheight*4) {
                aspw=((((double)screenwidth*3.0))/(((double)screenheight)*4.0));
                virtualscreenwidth=360.0*aspw;
                virtualscreenheight=240;
    	    } else {
                asph=((((double)screenheight)*4.0))/(((double)screenwidth*3.0));
                virtualscreenwidth=360;
                virtualscreenheight=240.0*asph;
    	    }
    }

    if (virtual_resolution_override) {
        virtualscreenwidth = virtual_resolution_override_width;
        virtualscreenheight = virtual_resolution_override_height;
    }
}

void load_default_settings(void) {
    int i;
    channels=2; musicvolume=64; soundvolume=64; gammalevel=1.0; stereo=0;
    i=0;

    mouseverticalmovement = 0;

#ifdef WIN32
    fullscr = 0;
#endif

#ifdef PLATFORM_AMIGA
    soundblock = 6;   /* 46.4 ms */
    music = 3;        /* MOD sampled music */
    inputdevice = 3;  /* Keyboard + mouse + joystick */
#endif

    for(i=0;i<ACTION_LAST;i++) {
        action_key[i] = action_key_default[i];
        action_joystick[i] = action_joystick_default[i];
        action_controller[i] = action_controller_default[i];
    }

    if (lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ||
        lab3dversion == WALKEN) {
        action_key[ACTION_OLD_LOAD]=PLK_l;
        action_key[ACTION_OLD_SAVE]=PLK_s;
    }
}

typedef struct {
    FILE* input;
    char buf[256];
} loadsettings_data;

typedef struct _setting_t {
    const char* name;
    int(*load)(const char* key, char* val, struct _setting_t* set);
    int(*save)(const char* key, FILE* f, struct _setting_t* set);
    void *p1, *p2;
    int i1, i2;
} setting_t;

typedef struct {
    const char* name;
    setting_t* settings;
} setting_section_t;

static int _parse_int(const char *svalue, int* p) {
    char* endptr;
    long val;
    val = strtol(svalue, &endptr, 0);
    if (*svalue == 0 || *endptr != 0) {
        return 1;
    }
    *p = val;
    return 0;
}

static int _load_int(const char* key, char* svalue, setting_t* set) {
    return _parse_int(svalue, (int*)set->p1);
}

static int _save_int(const char* key, FILE* f, setting_t* set) {
    fprintf(f, "%s = %d\n", key, *((int*)set->p1));
    return 0;
}

static int _load_float(const char* key, char* svalue, setting_t* set) {
    char* endptr;
    double val;
    val = strtod(svalue, &endptr);
    if (*svalue == 0 || *endptr != 0) {
        return 1;
    }
    *((double*)set->p1) = val;
    return 0;
}

static int _save_float(const char* key, FILE* f, setting_t* set) {
    fprintf(f, "%s = %f\n", key, *((double*)set->p1));
    return 0;
}

// static int _load_enum(const char* key, char* svalue, setting_t* set) {
//     int val = get_enum(svalue, (enumpair*)set->p2);
//     if (val == -1) {
//         return _parse_int(svalue, (int*)set->p1);
//     }
//     *((int*)set->p1) = val;
//     return 0;
// }

// static int _save_enum(const char* key, FILE* f, setting_t* set) {
//     enumpair* cur = (enumpair*)set->p2;
//     while (cur->name) {
//         if (cur->value == *((int*)set->p1)) {
//             fprintf(f, "%s = %s\n", key, cur->name);
//             return 0;
//         }
//         cur++;
//     }
//     return _save_int(key, f, set);
// }

static int _string_or_int(char* val, char** strval, int* ival) {
    char *end = val + strlen(val) - 1;
    if (end > val && *val == '"' && *end == '"') {
        *end-- = 0;
        *strval = val + 1;
        return 1;
    } else if (_parse_int(val, ival) == 0) {
        return 2;
    }
    return 0;
}

static int _load_key(const char* key, char* val, setting_t* set) {
    char *strval;
    int keycode;
    int action = set->i1;
    switch (_string_or_int(val, &strval, &keycode)) {
        case 0:
            return 1;
        case 1:
            keycode = PL_GetKeyFromName(strval);
            if (keycode == PLK_UNKNOWN) keycode = -1;
            break;
        case 2:
            break;
    }
    action_key[action] = keycode;
    return 0;
}

static int _save_key(const char* key, FILE* f, setting_t* set) {
    int action = set->i1;
    int keycode = action_key[action];
    const char *txt;
    if (keycode == -1) {
        txt = "";
    } else {
        txt = PL_GetKeyName(keycode);
        if (!*txt) {
            fprintf(f, "%s = %d\n", key, keycode);
            return 0;
        }
    }
    fprintf(f, "%s = \"%s\"\n", key, txt);
    return 0;
}

static int _load_joyaction(const char* key, char* val, setting_t* set) {
    char *strval;
    int flags = 0, which = 0, aval = ACTION_UNBOUND;
    int action = set->i1;
    int controller = set->i2;
    switch (_string_or_int(val, &strval, &which)) {
        case 0:
            return 1;
        case 1:
            if (*strval) {
                if (toupper(strval[0]) == 'A') {
                    if (strval[1] == '+') {
                        flags = JOY_FLAG_AXIS;
                    } else if (strval[1] == '-') {
                        flags = JOY_FLAG_AXIS | JOY_FLAG_NEG;
                    }
                }
                if (flags) {
                    which = PL_CONTROLLER_AXIS_INVALID;
                    if (controller)
                        which = PL_ControllerAxisFromName(strval + 2);
                    if (which == PL_CONTROLLER_AXIS_INVALID)
                        if (_parse_int(strval + 2, &which) != 0)
                            return 1;
                } else {
                    which = PL_CONTROLLER_BUTTON_INVALID;
                    if (controller)
                        which = PL_ControllerButtonFromName(strval);
                    if (which == PL_CONTROLLER_BUTTON_INVALID)
                        if (_parse_int(strval, &which) != 0)
                            return 1;
                }
                if (which & ~JOY_MASK)
                    return 1;

                aval = flags | which;
            }

            break;
        case 2:
            break;
    }
    if (controller) {
        action_controller[action] = aval;
    } else {
        action_joystick[action] = aval;
    }
    return 0;
}

static int _save_joyaction(const char* key, FILE* f, setting_t* set) {
    int action = set->i1;
    int controller = set->i2;
    int val, which;
    const char *txt = NULL;
    char txtbuf[32];

    val = controller ? action_controller[action] : action_joystick[action];
    which = val & JOY_MASK;

    if (val == ACTION_UNBOUND) {
        strcpy(txtbuf, "\"\"");
    } else {
        if (val & JOY_FLAG_AXIS) {
            char neg = val & JOY_FLAG_NEG ? '-' : '+';
            if (controller) {
                txt = PL_ControllerAxisName(which);
                if (txt && *txt) {
                    snprintf(txtbuf, 32, "\"A%c%s\"", neg, txt);
                }
            }
            if (!txt || !*txt) {
                snprintf(txtbuf, 32, "\"A%c%d\"", neg, which);
            }
        } else {
            if (controller) {
                txt = PL_ControllerButtonName(which);
                if (txt && *txt) {
                    snprintf(txtbuf, 32, "\"%s\"", txt);
                }
            }
            if (!txt || !*txt) {
                snprintf(txtbuf, 32, "\"%d\"", which);
            }
        }
    }
    makeupper(txtbuf);
    fprintf(f, "%s = %s\n", key, txtbuf);
    return 0;
}


// static int _save_blankline(const char* key, FILE* f, setting_t* set) {
//     fprintf(f, "\n");
//     return 0;
// }

#define INTSETTING(name, gvar) { #name, _load_int, _save_int, &gvar }
#define XINTSETTING(name, gvar) { #name, _load_int, NULL, &gvar }
#define FLOATSETTING(name, gvar) { #name, _load_float, _save_float, &gvar }
#define ENUMSETTING(name, values, gvar) { #name, _load_enum, _save_enum, &gvar, values }

#ifdef PLATFORM_AMIGA
/* Screen mode chosen through the ASL requester at startup. */
extern int amiga_cfg_modeid_i;
extern int amiga_cfg_width, amiga_cfg_height, amiga_cfg_depth;
extern int amiga_cfg_render, amiga_cfg_askmode, amiga_cfg_audio;
void amiga_settings_loaded(void);
void amiga_settings_saving(void);

static int amiga_cfg_oldscale;
#ifndef AMIGA_BLITTER_C2P
static int amiga_cfg_blitter_kept = AMIGA_BLITTER_AUTO_VALUE;
#endif

static setting_t amiga_settings[] = {
    INTSETTING(modeid, amiga_cfg_modeid_i),
    INTSETTING(width, amiga_cfg_width),
    INTSETTING(height, amiga_cfg_height),
    INTSETTING(depth, amiga_cfg_depth),
    INTSETTING(render, amiga_cfg_render),
    INTSETTING(viewsize, amiga_cfg_viewsize),
    /* The old pixel doubling setting, read and dropped so an existing
       settings.ini does not warn about it. */
    XINTSETTING(scale, amiga_cfg_oldscale),
    INTSETTING(askmode, amiga_cfg_askmode),
    INTSETTING(audio, amiga_cfg_audio),
    INTSETTING(rate, amiga_cfg_rate),
#ifdef AMIGA_BLITTER_C2P
    INTSETTING(blitter, amiga_cfg_blitter),
#else
    /* Only the plain 020 build uses it, but the builds share settings.ini,
       so keep the line as it was rather than warn about it or drop it. */
    INTSETTING(blitter, amiga_cfg_blitter_kept),
#endif
    { NULL }
};
#endif

static setting_t video_settings[] = {
    INTSETTING(fullscreen, fullscr),
    INTSETTING(width, window_width),
    INTSETTING(height, window_height),
    INTSETTING(filtering, filtering_selection),
    INTSETTING(scaling, scaling),
    FLOATSETTING(brightness, gammalevel),
    INTSETTING(texturedepth, texturedepth),
    INTSETTING(stereo, stereo),
    { NULL }
};

static setting_t sound_settings[] = {
    INTSETTING(enable, sound),
    INTSETTING(volume, soundvolume),
    INTSETTING(stereo, channel),
    INTSETTING(buffer, soundblock),
    { NULL }
};

static setting_t music_settings[] = {
    INTSETTING(enable, music),
    INTSETTING(volume, musicvolume),
    INTSETTING(stereo, musicchannel),
    { NULL }
};

static setting_t input_settings[] = {
    INTSETTING(inputdevice, inputdevice),
    INTSETTING(cheatkeymode, cheat),
    INTSETTING(mouseverticalmovement, mouseverticalmovement),
    { NULL }
};

static setting_t key_settings[ACTION_LAST+1];
static setting_t joystick_settings[ACTION_LAST+1];
static setting_t controller_settings[ACTION_LAST+1];

static setting_section_t sections[] = {
    { "Video", video_settings },
#ifdef PLATFORM_AMIGA
    { "Amiga", amiga_settings },
#endif
    { "Sound", sound_settings },
    { "Music", music_settings },
    { "Input", input_settings },
    { "Keyboard", key_settings },
    { "Joystick", joystick_settings },
    { "Controller", controller_settings },
    { NULL }
};

void loadsettings(void) {
    FILE* input;
    int newformat = 0;
    char buf[256];
    char *key, *val;
    int curline = 0;

    input = fileio_fopen("settings.ini", "r", FIO_USER | FIO_ASSET | FIO_GLOBAL);

    setting_section_t* cursection = NULL;
    setting_t* cursetting = NULL;

    load_default_settings();

#ifdef __SWITCH__
    if (input == NULL) {
        input = fopen("romfs:/settings_switch.ini", "r");
    }
#endif

    if (input == NULL) {
        return;
    }

    if (!key_settings[0].name) {
        int i;
        for (i = 0; i < ACTION_LAST; i++) {
            key_settings[i].name = joystick_settings[i].name =
                controller_settings[i].name = action_enum_names[i];
            key_settings[i].i1 = joystick_settings[i].i1 =
                controller_settings[i].i1 = i;
            key_settings[i].load = _load_key;
            key_settings[i].save = _save_key;
            joystick_settings[i].load = _load_joyaction;
            joystick_settings[i].save = _save_joyaction;
            controller_settings[i].load = _load_joyaction;
            controller_settings[i].save = _save_joyaction;
            controller_settings[i].i2 = 1;
        }
    }
    while (read_ini(input, buf, sizeof(buf), &key, &val, &curline)) {
        if (!val) {
            newformat = 1;
            cursection = sections;
            while (1) {
                if (!cursection->name) {
                    fprintf(stderr, "%s:%d: Invalid config section: %s\n", "settings.ini", curline, key);
                    cursection = NULL;
                    break;
                }
                if (strcasecmp(key, cursection->name) == 0)
                    break;
                cursection++;
            }
        } else {
            if (!cursection) {
                fprintf(stderr, "%s:%d: Config value outside of section: %s\n", "settings.ini", curline, key);
                continue;
            }
            cursetting = cursection->settings;
            while (1) {
                if (!cursetting->name) {
                    fprintf(stderr, "%s:%d: Unknown config setting in section %s: %s\n", "settings.ini", curline, cursection->name, key);
                    break;
                }
                if (strcasecmp(key, cursetting->name) == 0) {
                    int rv = cursetting->load(key, val, cursetting);
                    if (rv != 0) {
                        fprintf(stderr, "%s:%d: Invalid value for %s: %s\n", "settings.ini", curline, cursetting->name, val);
                    }
                    break;
                }
                cursetting++;
            }
        }
    }
    if (!newformat) {
        setup();
    }
    fclose(input);

#ifdef PLATFORM_AMIGA
    amiga_settings_loaded();
#endif
}

void savesettings(void) {
    FILE *output = fileio_fopen("settings.ini", "w", FIO_USER | FIO_GLOBAL);

    setting_section_t* cursection = sections;
    setting_t* cursetting = NULL;

    if (output == NULL) return;

#ifdef PLATFORM_AMIGA
    amiga_settings_saving();
#endif

    for (cursection = sections; cursection->name; cursection++) {
        fprintf(output, "[%s]\n", cursection->name);
        for (cursetting = cursection->settings; cursetting->name; cursetting++) {
            if (cursetting->save) {
                cursetting->save(cursetting->name, output, cursetting);
            }
        }
        fprintf(output, "\n");
    }

    fclose(output);
}

void setup(void)
{
    initgameversion(KENS_LABYRINTH_2_1);

    introskip = 1;

    override_fullscreen = 0;

    inittablesandsettings();

    initvideo();
    initaudio();
    initmemory();
    initgraphics(0, 0);

    setupmenu(0);
    savesettings();
    PL_Shutdown();
}
