/* Exercise the actual probe C with a mocked native file layer and GS queue. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "quick_hud_probe.c"

KFFile file_slots[2];
char *hud_area;
int hud_area_size = 0x20000;
s8 hud_option[1] = {1};
s32 hud_visible[1] = {1};
GameStatus game_status;
PlayerState player_state;
DefinitionByteSet item_counts;
static int frame_calls, frame_age, frame_arg;
void GameLoop_DrawFrame(int arg) {
    frame_calls++;
    frame_arg=arg;
    frame_age=anim[1].age;
}
static int resets;
void KF4Quick_ResetSession(void) { resets++; }
LevelDef item_level_defs[380];
static int ids[3][8], counts[3], selected[3], available=1, waits;
int KF4QuickUI_Count(int tab) { return counts[tab]; }
int KF4QuickUI_Id(int tab,int slot) { return ids[tab][slot]; }
int KF4QuickUI_Active(int tab) { return counts[tab]?selected[tab]:-1; }
int KF4QuickUI_Available(int tab,int id) { return available && id>0; }
int KF4QuickUI_NameId(int tab,int id) { return tab==KF4_Q_MAGIC?(id-1)*3+1:id; }
void Packet_WaitForSend(void) { waits++; }
static u8 gage[0x20000], resource[600000], font[FONT_SIZE];
s32 menu_heap=1;
s32 Message_GetFontTexture(s32 base) {
    assert(base==menu_heap && (unsigned long)font<=0x7fffffffUL);
    return (s32)(unsigned long)font;
}
static int fixture_size, cursor, locked, opens, reads, closes, missing, short_at;
static int events[128], ne, draws, digit_draws, icon_draws, digit_uploads;
static int rendered_digits[3];
static struct { int channel, tile, w,h,a,x,y; } icons[6];
static u64 tex0s[2];
static int nt;
static void event(int e) { assert(ne < 128); events[ne++] = e; }
void Hud_Draw(void) { event(8); }
int File_IsLocked(void) { return locked; }
int File_Open(char *name, int nowait, int pack) {
    assert(name[0]=='m' && nowait==0 && pack==1 && !file_slots[0].active);
    opens++; if (missing) return -1;
    file_slots[0].active=1; file_slots[0].start=100; file_slots[0].size=file_slots[0].remain=fixture_size; file_slots[0].cur=100; return 0;
}
int File_GetSize(int fd) { assert(fd==0); return fixture_size; }
int File_Read(int fd, void *buf, int size) {
    assert(fd==0 && size==2048 && file_slots[0].active);
    cursor=(file_slots[0].cur-file_slots[0].start)*2048;
    reads++; if (short_at==reads || cursor+size>fixture_size) return 0;
    copy(buf, resource+cursor, size); cursor+=size; file_slots[0].cur++; file_slots[0].remain-=size; return size;
}
int File_Close(int fd) { assert(fd==0 && file_slots[0].active); file_slots[0].active=0; closes++; return 1; }
static void verify_atlas_packet(int count);
void TextureTable_QueueAll(TextureTableHeader *table) {
    if (table==(TextureTableHeader *)digit_table) { digit_uploads++; event(7); }
    else { assert(table==(TextureTableHeader *)probe_table); verify_atlas_packet(cached_count); event(1); }
}
void TextureTable_QueueOne(TextureTableHeader *table, s32 index) { assert((char *)table==hud_area && index==3); event(3); }
void GsDraw_QueueTexFlush(void) { event(4); }
void Packet_BeginGsRegisters(void) { event(5); }
void Packet_EndGsRegisters(void) { event(6); }
void Packet_AddGsRegister(int reg, s64 value) {
    if (reg==GS_REG_TEX0_1) { assert(nt<2); tex0s[nt++]=value; }
    if (reg==GS_REG_ALPHA_1) assert(value==0x44 || value==0x48);
}
void Hud_InitSprite(ScreenSprite *s, s64 prim, u64 tex0, u64 tex1, u8 r,u8 g,u8 b,u8 a,
                    s32 x,s32 y,u32 z,s32 w,s32 h,s32 u,s32 v,s32 u2,s32 v2) {
    int channel=(x+w/2-24+25)/50, tile=(v/32)*8+u/32;
    assert(tex1==0 && z==0);
    if (tex0==DIGIT_TEX0) {
        assert(prim==0x156 && r==128 && g==128 && b==128 && a==128);
        assert(x>=62 && x+w<=86 && y==365 && w==8 && h==16);
        assert(u>=0 && u<=90 && u%10==0 && u2==u+10 && v==0 && v2==20);
        assert(digit_draws<3 && digit_uploads==1);
        rendered_digits[digit_draws++]=u/10;
    } else {
        assert(tex0==PROBE_TEX0);
        assert(prim==0x156 && channel>=0 && channel<3 && tile>=0 && tile<cached_count);
        assert(r==128 && g==128 && b==128 && a>0 && a<=128);
        assert(x==24+channel*50-w/2 && y==404-(channel==1?0:15)-h/2);
        assert(u2==u+32 && v2==v+32 && icon_draws<6);
        icons[icon_draws].channel=channel; icons[icon_draws].tile=cached[tile];
        icons[icon_draws].w=w; icons[icon_draws].h=h; icons[icon_draws].a=a;
        icons[icon_draws].x=x; icons[icon_draws].y=y; icon_draws++;
    }
    s->tex0=tex0;
}
void GsDraw_QueueTexturedSprite(void *s) { assert(((ScreenSprite *)s)->tex0==PROBE_TEX0 || ((ScreenSprite *)s)->tex0==DIGIT_TEX0); draws++; event(2); }
static int readfile(const char *p, u8 *buf, int cap) {
    FILE *f=fopen(p,"rb"); int n; assert(f); n=fread(buf,1,cap,f); assert(fgetc(f)==EOF); fclose(f); return n;
}
/* Interpret the packet exactly as TextureTable_QueueAll and VIF DIRECT
   do. Check every non-payload byte against the known native template,
   including the relocated CLUT transfer and the GIF EOP bit. */
static void verify_atlas_packet(int count) {
    const u8 *p=probe_table+32, *native=gage+word(gage+64);
    int rows=(count+7)/8,bytes,tail,size,qwc,i;
    if (!rows) rows=1;
    bytes=rows*8192; tail=IMAGE+bytes; size=tail+ATLAS_TAIL_BYTES;
    qwc=size/16-1;
    assert(sizeof(probe_table)==0x6520 && ATLAS_CAPACITY==24);
    assert(word(probe_table)==32+size && 32+size<=sizeof(probe_table));
    assert(word(probe_table+4)==1 && word(probe_table+16)==32);
    assert(word(p)==(0x70000000|qwc));
    assert(word(p+0x1c)==(0x51000000|(qwc-1)));
    assert(word(p+0x64)==rows*32 && word(p+0x80)==bytes/16);
    assert((word(p)&0xffff)*16+16==size);
    assert((word(p+0x1c)&0xffff)*16==size-32);
    assert(word(p+0x44)==0x13043640 && word(p+0x60)==256);
    for (i=0;i<IMAGE;i+=4) {
        if(i==0 || i==0x1c || i==0x64 || i==0x80) continue;
        assert(word(p+i)==word(native+i));
    }
    for (i=0;i<TAIL_CLUT;i++) assert(p[tail+i]==native[NATIVE_TAIL+i]);
    for (i=0;i<1024;i++) {
        assert(p[tail+TAIL_CLUT+i]==resource[2048+i]);
        assert(p[ATLAS_MAX_TAIL+TAIL_CLUT+i]==resource[2048+i]);
    }
}
static void verify_tiles(void) {
    const u8 *p=probe_table+32;
    int t,i,j;
    verify_atlas_packet(cached_count);
    for(t=0;t<cached_count;t++) for(i=0;i<32;i++) for(j=0;j<32;j++)
        assert(p[IMAGE+(t/8*32+i)*256+t%8*32+j]==resource[4096+cached[t]*1024+i*32+j]);
}
static void verify_font(void) {
    const u8 *p=digit_table+32;
    int i,j;
    assert(font_ready && font_source_ok(font));
    assert(word(digit_table)==sizeof(digit_table) && word(digit_table+4)==1 && word(digit_table+16)==32);
    assert(word(p)==0x70000093 && word(p+0x1c)==0x51000092);
    assert((word(p)&0xffff)*16+16==DIGIT_CHUNK);
    assert(word(p+0x44)==0x14023640 && word(p+0x60)==128 && word(p+0x64)==32 && word(p+0x80)==128);
    assert(word(p+0x890+0x24)==0x00013ed4);
    assert(word(p+0x890+0x40)==8 && word(p+0x890+0x44)==2 && word(p+0x890+0x60)==0x8004);
    for (i=0;i<32;i++) for (j=0;j<64;j++)
        assert(p[DIGIT_IMAGE+i*64+j]==(i<20 && j<50?font[FONT_IMAGE+(460+i)*256+80+j]:0xff));
    for (i=0;i<64;i++) assert(p[DIGIT_CLUT+i]==font[FONT_CLUT+i]);
}
static void clear_draw(void) { ne=nt=draws=digit_draws=icon_draws=digit_uploads=0; }
int main(int argc, char **argv) {
    int i,n,old_reads,old_waits,first,second,old_tile,new_tile; u32 off; u8 saved;
    assert(argc==4); n=readfile(argv[1],gage,sizeof(gage)); assert(n==110192);
    assert(readfile(argv[3],font,sizeof(font))==FONT_SIZE);
    assert(font_source_ok(font));
    saved=font[0x20184]; font[0x20184]^=1; assert(!font_source_ok(font)); font[0x20184]=saved;
    fixture_size=readfile(argv[2],resource,sizeof(resource)); hud_area=(char *)gage;
    /* Pick real model numbers from each resource's item lookup table. */
    first=word(resource+64)&0xffff;
    for(i=1;i<(int)word(resource+28);i++) if((word(resource+64+i*4)>>16)!=(word(resource+64)>>16)) break;
    assert(i<(int)word(resource+28)); second=word(resource+64+i*4)&0xffff;
    item_level_defs[1].file_number=first;
    item_level_defs[2].file_number=second;
    item_level_defs[151].file_number=first;
    counts[KF4_Q_ITEMS]=2; ids[KF4_Q_ITEMS][0]=1; ids[KF4_Q_ITEMS][1]=2;
    counts[KF4_Q_WEAPONS]=1; ids[KF4_Q_WEAPONS][0]=151; player_state.weapon=1;
    for (i=0;i<(int)word(resource+32);i++) {
        n=word(resource+64+4*(word(resource+28)+i))&0xffff;
        if (n>=1 && n<=90) { player_state.equipped_magic=n; break; }
    }
    assert(player_state.equipped_magic!=0);
    KF4QuickHud_ResetSession(); assert(resets==1); locked=1; KF4QuickHud_Update(); assert(opens==0); locked=0;
    file_slots[1].active=1; KF4QuickHud_Update(); assert(opens==0); file_slots[1].active=0;
    file_slots[0].pending=1; KF4QuickHud_Update(); assert(opens==0); file_slots[0].pending=0;
    assert(header_ok(resource,fixture_size));
    n=word(resource+44); putword(resource+44,2048); assert(!header_ok(resource,fixture_size)); putword(resource+44,n);
    n=word(resource+24); putword(resource+24,0xffffffff); assert(!header_ok(resource,fixture_size)); putword(resource+24,n);
    n=word(resource+64); putword(resource+64,(word(resource+24)<<16)|(n&0xffff)); assert(!header_ok(resource,fixture_size)); putword(resource+64,n);
    assert(!header_ok(resource,fixture_size-2048));
    off=word(gage+64); saved=gage[off]; gage[off]^=1; KF4QuickHud_Update(); assert(opens==0 && disabled); gage[off]=saved;
    KF4QuickHud_ProbeLoad(); missing=1; KF4QuickHud_Update(); assert(opens==1 && disabled); missing=0;
    KF4QuickHud_ProbeLoad(); short_at=reads+1; KF4QuickHud_Update(); assert(!probe_ready && closes==1); short_at=0;
    /* A bad native font must not disable the item HUD or upload stale digits. */
    saved=font[0x20184]; font[0x20184]^=1;
    KF4QuickHud_ProbeLoad(); KF4QuickHud_Update(); assert(probe_ready && !font_ready);
    item_counts.bytes[1]=12; clear_draw(); KF4QuickHud_ProbeDraw();
    assert(icon_draws==3 && !digit_draws && !digit_uploads && events[4+draws]==3);
    font[0x20184]=saved; clear_draw();
    KF4QuickHud_ProbeLoad(); KF4QuickHud_Update(); assert(probe_ready && cached_count>=1 && cached_count<=3);
    verify_tiles(); verify_font();
    assert(cached_slot(canonical(0,first))>=0 && cached_slot(canonical(0,second))>=0);
    old_reads=reads; old_waits=waits;
    item_counts.bytes[1]=12; item_counts.bytes[2]=255;
    KF4QuickHud_ProbeDraw(); assert(icon_draws==3 && digit_draws==2 && rendered_digits[0]==1 && rendered_digits[1]==2);
    assert(icons[0].y==369 && icons[1].y==384 && icons[2].y==369);
    assert(icons[1].w==32 && icons[1].h==40 && icons[1].a==128);
    clear_draw(); old_tile=active_tile(1);
    selected[KF4_Q_ITEMS]=1; new_tile=active_tile(1);
    assert(old_tile!=new_tile);
    KF4QuickHud_Update(); assert(reads==old_reads && waits==old_waits);
    assert(anim[1].old==old_tile && anim[1].current==new_tile && anim[1].age==0);
    KF4QuickHud_ProbeDraw(); assert(icon_draws==3 && digit_draws==3 && rendered_digits[0]==2 && rendered_digits[1]==5 && rendered_digits[2]==5 && icons[1].tile==old_tile && icons[1].a==128);
    clear_draw();
    for (i=1;i<ANIM_TICKS;i++) {
        KF4QuickHud_Update(); assert(anim[1].age==i);
        KF4QuickHud_ProbeDraw(); assert(icon_draws==4 && digit_draws==3 && rendered_digits[0]==2 && rendered_digits[1]==5 && rendered_digits[2]==5);
        assert(icons[1].tile==old_tile && icons[2].tile==new_tile);
        assert(icons[1].a==interpolate(128,0,i) && icons[2].a==interpolate(0,128,i));
        assert(icons[1].w==(32*interpolate(1000,600,i)+500)/1000);
        assert(icons[2].w==(32*interpolate(1300,1000,i)+500)/1000);
        clear_draw();
    }
    KF4QuickHud_Update(); assert(anim[1].age==ANIM_TICKS && anim[1].old==-1);
    KF4QuickHud_ProbeDraw(); assert(icon_draws==3 && icons[1].tile==new_tile && icons[1].w==32 && icons[1].h==40 && icons[1].a==128);
    assert(reads==old_reads && waits==old_waits && nt==2 && events[0]==1 && events[6+draws]==3 && digit_uploads==1 && events[4+icon_draws]==7 && events[5+icon_draws]==4);
    assert(tex0s[0]==0x2007DD05DD30B540UL && tex0s[1]==NATIVE_TEX0);
    for (i=1;i<=255;i++) {
        clear_draw(); item_counts.bytes[2]=i; KF4QuickHud_ProbeDraw();
        n=i>=100?3:i>=10?2:1;
        assert(digit_draws==n && digit_uploads==1 && events[6+draws]==3);
        assert(rendered_digits[n-1]==i%10);
        if (n>=2) assert(rendered_digits[n-2]==(i/10)%10);
        if (n>=3) assert(rendered_digits[0]==i/100);
    }
    clear_draw(); item_counts.bytes[2]=0; KF4QuickHud_ProbeDraw(); assert(digit_draws==0 && digit_uploads==0);
    item_counts.bytes[2]=255;
    font_ready=0; clear_draw(); KF4QuickHud_ProbeDraw(); assert(icon_draws==3 && digit_draws==0 && digit_uploads==0);
    font_ready=1;
    item_counts.bytes[2]=255;
    clear_draw(); hud_option[0]=0; KF4QuickHud_ProbeDraw(); assert(ne==0); hud_option[0]=1;
    hud_visible[0]=0; KF4QuickHud_ProbeDraw(); assert(ne==0); hud_visible[0]=1;
    game_status.paused=1; KF4QuickHud_ProbeDraw(); assert(ne==0); game_status.paused=0;
    /* Change a model mapping to a tile not cached. Busy drive must defer. */
    for(i=0;i<(int)word(resource+28);i++) {
        n=word(resource+64+i*4); if(cached_slot(n>>16)<0) break;
    }
    assert(i<(int)word(resource+28)); item_level_defs[2].file_number=n&0xffff;
    locked=1; KF4QuickHud_Update(); assert(reads==old_reads && cached_slot(n>>16)<0); locked=0;
    KF4QuickHud_Update(); assert(reads>old_reads && waits>old_waits && cached_slot(n>>16)>=0); verify_tiles();
    assert(anim[1].old==new_tile && cached_slot(new_tile)>=0 && anim[1].current==(n>>16));
    available=0; assert(active_tile(1)<0); available=1;
    /* Fill all fourteen assignments with distinct item/weapon tiles and
       three magic families; active channels must resolve within the set. */
    {
        int used[496]={0}, k=0, pair, tile, id, tab, slot, saved_reads;
        for (i=0;i<(int)word(resource+28) && k<11;i++) {
            pair=word(resource+64+4*i); tile=(u32)pair>>16;
            if (used[tile]) continue;
            used[tile]=1; tab=k<8?KF4_Q_ITEMS:KF4_Q_WEAPONS;
            slot=k<8?k:k-8; id=k<8?k+1:151+k-8;
            ids[tab][slot]=id; item_level_defs[id].file_number=pair&0xffff; k++;
        }
        assert(k==11);
        counts[KF4_Q_ITEMS]=8; counts[KF4_Q_WEAPONS]=3; counts[KF4_Q_MAGIC]=3;
        for (i=0;i<3;i++) ids[KF4_Q_MAGIC][i]=i+1;
        player_state.weapon=1; player_state.equipped_magic=1;
        KF4QuickHud_Update(); assert(cached_count>=11 && cached_count<=20); verify_tiles();
        saved_reads=reads;
        for (i=0;i<8;i++) { selected[KF4_Q_ITEMS]=i; KF4QuickHud_Update(); assert(cached_slot(active_tile(1))>=0); }
        for (i=0;i<3;i++) { player_state.weapon=i+1; player_state.equipped_magic=3*i+1; KF4QuickHud_Update(); assert(cached_slot(active_tile(2))>=0 && cached_slot(active_tile(0))>=0); }
        assert(reads==saved_reads);
        id=ids[KF4_Q_ITEMS][0]; ids[KF4_Q_ITEMS][0]=ids[KF4_Q_ITEMS][7]; ids[KF4_Q_ITEMS][7]=id;
        KF4QuickHud_Update(); assert(reads==saved_reads);
    }
    /* Rapid reversal keeps the outgoing current layer at its visible alpha
       and scale; ordinary changes never read from DVD. */
    selected[KF4_Q_ITEMS]=0; KF4QuickHud_Update();
    KF4QuickHud_Update(); KF4QuickHud_Update();
    old_tile=anim[1].current; i=anim[1].age;
    selected[KF4_Q_ITEMS]=1; KF4QuickHud_Update();
    assert(anim[1].old==old_tile && anim[1].old_alpha==interpolate(0,128,i));
    assert(anim[1].old_scale==interpolate(1300,1000,i));
    hud_visible[0]=0; KF4QuickHud_Update(); assert(!anim_initialized);
    hud_visible[0]=1; KF4QuickHud_Update(); assert(anim[1].age==ANIM_TICKS);
    /* The wrapper must update the cache/animation before calling the native
       draw, once, at the same boundary, forwarding the draw argument. */
    selected[KF4_Q_ITEMS]=0; KF4QuickHud_Update();
    assert(anim[1].age==0);
    old_reads=reads;
    KF4QuickHud_DrawFrame(1);
    assert(frame_calls==1 && frame_arg==1 && frame_age==1 && reads==old_reads);
    puts("PASS: single-call frame wrapper, update before draw, no extra reads");
    puts("PASS: dynamic ID lookup, deduplication, sector reads, DMA wait, busy deferral, no reads on cycle, native draw/restore");
    puts("PASS: 9-tick old/new animation, centered dimensions, raised magic/weapon, all 1..255 quantities, rapid reversal, visibility reset");
    puts("PASS: native PSMT4 digit packet, exact glyph indices and second CLUT, upload/draw/restore order, font failure isolation");
    clear_draw(); KF4QuickHud_DrawHud();
    assert(ne>1 && events[0]==8 && events[1]==1);
    hud_option[0]=0; clear_draw(); KF4QuickHud_DrawHud();
    assert(ne==1 && events[0]==8);
    hud_option[0]=1;
    puts("PASS: native HUD wrapper order and hidden QuickHUD passthrough");
    /* Exercise a real third-row cache rebuild: 14 assignments plus six
       distinct animation layers retained from an older loadout. Then force
       a cache miss with a small loadout to check actual packet shrinkage. */
    {
        u16 wanted[ATLAS_CAPACITY];
        int n, k, candidate, unused, used[496]={0};
        anim_initialized=0;
        n=desired_tiles(wanted);
        assert(n==14);
        for (i=0;i<n;i++) used[wanted[i]]=1;
        candidate=0;
        for (k=0;k<3;k++) {
            while (used[candidate]) candidate++;
            assert(candidate<(int)word(resource+24));
            anim[k].current=candidate; used[candidate++]=1;
            while (used[candidate]) candidate++;
            assert(candidate<(int)word(resource+24));
            anim[k].old=candidate; used[candidate++]=1;
            anim[k].age=2; anim[k].old_alpha=128; anim[k].old_scale=1000;
        }
        anim_initialized=1;
        n=desired_tiles(wanted); assert(n==20);
        KF4QuickHud_Update(); assert(cached_count==20);
        verify_tiles(); assert(word(probe_table+32+0x64)==96);
        for (i=0;i<n;i++) assert(cached_slot(wanted[i])>=0);
        /* Choose a missing tile mapped to an item. */
        unused=-1;
        for (i=0;i<(int)word(resource+28);i++) {
            u32 pair=word(resource+64+i*4);
            if (cached_slot(pair>>16)<0) { unused=pair&0xffff; break; }
        }
        assert(unused>=0);
        counts[KF4_Q_ITEMS]=1; counts[KF4_Q_WEAPONS]=0; counts[KF4_Q_MAGIC]=0;
        ids[KF4_Q_ITEMS][0]=1; selected[KF4_Q_ITEMS]=0;
        item_level_defs[1].file_number=unused;
        anim_initialized=0;
        KF4QuickHud_Update(); assert(cached_count==3);
        verify_tiles(); assert(word(probe_table+32+0x64)==32);
        old_reads=reads; old_waits=waits;
        KF4QuickHud_Update(); assert(reads==old_reads && waits==old_waits);
        clear_draw(); KF4QuickHud_ProbeDraw(); assert(icon_draws==3);
        puts("PASS: real 20-tile cache rebuild, three-row upload, shrink to one row, cached draws unchanged");
    }
    /* Force all valid upload heights, including shrink/grow transitions.
       No GS emulation: this verifies exact serialized transfer lengths. */
    for (i=0;i<=ATLAS_CAPACITY;i++) {
        finish_atlas_packet(i); verify_atlas_packet(i);
        finish_atlas_packet(ATLAS_CAPACITY-i); verify_atlas_packet(ATLAS_CAPACITY-i);
    }
    {
        u16 list[ATLAS_CAPACITY]; int n=0;
        for (i=22;i>=0;i--) insert_tile(list,&n,i);
        assert(n==23);
        for (i=0;i<23;i++) assert(list[i]==i);
        insert_tile(list,&n,7); assert(n==23);
        insert_tile(list,&n,23); assert(n==24);
        insert_tile(list,&n,24); assert(n==24);
    }
    puts("PASS: 24-cell RAM bound, 0..24 occupancy, 32/64/96-row DMA and CLUT placement");
    return 0;
}
