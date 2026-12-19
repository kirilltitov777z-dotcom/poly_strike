#include "game.h"
#include <stdio.h>
#include <stdlib.h>

SDL_Window *g_win=NULL;
static SDL_GLContext ctx=NULL;

static void makeWindow(int fullscreen){
    if(ctx){ SDL_GL_DeleteContext(ctx);ctx=NULL; }
    if(g_win){ SDL_DestroyWindow(g_win);g_win=NULL; }
    Uint32 flags=SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE;
    if(fullscreen)flags|=SDL_WINDOW_FULLSCREEN;
    g_win=SDL_CreateWindow("POLY STRIKE - 32bit",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,800,600,flags);
    if(!g_win){ fprintf(stderr,"SDL_CreateWindow: %s\n",SDL_GetError());exit(1); }
    ctx=SDL_GL_CreateContext(g_win);
    if(!ctx){ fprintf(stderr,"SDL_GL_CreateContext: %s\n",SDL_GetError());exit(1); }
    SDL_GL_SetSwapInterval(G.vsync?1:0);
    renderInit();
}

int main(int argc,char**argv){
    (void)argc;(void)argv;
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS)<0){
        fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_ShowCursor(SDL_DISABLE);

    gameInit();
    makeWindow(G.fullscreen);
    texInit();fontInit();
    worldInit(G.map);   /* display lists need a live GL context */
    inputInit();audioInit();
    weaponsInit();renderInit();

    Uint32 last=SDL_GetTicks();
    int wasFull=G.fullscreen, wasCap=G.fpsCap, wasVs=G.vsync;
    while(1){
        Uint32 frameStart=SDL_GetTicks();
        G.dt=(float)(frameStart-last)/1000.f;last=frameStart;
        if(G.dt<=0.f)G.dt=1.f/60.f;
        if(G.dt>0.05f)G.dt=0.05f;
        G.fps=G.fps*0.85f+(1.f/G.dt)*0.15f;
        G.time+=G.dt;

        if(wasFull!=G.fullscreen||wasCap!=G.fpsCap||wasVs!=G.vsync){
            wasFull=G.fullscreen;wasCap=G.fpsCap;wasVs=G.vsync;
            makeWindow(G.fullscreen);
        }
        inputPoll();
        gameTick();
        audioTick();
        renderFrame();

        Uint32 el=SDL_GetTicks()-frameStart;
        Uint32 target=1000U/(Uint32)(G.fpsCap>0?G.fpsCap:60);
        if(el<target)SDL_Delay(target-el);
    }
    SDL_Quit();
    return 0;
}
