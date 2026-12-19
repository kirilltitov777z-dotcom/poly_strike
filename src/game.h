/* game.h - shared types, globals and subsystem interface */
#ifndef PS_GAME_H
#define PS_GAME_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <string.h>
#include "psmath.h"

#define MAX_BOTS      8
#define MAX_NADES     16
#define MAX_SHELLS    16
#define MAX_TRACERS   32
#define MAX_PARTICLES 72
#define MAX_WAYPOINTS 128

/* game states */
enum { ST_MENU, ST_PLAY, ST_ROUNDEND, ST_PAUSE };
/* maps */
enum { MAP_MIRAGE, MAP_BHOP, MAP_SURF };
/* modes */
enum { MODE_BOMB, MODE_DM, MODE_DUMMY };
/* teams */
enum { TEAM_T, TEAM_CT };
/* bot states */
enum { B_PATROL, B_ATTACK, B_PLANT, B_DEFUSE, B_DEAD };
/* weapon ids */
enum {
    W_AK=0,W_M4A1S,W_GALIL,W_FAMAS,W_AWP,W_SSG08,W_DEAGLE,W_USPS,
    W_GLOCK,W_TEC9,W_MP5,W_P90,W_XM1014,W_UZI,W_KNIFE,W_PAN,
    W_COUNT
};
/* nade types */
enum { N_HE, N_FLASH, N_SMOKE };
/* texture slots */
enum { TEX_SAND, TEX_BRICK, TEX_PLASTER, TEX_WOOD, TEX_METAL, TEX_FLOOR, TEX_DIRT, TEX_GRATE, TEX_COUNT };

typedef struct { Vec3 mn, mx; int tex; int solid; int alive; int hp; int crate; } Box;
typedef struct { float x1,z1,x2,z2; } RadarSeg;

typedef struct {
    Vec3 pos, vel;
    float yaw, pitch;
    int onGround;
    int health, armor, helmet, money;
    int team, alive, hasKit;
    int kills, deaths, damage;
    int nades[3], selNade;
    int slot;                 /* currently equipped weapon id */
    int primary, secondary;   /* owned guns */
    int ammo[W_COUNT], reserve[W_COUNT];
    int reloading; float reloadT, fireT, recoil, viewKick, bob, bobT;
    float flash;              /* flashbang blindness seconds */
    int defusing;
    float style, styleDecay;
    int styleKills;
    int bhopCombo;
    float lastBhop;
} Player;

typedef struct {
    Vec3 pos, vel; float yaw, pitch;
    int team, alive, health, armor, helmet;
    int state, wp, target, weapon, ammo, reserve, reloading;
    float fireT, reloadT, thinkT, bob, damage;
    int kills, deaths;
} Bot;

typedef struct { int planted, ticking; float timer; Vec3 pos; int site; } Bomb;
typedef struct { int active, type; Vec3 pos, vel; float t; } Nade;
typedef struct { int active; Vec3 a,b; float life; } Tracer;
typedef struct { int active; Vec3 pos, vel; float life, spin; int tex; } Shell;
typedef struct { int active; Vec3 pos, vel; float life, size; float r,g,b; } Particle;

typedef struct {
    int state, map, mode, numBots, difficulty, side;
    int round, scoreT, scoreCT, roundTime;
    Player p;
    Bot bots[MAX_BOTS];
    Bomb bomb;
    Nade nades[MAX_NADES];
    Tracer tracers[MAX_TRACERS];
    Shell shells[MAX_SHELLS];
    Particle particles[MAX_PARTICLES];
    float time, dt, fps, speed, muzzle;
    float smokeT; Vec3 smokePos;
    int buyOpen, scoreOpen, menuSel, subMenu, settingsSel;
    float sens, volume;
    int quality, fullscreen, fpsCap, vsync;
    float introT, hitMarker, damageDir;
    int lastKiller;
    char msg[64]; float msgT;
} Game;

extern Game G;
extern SDL_Window *g_win;
extern GLuint g_tex[TEX_COUNT];
extern GLuint g_fontTex;

/* subsystem init / tick */
void inputInit(void);
void inputPoll(void);
int  keyDown(int scancode);
int  keyHit(int scancode);
void mouseDelta(int *dx, int *dy);
void mouseButton(int *l, int *r, int *lhit, int *rhit);
void inputLock(int on);

void audioInit(void);
void audioTick(void);
void sfx(int id);
enum { SF_SHOT,SF_SILENCED,SF_RELOAD,SF_STEP,SF_KNIFE,SF_BEEP,SF_HIT,SF_HEAD,
       SF_EXPLODE,SF_PLANT,SF_DEFUSE,SF_FLASH,SF_PAN,SF_AWP,SF_DIE,SF_BUY,SF_HURT };

void texInit(void);
void fontInit(void);

void worldInit(int map);
void worldRender(void);
void worldRebuild(void);
int  worldMove(Vec3 *pos, Vec3 delta, float radius, float height, int *ground);
int  worldRay(Vec3 o, Vec3 d, float maxd, Vec3 *hit, Vec3 *nrm, int *tex, float *dist);
int  worldVisible(Vec3 a, Vec3 b);
void worldSpawn(int team, Vec3 *pos, float *yaw);
Vec3* worldWaypoints(int *count);
void worldHitBox(Vec3 p, int dmg);
int  worldRadar(RadarSeg *out, int max);
int  worldInSite(Vec3 p, int *site);

void playerInit(void);
void playerTick(void);
Vec3 playerViewDir(void);
void playerHurt(float dmg, int fromFront);

void weaponsInit(void);
void weaponsTick(void);
void weaponFire(void);
void weaponReload(void);
void weaponDrawView(void);
void drawWeaponWorld(int id, Vec3 pos, float yaw, float pitch);
void grenadeThrow(int type);
const char* weaponName(int id);
int  weaponPrice(int id);

void botsInit(void);
void botsTick(void);
void botsDraw(void);
void botHurt(int i, float dmg, Vec3 from, int head);

void gameInit(void);
void gameTick(void);
void gameDraw(void);
void roundReset(void);

void renderInit(void);
void renderFrame(void);
void drawText(float x, float y, float size, const char *s, float r,float g,float b,float a);
float textWidth(const char *s, float size);
void drawRect(float x,float y,float w,float h,float r,float g,float b,float a);
void hudDraw(void);
void menuDraw(void);

#endif
