// GDI draws Unicode into an off-screen bitmap. Only the completed texture is
// sent to the game's Direct3D device, including in exclusive fullscreen.
#define TXT(en,rus,ja) (language==JAPANESE ? L##ja : language==RUSSIAN ? L##rus : L##en)
enum { W=440, H=386, TEX=512 };
#define GOLD RGB(255,215,146)
#define WHITE RGB(246,242,255)
#define DIM RGB(181,182,214)
#define MINT RGB(115,236,202)

static void box(HDC dc,int x,int y,int w,int h,COLORREF color)
{
    RECT r={x,y,x+w,y+h};
    SetDCBrushColor(dc,color);
    FillRect(dc,&r,GetStockObject(DC_BRUSH));
}

static HFONT font(int size,int weight)
{
    return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,
        language==JAPANESE ? SHIFTJIS_CHARSET : DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
        language==JAPANESE ? L"Yu Gothic UI" : L"Segoe UI");
}

static void label(HDC dc,HFONT face,int x,int y,int align,COLORREF color,const WCHAR *s)
{
    SelectObject(dc,face);
    SetTextAlign(dc,align|TA_TOP);
    SetTextColor(dc,color);
    TextOutW(dc,x,y,s,lstrlenW(s));
}

#include "welcome.h"

static void paint(HDC dc)
{
    if (setting) { welcome(dc); return; }
    const WCHAR *names[]={
        TXT("Invincibility","Бессмертие","無敵"),
        TXT("One-hit KO","Нокаут одним ударом","一撃でKO"),
        TXT("Infinite spirit","Бесконечный дух","霊力無限"),
        TXT("Max spell stock","Максимум спелл-карт","スペルカード最大"),
        TXT("Restore health","Восстановить здоровье","体力を全回復"),
        TXT("Set opponent to 1 HP","Оставить сопернику 1 HP","相手の体力を1にする"),
        TXT("Disable all cheats","Выключить все читы","すべてのチートを解除")
    };
    HFONT title=font(25,700), body=font(18,600), small=font(15,500);
    HGDIOBJ old=SelectObject(dc,small);
    SetBkMode(dc,TRANSPARENT);
    box(dc,0,0,W,H,RGB(14,13,31));
    box(dc,3,3,W-6,H-6,RGB(128,101,135));
    box(dc,4,4,W-8,H-8,RGB(27,25,51));
    box(dc,4,4,W-8,52,RGB(52,41,82));
    box(dc,4,4,W-8,2,GOLD);
    box(dc,22,22,5,17,GOLD);
    box(dc,31,22,5,17,GOLD);
    label(dc,title,49,12,TA_LEFT,WHITE,TXT("Battle debug","Отладка боя","対戦デバッグ"));
    label(dc,small,W-22,20,TA_RIGHT,GOLD,TXT("PAUSED","ПАУЗА","一時停止"));
    WCHAR status[48];
    swprintf(status,48,L"P1   %d HP",HP(p1));
    label(dc,small,26,62,TA_LEFT,MINT,status);
    swprintf(status,48,TXT("%d SP   ·   Cards %d","%d SP   ·   Карт %d","霊力 %d   /   カード %d枚"),
        SPIRIT(p1),(int)(STOCK(p1)/100));
    label(dc,small,W/2,62,TA_CENTER,DIM,status);
    swprintf(status,48,L"P2   %d HP",HP(p2));
    label(dc,small,W-26,62,TA_RIGHT,GOLD,status);
    for (unsigned i=0;i<ROWS;i++) {
        int y=89+32*i+(i>=HEAL?8:0);
        bool selected=i==cursor;
        bool locked=!active && (i==HEAL || i==WEAKEN);
        if (i==HEAL) box(dc,20,y-5,W-40,1,RGB(75,68,101));
        if (selected) {
            box(dc,13,y,W-26,32,RGB(78,61,110));
            box(dc,13,y,4,32,GOLD);
        }
        label(dc,body,27,y+3,TA_LEFT,locked?DIM:selected?GOLD:WHITE,names[i]);
        if (i<HEAL) {
            bool on=enabled[i];
            box(dc,W-91,y+5,64,23,on?RGB(26,79,80):RGB(44,42,70));
            label(dc,small,W-59,y+6,TA_CENTER,on?MINT:DIM,
                on?TXT("ON","ВКЛ","オン"):TXT("OFF","ВЫКЛ","オフ"));
        } else {
            bool done=ticks && notice==(int)i;
            label(dc,small,W-30,y+6,TA_RIGHT,done?MINT:DIM,
                locked?L"—":done?TXT("DONE","ГОТОВО","完了"):L"ENTER");
        }
    }
    box(dc,4,329,W-8,H-333,RGB(38,34,65));
    label(dc,small,W/2,333,TA_CENTER,WHITE,
        TXT("↑ ↓  Select      ← →  Off / On      Enter  Apply","↑ ↓  Выбор      ← →  Выкл / Вкл      Enter  ОК","↑ ↓  選択     ← →  切替     Enter  決定"));
    label(dc,small,W/2,355,TA_CENTER,GOLD,active?
        TXT("F11  Step one frame          F12 / Esc  Resume","F11  Шаг на кадр          F12 / Esc  Продолжить","F11  コマ送り        F12 / Esc  再開"):
        TXT("F12 / Esc  Resume","F12 / Esc  Продолжить","F12 / Esc  再開"));
    SelectObject(dc,old);
    DeleteObject(title); DeleteObject(body); DeleteObject(small);
}

static bool upload(IDirect3DTexture8 *tex)
{
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB};
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return false;
    BYTE *bits=NULL;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void **)&bits,NULL,0);
    if (!bmp) { DeleteDC(dc); return false; }
    HGDIOBJ old=SelectObject(dc,bmp);
    paint(dc);
    GdiFlush();
    D3DLOCKED_RECT lock;
    bool ok=SUCCEEDED(IDirect3DTexture8_LockRect(tex,0,&lock,NULL,0));
    if (ok) {
        for (int y=0;y<H;y++)
            memcpy((BYTE *)lock.pBits+y*lock.Pitch,bits+4*W*y,4*W);
        IDirect3DTexture8_UnlockRect(tex,0);
    }
    SelectObject(dc,old);
    DeleteObject(bmp);
    DeleteDC(dc);
    return ok;
}

// A frozen scene changes only on a menu command, a step, or notice timeout.
// Release the managed texture on resume, before the next possible mode switch.
static IDirect3DTexture8 *tex;
static void discard_menu(void)
{
    if (tex) IDirect3DTexture8_Release(tex);
    tex=NULL;
}

static bool draw_menu(void)
{
    IDirect3DDevice8 *dev=*(IDirect3DDevice8 **)0x671230;
    if (!dev) return false;
    DWORD state=0;
    bool ok=false;
    const struct { float x,y,z,rhw,u,v; } quad[]={
        {99.5f,46.5f,0,1,0,0}, {99.5f+W,46.5f,0,1,(float)W/TEX,0},
        {99.5f,46.5f+H,0,1,0,(float)H/TEX}, {99.5f+W,46.5f+H,0,1,(float)W/TEX,(float)H/TEX}
    };
    if (!tex) {
        if (FAILED(IDirect3DDevice8_CreateTexture(dev,TEX,TEX,1,0,D3DFMT_X8R8G8B8,D3DPOOL_MANAGED,&tex)))
            return false;
        if (!upload(tex)) return false;
    }
    if (SUCCEEDED(IDirect3DDevice8_CreateStateBlock(dev,D3DSBT_ALL,&state))) {
        if (SUCCEEDED(IDirect3DDevice8_BeginScene(dev))) {
            IDirect3DDevice8_SetVertexShader(dev,D3DFVF_XYZRHW|D3DFVF_TEX1);
            IDirect3DDevice8_SetPixelShader(dev,0);
            IDirect3DDevice8_SetTexture(dev,0,(IDirect3DBaseTexture8 *)tex);
            IDirect3DDevice8_SetRenderState(dev,D3DRS_ZENABLE,FALSE);
            IDirect3DDevice8_SetRenderState(dev,D3DRS_CULLMODE,D3DCULL_NONE);
            IDirect3DDevice8_SetRenderState(dev,D3DRS_ALPHABLENDENABLE,FALSE);
            IDirect3DDevice8_SetRenderState(dev,D3DRS_ALPHATESTENABLE,FALSE);
            IDirect3DDevice8_SetRenderState(dev,D3DRS_FOGENABLE,FALSE);
            IDirect3DDevice8_SetTextureStageState(dev,0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
            IDirect3DDevice8_SetTextureStageState(dev,0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
            IDirect3DDevice8_SetTextureStageState(dev,0,D3DTSS_TEXCOORDINDEX,0);
            IDirect3DDevice8_SetTextureStageState(dev,0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);
            IDirect3DDevice8_SetTextureStageState(dev,1,D3DTSS_COLOROP,D3DTOP_DISABLE);
            ok=SUCCEEDED(IDirect3DDevice8_DrawPrimitiveUP(dev,D3DPT_TRIANGLESTRIP,2,quad,sizeof(quad[0])));
            IDirect3DDevice8_EndScene(dev);
            IDirect3DDevice8_ApplyStateBlock(dev,state);
        }
        IDirect3DDevice8_DeleteStateBlock(dev,state);
    }
    return ok;
}
