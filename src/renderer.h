// Support only the fixed, unmodified Japanese IaMP 1.11 game image.
// Both translation launchers ultimately run this same game.
static bool supported_game(void)
{
    static const BYTE expected[]={
        0xbd,0x44,0x1e,0x99,0x07,0x54,0x36,0xe8,0xdc,0xad,0x26,0xf8,0x6f,0xfc,0xf5,0xe6,
        0xaa,0xc4,0xf5,0x8b,0x0e,0xd3,0xee,0x74,0x42,0xe4,0xcb,0x39,0xd8,0xe2,0x2c,0x98
    };
    WCHAR path[1024];
    DWORD n=GetModuleFileNameW(NULL,path,1024);
    if (!n || n>=1024 || GetModuleHandleW(NULL)!=(HMODULE)0x400000 ||
        GetModuleHandleW(L"iamp_debug.dll")) return false; // legacy debug launcher
    WCHAR *leaf=wcsrchr(path,L'\\');
    if (!leaf || lstrcmpiW(leaf+1,L"th075.exe")) return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return false;
    HCRYPTPROV provider=0;
    HCRYPTHASH hash=0;
    BYTE block[16384], digest[32];
    DWORD bytes=sizeof(digest);
    bool ok=GetFileSize(file,NULL)==2576384 &&
        CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
        CryptCreateHash(provider,CALG_SHA_256,0,0,&hash);
    while (ok) {
        ok=ReadFile(file,block,sizeof(block),&n,NULL);
        if (!ok || !n) break;
        ok=CryptHashData(hash,block,n,0);
    }
    ok=ok && CryptGetHashParam(hash,HP_HASHVAL,digest,&bytes,0) &&
        bytes==sizeof(expected) && !memcmp(digest,expected,bytes);
    if (hash) CryptDestroyHash(hash);
    if (provider) CryptReleaseContext(provider,0);
    CloseHandle(file);
    return ok;
}

static void install_scenes(void)
{
    // All three method slots are in one read-only data page. No executable
    // instructions, system configuration, or files of the game are changed.
    SceneDraw *title=(SceneDraw *)0x658310, *draw=(SceneDraw *)0x65833c;
    SceneTick *battle=(SceneTick *)0x658338;
    if (*title!=(SceneDraw)0x43a7a0 || *battle!=(SceneTick)0x43b1b0 ||
        *draw!=(SceneDraw)0x43d9d0 || memcmp((void *)0x6579a8,"score.dat",10) ||
        memcmp((void *)0x6579b4,"score.dat",10)) return;
    read_options();
    if (ready && !accessible()) { ready=false; fault=2; }
    DWORD old;
    if (!VirtualProtect(title,0x30,PAGE_READWRITE,&old)) return;
    if (select_save()) {
        *title=title_draw;
        *battle=battle_tick;
        *draw=battle_draw;
    }
    VirtualProtect(title,0x30,old,&old);
}

// IaMP requests the Direct3D 8 device factory with SDK version 220. The OS
// runtime continues to provide the complete renderer and its device lifetime.
IDirect3D8 *WINAPI IaMP_Create8(UINT sdk)
{
    typedef IDirect3D8 *(WINAPI *Factory)(UINT);
    static Factory create;
    if (!create) {
        WCHAR system[MAX_PATH];
        UINT length=GetSystemDirectoryW(system,MAX_PATH);
        if (!length || length>=MAX_PATH-11) return NULL;
        lstrcatW(system,L"\\d3d8.dll");
        HMODULE graphics=LoadLibraryW(system);
        if (!graphics) return NULL;
        create=(Factory)GetProcAddress(graphics,"Direct3DCreate8");
        if (!create || create==IaMP_Create8) { create=NULL; return NULL; }
        if (sdk==220 && supported_game()) install_scenes();
    }
    return create(sdk);
}
