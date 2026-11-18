/* Cursor movement and map cells, from move.s. Map coordinates: 0x70-0x5F8F playable, the high byte is
   the tile (96x96 tiles, a list head per tile in _grid), the low byte the position inside it. */
#include "sys.h"
#include "move.h"

extern short cursor_x, cursor_y;
extern char double_move;
extern short grid[];
extern char objects[];
extern short sin_table[], cos_table[];
extern short Angle(short dx, short dy);

static short scaled(short r, short t)
{
    if (t < 0)
        return (short)-(short)(((uint32_t)(unsigned short)r * (unsigned short)-t) >> 8);
    return (short)(((uint32_t)(unsigned short)r * (unsigned short)t) >> 8);
}

static int off_map(short v)
{
    return (unsigned short)(v - 0x70) >= 0x5F20;
}

/* StepCursorToward (005280): move the cursor by speed towards (dx, dy), or by (dx, dy) when that is
   nearer (returns -1); returns the direction. No map limits (unused). */
short StepCursorToward(short speed, short dx, short dy)
{
    short dir;
    if ((uint32_t)((unsigned short)speed * (unsigned short)speed) > (uint32_t)(dx * dx + dy * dy)) {
        cursor_x += dx;
        cursor_y += dy;
        return -1;
    }
    dir = Angle(dx, dy);
    cursor_x += scaled(speed, sin_table[(unsigned char)dir]);
    cursor_y += scaled(speed, cos_table[(unsigned char)dir]);
    return dir;
}

/* The direction turned 90 degrees to slide along the map edge the step would cross. */
static short slide(short dir, int below)
{
    uint8_t d = (uint8_t)dir;
    if (below ? (dir & 0x20) : !(dir & 0x20))
        d -= 0x40;
    else
        d += 0x40;
    return (short)((dir & 0xFF00) | d);
}

/* MoveCursorToward (0052F6): as StepCursorToward, but a step off the map is refused and returns the
   direction turned 90 degrees. */
short MoveCursorToward(short speed, short dx, short dy)
{
    short dir, x, y, t;
    if ((uint32_t)((unsigned short)speed * (unsigned short)speed) > (uint32_t)(dx * dx + dy * dy)) {
        cursor_x += dx;
        cursor_y += dy;
        return -1;
    }
    dir = Angle(dx, dy);
    x = cursor_x + scaled(speed, sin_table[(unsigned char)dir]);
    y = cursor_y + scaled(speed, cos_table[(unsigned char)dir]);
    t = x - 0x70;
    if ((unsigned short)t < 0x5F20) {
        t = y - 0x70;
        if ((unsigned short)t < 0x5F20) {
            cursor_x = x;
            cursor_y = y;
            return dir;
        }
    }
    /* signed compare of the failing coordinate - 0x70 with 0x5F20 */
    return slide(dir, t < 0x5F20);
}

/* MoveCursor (0053B2): move the cursor by speed in direction dir within the map; returns -1, or dir
   turned 90 degrees if the step would leave the map. */
short MoveCursor(short speed, short dir)
{
    short x, y;
    uint8_t d;
    y = cursor_y + scaled(speed, cos_table[(unsigned char)dir]);
    x = cursor_x + scaled(speed, sin_table[(unsigned char)dir]);
    if (!off_map(x) && !off_map(y)) {
        cursor_x = x;
        cursor_y = y;
        return -1;
    }
    d = (uint8_t)dir;
    d = (dir & 0x20) ? d - 0x40 : d + 0x40;
    return (short)((dir & 0xFF00) | d);
}

/* MoveCursorFast (0053A0): MoveCursor at double speed when double_move. */
short MoveCursorFast(short speed, short dir)
{
    return MoveCursor(double_move ? speed * 2 : speed, dir);
}

/* OffMap (005422): -1 if (x, y) is outside the playable map, else 0 (unused). */
short OffMap(short x, short y)
{
    return off_map(x) || off_map(y) ? -1 : 0;
}

/* CursorOffMap (005444) */
short CursorOffMap(void)
{
    return OffMap(cursor_x, cursor_y);
}

static unsigned tile_index(short x, short y)
{
    return (unsigned)((unsigned short)y >> 8) * 96 + ((unsigned short)x >> 8);
}

/* MoveObject (005466): clamp to 0-0x5FFF and store x, y; when the tile changes, move the object from its
   old tile's list (flags bit 2 = listed) to the head of the new one. */
void MoveObject(void *obj, short x, short y)
{
    struct obj *o = obj;
    unsigned nt, ot;
    unsigned short id;

    if ((unsigned short)x > 0x5FFF)
        x = x > 0x5FFF ? 0x5FFF : 0;
    if ((unsigned short)y > 0x5FFF)
        y = y > 0x5FFF ? 0x5FFF : 0;
    nt = tile_index(x, y);
    ot = tile_index(o->x, o->y);
    if (nt != ot) {
        if (o->flags & 4) {
            if (o->prev)
                ((struct obj *)(objects + o->prev))->next = o->next;
            else
                grid[ot] = o->next;
            if (o->next)
                ((struct obj *)(objects + o->next))->prev = o->prev;
        }
        id = (unsigned short)((char *)o - objects);
        o->prev = 0;
        o->next = grid[nt];
        if (o->next)
            ((struct obj *)(objects + o->next))->prev = id;
        grid[nt] = id;
        o->flags |= 4;
    }
    o->x = x;
    o->y = y;
}

/* CanStandAt (00551C): 0 off the map or on a tile holding an object of type 0x26; else by the tile's shape
   in tile_map: 1 = walkable, half and diagonal shapes test the position inside the tile. */
short CanStandAt(short x, short y)
{
    static const signed char shapes[42] = {
        1, 2, 0, 3, 4, 5, 2, 0, 3, 4, 5, 1, 1, 1, 1, 1, 1, 2, 0, 3, 4,
        5, 1, 1, 1, 1, 6, 7, 8, 1, 2, 3, 4, 5, 1, 1, 1, 1, 2, 3, 4, 5,
    };
    unsigned short id;
    uint8_t lx = (uint8_t)x, ly = (uint8_t)y, shape;

    if (off_map(x) || off_map(y))
        return 0;
    for (id = grid[tile_index(x, y)]; id; id = ((struct obj *)(objects + id))->next)
        if (((struct obj *)(objects + id))->type == 0x26)
            return 0;
    shape = TILE_SHAPE(x, y);
    if (shape >= sizeof shapes)
        return 1;
    switch (shapes[shape]) {
    case 1:
        return 1;
    case 0:
        return 0;
    case 2:
        return ly >= lx;
    case 3:
        return (uint8_t)~ly <= lx;
    case 4:
        return (uint8_t)~ly >= lx;
    case 5:
        return ly <= lx;
    case 6:
        if ((uint8_t)(lx - 0x50) >= 0xA0)
            return 1;
        break;
    case 7:
        if (lx <= 0x90)
            return 1;
        break;
    case 8:
        if (lx >= 0x70)
            return 1;
        break;
    }
    return (uint8_t)(ly - 0x30) >= 0xC0;
}
