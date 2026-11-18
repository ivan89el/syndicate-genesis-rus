/* Maths helpers, from maths.s: distances, the random generator, the sine/cosine tables (256 steps per
   turn, 1.0 = 256) and cursor moves along a direction. */
#include "sys.h"
#include "maths.h"

extern short rng_seed;
extern short cursor_x, cursor_y;
extern char double_move;
extern void AimAt(struct obj *p, short x, short y);

short sin_table[256] = {
    0, 6, 12, 18, 25, 31, 37, 43, 49, 56, 62, 68, 74, 80, 86, 92,
    97, 103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176,
    181, 185, 189, 193, 197, 201, 205, 209, 212, 216, 219, 222, 225, 228, 231, 234,
    236, 238, 241, 243, 244, 246, 248, 249, 251, 252, 253, 254, 254, 255, 255, 255,
    256, 255, 255, 255, 254, 254, 253, 252, 251, 249, 248, 246, 244, 243, 241, 238,
    236, 234, 231, 228, 225, 222, 219, 216, 212, 209, 205, 201, 197, 193, 189, 185,
    181, 176, 171, 167, 162, 157, 152, 147, 142, 136, 131, 126, 120, 115, 109, 103,
    97, 92, 86, 80, 74, 68, 62, 56, 49, 43, 37, 31, 25, 18, 12, 6,
    0, -6, -12, -18, -25, -31, -37, -43, -49, -56, -62, -68, -74, -80, -86, -92,
    -97, -103, -109, -115, -120, -126, -131, -136, -142, -147, -152, -157, -162, -167, -171, -176,
    -181, -185, -189, -193, -197, -201, -205, -209, -212, -216, -219, -222, -225, -228, -231, -234,
    -236, -238, -241, -243, -244, -246, -248, -249, -251, -252, -253, -254, -254, -255, -255, -255,
    -256, -255, -255, -255, -254, -254, -253, -252, -251, -249, -248, -246, -244, -243, -241, -238,
    -236, -234, -231, -228, -225, -222, -219, -216, -212, -209, -205, -201, -197, -193, -189, -185,
    -181, -176, -171, -167, -162, -157, -152, -147, -142, -136, -131, -126, -120, -115, -109, -103,
    -97, -92, -86, -80, -74, -68, -62, -56, -49, -43, -37, -31, -25, -18, -12, -6,
};

short cos_table[256];

/* The cosine table is the sine table a quarter turn on. */
__attribute__((constructor)) static void init_cos(void)
{
    int i;
    for (i = 0; i < 256; i++)
        cos_table[i] = sin_table[(i + 64) & 255];
}

/* Distance (005658): isqrt(dx * dx + dy * dy). */
unsigned short Distance(short dx, short dy)
{
    return (unsigned short)isqrt((uint32_t)(dx * dx) + (uint32_t)(dy * dy));
}

/* DistanceSq (005668) */
uint32_t DistanceSq(short dx, short dy)
{
    return (uint32_t)(dx * dx) + (uint32_t)(dy * dy);
}

/* FollowersAimAt (005676): AimAt(cmd target) for every person whose leader is p. */
void FollowersAimAt(struct obj *p, struct syndicate *cmd)
{
    unsigned short id = (unsigned short)((char *)p - objects);
    int i;
    for (i = 0; i < 128; i++)
        if (agents[i].leader == id)
            AimAt(&agents[i], cmd->arg0, cmd->arg1);
}

static unsigned short rng_step(void)
{
    rng_seed = (short)(rng_seed * 0x2479 + 0x24DF);
    return (unsigned short)rng_seed;
}

/* Random (0056B2): step the generator; |seed| mod n (0xFFFF when the seed is 0x8000: divu overflows). */
unsigned short Random(short n)
{
    unsigned short v = rng_step();
    if (v & 0x8000)
        v = (unsigned short)-v;
    if (v == 0x8000)
        return 0xFFFF;
    return v % (unsigned short)n;
}

/* RandomStep (0056D4) */
short RandomStep(void)
{
    return (short)rng_step();
}

static short scaled(short r, short t)
{
    if (t < 0)
        return (short)-(short)(((uint32_t)(unsigned short)r * (unsigned short)-t) >> 8);
    return (short)(((uint32_t)(unsigned short)r * (unsigned short)t) >> 8);
}

static void move_cursor(short speed, unsigned char dir)
{
    cursor_x += scaled(speed, sin_table[dir]);
    cursor_y += scaled(speed, cos_table[dir]);
}

/* MoveCursorDirFast (0056EA): MoveCursorDir at double speed when double_move (unused). */
void MoveCursorDirFast(short speed, unsigned char dir)
{
    move_cursor(double_move ? speed * 2 : speed, dir);
}

/* MoveCursorDir (0056FC): cursor += speed * (sin, cos)(dir) / 256. */
void MoveCursorDir(short speed, unsigned char dir)
{
    move_cursor(speed, dir);
}

/* SinScaled (00573C): r * sin(angle) / 256. */
short SinScaled(short r, unsigned char angle)
{
    return scaled(r, sin_table[angle]);
}

/* CosScaled (00595C): r * cos(angle) / 256. */
short CosScaled(short r, unsigned char angle)
{
    return scaled(r, cos_table[angle]);
}
