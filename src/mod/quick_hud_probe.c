/* Dynamic QuickHUD: cache assigned canonical tiles, borrow native HUD texture. */
#include "core/file.h"
#include "core/display.h"
#include "ui/message.h"
#include "ui/hud.h"
#include "core/game.h"
#include "core/memory.h"
#include "gfx/gs.h"
#include "gfx/gs_draw.h"
#include "gfx/packet.h"
#include "gfx/texture.h"
#include "save/save_state.h"
#include "player/player.h"
#include "item/item.h"
#include "quick_slots.h"

#define SECTOR 2048
#define TILE 1024
#define NATIVE_CHUNK 0x8500
#define NATIVE_TAIL 0x8090
#define IMAGE 0x90
/* At most 14 assignments + 3 active + 3 animation current + 3 old = 23.
   Keep 24 cells in three rows; texture stride and GS base stay unchanged.
   The final row of the native 256x128 texture is never needed by QuickHUD. */
#define ATLAS_COLS 8
#define ATLAS_MAX_ROWS 3
#define ATLAS_CAPACITY (ATLAS_COLS * ATLAS_MAX_ROWS)
#define ATLAS_ROW_BYTES (ATLAS_COLS * TILE)
#define ATLAS_TAIL_BYTES (NATIVE_CHUNK - NATIVE_TAIL)
#define ATLAS_MAX_TAIL (IMAGE + ATLAS_MAX_ROWS * ATLAS_ROW_BYTES)
#define ATLAS_CHUNK (ATLAS_MAX_TAIL + ATLAS_TAIL_BYTES)
#define TAIL_CLUT 0x70
#define NATIVE_TEX0 0x8007DD05DD30B540UL
#define PROBE_TEX0 0x2007DA85E1313640UL
/* A second, smaller upload borrows the same texture and CLUT blocks. */
#define DIGIT_TEX0 0x2007DA855D40B640UL
#define DIGIT_CHUNK 0x940
#define DIGIT_IMAGE 0x90
#define DIGIT_CLUT 0x900
#define FONT_SIZE 0x20210
#define FONT_IMAGE 0xb0
#define FONT_CLUT 0x201d0

/* Mutated only at the main-loop update boundary after waiting for DMA. */
static u8 probe_table[32 + ATLAS_CHUNK] __attribute__((aligned(64)));
static u8 digit_table[32 + DIGIT_CHUNK] __attribute__((aligned(64)));
static int font_ready;
static u8 sector[SECTOR] __attribute__((aligned(64)));
static int probe_ready, metadata_ready, disabled;
static u8 lookup[SECTOR];
static u16 cached[ATLAS_CAPACITY];
static int cached_count;
static u32 resource_size;
/* NTSC interlaced loop waits for field 1 (nominal 29.97 Hz): nine
   rendered updates are about 300 ms. Advance only in the main loop. */
#define ANIM_TICKS 9
#define ANIM_SCALE 1000
static struct {
    int current, old, age, old_scale, old_alpha;
} anim[3];
static int anim_initialized;
extern void KF4Quick_ResetSession(void);
extern void Hud_InitSprite(ScreenSprite *, s64, u64, u64, u8, u8, u8, u8,
                           s32, s32, u32, s32, s32, s32, s32, s32, s32);

/* EE uses 32-bit pointers but 64-bit unsigned long. Host tests use LP64. */
static const u8 *font_address(void) {
#ifdef __mips__
    return (const u8 *)(u32)Message_GetFontTexture(menu_heap);
#else
    return (const u8 *)(unsigned long)(u32)Message_GetFontTexture(menu_heap);
#endif
}

static u32 word(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static void putword(u8 *p, u32 v) {
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24;
}
static void copy(u8 *d, const u8 *s, int n) {
    int i;
    for (i = 0; i < n; i++) d[i] = s[i];
}

/* The template is supplied by the retail game, not embedded assets. Validate
   all non-payload words before cloning it (SLUS-203.18 gage.tx2 chunk 3). */
static int template_ok(const u8 *p) {
    static const u32 head[] = {
        0x7000084f,0,0,0, 0,0,0,0x5100084e,
        5,0x10000000,0xe,0, 0xffffffff,0,0x3f,0,
        0,0x13043640,0x50,0, 0,0,0x51,0,
        0x100,0x80,0x52,0, 0,0,0x53,0,
        0x800,0x08000000,0,0
    };
    static const u32 middle[] = {
        5,0x10000000,0xe,0, 0xffffffff,0,0x3f,0,
        0,0x00013ed4,0x50,0, 0,0,0x51,0,
        0x10,0x10,0x52,0, 0,0,0x53,0,
        0x8040,0x08000000,0,0
    };
    int i;
    for (i = 0; i < 36; i++) if (word(p + i*4) != head[i]) return 0;
    for (i = 0; i < 28; i++) if (word(p + 0x8090 + i*4) != middle[i]) return 0;
    return 1;
}
/* Message_Init has already loaded font.tmr at menu_heap+0x180000.
   Check the source layout before reading the half-width digit cells and the
   second 16-colour CLUT. Never execute commands copied from this resource. */
static int font_source_ok(const u8 *f) {
    return f && word(f)==FONT_SIZE && word(f+4)==1 && word(f+16)==32 &&
        word(f+32)==0x7000201e && word(f+60)==0x5100201d &&
        word(f+0x64)==0x14083b40 && word(f+0x68)==0x50 &&
        word(f+0x74)==0 && word(f+0x78)==0x51 &&
        word(f+0x80)==512 && word(f+0x84)==512 && word(f+0x88)==0x52 &&
        word(f+0x98)==0x53 && word(f+0xa0)==0x2000 && word(f+0xa4)==0x08000000 &&
        word(f+0x20184)==0x00013fe1 && word(f+0x20188)==0x50 &&
        word(f+0x201a0)==8 && word(f+0x201a4)==2 && word(f+0x201a8)==0x52 &&
        word(f+0x201b8)==0x53 && word(f+0x201c0)==0x8004 && word(f+0x201c4)==0x08000000;
}
/* Build a native 128x32 PSMT4 transfer from the validated HUD packet.
   0x810..0x819 = glyph indices 16..25 on the half-width row at y=460.
   The ten adjacent 10x20 cells start at x=160, hence byte-aligned.
   Packet source remains immutable until the next session DMA wait. */
static int build_digit_table(const u8 *f, const u8 *native) {
    u8 *p=digit_table+32;
    int i,row;
    if (!font_source_ok(f)) return 0;
    copy(p,native,0x90);
    copy(p+0x890,native+0x8090,0x70);
    putword(digit_table,sizeof(digit_table));
    putword(digit_table+4,1);
    putword(digit_table+16,32);
    putword(p,0x70000093);
    putword(p+0x1c,0x51000092);
    putword(p+0x44,0x14023640);
    putword(p+0x60,128);
    putword(p+0x64,32);
    putword(p+0x80,128);
    putword(p+0x890+0x40,8);
    putword(p+0x890+0x44,2);
    putword(p+0x890+0x60,0x8004);
    for (i=0;i<0x800;i++) p[DIGIT_IMAGE+i]=0xff;
    for (row=0;row<20;row++)
        copy(p+DIGIT_IMAGE+row*64,f+FONT_IMAGE+(460+row)*256+80,50);
    copy(p+DIGIT_CLUT,f+FONT_CLUT,64);
    return 1;
}
static int header_ok(const u8 *p, u32 size) {
    u32 count, ni, nm, i, prev, id;
    if (word(p) != 0x44554851 || word(p+4) != 1 || word(p+8) != 64 ||
        word(p+12) != 32 || word(p+16) != 0x13 || word(p+20) != 0 ||
        word(p+36) != 64 || word(p+40) != 2048 || word(p+44) != 4096 ||
        word(p+48) != 1024 || word(p+52) != size || word(p+60) != 0) return 0;
    count = word(p+24); ni = word(p+28); nm = word(p+32);
    if (count == 0 || count > 496 || ni > 496 || nm > 496 || ni+nm > 496 ||
        count > ni+nm || size != 4096 + ((count+1)&~1U)*1024) return 0;
    prev = 0;
    for (i = 0; i < ni+nm; i++) {
        u32 pair = word(p+64+i*4);
        id = pair & 0xffff;
        if ((pair >> 16) >= count || (i != 0 && i != ni && id <= prev)) return 0;
        prev = id;
    }
    return 1;
}

/* Read an aligned sector from our own synchronous descriptor only. */
static int read_sector(int fd, u32 index) {
    KFFile *f = &file_slots[fd];
    if (!f->active || f->nowait || f->pending || index >= (u32)f->size / SECTOR) return 0;
    f->cur = f->start + index;
    f->remain = f->size - index * SECTOR;
    return File_Read(fd, sector, SECTOR) == SECTOR;
}
static int canonical(int magic, int id) {
    int lo = magic ? word(lookup+28) : 0;
    int hi = magic ? lo + word(lookup+32) : word(lookup+28);
    while (lo < hi) {
        int mid = (lo+hi)/2;
        u32 pair = word(lookup+64+mid*4);
        if ((int)(pair & 0xffff) == id) return pair >> 16;
        if ((int)(pair & 0xffff) < id) lo = mid+1;
        else hi = mid;
    }
    return -1;
}
static int item_tile(int id) {
    if (id <= 0 || id >= ITEM_WORN_FIRST || id == ITEM_WEAPON_FIRST) return -1;
    return canonical(0, item_level_defs[id].file_number);
}
static int assigned_tile(int tab, int id) {
    if (tab == KF4_Q_MAGIC) {
        if (!KF4QuickUI_Available(tab,id)) return -1;
        return canonical(1,KF4QuickUI_NameId(tab,id));
    }
    return item_tile(id);
}
static int active_tile(int channel) {
    int id, slot;
    if (channel == 0) {
        id = player_state.equipped_magic;
        return id >= 1 && id <= 90 ? canonical(1,id) : -1;
    }
    if (channel == 2) return item_tile(player_state.weapon + ITEM_WEAPON_FIRST);
    slot = KF4QuickUI_Active(KF4_Q_ITEMS);
    if (slot < 0) return -1;
    id = KF4QuickUI_Id(KF4_Q_ITEMS,slot);
    return KF4QuickUI_Available(KF4_Q_ITEMS,id) ? item_tile(id) : -1;
}
static void insert_tile(u16 *list, int *n, int tile) {
    int i,j;
    if (tile < 0 || *n >= ATLAS_CAPACITY) return;
    for (i=0;i<*n && list[i]<tile;i++) {}
    if (i<*n && list[i]==tile) return;
    for (j=*n;j>i;j--) list[j]=list[j-1];
    list[i]=tile; ++*n;
}
static int desired_tiles(u16 *list) {
    int n=0, tab,i,count;
    for (tab=0;tab<3;tab++) {
        count=KF4QuickUI_Count(tab);
        if (count<0 || count>(tab==KF4_Q_ITEMS?8:3)) continue;
        for (i=0;i<count;i++) insert_tile(list,&n,assigned_tile(tab,KF4QuickUI_Id(tab,i)));
    }
    for (i=0;i<3;i++) {
        insert_tile(list,&n,active_tile(i));
        if (anim_initialized) {
            insert_tile(list,&n,anim[i].current);
            if (anim[i].age<ANIM_TICKS) insert_tile(list,&n,anim[i].old);
        }
    }
    return n;
}
static int cached_slot(int tile) {
    int i;
    if (tile<0) return -1;
    for (i=0;i<cached_count;i++) if (cached[i]==tile) return i;
    return -1;
}
static int open_resource(void) {
    if (File_IsLocked() || file_slots[0].active || file_slots[1].active ||
        file_slots[0].pending || file_slots[1].pending) return -2;
    return File_Open("menu/quickhud.bin",0,1);
}
void KF4QuickHud_ProbeLoad(void) {
    /* Session reset; never write the DMA payload here. */
    probe_ready=metadata_ready=disabled=cached_count=font_ready=0;
    anim_initialized=0;
}
/* One retail call instead of two: avoid the ResetSystems slot overflow. */
void KF4QuickHud_ResetSession(void) {
    KF4Quick_ResetSession();
    KF4QuickHud_ProbeLoad();
}
static int interpolate(int a,int b,int age) {
    return a+(b-a)*age/ANIM_TICKS;
}
static void animate(void) {
    int i,tile;
    for (i=0;i<3;i++) {
        tile=active_tile(i);
        if (tile>=0 && cached_slot(tile)<0) continue;
        if (!anim_initialized) {
            anim[i].current=tile; anim[i].old=-1; anim[i].age=ANIM_TICKS;
        } else if (tile!=anim[i].current) {
            anim[i].old=anim[i].current;
            anim[i].old_scale=interpolate(1300,1000,anim[i].age);
            anim[i].old_alpha=interpolate(0,128,anim[i].age);
            anim[i].current=tile; anim[i].age=0;
        } else if (anim[i].age<ANIM_TICKS) {
            if (++anim[i].age==ANIM_TICKS) anim[i].old=-1;
        }
    }
    anim_initialized=1;
}
/* Keep the native 256x128 TEX0 (power-of-two dimensions) and 256-pixel
   transfer stride; only the uploaded rectangle height changes. The draw UVs
   address populated cells only. Move the validated palette packet immediately
   after the used image rows and update all four length fields together.
   Called only after Packet_WaitForSend, never from the draw function. */
static void finish_atlas_packet(int count) {
    u8 *p=probe_table+32;
    int rows=(count+ATLAS_COLS-1)/ATLAS_COLS;
    int bytes,tail,size,qwc;
    if (!rows) rows=1; /* valid packet, even when no icons are drawn */
    bytes=rows*ATLAS_ROW_BYTES;
    tail=IMAGE+bytes;
    size=tail+ATLAS_TAIL_BYTES;
    qwc=size/16-1;
    if (tail!=ATLAS_MAX_TAIL)
        copy(p+tail,p+ATLAS_MAX_TAIL,ATLAS_TAIL_BYTES);
    putword(probe_table,32+size);
    putword(p,0x70000000|qwc);
    putword(p+0x1c,0x51000000|(qwc-1));
    putword(p+0x64,rows*32);
    putword(p+0x80,bytes/16);
}
/* Only called once per ordinary game-loop frame, before queuing HUD draws.
   No resource reads when the sorted canonical set is unchanged. */
void KF4QuickHud_Update(void) {
    const u8 *native;
    u8 *chunk=probe_table+32;
    u16 wanted[ATLAS_CAPACITY];
    u32 off,next,size;
    int fd=-1,n,i,row,tile,last=-1;
    if (disabled || !hud_option[0] || !hud_visible[0] || game_status.paused) { anim_initialized=0; return; }
    if (!metadata_ready) {
        if (!hud_area || hud_area_size<0x20000) return;
        native=(const u8 *)hud_area;
        size=word(native);
        if (size!=110192 || word(native+4)!=6) goto fail;
        off=word(native+64); next=word(native+80);
        if (off<112 || off>size || next>size || next<off || next-off!=NATIVE_CHUNK ||
            (off&15) || !template_ok(native+off)) goto fail;
        fd=open_resource();
        if (fd==-2) return;
        if (fd<0) goto fail;
        resource_size=File_GetSize(fd);
        if (!read_sector(fd,0) || !header_ok(sector,resource_size)) goto fail;
        copy(lookup,sector,SECTOR);
        if (!read_sector(fd,1)) goto fail;
        Packet_WaitForSend();
        /* Keep the validated CLUT transfer at the end of the maximum
           packet. It is also the immutable source for shorter transfers. */
        copy(chunk,native+off,ATLAS_MAX_TAIL);
        copy(chunk+ATLAS_MAX_TAIL,native+off+NATIVE_TAIL,ATLAS_TAIL_BYTES);
        copy(chunk+ATLAS_MAX_TAIL+TAIL_CLUT,sector,1024);
        font_ready=menu_heap && build_digit_table(
            font_address(),native+off);
        if (!font_ready) puts("QHUD: native font unavailable; quantity hidden");
        putword(probe_table+4,1);
        putword(probe_table+16,32);
        metadata_ready=1;
    }
    n=desired_tiles(wanted);
    /* Keep surplus cached tiles until a new tile is needed. This avoids DVD
       reads on animation completion or removal of an assignment. */
    if (probe_ready) {
        for (i=0;i<n && cached_slot(wanted[i])>=0;i++) {}
        if (i==n) { animate(); return; }
    }
    if (fd<0 && n) {
        fd=open_resource();
        if (fd==-2) return;
        if (fd<0 || (u32)File_GetSize(fd)!=resource_size) goto fail;
    }
    Packet_WaitForSend();
    probe_ready=0;
    /* Repack only on a changed set; unused cells are never drawn. */
    for (i=0;i<n;i++) {
        tile=wanted[i];
        if (last!=tile/2) {
            if (!read_sector(fd,2+tile/2)) goto fail;
            last=tile/2;
        }
        for (row=0;row<32;row++)
            copy(chunk+IMAGE+((i/ATLAS_COLS)*32+row)*256+(i%ATLAS_COLS)*32,
                 sector+(tile&1)*TILE+row*32,32);
        cached[i]=tile;
    }
    finish_atlas_packet(n);
    if (fd>=0) File_Close(fd);
    cached_count=n; probe_ready=1;
    animate();
    printf("QHUD: cached %d unique tiles\n", n);
    return;
fail:
    if (fd>=0) File_Close(fd);
    probe_ready=0; disabled=1;
    puts("QHUD: unavailable for this session");
}

/* Keep the retail GameLoop_Run call site at one call with the original
   argument and execute the cache update at the same frame boundary. */
void KF4QuickHud_DrawFrame(int arg) {
    KF4QuickHud_Update();
    GameLoop_DrawFrame(arg);
}

static void draw_icon(int channel,int id,int scale,int alpha) {
    ScreenSprite sprite;
    int tile=cached_slot(id), x,y,w,h;
    if (tile<0 || alpha<=0) return;
    w=(32*scale+500)/ANIM_SCALE; h=(40*scale+500)/ANIM_SCALE;
    x=(tile%ATLAS_COLS)*32; y=(tile/ATLAS_COLS)*32;
    Hud_InitSprite(&sprite,0x156,PROBE_TEX0,0,128,128,128,alpha,
                   24+channel*50-w/2,404-(channel==1?0:15)-h/2,0,w,h,x,y,x+32,y+32);
    GsDraw_QueueTexturedSprite(&sprite);
}
/* Original KFIV half-width glyphs: one textured sprite per digit.
   Icons have already been drawn. Temporarily reuse their GS blocks for this
   small PSMT4 transfer; the existing retail texture restore follows. */
static void draw_count(void) {
    ScreenSprite sprite;
    int slot,id,count,n,i,x,u,divisor;
    if (!font_ready) return;
    slot=KF4QuickUI_Active(KF4_Q_ITEMS);
    if (slot<0 || cached_slot(active_tile(1))<0 || active_tile(1)!=anim[1].current) return;
    id=KF4QuickUI_Id(KF4_Q_ITEMS,slot);
    if (id<=0 || id>=ITEM_WEAPON_FIRST) return;
    count=item_counts.bytes[id];
    if (!count) return;
    n=count>=100?3:count>=10?2:1;
    x=74-n*4;
    divisor=n==3?100:n==2?10:1;
    TextureTable_QueueAll((TextureTableHeader *)digit_table);
    GsDraw_QueueTexFlush();
    for (i=0;i<n;i++,x+=8,divisor/=10) {
        u=((count/divisor)%10)*10;
        Hud_InitSprite(&sprite,0x156,DIGIT_TEX0,0,128,128,128,128,
            x,365,0,8,16,u,0,u+10,20);
        GsDraw_QueueTexturedSprite(&sprite);
    }
}
void KF4QuickHud_ProbeDraw(void) {
    int i;
    if (!probe_ready || !hud_option[0] || !hud_visible[0] || game_status.paused) return;
    if (!anim_initialized) return;
    for (i=0;i<3;i++) if (cached_slot(anim[i].current)>=0 || cached_slot(anim[i].old)>=0) break;
    if (i==3) return;
    /* The original Hud_Draw has already queued the retail textures and quads.
       QueueAll / QueueOne insert the native FLUSHA before DMA references. */
    TextureTable_QueueAll((TextureTableHeader *)probe_table);
    GsDraw_QueueTexFlush();
    Packet_BeginGsRegisters();
    Packet_AddGsRegister(GS_REG_ALPHA_1, 0x44);
    Packet_EndGsRegisters();
    for (i=0;i<3;i++) {
        if (anim[i].age<ANIM_TICKS)
            draw_icon(i,anim[i].old,interpolate(anim[i].old_scale,600,anim[i].age),
                      interpolate(anim[i].old_alpha,0,anim[i].age));
        draw_icon(i,anim[i].current,interpolate(1300,1000,anim[i].age),interpolate(0,128,anim[i].age));
    }
    draw_count();
    TextureTable_QueueOne((TextureTableHeader *)hud_area, 3);
    GsDraw_QueueTexFlush();
    Packet_BeginGsRegisters();
    /* Reload the palette of the last native HUD sprite without changing the
       CBP0/CBP1 compare registers (CLD=1), then restore its TEX0/TEX1. */
    Packet_AddGsRegister(GS_REG_TEX0_1, (NATIVE_TEX0 & 0x1fffffffffffffffUL) | 0x2000000000000000UL);
    Packet_AddGsRegister(GS_REG_TEX0_1, NATIVE_TEX0);
    Packet_AddGsRegister(GS_REG_TEX1_1, 0);
    Packet_AddGsRegister(GS_REG_ALPHA_1, 0x48);
    Packet_EndGsRegisters();
}

/* One retail call, same order, including when QuickHUD is hidden. */
void KF4QuickHud_DrawHud(void) {
    Hud_Draw();
    KF4QuickHud_ProbeDraw();
}
