// IaMP 1.11 local Direct3D 8 overlay. All scene work runs on the game thread.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <commctrl.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <d3d8.h>


#include <wincrypt.h>
typedef void (__thiscall *SceneDraw)(BYTE *);
typedef short (__thiscall *SceneTick)(BYTE *);
_Static_assert(sizeof(void *)==4,"IaMP is Win32");
#define FIELD(type,base,offset) (*(type *)((uintptr_t)(base)+(offset)))
#define HP(p) FIELD(int16_t,p,0x324)
#define RECOVER(p) FIELD(int16_t,p,0x326)
#define SPIRIT(p) FIELD(int16_t,p,0x3b0)
#define STOCK(p) FIELD(float,p,0x36c)
#define REPLAY (*(BYTE *)0x66c238)
enum { GOD, KO, MANA, CARDS, HEAL, WEAKEN, RESET, ROWS };
enum Language { ENGLISH, RUSSIAN, JAPANESE, LANGUAGE_COUNT };
static enum Language language, old_language;
static const char *const codes[LANGUAGE_COUNT]={"en","ru","ja"};
static bool opened, active, enabled[HEAL];
static unsigned cursor;
static BYTE *p1, *p2;
static int notice, ticks;
static int clicked=-1;
static bool draw_menu(void);
static void discard_menu(void);
static void connect_input(void);
static unsigned menu_keys(const BYTE *scans, unsigned count);

#include "setup.h"
#include "panel.h"
#include "input.h"

static void refill(void)
{
    if (!active) return;
    if (enabled[GOD]) HP(p1)=RECOVER(p1)=10000;
    if (enabled[MANA]) {
        SPIRIT(p1)=FIELD(int16_t,p1,0x3b2)=1000;
        FIELD(int16_t,p1,0x3b6)=0; // guard break countdown
    }
    if (enabled[CARDS]) STOCK(p1)=900.0f;
}

static void action(void)
{
    if (cursor<HEAL) enabled[cursor]=!enabled[cursor];
    else if (cursor==RESET) memset(enabled,0,sizeof(enabled));
    else if (!active) return;
    else if (cursor==HEAL) HP(p1)=RECOVER(p1)=10000;
    else HP(p2)=RECOVER(p2)=1;
    if (cursor>=HEAL) { notice=cursor; ticks=50; }
}


// The normal engine tick owns all round, replay, AI and native pause logic.
// In one-hit mode only, give P2 one point during resolution, after the HUD
// has been drawn. Never carry the temporary value into another round.
static int16_t saved_hp, saved_recovery;
static bool resolving;

static void __thiscall battle_draw(BYTE *world)
{
    ((SceneDraw)0x43d9d0)(world);
    if (!active || !enabled[KO] || world[0xa0] || world[0xa1] || HP(p2)<=1) return;
    saved_hp=HP(p2);
    saved_recovery=RECOVER(p2);
    HP(p2)=RECOVER(p2)=1;
    resolving=true;
}

static short __thiscall battle_tick(BYTE *world)
{
    static unsigned previous;
    static bool closing;
    const SceneTick engine=(SceneTick)0x43b1b0;
    active=false;
    if (!ready || REPLAY==2 || REPLAY==4 || world[0xa0] || world[0xa1] ||
        *(BYTE *)0x6714b4==6) {
        if (opened) discard_menu();
        opened=closing=false;
        previous=0;
        return engine(world);
    }
    p1=FIELD(BYTE *,world,0x44);
    p2=FIELD(BYTE *,world,0x48);
    if (!p1 || !p2) return engine(world);
    active=world[0x18]==1 && HP(p1)>0 && HP(p2)>0;
    ((void (__cdecl *)(void))0x403e50)(); // game's own DirectInput keyboard poll
    static const BYTE scans[]={88,1,200,208,203,205,28,44,87,156};
    enum { F12=1, ESC=2, UP=4, DOWN=8, LEFT=16, RIGHT=32, ENTER=64, Z=128, F11=256, NUMENTER=512 };
    unsigned held=menu_keys(scans,sizeof(scans));
    unsigned press=held & ~previous;
    previous=held;

    if (!(held&(ESC|ENTER|Z|NUMENTER))) closing=false;
    if (!opened && (press&F12)) {
        opened=true;
        ticks=0;
        discard_menu();
    } else if (opened && (press || clicked>=0)) {
        discard_menu();
        ticks=0;
        if (clicked>=0) {
            cursor=clicked;
            clicked=-1;
            action();
        } else if (press&(F12|ESC)) {
            opened=false;
            closing=(held&(ESC|ENTER|Z|NUMENTER))!=0;
        } else if (press&UP) cursor=(cursor+ROWS-1)%ROWS;
        else if (press&DOWN) cursor=(cursor+1)%ROWS;
        else if (press&(ENTER|Z|NUMENTER)) action();
        else if (cursor<HEAL && (press&(LEFT|RIGHT))) enabled[cursor]=(press&RIGHT)!=0;
    }
    refill();
    if (closing || (opened && !(active && (press&F11)))) {
        if (ticks && !--ticks) discard_menu();
        world[0xa0]=1; // skip camera movement while the panel is open
        ((SceneDraw)0x43d9d0)(world);
        world[0xa0]=0;
        if (opened && !draw_menu()) { discard_menu(); opened=false; }
        ((void (__cdecl *)(void))0x4028f0)();
        return 0;
    }
    short result=engine(world);
    if (resolving) {
        resolving=false;
        if (world[0x18]==1 && HP(p2)==1) {
            HP(p2)=saved_hp;
            RECOVER(p2)=saved_recovery;
        }
    }
    // A simultaneous hit can land on the last tick of a boss phase.
    // Refresh based on the phase at entry, before the next scene takes over.
    if (!result && active && HP(p1)>0) refill();
    return result;
}

#include "renderer.h"
