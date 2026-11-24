#include "lab3d.h"

typedef void (*text_drawfunc)(int xbase, int ybase);

static void draw_gamelaunchermenu(void) {
    inlauncher = 1;

    int n = 18;
    drawmenu(360,240,menu);

    n = 18;
    sprintf(textbuf,"LAB3D/SDL v%d.%d.%d game launcher menu", LAB3D_VERSION_MAJOR, LAB3D_VERSION_MINOR, LAB3D_VERSION_PATCH);
    textprint(40,16,126);

    strcpy(textbuf,"Ken's Labyrinth 2.1 (Full)");
    n += 12; textprint(51,n,34);
    strcpy(textbuf,"Ken's Labyrinth 2.0 (Shareware)");
    n += 12; textprint(51,n,34);
    strcpy(textbuf,"Ken's Labyrinth 1.1 (Full)");
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Ken's Labyrinth 1.0 (Shareware)");
    n += 12; textprint(51,n,64);
    strcpy(textbuf,"Walken (1992 Pre-release)");
    n += 12; textprint(51,n,48);
    strcpy(textbuf,"What's New");
    n += 12; textprint(51,n,79);
    strcpy(textbuf,"Setup");
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"About");
    n += 12; textprint(51,n,96);
    strcpy(textbuf,"Exit");
    n += 12; textprint(51,n,96);

    n = 220;

    strcpy(textbuf,"Use cursor keys / left stick to select.");
    textprint(31,n,lab3dversion == KENS_LABYRINTH_1_0 || lab3dversion == KENS_LABYRINTH_1_1 ? 32 : 34);

    finalisemenu();
}

#define DTEXTC(color, str) strcpy(textbuf, str); textprint(xbase, ybase, color); ybase += 10
#define DTEXT(str) DTEXTC(96, str)

void whatsnew440(int xbase, int ybase) {
    DTEXTC(80, "Version 4.4.0 Release");
    DTEXT("Added Walken, the 1992 pre-release");
    DTEXT("of Ken's Labyrinth.");

    ybase += 10;

    DTEXT("It has no doors, strafing or spinning");
    DTEXT("sprites yet, and only one weapon.");

    ybase += 10;

    DTEXT("Hold both Shift keys to cheat.");

}

void whatsnew430(int xbase, int ybase) {
    DTEXTC(80, "Version 4.3.0 Release");
    DTEXT("Ported to the Commodore Amiga");

}

void whatsnew421(int xbase, int ybase) {
    DTEXTC(80, "Version 4.2.1 Release");
    DTEXT("Added support for Linux installation");
    DTEXT("via 'make install'");

    ybase += 10;

    DTEXT("Make now also produces a .deb file");
}

void whatsnew420(int xbase, int ybase) {
    DTEXTC(80, "Version 4.2.0 Release");
    DTEXT("Added support for ARM64 based");
    DTEXT("systems for Windows");

    ybase += 10;

    DTEXT("Fix crash when enabling sound if the");
    DTEXT("game was started without sound");
    ybase += 10;

    DTEXT("macOS version bundled with all the");
    DTEXT("required libraries and codesigned");

}

void whatsnew418(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.8 Release");
    DTEXT("Fix MIDI music (Windows and Linux).");

}

void whatsnew417(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.7 Release");
    DTEXT("Update to latest SDL2 for Windows.");

    ybase += 10;

    DTEXT("Ensure the display size setting reads");
    DTEXT("the correct value.");

}

void whatsnew416(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.6 Release");
    DTEXT("Fix crash starting up Ken's Labyrinth");
    DTEXT("1.x.");

    ybase += 10;

    DTEXT("Joycon controls work again in the");
    DTEXT("latest Switch firmware.");

    ybase += 10;

    DTEXT("Vertical mouse movement can be");
    DTEXT("switched off for Ken's Labyrinth 1.x.");

    ybase += 10;

    DTEXT("macOS version now saves settings.");
}

void whatsnew415(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.5 Release");
    DTEXT("Fix the broken input configuration");
    DTEXT("menu.");

    ybase += 10;

    DTEXT("New setting for enabling/disabling");
    DTEXT("vertical movement with the mouse.");
    DTEXT("Disabled by default.");

}

void whatsnew414(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.4 Release");
    DTEXT("Update SDL.");

    ybase += 10;

    DTEXT("Fix crash on Windows.");
}

void whatsnew413(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.3 Release");
    DTEXT("New port for Apple Silicon and Intel");
    DTEXT("machines running macOS.");

    ybase += 8;

    DTEXT("Nintendo Switch version built with");
    DTEXT("the latest devkitPro.");

    ybase += 10;

    DTEXT("Compiles for ARM based Linux.");
}

void whatsnew412(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.2 Release");
    DTEXT("Memory errors fixed");

    ybase += 8;

    DTEXT("A bug in the Ken's Labyrinth 1.x");
    DTEXT("welcome screen that appears before");
    DTEXT("every stage caused an access violation");
    DTEXT("which depending on which platform and");
    DTEXT("build you're running could cause it");
    DTEXT("to crash.");
}

void whatsnew412_p2(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.2 Release");
    DTEXT("This version also now uses double");
    DTEXT("buffering everywhere instead of");
    DTEXT("single buffering since this is no");
    DTEXT("longer supported on modern GPUs.");
    DTEXT("Nvidia cards will no longer flicker");
    DTEXT("during the intro.");
}

void whatsnew411(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.1 Release");
    DTEXT("Critical fix for Switch");

    ybase += 8;

    DTEXT("Versions above 4.0.0 were untested");
    DTEXT("on the Nintendo Switch and it crashes");
    DTEXT("immediately after the game launches.");
    DTEXT("Now it will correctly use a 64 bit");
    DTEXT("integer pointer instead of a 32 bit");
    DTEXT("one.");
    DTEXT("Sorry about that!");

}

void whatsnew410(int xbase, int ybase) {
    DTEXTC(80, "Version 4.1.0 Release");
    DTEXT("New port for macOS!");

    ybase += 8;

    DTEXT("For the first time LAB3D/SDL");
    DTEXT("has been ported to macOS.");
    DTEXT("It is currently only available");
    DTEXT("as an external download. Perhaps");
    DTEXT("it will appear in the App Store");
    DTEXT("later on if certain hurdles can be");
    DTEXT("overcome including Xcode distribution");
    DTEXT("issues and Apple reviewers.");
}

void whatsnew401(int xbase, int ybase) {
    DTEXTC(80, "Version 4.0.1 Release");
    DTEXT("New enhanced multiplatform building!");

    ybase += 8;

    DTEXT("This new version has incorporated");
    DTEXT("a modern build system generator called");
    DTEXT("CMake. This makes it easy to compile");
    DTEXT("for both Windows using Visual Studio");
    DTEXT("& Linux. For the first time LAB3D/SDL");
    DTEXT("is available to 64-bit Windows and");
    DTEXT("includes the latest version of SDL");
    DTEXT("which includes a bugfix for multi");
    DTEXT("monitor setups. This paves the way for");
    DTEXT("a macOS version in the future...");

}

void whatsnew400(int xbase, int ybase) {
    DTEXTC(80, "Version 4.0.0 Release");
    DTEXT("A brand new version has been released!");

    ybase += 8;

    DTEXT("This is a major release and includes");
    DTEXT("a launcher to run any version of the");
    DTEXT("game and 3D stereoscopic mode put");
    DTEXT("into the setup menu. Stereo mode on");
    DTEXT("Nintendo Switch only currently works");
    DTEXT("in docked mode. When playing Ken 1.0");
    DTEXT("or 1.1 on Switch, load/save your game");
    DTEXT("by using -/+. The 4 save slots are");
    DTEXT("L,R,ZL and ZR.");

}

void whatsnewkenslabyrinth2(int xbase, int ybase) {
    DTEXTC(80, "Ken's Labyrinth II in development");
    DTEXT("Incoming sequel to Ken's Labyrinth!");

    ybase += 8;

    DTEXT("After all these decades we will get");
    DTEXT("to see a brand new installment to");
    DTEXT("Ken's Labyrinth. Led by Ian M. Burton,");
    DTEXT("he and his team are working hard to");
    DTEXT("bring this project to life.");

    ybase += 10;

    DTEXT("Support the project on Patreon:");
    DTEXTC(48, "www.patreon.com/user?u=17853987");

    ybase += 10;

    DTEXT("For updates on the project on Twitter:");
    DTEXTC(48, "twitter.com/kenslabyrinthii");
}

static text_drawfunc whatsnew_pages[] = {
    whatsnew440,
    whatsnew430,
    whatsnew421,
    whatsnew420,
    whatsnew418,
    whatsnew417,
    whatsnew416,
    whatsnew415,
    whatsnew414,
    whatsnew413,
    whatsnew412,
    whatsnew412_p2,
    whatsnew411,
    whatsnew410,
    whatsnew401,
    whatsnew400,
    whatsnewkenslabyrinth2,
    NULL
};

static int poll_menu_action() {
    if (repeatkeydef(ACTION_MENU_UP1) || repeatkeydef(ACTION_MENU_UP2)) {
        return ACTION_MENU_UP1;
    }

    if (repeatkeydef(ACTION_MENU_DOWN1) || repeatkeydef(ACTION_MENU_DOWN2)) {
        return ACTION_MENU_DOWN1;
    }

    if (repeatkeydef(ACTION_MENU_SELECT1) ||
        repeatkeydef(ACTION_MENU_SELECT2) ||
        repeatkeydef(ACTION_MENU_SELECT3)) {
        return ACTION_MENU_SELECT1;
    }

    if (repeatkeydef(ACTION_MENU_CANCEL)) {
        return ACTION_MENU_CANCEL;
    }

    return -1;
}

static void whatsnew() {
    int lastpage = -1;
    int page = 0;
    int npages = 0;
    int done = 0;

    while (whatsnew_pages[npages])
        npages++;

    clearkeydefstat(ACTION_MENU);
    clearkeydefstat(ACTION_MENU_CANCEL);
    clearkeydefstat(ACTION_MENU_SELECT1);
    clearkeydefstat(ACTION_MENU_SELECT2);
    clearkeydefstat(ACTION_MENU_SELECT3);
    clearkeydefstat(ACTION_MENU_UP1);
    clearkeydefstat(ACTION_MENU_UP2);
    clearkeydefstat(ACTION_MENU_DOWN1);
    clearkeydefstat(ACTION_MENU_DOWN2);

    while (!done) {
        if (page != lastpage) {
            drawmenu(320, 172 + 20, menu);

            whatsnew_pages[page](30, 36);

            sprintf(textbuf, "Page %2d/%d", page + 1, npages);
            textprint(30, 196, 34);

            finalisemenu();
            PL_SwapBuffers();

            lastpage = page;
        }

        PollInputs();

        switch (poll_menu_action()) {
            case ACTION_MENU_UP1:
                if (page > 0) {
                    page--;
                    ksayui(27);
                }
                break;

            case ACTION_MENU_DOWN1:
                if (whatsnew_pages[page + 1]) {
                    page++;
                    ksayui(27);
                }
                break;

            case ACTION_MENU_SELECT1:
                if (whatsnew_pages[page + 1]) {
                    page++;
                    ksayui(27);
                } else {
                    done = 1;
                }
                break;

            case ACTION_MENU_CANCEL:
                done = 1;
                break;
        }
        PL_Delay(10);
    }

    ksayui(27);
}


void gamelaunchermenu() {
    int done=0,sel=0;

    statusbaryoffset=250;
    musicoff();
    loadmusic("LABSNG22");
    musicon();

    draw_ptr[++drawStackTopIndex] = draw_gamelaunchermenu;

    while(!done) {
        if ((sel = getselection(12,7,sel,9)) < 0) {
            quitgame = 1;
            quit();
        } else {
            switch(sel) {
                case 0:
                    /* Version 2.1 */
                    lab3dversion = KENS_LABYRINTH_2_1;
                    done = 1;
                    break;
                case 1:
                    /* Version 2.0 */
                    lab3dversion = KENS_LABYRINTH_2_0;
                    done = 1;
                    break;
                case 2:
                    /* Version 1.1 */
                    lab3dversion = KENS_LABYRINTH_1_1;
                    done = 1;
                    break;
                case 3:
                    /* Version 1.0 */
                    lab3dversion = KENS_LABYRINTH_1_0;
                    done = 1;
                    break;
                case 4:
                    /* Walken */
                    lab3dversion = WALKEN;
                    done = 1;
                    break;
                case 5:
                    whatsnew();
                    break;
                case 6:
                    setupmenu(0);
                    savesettings();
                    break;
                case 7:
                    orderinfomenu();
                    break;
                case 8:
                    quitgame = 1;
                    quit();
                    break;
            }
        }
    }
}
