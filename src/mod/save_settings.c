/* KF IV USA Enhanced save extension v3 (reads v1/v2). No heap allocation or card I/O.
 * The stock writer clears the image before this call and generates the
 * inner checksums afterwards. The stock MC writer covers the whole payload.
 * All offsets refer to the decoded image, NOT the checked MC file. */
#include "common.h"
#include "core/game.h"
#include "input/pad.h"
#include "input/input.h"
#include "quick_slots.h"

#define SAVE_PAYLOAD 0x15400
#define SAVE_STATE 0x14080
#define EXT_OFFSET 0x14304
#define EXT_SIZE 64
#define LEGACY_ACTION_COUNT 6
#define RUN_OFFSET 42
#define EXT_VERSION 3
#define QUICK_OFFSET 44

#if QUICK_OFFSET + KF4_QUICK_SAVE_SIZE != EXT_SIZE
#error Invalid KF4E v3 record size
#endif
#define ANALOG_COUNT 8
#define ALLOWED (PAD_L1|PAD_L2|PAD_R1|PAD_R2|PAD_CROSS|PAD_SQUARE|PAD_TRIANGLE|PAD_CIRCLE|PAD_SELECT|PAD_L3|PAD_R3)

extern u16 kf4_run_button;
extern int KF4Analog_DefaultSetting(int row);
extern int KF4Analog_GetSetting(int row);
extern int KF4Analog_AdjustSetting(int row,int value,int direction);
extern void KF4Analog_SetSetting(int row,int value);
extern int KF4Fov_Get(void);
extern void KF4Fov_Set(int value);

/* Save field order in retail Game_WriteSaveImage. The live globals must
 * never be temporarily replaced with these masks, even during a save. */
static const u16 stock[14] = {
    PAD_UP,PAD_DOWN,PAD_RIGHT,PAD_LEFT,PAD_R1,PAD_L1,PAD_L2,PAD_R2,
    PAD_SQUARE,PAD_TRIANGLE,PAD_CROSS,PAD_CIRCLE,PAD_SELECT,PAD_START
};
static u16 *const actions[LEGACY_ACTION_COUNT] = {
    &attack_button,&magic_button,&step_left_button,&action_button,&shortcut_button,&menu_button
};
static const u8 signature[4] = {'K','F','4','E'};

static unsigned get16(const u8 *p) { return (unsigned)p[0] | ((unsigned)p[1]<<8); }
static u32 get32(const u8 *p) { return get16(p) | ((u32)get16(p+2)<<16); }
static void put16(u8 *p,unsigned x) { p[0]=(u8)x; p[1]=(u8)(x>>8); }
static void put32(u8 *p,u32 x) { put16(p,x); put16(p+2,x>>16); }

/* IEEE CRC32 with the stored CRC field treated as four zero bytes. */
static u32 record_crc(const u8 *p) {
    u32 c=0xffffffffU;
    int i,j;
    for(i=0;i<EXT_SIZE;++i) {
        if(i<8 || i>=12) c ^= p[i];
        for(j=0;j<8;++j) c=(c>>1)^((c&1U)?0xedb88320U:0U);
    }
    return c^0xffffffffU;
}
static int valid_values(const u8 *p, unsigned version) {
    unsigned used=0,v;
    int i;
    for(i=0;i<LEGACY_ACTION_COUNT;++i) {
        v=get16(p+12+2*i);
        if(!v || (v&(v-1)) || (v&~(unsigned)ALLOWED) || (used&v)) return 0;
        used|=v;
    }
    for(i=0;i<ANALOG_COUNT;++i) {
        v=get16(p+24+2*i);
        if(KF4Analog_AdjustSetting(i,(int)v,0)!=(int)v) return 0;
    }
    if(p[40]<60 || p[40]>90) return 0;
    if(version>=2) {
        v=get16(p+RUN_OFFSET);
        if(!v || (v&(v-1)) || (v&~(unsigned)ALLOWED) || (used&v)) return 0;
        if(p[41]) return 0;
        if(version==2) {
            for(i=QUICK_OFFSET;i<EXT_SIZE;++i) if(p[i]) return 0;
        } else if(!KF4QuickSave_Valid(p+QUICK_OFFSET)) return 0;
    } else {
        for(i=41;i<EXT_SIZE;++i) if(p[i]) return 0;
    }
    return 1;
}
static int valid_record(const u8 *p) {
    int i;
    unsigned version=get16(p+4);
    for(i=0;i<4;++i) if(p[i]!=signature[i]) return 0;
    return (version==1 || version==2 || version==EXT_VERSION) && get16(p+6)==EXT_SIZE &&
           get32(p+8)==record_crc(p) && valid_values(p,version);
}
static void reset_settings(void) {
    int i;
    Input_SetDefaultControls();
    kf4_run_button=PAD_L3;
    for(i=0;i<ANALOG_COUNT;++i) KF4Analog_SetSetting(i,KF4Analog_DefaultSetting(i));
    KF4Fov_Set(64);
}
void KF4Save_WriteSettings(u8 *image) {
    u8 *p=image+EXT_OFFSET;
    int i;
    for(i=0;i<14;++i) put16(image+0x20+2*i,stock[i]);
    for(i=0;i<EXT_SIZE;++i) p[i]=0;
    for(i=0;i<4;++i) p[i]=signature[i];
    put16(p+4,EXT_VERSION); put16(p+6,EXT_SIZE);
    for(i=0;i<LEGACY_ACTION_COUNT;++i) put16(p+12+2*i,*actions[i]);
    for(i=0;i<ANALOG_COUNT;++i) put16(p+24+2*i,KF4Analog_GetSetting(i));
    p[40]=(u8)KF4Fov_Get();
    put16(p+RUN_OFFSET,kf4_run_button);
    KF4QuickSave_Write(p+QUICK_OFFSET);
    /* Never serialize an invalid profile. Leave an absent record rather
     * than silently modify the live settings or write a partial profile. */
    if(!valid_values(p,EXT_VERSION)) {
        for(i=0;i<EXT_SIZE;++i) p[i]=0;
        return;
    }
    put32(p+8,record_crc(p));
}
/* v1 had six actions; the old Run slot now means Dash. Keep every
 * legacy assignment, prefer L3 then R3, then the remaining allowed masks. */
static u16 migrate_run(const u8 *p) {
    unsigned used=0, b;
    int i;
    for(i=0;i<LEGACY_ACTION_COUNT;++i) used|=get16(p+12+2*i);
    if(!(used&PAD_L3)) return PAD_L3;
    if(!(used&PAD_R3)) return PAD_R3;
    for(b=1;b<=0x8000U;b<<=1) if((b&ALLOWED) && !(used&b)) return (u16)b;
    return PAD_L3; /* unreachable for a validated six-action record */
}
void KF4Save_ReadSettings(const u8 *image) {
    const u8 *p=image+EXT_OFFSET;
    int i;
    /* Every load resets the previous session's values, including when
     * loading a retail/older Enhanced save or an unknown record version. */
    reset_settings();
    if(get32(image)!=SAVE_PAYLOAD || get32(image+4)!=SAVE_STATE || !valid_record(p)) {
        KF4QuickSave_Read(NULL);
        return;
    }
    for(i=0;i<LEGACY_ACTION_COUNT;++i) *actions[i]=(u16)get16(p+12+2*i);
    for(i=0;i<ANALOG_COUNT;++i) KF4Analog_SetSetting(i,get16(p+24+2*i));
    KF4Fov_Set(p[40]);
    kf4_run_button=get16(p+4)==1 ? migrate_run(p) : (u16)get16(p+RUN_OFFSET);
    KF4QuickSave_Read(get16(p+4)==EXT_VERSION ? p+QUICK_OFFSET : NULL);
}
