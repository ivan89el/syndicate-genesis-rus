/* Agent panels on the team/equipment/mods screens, from agent_panel.s: the selected agent's frame, mod
   icons, the body figure with its mods, portraits, weapon slots and icons, button prompts, scrolling
   credits. ROM 0x2B77C: panel x by agent; 0x2B784: tile offset by mod level. */
#include <string.h>
#include "render.h"
#include "draw.h"

extern short sel_agent;
extern uint16_t panel_attr;
extern short body_shown, body_wanted, portrait_shown, portrait_wanted;
extern short weapon_icon_shown, weapon_icon_wanted;

static uint16_t panel_x(short agent)
{
    return ROM16(0x2B77C + agent * 2);
}

static uint16_t level_tile(short level)
{
    return ROM16(0x2B784 + level * 2 - 2);
}

/* Port: sprites from the menu tiles (ROM 0x1C07D0 at tile 2) */
static void from_menu_tiles(void)
{
    sprite_source(host_sheet(0x1C07D0), 2);
}

/* DrawSelAgentFrame (00B1DC): on alternate ticks, the frame of the selected agent's panel (9 columns of 3
   cells, tiles from 0x56 with the agent as palette) into the plane at VRAM 0xEB00 + the panel's x. */
void DrawSelAgentFrame(void)
{
    uint32_t cmd;
    uint16_t t;
    int i;
    if ((clock_ticks >> 8) & 1)
        return;
    cmd = 0x6B000003 + ((uint32_t)(panel_x(sel_agent) >> 2) << 16);
    t = (uint16_t)((((uint16_t)sel_agent >> 3) | ((uint16_t)sel_agent << 13)) + 0x56);
    for (i = 0; i < 9; i++, cmd += 0x20000) {
        /* words 0x80 bytes apart: down a column */
        vram_w16(cmd_addr(cmd), t++);
        vram_w16((uint16_t)(cmd_addr(cmd) + 0x80), t++);
        vram_w16((uint16_t)(cmd_addr(cmd) + 0x100), t++);
    }
}

/* mod_cell (00B242): a mod icon as a tile_buf cell at x, row + 22 of the agent's panel: tile plus the
   level's offset, high priority. */
static void mod_cell(short agent, short level, short x, short row, uint16_t tile)
{
    uint8_t *p = (uint8_t *)tile_buf + (uint16_t)(((row + 22) * 40 + x) * 2) + (panel_x(agent) >> 2);
    *(uint16_t *)p = (uint16_t)(tile + level_tile(level) + 0x8000);
}

/* mod_sprite (00B282): a mod icon sprite at x + the agent's panel x, y + 0xB0. */
static void mod_sprite(short agent, short level, uint32_t piece, short x, short y, uint16_t tile)
{
    from_menu_tiles();
    queue_sprite(piece, (short)(panel_x(agent) + x), (short)(y + 0xB0), (uint16_t)(tile + level_tile(level)));
    sprite_source(-1, 0);
}

/* ClearAgentPanel (00B2AE): the empty-panel sprites of an agent. */
void ClearAgentPanel(short agent)
{
    struct spr s;
    int i;
    s.x = (int16_t)(0x28 + panel_x(agent));
    s.y = 0xB4;
    s.attr = 0x71;
    s.piece = 0x6C0;
    from_menu_tiles();
    spr_q(&s);
    s.x -= 0x20;
    s.attr = 0x77;
    s.piece = 0x6A0;
    spr_hw(&s);
    for (i = 0; i < 3; i++) {
        s.x += 8;
        s.piece -= 4;
        spr_hw(&s);
    }
    sprite_source(-1, 0);
}

void DrawBrainMod(short agent, short level)
{
    mod_cell(agent, level, 6, 0, 0x7C);
}

void DrawEyesMod(short agent, short level)
{
    mod_cell(agent, level, 6, 1, 0x7D);
}

void DrawHeartMod(short agent, short level)
{
    mod_sprite(agent, level, 0x69C, 0x34, 5, 0x7E);
}

void DrawChestMod(short agent, short level)
{
    mod_sprite(agent, level, 0x69C, 0x34, 5, 0x7F);
}

void DrawArmsMod(short agent, short level)
{
    mod_sprite(agent, level, 0x6AC, 0x2E, 5, 0x80);
}

void DrawLegsMod(short agent, short level)
{
    mod_sprite(agent, level, 0x6AC, 0x2E, 0xD, 0x82);
}

/* DrawPanelWeapon (00B350): weapon icon (ROM 0x2B78A by item_sprite_kind) in the agent's panel: slots
   0-3 as two cells in tile_buf, the others as sprites below. */
void DrawPanelWeapon(short agent, short slot, short type)
{
    uint16_t t;
    if (type <= 0)
        return;
    t = ROM16(0x2B78A + (type < 57 ? item_sprite_kind[type] : 0) * 2);
    if ((uint16_t)slot < 4) {
        uint16_t *p = (uint16_t *)((uint8_t *)tile_buf + 0x6E0 + (panel_x(agent) >> 2) + (slot + 1) * 2);
        p[0] = (uint16_t)(t + 0x8079);
        p[40] = (uint16_t)(t + 0x807A);
        return;
    }
    from_menu_tiles();
    queue_sprite(0x69C, (short)(panel_x(agent) + (slot & 3) * 8 + 8), 0xBD, (uint16_t)(t + 0x7B));
    sprite_source(-1, 0);
}

/* UploadBodyGfx (00B3D4): when body_wanted changed, unpack the body figure tiles (ROM 0x1DC81C male,
   0x1DDD6C female) at panel_attr. */
void UploadBodyGfx(void)
{
    uint32_t a;
    if (body_wanted < 0 || body_wanted == body_shown)
        return;
    body_shown = body_wanted;
    a = body_wanted ? 0x1DDD6C : 0x1DC81C;
    unpack_tiles_at(a + (int16_t)ROM16(a), panel_attr & 0x7FF);
}

/* body_gfx (00B4FA): the body figure data shown (female when body_shown > 0). */
static uint32_t body_gfx(void)
{
    return body_shown > 0 ? 0x1DDD6C : 0x1DC81C;
}

/* Port: sprites from the body figure shown (at panel_attr, as UploadBodyGfx unpacks it) */
static void from_body(void)
{
    uint32_t a = body_gfx();
    sprite_source(host_sheet(a + (int16_t)ROM16(a)), panel_attr & 0x7FF);
}

/* ClearModDisplay (00B414): the bare body figure as sprites at 0xCA, 0xB0. */
void ClearModDisplay(void)
{
    struct spr s;
    uint32_t a = body_gfx();
    s.piece = a + (int16_t)ROM16(a + 2);
    from_body();
    for (;;) {
        s.x = (int16_t)(0xCA + spr_word(&s));
        if (s.x < 0)
            break;
        s.y = (int16_t)(0xB0 + spr_word(&s));
        s.attr = panel_attr;
        spr_hw(&s);
    }
    sprite_source(-1, 0);
}

static void show_mod(short level, uint16_t tile, short x, short y)
{
    tile = (uint16_t)(tile + level * 4);
    if (level == 3)
        tile -= 0x2000;
    sprite_source(host_sheet(0x1DC5EC), 0x692); /* the panel extras, at 0x692 */
    queue_sprite(0x6B0, x, y, tile);
    sprite_source(-1, 0);
}

/* ShowBrainMod (00B43E) / ShowEyesMod / ShowHeartMod: the mod sprite on the figure (level 3 on palette
   line 2). */
void ShowBrainMod(short level)
{
    show_mod(level, 0x668E, 0x49, 0x2A);
}

void ShowEyesMod(short level)
{
    show_mod(level, 0x669A, 0x49, 0x2E);
}

void ShowHeartMod(short level)
{
    show_mod(level, 0x66A6, 0x4A, 0x43);
}

/* show_body_mod (00B4B4): pieces of body part `part` (table offset) for the level on the figure. */
static void show_body_mod(short part, short level)
{
    uint32_t a = body_gfx();
    int16_t y0 = (int16_t)(ROM16(a + part) + 0xB0);
    uint16_t ofs;
    struct spr s;
    a += (int16_t)ROM16(a + part + 2);
    ofs = (uint16_t)((uint16_t)(level - 1) * ROM16(a));
    s.piece = a + 2;
    from_body();
    for (;;) {
        s.x = (int16_t)(0xCA + spr_word(&s));
        if (s.x < 0)
            break;
        s.y = (int16_t)(y0 + spr_word(&s));
        s.attr = (uint16_t)(ofs + panel_attr);
        if (level == 3)
            s.attr -= 0x2000;
        spr_hw(&s);
    }
    sprite_source(-1, 0);
}

void ShowChestMod(short level)
{
    show_body_mod(8, level);
}

void ShowArmsMod(short level)
{
    show_body_mod(4, level);
}

void ShowLegsMod(short level)
{
    show_body_mod(0xC, level);
}

/* UploadPortraitGfx (00B510): when portrait_wanted changed, unpack the portrait set (ROM 0x1DEF60, male or
   female) at tile 0x790. */
void UploadPortraitGfx(void)
{
    uint16_t o;
    if (portrait_wanted < 0 || portrait_wanted == portrait_shown)
        return;
    portrait_shown = portrait_wanted;
    o = portrait_wanted ? 2 : 0;
    unpack_tiles_at(0x1DEF60 + (int16_t)ROM16(0x1DEF60 + 2 + o), 0x790);
}

/* portrait_part (00B618): sprites of portrait part `part` (+ fem for the female set) at 0x185, 0xB9; each
   part picks one of the two attributes (attrs[0] dim, attrs[1] colour). */
static void portrait_part(short part, short fem, const uint16_t attrs[2])
{
    uint32_t a = 0x1DEF60;
    int16_t sel;
    uint16_t t;
    struct spr s;
    part += fem;
    s.piece = a + (int16_t)ROM16(a + 6 + part);
    sel = spr_word(&s);
    if (sel < 0)
        return;
    t = (uint16_t)(attrs[(sel >> 1) & 1] + 0x770);
    s.x = (int16_t)(0x185 + spr_word(&s));
    s.y = 0xB9;
    do {
        s.y += spr_word(&s);
        s.attr = t;
        /* port: the parts (ROM 0x1DEF60 + (0x1DEF60) at 0x770) or the male or female set (at 0x790) */
        if (((t + bus_read16(s.piece + 2)) & 0x7FF) < 0x790)
            sprite_source(host_sheet(a + (int16_t)ROM16(a)), 0x770);
        else
            sprite_source(host_sheet(a + (int16_t)ROM16(a + 2 + (portrait_shown ? 2 : 0))), 0x790);
        spr_hw(&s);
        s.x += spr_word(&s);
    } while (s.x >= 0);
    sprite_source(-1, 0);
}

/* DrawPortrait (00B548): build the face from parts chosen by the mod bits once the right set is loaded.
   mods < 0 (dead) dims it. */
void DrawPortrait(short female, short mods, short colour)
{
    uint16_t attrs[2];
    short fem = female ? 2 : 0;
    uint16_t m = (uint16_t)mods;
    short p;

    portrait_wanted = female ? 1 : 0;
    if (portrait_wanted != portrait_shown)
        return;
    if (colour < 0)
        colour = 3;
    attrs[1] = (uint16_t)(((uint16_t)colour >> 3) | ((uint16_t)colour << 13));
    attrs[0] = mods < 0 ? 0x6000 : 0;
    portrait_part(0, fem, attrs);
    if (m & 2)
        portrait_part((m & 1) ? 8 : 4, fem, attrs);
    portrait_part((m & 4) ? 0x10 : 0xC, fem, attrs);
    portrait_part((m & 0x18) ? 0x14 : 0x18, fem, attrs);
    portrait_part((short)(0x1C + ((m & 0x60) >> 3)), fem, attrs);
    portrait_part(0x2C, fem, attrs);
    if (!(m & 0x200))
        portrait_part((short)(0x30 + ((m & 0x180) >> 5)), fem, attrs);
    if (!(m & 0x7000)) {
        p = (m & 2) ? 0x54 : 0x50;
        portrait_part(p, fem, attrs);
    }
    portrait_part((short)(0x40 + ((m & 0xC00) >> 8)), fem, attrs);
}

static const int16_t slot_x[8] = {0x75, 0x8A, 0x9F, 0xB4, 0x75, 0x8A, 0x9F, 0xB4};
static const int16_t slot_y[8] = {0x7D, 0x7D, 0x7D, 0x7D, 0x8E, 0x8E, 0x8E, 0x8E};

/* DrawWeaponSlot (00B648): the weapon icon sprite in one of the 8 slots; type 0 or less: the empty icon. */
void DrawWeaponSlot(short slot, short type)
{
    short t = type;
    if (type <= 0) /* the original's empty icon (piece 0x6C0, tile 0x664): no tiles are loaded there */
        return;
    from_menu_tiles();
    if (t == 0x11)
        t = 0xC;
    else if (t == 0x14)
        t = 0xD;
    else if ((uint16_t)t > 0xA)
        t--;
    queue_sprite(0x6C0, slot_x[slot & 7], slot_y[slot & 7], (uint16_t)(t * 6 + 0x7E));
    sprite_source(-1, 0);
}

/* DrawWeaponIcon (00B6C8): once that icon is uploaded, map the 8 x 5 cells of the large weapon picture
   into tile_buf (row 8, column 28). */
void DrawWeaponIcon(short type)
{
    uint16_t t, *p;
    int c, r;
    weapon_icon_wanted = type;
    if (type <= 0 || type != weapon_icon_shown)
        return;
    t = (uint16_t)(ROM16(0x1DA7A2 + type * 4 - 4) + 0x66A);
    p = tile_buf + (0x280 + 0x38) / 2;
    for (c = 0; c < 8; c++, p++)
        for (r = 0; r < 5; r++)
            p[r * 40] = t++;
}

/* UploadWeaponIcon (00B736): when weapon_icon_wanted changed, unpack the large weapon picture (ROM
   0x1DA7A2) at tile 0x66A. */
void UploadWeaponIcon(void)
{
    short w = weapon_icon_wanted;
    if (w <= 0 || w == weapon_icon_shown)
        return;
    weapon_icon_shown = w;
    unpack_tiles_at(0x1DA7A2 + (int16_t)ROM16(0x1DA7A2 + w * 4 - 2), 0x66A);
}

/* DrawButtonIcon (00B76C): button prompt sprite (1 at x 0xCC, others at 0x129; negative = pressed). */
void DrawButtonIcon(short n)
{
    short a = n < 0 ? (short)-n : n;
    short x = a == 1 ? 0xCC : 0x129;
    uint16_t t = a == 1 ? 0x2026 : 0x202F;
    if (n < 0)
        t = 0x2002;
    from_menu_tiles();
    queue_sprite(0x6C4, x, 0x91, t);
    sprite_source(-1, 0);
}

/* PassDrawCursor (00B7A4): the cursor sprite at cell x, y. */
void PassDrawCursor(short x, short y)
{
    from_menu_tiles();
    queue_sprite(0x6C4, (short)(x * 8 - 6), (short)(y * 8 - 9), 0xE002);
    sprite_source(-1, 0);
}

/* ScrollText (00B7C0): scroll plane A up a line every 2 frames, printing the next text line centred every
   16 lines (a leading 1 = large font, 0 = empty line), until a negative byte. */
void ScrollText(char *text)
{
    short count = 0;
    plane_a_attr = 0xE00;
    do {
        if (--count <= 0) {
            short rows = 1;
            memset(tile_buf, 0, 160);
            count = 16;
            if (*text <= 0)
                text++;
            else {
                short font = 8, big = 0;
                uint16_t n;
                if (*text == 1) {
                    text++;
                    font = 0x18;
                    big = 1;
                }
                n = (uint16_t)strlen(text);
                TextAt((short)(0x14 - (short)((uint16_t)(n << big) >> 1)), 0);
                Print(font, text);
                text += n + 1;
            }
            upload_plane_rows(0, rows);
            plane_a_attr = (uint16_t)(((plane_a_attr + 0x100) & 0x1FFF) | (plane_a_attr & ~0x1FFF));
        }
        vscroll_a = (int16_t)((vscroll_a + 1) & 0x1FF);
        WaitVBlankAll();
        WaitVBlankAll();
        RefreshVdp();
    } while (*text >= 0);
}
