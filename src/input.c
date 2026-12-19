#include "game.h"

static Uint8 keys[SDL_NUM_SCANCODES];
static Uint8 prev[SDL_NUM_SCANCODES];
static int mdx, mdy, ml, mr, mlh, mrh;
static int locked = 0;

void inputInit(void){
    memset(keys,0,sizeof keys); memset(prev,0,sizeof prev);
    mdx=mdy=0; ml=mr=mlh=mrh=0;
}

void inputPoll(void){
    memcpy(prev,keys,sizeof keys);
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    memcpy(keys,k,sizeof keys);
    mdx=mdy=0; mlh=mrh=0;
    SDL_Event e;
    while(SDL_PollEvent(&e)){
        if(e.type==SDL_MOUSEMOTION){
            if(locked){ mdx+=e.motion.xrel; mdy+=e.motion.yrel; }
        } else if(e.type==SDL_MOUSEBUTTONDOWN){
            if(e.button.button==SDL_BUTTON_LEFT){ ml=1; mlh=1; }
            if(e.button.button==SDL_BUTTON_RIGHT){ mr=1; mrh=1; }
        } else if(e.type==SDL_MOUSEBUTTONUP){
            if(e.button.button==SDL_BUTTON_LEFT) ml=0;
            if(e.button.button==SDL_BUTTON_RIGHT) mr=0;
        } else if(e.type==SDL_QUIT){
            G.state = ST_MENU; G.menuSel = 6;
        } else if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
            inputLock(0);
        }
    }
}

int keyDown(int sc){ return sc>=0 && sc<SDL_NUM_SCANCODES ? keys[sc] : 0; }
int keyHit(int sc){ return sc>=0 && sc<SDL_NUM_SCANCODES ? (keys[sc] && !prev[sc]) : 0; }
void mouseDelta(int *dx,int *dy){ *dx=mdx; *dy=mdy; }
void mouseButton(int *l,int *r,int *lh,int *rh){ *l=ml; *r=mr; *lh=mlh; *rh=mrh; }
void inputLock(int on){
    if(on==locked) return;
    locked=on;
    SDL_SetRelativeMouseMode(on?SDL_TRUE:SDL_FALSE);
    if(on) SDL_WarpMouseInWindow(g_win, 400, 300);
}
