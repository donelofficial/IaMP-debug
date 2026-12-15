// Preserve short menu taps that fit entirely between two DirectInput polls.
// Only the game's own focused window receives these messages. Game controls
// outside the debug panel are left entirely to the original input routine.
static HWND game_window;
static DWORD tap_time;
static BYTE tap;

static LRESULT CALLBACK menu_message(HWND window,UINT msg,WPARAM key,LPARAM data,
                                     UINT_PTR id,DWORD_PTR context)
{
    if (msg==WM_NCDESTROY) {
        RemoveWindowSubclass(window,menu_message,id);
        game_window=NULL;
        tap=0;
    } else if (msg==WM_KILLFOCUS) { tap=0; clicked=-1; }
    else if (msg==WM_LBUTTONDOWN && (setting || opened)) {
        RECT area;
        if (GetClientRect(window,&area) && area.right>0 && area.bottom>0) {
            int x=MulDiv((short)LOWORD(data),640,area.right)-100;
            int y=MulDiv((short)HIWORD(data),480,area.bottom)-47;
            if (x>=14 && x<W-14) {
                if (setting) {
                    if (y>=86 && y<132) clicked=0;
                    if (y>=138 && y<184) clicked=1;
                    if (y>=288 && y<328) clicked=2;
                } else for (int i=0;i<ROWS;i++) {
                    int top=89+32*i+(i>=HEAL?8:0);
                    if (y>=top && y<top+32) clicked=i;
                }
            }
        }
    }
    else if (msg==WM_KEYDOWN && !(data&(1u<<30)) &&
             (key==VK_F12 || setting || opened)) {
        switch (key) {
        case VK_F12: tap=88; break;
        case VK_F11: tap=87; break;
        case VK_ESCAPE: tap=1; break;
        case VK_RETURN: tap=28; break;
        case VK_F1: tap=59; break;
        case VK_UP: tap=200; break;
        case VK_DOWN: tap=208; break;
        case VK_LEFT: tap=203; break;
        case VK_RIGHT: tap=205; break;
        case 'W': tap=17; break;
        case 'A': tap=30; break;
        case 'S': tap=31; break;
        case 'D': tap=32; break;
        case 'Z': tap=44; break;
        default: return DefSubclassProc(window,msg,key,data);
        }
        tap_time=GetTickCount();
    }
    return DefSubclassProc(window,msg,key,data);
}

static void connect_input(void)
{
    HWND hwnd=*(HWND *)0x671608;
    if (!game_window && hwnd && GetWindowThreadProcessId(hwnd,NULL)==GetCurrentThreadId() &&
        SetWindowSubclass(hwnd,menu_message,75,0)) game_window=hwnd;
}

static unsigned menu_keys(const BYTE *scans,unsigned count)
{
    const BYTE *keys=(void *)0x671240;
    unsigned held=0;
    BYTE pressed=(GetTickCount()-tap_time<120)?tap:0;
    tap=0;
    for (unsigned i=0;i<count;i++)
        if ((keys[scans[i]]&128) || pressed==scans[i]) held|=1u<<i;
    return held;
}
