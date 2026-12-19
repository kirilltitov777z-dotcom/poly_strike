#include "game.h"

static int wasGround=1;
static float stepT=0;
static Vec3 wallNormal(void){
    Vec3 o=vadd(G.p.pos,v3(0,1.0f,0)); Vec3 n=v3(0,0,0);
    float a=G.p.yaw;
    Vec3 side=v3(cosf(a),0,sinf(a));
    for(int s=-1;s<=1;s+=2){
        Vec3 d=vmul(side,(float)s); Vec3 h,nn; int t; float dist;
        if(worldRay(o,d,0.85f,&h,&nn,&t,&dist)) n=vadd(n,vmul(nn,(float)s));
    }
    return vnorm(n);
}

void playerInit(void){
    Player *p=&G.p;
    memset(p,0,sizeof *p);
    p->health=100; p->armor=100; p->helmet=1; p->money=800; p->team=G.side;
    p->alive=1; p->primary=W_AK; p->secondary=W_USPS; p->slot=W_AK;
    p->nades[0]=1; p->nades[1]=1; p->nades[2]=0; p->selNade=0;
    for(int i=0;i<W_COUNT;i++){
        switch(i){
        case W_AK: p->ammo[i]=30;p->reserve[i]=90;break;
        case W_M4A1S: p->ammo[i]=20;p->reserve[i]=80;break;
        case W_GALIL: p->ammo[i]=30;p->reserve[i]=90;break;
        case W_FAMAS: p->ammo[i]=25;p->reserve[i]=75;break;
        case W_AWP: p->ammo[i]=5;p->reserve[i]=35;break;
        case W_SSG08: p->ammo[i]=10;p->reserve[i]=60;break;
        case W_DEAGLE: p->ammo[i]=7;p->reserve[i]=35;break;
        case W_USPS: p->ammo[i]=12;p->reserve[i]=48;break;
        case W_GLOCK: p->ammo[i]=20;p->reserve[i]=120;break;
        case W_TEC9: p->ammo[i]=32;p->reserve[i]=120;break;
        case W_MP5: p->ammo[i]=30;p->reserve[i]=120;break;
        case W_P90: p->ammo[i]=50;p->reserve[i]=150;break;
        case W_XM1014: p->ammo[i]=7;p->reserve[i]=32;break;
        case W_UZI: p->ammo[i]=32;p->reserve[i]=160;break;
        default: p->ammo[i]=0;p->reserve[i]=0;
        }
    }
    worldSpawn(p->team,&p->pos,&p->yaw); p->pitch=0; p->vel=v3(0,0,0);
    wasGround=1; stepT=0;
}

Vec3 playerViewDir(void){
    float cp=cosf(G.p.pitch);
    return v3(sinf(G.p.yaw)*cp, sinf(G.p.pitch), -cosf(G.p.yaw)*cp);
}

static void accel(Vec3 *vel,Vec3 wish,float ws,float a,float dt){
    float cur=vdot(*vel,wish), add=ws-cur;
    if(add<=0)return;
    float as=a*ws*dt; if(as>add)as=add;
    *vel=vadd(*vel,vmul(wish,as));
}

void playerHurt(float dmg,int fromFront){
    Player*p=&G.p;
    if(!p->alive) return;
    float d=dmg;
    if(p->armor>0){ float abs=d*0.5f; if(p->helmet)abs=d*0.65f; if(p->armor>abs){p->armor-=(int)abs; d-=abs;} else {d-=(float)p->armor;p->armor=0;} }
    p->health-=(int)d; p->damage+=(int)(dmg-d);
    G.hitMarker=0.25f; G.damageDir=fromFront?0:1;
    sfx(d>12?SF_HURT:SF_HIT);
    if(p->health<=0){ p->health=0; p->alive=0; p->deaths++; sfx(SF_DIE); strcpy(G.msg,"YOU DIED"); G.msgT=2.f; }
}

void playerTick(void){
    Player*p=&G.p;
    if(p->flash>0) p->flash-=G.dt;
    if(p->styleDecay>0){ p->styleDecay-=G.dt; if(p->styleDecay<=0) p->style*=0.6f; }
    if(p->recoil>0) p->recoil=fmaxf(0,p->recoil-G.dt*3.2f);
    if(p->viewKick>0) p->viewKick=fmaxf(0,p->viewKick-G.dt*2.5f);
    if(p->fireT>0) p->fireT-=G.dt;
    if(p->reloading){ p->reloadT-=G.dt; if(p->reloadT<=0){
        int w=p->slot; int need=p->ammo[w]<(w==W_AWP?5:(w==W_P90?50:30))?1:0; (void)need;
        int size = (w==W_AWP)?5:(w==W_M4A1S)?20:(w==W_P90)?50:(w==W_XM1014)?7:(w==W_DEAGLE)?7:30;
        int take=size-p->ammo[w]; if(take>p->reserve[w])take=p->reserve[w];
        p->ammo[w]+=take; p->reserve[w]-=take; p->reloading=0;
    }}
    if(!p->alive) return;

    int dx,dy; mouseDelta(&dx,&dy);
    p->yaw += dx*0.0022f*G.sens;
    p->pitch = clampf(p->pitch - dy*0.0022f*G.sens, -1.48f, 1.48f);
    if(p->yaw>6.28318f)p->yaw-=6.28318f;
    if(p->yaw<0)p->yaw+=6.28318f;

    int crouch = keyDown(SDL_SCANCODE_LSHIFT);
    float h = crouch?1.25f:1.8f;
    float maxs = crouch?2.7f:5.4f;

    float fwd=(keyDown(SDL_SCANCODE_W)?1:0)-(keyDown(SDL_SCANCODE_S)?1:0);
    float str=(keyDown(SDL_SCANCODE_D)?1:0)-(keyDown(SDL_SCANCODE_A)?1:0);
    Vec3 wish=v3(sinf(p->yaw)*fwd+cosf(p->yaw)*str, 0, -cosf(p->yaw)*fwd+sinf(p->yaw)*str);
    if(vlen(wish)>0) wish=vnorm(wish);

    int space=keyDown(SDL_SCANCODE_SPACE);
    int spaceHit=keyHit(SDL_SCANCODE_SPACE);
    if(p->onGround){
        float sp=vlen(p->vel);
        if(sp>0){ float drop=sp*6.0f*G.dt; float ns=fmaxf(sp-drop,0)/sp; p->vel=vmul(p->vel,ns); }
        accel(&p->vel,wish,maxs,14.f,G.dt);
        if(space && !wasGround){
            p->vel.y=6.1f; p->onGround=0;
            p->bhopCombo++; p->lastBhop=G.time;
            if(p->bhopCombo>2){ p->style+=2.f*p->bhopCombo; p->styleDecay=3.f; }
            sfx(SF_STEP);
        }
    } else {
        float ws=1.05f;
        accel(&p->vel,wish,ws,crouch?24.f:17.f,G.dt);
        if(spaceHit){
            Vec3 n=wallNormal();
            if(vlen(n)>0.1f){
                Vec3 push=vadd(vmul(n,4.6f),v3(0,5.4f,0));
                p->vel=v3(p->vel.x*0.5f+push.x, fmaxf(p->vel.y,0)+push.y, p->vel.z*0.5f+push.z);
                p->style+=6; p->styleDecay=3.f;
                strcpy(G.msg,"WALL-KICK"); G.msgT=0.8f; sfx(SF_KNIFE);
            }
        }
    }
    p->vel.y-=19.0f*G.dt;
    if(p->vel.y<-30)p->vel.y=-30;

    int ground=p->onGround;
    worldMove(&p->pos,vmul(p->vel,G.dt),0.34f,h,&ground);
    if(ground){
        if(!wasGround){
            float hs=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);
            if(hs<5.5f && !space) p->bhopCombo=0;
            if(space){ p->vel.y=6.1f; p->bhopCombo++; if(p->bhopCombo>2){p->style+=2.f*p->bhopCombo;p->styleDecay=3.f;} ground=0; }
            sfx(SF_STEP);
        }
        if(p->vel.y<0)p->vel.y=0;
    }
    wasGround=ground; p->onGround=ground;

    float hs=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);
    G.speed=hs*10.f;
    if(hs>0.5f && ground){ p->bobT+=G.dt*hs*2.2f; p->bob=sinf(p->bobT)*0.035f; }
    else p->bob*=0.9f;

    stepT+=G.dt;
}
