#include "game.h"
#include <stdlib.h>

#define SR 22050
static SDL_AudioDeviceID dev;
typedef struct { int type; float t, dur, vol; unsigned seed; } Voice;
static Voice voices[48];
static int nv = 0;
static unsigned rng = 12345;
static float noise(void){ rng=rng*1664525u+1013904223u; return ((float)(rng>>8)/(float)0xFFFFFF)*2.f-1.f; }

void audioInit(void){
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq=SR; want.format=AUDIO_S16SYS; want.channels=1; want.samples=512;
    dev=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
    if(dev) SDL_PauseAudioDevice(dev,0);
}

static float gen(Voice *v, float t){
    float p=t/v->dur; if(p>1.f) return 0.f;
    float e=1.f-p; e*=e;
    switch(v->type){
    case SF_SHOT: case SF_AWP: {
        float n=noise()*e*e;
        float thump=sinf(2.f*3.14159f*70.f*t)*e*0.5f;
        return v->vol*(n*0.7f+thump);
    }
    case SF_SILENCED: return v->vol*noise()*e*e*0.35f;
    case SF_RELOAD: return v->vol*noise()*e*0.3f + v->vol*sinf(2.f*3.14159f*1400.f*t)*e*0.1f;
    case SF_STEP:  return v->vol*noise()*e*e*0.22f;
    case SF_KNIFE: return v->vol*noise()*e*0.18f*(0.3f+0.7f*p);
    case SF_BEEP: case SF_PLANT: case SF_DEFUSE:
        return v->vol*sinf(2.f*3.14159f*(v->type==SF_BEEP?920.f:660.f)*t)*e*0.25f;
    case SF_HIT: return v->vol*noise()*e*0.2f + v->vol*sinf(2.f*3.14159f*320.f*t)*e*0.1f;
    case SF_HEAD: return v->vol*sinf(2.f*3.14159f*1500.f*t)*e*0.25f;
    case SF_EXPLODE: return v->vol*noise()*e*e*0.9f + v->vol*sinf(2.f*3.14159f*48.f*t)*e*0.4f;
    case SF_FLASH: return v->vol*noise()*e*0.4f;
    case SF_PAN: return v->vol*(sinf(2.f*3.14159f*520.f*t)+sinf(2.f*3.14159f*783.f*t)*0.5f)*e*0.3f;
    case SF_DIE: return v->vol*sinf(2.f*3.14159f*(180.f-120.f*p)*t)*e*0.25f;
    case SF_BUY: return v->vol*sinf(2.f*3.14159f*880.f*t)*e*0.12f;
    case SF_HURT: return v->vol*noise()*e*0.3f;
    default: return 0.f;
    }
}

void sfx(int type){
    if(nv>=48) return;
    Voice *v=&voices[nv++];
    v->type=type; v->t=0; v->vol=G.volume;
    switch(type){
    case SF_SHOT: v->dur=0.20f; break;
    case SF_AWP: v->dur=0.30f; v->vol*=1.1f; break;
    case SF_SILENCED: v->dur=0.12f; break;
    case SF_RELOAD: v->dur=0.10f; break;
    case SF_STEP: v->dur=0.09f; break;
    case SF_KNIFE: v->dur=0.14f; break;
    case SF_BEEP: v->dur=0.09f; break;
    case SF_HIT: case SF_HEAD: v->dur=0.07f; break;
    case SF_EXPLODE: v->dur=0.75f; break;
    case SF_FLASH: v->dur=0.35f; break;
    case SF_PAN: v->dur=0.30f; break;
    case SF_DIE: v->dur=0.35f; break;
    case SF_BUY: v->dur=0.05f; break;
    case SF_HURT: v->dur=0.16f; break;
    default: v->dur=0.12f;
    }
}

void audioTick(void){
    if(!dev) return;
    int n = SR/60;
    if(G.dt>0) n=(int)(SR*G.dt);
    if(n<64) n=64;
    if(n>SR/10) n=SR/10;
    short *buf=(short*)malloc((size_t)n*2);
    for(int i=0;i<n;i++){
        float s=0;
        for(int k=0;k<nv;k++){
            s+=gen(&voices[k],voices[k].t);
            voices[k].t+=1.f/SR;
        }
        buf[i]=(short)(clampf(s,-1.f,1.f)*24000.f);
    }
    for(int k=nv-1;k>=0;k--) if(voices[k].t>voices[k].dur) voices[k]=voices[nv-1], nv--;
    SDL_QueueAudio(dev,buf,(Uint32)n*2);
    free(buf);
}
