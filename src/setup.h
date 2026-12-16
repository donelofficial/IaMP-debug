// The score object reads once before the title, then saves even on exit.
// Neither of the two game filenames is usable until a profile is selected.
static bool ready, setting, chosen_main, live_main, old_main, draining;
static int row, fault;
static const WCHAR prefs[]=L"IaMP-debug.ini";

static void read_options(void)
{
    LANGID system_lang=PRIMARYLANGID(GetUserDefaultUILanguage());
    language=system_lang==LANG_JAPANESE ? JAPANESE :
             system_lang==LANG_RUSSIAN ? RUSSIAN : ENGLISH;
    HANDLE h=CreateFileW(prefs,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if (h==INVALID_HANDLE_VALUE) return;
    char data[128]={0};
    DWORD n=0;
    BOOL ok=ReadFile(h,data,sizeof(data)-1,&n,NULL);
    CloseHandle(h);
    if (!ok || n==sizeof(data)-1) return;
    char lang[8]={0}, profile[8]={0}, extra;
    if (sscanf(data,"[menu] language=%7[a-z] save=%7[a-z] %c",lang,profile,&extra)!=2 ||
        (strcmp(profile,"main") && strcmp(profile,"debug"))) return;
    int index=0;
    while (index<LANGUAGE_COUNT && strcmp(lang,codes[index])) ++index;
    if (index==LANGUAGE_COUNT) return;
    language=(enum Language)index;
    chosen_main=live_main=!strcmp(profile,"main");
    ready=true;
}

static bool persist(void)
{
    char bytes[96];
    DWORD size=snprintf(bytes,sizeof(bytes),"[menu]\r\nlanguage=%s\r\nsave=%s\r\n",
                        codes[language],chosen_main?"main":"debug"),written=0;
    WCHAR tmp[64];
    swprintf(tmp,64,L"IaMP-debug.ini.%lu.tmp",GetCurrentProcessId());
    HANDLE h=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (h==INVALID_HANDLE_VALUE) return false;
    bool ok=WriteFile(h,bytes,size,&written,NULL) && written==size && FlushFileBuffers(h);
    CloseHandle(h);
    if (ok && MoveFileExW(tmp,prefs,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp);
    return false;
}

static bool prepare_profile(void)
{
    if (live_main || GetFileAttributesW(L"debug.dat")!=INVALID_FILE_ATTRIBUTES) return true;
    if (GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
    if (GetFileAttributesW(L"score.dat")==INVALID_FILE_ATTRIBUTES)
        return GetLastError()==ERROR_FILE_NOT_FOUND;
    return CopyFileW(L"score.dat",L"debug.dat",TRUE)!=0;
}


static bool select_save(void)
{
    // These are the two fixed 10-byte string literals in IaMP 1.11 .rdata.
    // A '?' cannot be opened for reading or writing by the game's file API.
    const char *name=ready ? (live_main?"score.dat":"debug.dat") : "?????????";
    DWORD old;
    if (!VirtualProtect((void *)0x6579a8,22,PAGE_READWRITE,&old)) return false;
    memcpy((void *)0x6579a8,name,10);
    memcpy((void *)0x6579b4,name,10);
    VirtualProtect((void *)0x6579a8,22,old,&old);
    return true;
}

static bool accessible(void)
{
    if (!prepare_profile()) return false;
    HANDLE h=CreateFileW(live_main?L"score.dat":L"debug.dat",GENERIC_READ|GENERIC_WRITE,
                         0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (h==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
    CloseHandle(h);
    return true;
}

static void confirm_options(void)
{
    if (!ready) {
        live_main=chosen_main;
        if (!accessible()) { fault=2; return; }
    }
    if (!persist()) { fault=1; return; }
    if (!ready) {
        ready=true;
        if (!select_save()) { ready=false; fault=2; return; }
        // Run the game's own score reader just once after first selection.
        ((void (__thiscall *)(void *))0x416b10)((void *)0x6718f8);
    }
    setting=false;
    draining=true;
}

// The original title update calls this after input polling, before Present.
static void __thiscall title_draw(BYTE *title)
{
    ((SceneDraw)0x43a7a0)(title);
    connect_input();
    static unsigned previous;
    static const BYTE scans[]={88,1,200,208,203,205,28,44,59,156,17,31,30,32};
    enum { F12=1, ESC=2, UP=4|1024, DOWN=8|2048, LEFT=16|4096, RIGHT=32|8192, OK=64|128|256|512 };
    unsigned held=menu_keys(scans,sizeof(scans));
    unsigned press=held & ~previous;
    previous=held;
    // Let the logo fade in, without accepting a game mode behind the dialog.
    bool wait_for_title=!ready && title[0x21]<255;
    if (draining && !held) draining=false;
    if (!wait_for_title && !setting && !draining) {
        if (ready && !(press&F12)) return;
        old_language=language; old_main=chosen_main;
        row=0;
        setting=true;
        discard_menu();
    } else if (setting && (press || clicked>=0)) {
        discard_menu();
        fault=0;
        if (clicked>=0) {
            row=clicked;
            clicked=-1;
            press=(row==2)?OK:RIGHT;
        }
        if (ready && (press&(ESC|F12))) {
            language=old_language; chosen_main=old_main;
            setting=false; draining=true;
        } else if (press&UP) row=(row+2)%3;
        else if (press&DOWN) row=(row+1)%3;
        else if (press&(LEFT|RIGHT)) {
            if (row==0) {
                unsigned step=(press&RIGHT)?1:LANGUAGE_COUNT-1;
                language=(enum Language)((language+step)%LANGUAGE_COUNT);
            }
            if (row==1) chosen_main=!chosen_main;
        } else if (press&OK) {
            if (row<2) row++;
            else confirm_options();
        }
    }
    if (setting && !draw_menu()) discard_menu();

    // Suppress title actions for this frame only, including both controllers.
    for (int pad=0;pad<2;pad++) {
        int *buttons=(int *)(0x67166c+pad*0x48);
        if (buttons[0]==1) buttons[0]=2;
        if (buttons[1]==1) buttons[1]=2;
    }
    FIELD(DWORD,title,0x10)=timeGetTime();
    FIELD(DWORD,title,0x0c)=0;
    FIELD(DWORD,title,0x18)=0;
    FIELD(DWORD,title,0x1c)=0;
}
