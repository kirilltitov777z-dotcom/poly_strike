#include "game.h"
#include <stdlib.h>

typedef struct {
    const char *name; int mag, reserve, dmg, rpm, pellets, spread, recoil, reload, autof, zoom, price;
    float len,w,h,r,g,b;
} WDef;

static const WDef WD[W_COUNT]={
{"AK-47",30,90,36,600,1,3,5,2.4f,1,0,2700, 0.95f,0.10f,0.09f,0.34f,0.27f,0.20f},
{"M4A1-S",20,80,33,600,1,3,4,2.9f,1,0,3100, 0.88f,0.09f,0.09f,0.22f,0.24f,0.26f},
{"Galil AR",30,90,30,675,1,4,4,2.5f,1,0,1800, 0.90f,0.10f,0.09f,0.42f,0.30f,0.18f},
{"FAMAS",25,75,30,700,1,4,4,2.5f,1,0,2050, 0.86f,0.09f,0.09f,0.30f,0.34f,0.30f},
{"AWP",5,35,115,41,1,1,14,3.6f,0,1,4750, 1.18f,0.09f,0.10f,0.18f,0.34f,0.20f},
{"SSG 08",10,60,88,50,1,2,10,3.2f,0,1,1500, 1.00f,0.08f,0.09f,0.36f,0.26f,0.16f},
{"Desert Eagle",7,35,53,267,1,4,11,2.2f,0,0,700, 0.44f,0.11f,0.13f,0.52f,0.42f,0.20f},
{"USP-S",12,48,35,352,1,3,5,2.3f,0,0,200, 0.42f,0.09f,0.11f,0.20f,0.22f,0.24f},
{"Glock-18",20,120,30,400,1,4,4,2.1f,0,0,200, 0.40f,0.09f,0.11f,0.18f,0.20f,0.22f},
{"Tec-9",32,120,33,500,1,5,6,2.4f,0,0,500, 0.46f,0.10f,0.12f,0.30f,0.28f,0.22f},
{"MP5",30,120,27,800,1,5,3,2.6f,1,0,1250, 0.78f,0.10f,0.12f,0.20f,0.23f,0.26f},
{"P90",50,150,26,857,1,6,3,2.8f,1,0,2350, 0.84f,0.11f,0.14f,0.26f,0.28f,0.30f},
{"XM1014",7,32,30,68,6,9,9,3.9f,0,0,2000, 1.02f,0.11f,0.12f,0.40f,0.28f,0.18f},
{"UZI",32,160,26,750,1,6,3,2.3f,1,0,1250, 0.66f,0.10f,0.12f,0.24f,0.26f,0.28f},
{"Butterfly Knife",0,0,55,150,1,0,0,0,0,0,0, 0.0f,0.0f,0.0f,0.80f,0.82f,0.86f},
{"Pan",0,0,70,100,1,0,0,0,0,0,0, 0.0f,0.0f,0.0f,0.30f,0.28f,0.24f}
};

static float inspectT=0, swingT=0, reloadSpin=0;

void weaponsInit(void){ inspectT=0;swingT=0;reloadSpin=0; }
const char* weaponName(int id){ return WD[id].name; }
int weaponPrice(int id){ return WD[id].price; }

/* ray vs axis aligned box */
static int rayBox(Vec3 o,Vec3 d,Vec3 mn,Vec3 mx,float *t){
    float t0=0.f,t1=*t;
    float oo[3]={o.x,o.y,o.z},dd[3]={d.x,d.y,d.z},a0[3]={mn.x,mn.y,mn.z},a1[3]={mx.x,mx.y,mx.z};
    for(int i=0;i<3;i++){
        if(fabsf(dd[i])<1e-6f){ if(oo[i]<a0[i]||oo[i]>a1[i])return 0; continue; }
        float ta=(a0[i]-oo[i])/dd[i],tb=(a1[i]-oo[i])/dd[i];
        if(ta>tb){float q=ta;ta=tb;tb=q;}
        if(ta>t0)t0=ta;
        if(tb<t1)t1=tb;
        if(t0>t1)return 0;
    }
    *t=t0; return t0>0.f;
}

static void spawnTracer(Vec3 a,Vec3 b){
    for(int i=0;i<MAX_TRACERS;i++) if(!G.tracers[i].active){
        G.tracers[i].active=1;G.tracers[i].a=a;G.tracers[i].b=b;G.tracers[i].life=0.09f;return;
    }
}
static void spawnShell(Vec3 eye,Vec3 dir){
    for(int i=0;i<MAX_SHELLS;i++) if(!G.shells[i].active){
        Vec3 side=vnorm(vcross(dir,v3(0,1,0)));
        G.shells[i].active=1;G.shells[i].pos=vadd(eye,vadd(vmul(dir,0.35f),vmul(side,0.18f)));
        G.shells[i].vel=vadd(vmul(side,2.f+randf()),v3(0,1.f+randf(),0));
        G.shells[i].life=1.4f;G.shells[i].spin=randf()*6.f;G.shells[i].tex=TEX_METAL;return;
    }
}
static void impact(Vec3 p,Vec3 n){
    for(int i=0;i<8;i++){
        int k=(int)(G.time*137.f+i)%MAX_PARTICLES;
        Particle*q=&G.particles[k];
        q->active=1;q->pos=p;q->vel=vadd(vmul(vnorm(vadd(n,vmul(v3(randf()-0.5f,randf()-0.5f,randf()-0.5f),0.7f))),1.5f+randf()*2.f),v3(0,1.f,0));
        q->life=0.25f+randf()*0.3f;q->size=0.05f;q->r=0.9f;q->g=0.75f;q->b=0.4f;
    }
}

void weaponFire(void){
    Player*p=&G.p;
    if(!p->alive||G.state!=ST_PLAY||G.buyOpen||G.scoreOpen) return;
    int w=p->slot;
    if(w==W_KNIFE||w==W_PAN){
        if(swingT>0)return;
        swingT=0.45f; sfx(w==W_KNIFE?SF_KNIFE:SF_PAN);
        Vec3 o=vadd(p->pos,v3(0,1.55f,0)),d=playerViewDir();
        float best=2.4f; int bh=-1; int bhead=0;
        for(int i=0;i<G.numBots;i++){ Bot*b=&G.bots[i]; if(!b->alive||b->team==p->team)continue;
            float t=best;
            if(rayBox(o,d,vadd(b->pos,v3(-0.35f,1.5f,-0.35f)),vadd(b->pos,v3(0.35f,1.85f,0.35f)),&t)){best=t;bh=i;bhead=1;}
            t=best; if(rayBox(o,d,vadd(b->pos,v3(-0.35f,0,-0.35f)),vadd(b->pos,v3(0.35f,1.5f,0.35f)),&t)){best=t;bh=i;bhead=0;}
        }
        Vec3 hp,n;int tx;float wd=3.f;
        if(worldRay(o,d,3.f,&hp,&n,&tx,&wd)&&wd<best){ best=wd; worldHitBox(hp,w==W_KNIFE?25:40); }
        if(bh>=0){ botHurt(bh,w==W_KNIFE?(bhead?200:55):(bhead?200:70),o,bhead);
            p->style+=bhead?14:10;p->styleDecay=3.f; }
        return;
    }
    if(p->reloading||p->fireT>0)return;
    if(p->ammo[w]<=0){ weaponReload(); return; }
    const WDef*d=&WD[w];
    p->ammo[w]--;
    p->fireT=60.f/(float)d->rpm;
    p->recoil=fminf(2.f,p->recoil+d->recoil*0.03f);
    p->viewKick=fminf(0.16f,p->viewKick+d->recoil*0.0025f);
    p->pitch=clampf(p->pitch+d->recoil*0.0018f,-1.48f,1.48f);
    G.muzzle=1.f;
    sfx(d->zoom?SF_AWP:(w==W_M4A1S||w==W_USPS)?SF_SILENCED:SF_SHOT);

    Vec3 eye=vadd(p->pos,v3(0,p->onGround?1.62f:1.55f,0));
    Vec3 dir=playerViewDir();
    Vec3 right=vnorm(vcross(dir,v3(0,1,0)));
    float hs=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);
    float spread=(d->spread+hs*0.55f+p->recoil*2.f)*(p->onGround?1.f:1.7f);
    for(int pellet=0;pellet<d->pellets;pellet++){
        Vec3 dd=vadd(dir,vmul(v3(randf()-0.5f,randf()-0.5f,randf()-0.5f),spread*0.01f));
        dd=vnorm(dd);
        Vec3 hp,n;int tx;float wd=1000.f;
        if(worldRay(eye,dd,1000.f,&hp,&n,&tx,&wd)){ impact(hp,n); if(hp.y>0&&hp.y<6)worldHitBox(hp,d->dmg); }
        float best=wd;int bh=-1;int bhead=0;
        for(int i=0;i<G.numBots;i++){
            Bot*b=&G.bots[i]; if(!b->alive||b->team==p->team)continue;
            float t=best;
            if(rayBox(eye,dd,vadd(b->pos,v3(-0.32f,1.48f,-0.32f)),vadd(b->pos,v3(0.32f,1.82f,0.32f)),&t)&&t<best){best=t;bh=i;bhead=1;}
            t=best;
            if(rayBox(eye,dd,vadd(b->pos,v3(-0.32f,0.02f,-0.32f)),vadd(b->pos,v3(0.32f,1.48f,0.32f)),&t)&&t<best){best=t;bh=i;bhead=0;}
        }
        Vec3 end = bh>=0 ? vadd(eye,vmul(dd,best)) : (wd<1000.f?hp:vadd(eye,vmul(dd,90.f)));
        if(bh>=0){
            float dmg=d->dmg*(bhead?4.f:(best>25?0.8f:1.f));
            botHurt(bh,dmg,eye,bhead);
            if(bhead){ p->style+=5; p->styleDecay=2.5f; sfx(SF_HEAD); }
            G.hitMarker=0.18f;
            if(!p->onGround && w==W_AWP){ p->style+=8; p->styleDecay=3.f; }
        }
        if(pellet==0)spawnTracer(vadd(eye,vadd(vmul(dir,0.4f),vmul(right,0.14f))),end);
    }
    spawnShell(eye,dir);
}

void weaponReload(void){
    Player*p=&G.p; int w=p->slot;
    if(p->reloading||w==W_KNIFE||w==W_PAN)return;
    int size=(w==W_AWP)?5:(w==W_M4A1S)?20:(w==W_P90)?50:(w==W_XM1014)?7:(w==W_DEAGLE)?7:(w==W_GALIL||w==W_AK||w==W_FAMAS||w==W_MP5||w==W_UZI)?30:20;
    if(p->ammo[w]>=size||p->reserve[w]<=0)return;
    p->reloading=1;p->reloadT=WD[w].reload;sfx(SF_RELOAD);
}

void grenadeThrow(int type){
    Player*p=&G.p;
    if(!p->alive||p->nades[type]<=0)return;
    p->nades[type]--;
    for(int i=0;i<MAX_NADES;i++) if(!G.nades[i].active){
        Vec3 d=playerViewDir();
        G.nades[i].active=1;G.nades[i].type=type;
        G.nades[i].pos=vadd(p->pos,v3(0,1.5f,0));
        G.nades[i].vel=vadd(vmul(d,17.f),v3(0,6.f,0));
        G.nades[i].t=(type==N_FLASH)?1.6f:(type==N_SMOKE)?2.f:2.3f;
        sfx(SF_KNIFE);
        return;
    }
}

static void explodeNade(Nade*n){
    sfx(n->type==N_HE?SF_EXPLODE:(n->type==N_FLASH?SF_FLASH:SF_BEEP));
    if(n->type==N_HE){
        float r=7.f;
        for(int i=0;i<G.numBots;i++){
            Bot*b=&G.bots[i]; if(!b->alive)continue;
            float d=vdist(vadd(b->pos,v3(0,1.f,0)),n->pos);
            if(d<r) botHurt(i,100.f*(1.f-d/r),n->pos,0);
        }
        float d=vdist(vadd(G.p.pos,v3(0,1.f,0)),n->pos);
        if(d<r) playerHurt(85.f*(1.f-d/r),1);
        for(int k=0;k<28;k++){
            int q=(k+ (int)(G.time*50))%MAX_PARTICLES;
            G.particles[q].active=1;G.particles[q].pos=n->pos;
            G.particles[q].vel=vmul(vnorm(v3(randf()-0.5f,randf()-0.3f,randf()-0.5f)),3.f+randf()*8.f);
            G.particles[q].life=0.4f+randf()*0.5f;G.particles[q].size=0.14f;
            G.particles[q].r=1.f;G.particles[q].g=0.5f+randf()*0.3f;G.particles[q].b=0.12f;
        }
    } else if(n->type==N_FLASH){
        Vec3 to=vsub(vadd(G.p.pos,v3(0,1.5f,0)),n->pos); float d=vlen(to);
        float dot=vdot(vnorm(to),playerViewDir());
        if(d<12.f && dot>-0.3f) G.p.flash=clampf((12.f-d)/12.f*(0.5f+0.5f*dot)*2.6f,0,2.3f);
    } else { G.smokeT=15.f; G.smokePos=n->pos; }
}

void weaponsTick(void){
    if(swingT>0)swingT-=G.dt;
    if(inspectT>0)inspectT-=G.dt;
    if(G.muzzle>0)G.muzzle-=G.dt*9.f;
    if(G.hitMarker>0)G.hitMarker-=G.dt;
    if(G.smokeT>0)G.smokeT-=G.dt;
    if(keyHit(SDL_SCANCODE_F)&&G.p.slot==W_KNIFE) inspectT=1.6f;

    for(int i=0;i<MAX_NADES;i++){
        Nade*n=&G.nades[i]; if(!n->active)continue;
        n->vel.y-=19.f*G.dt;
        int g=0;
        worldMove(&n->pos,vmul(n->vel,G.dt),0.12f,0.12f,&g);
        if(g){ if(n->vel.y<-1.f)n->vel.y=-n->vel.y*0.42f; n->vel.x*=0.75f;n->vel.z*=0.75f; }
        n->t-=G.dt; if(n->t<=0){ explodeNade(n); n->active=0; }
    }
    for(int i=0;i<MAX_TRACERS;i++){ Tracer*t=&G.tracers[i]; if(!t->active)continue; t->life-=G.dt; if(t->life<=0)t->active=0; }
    for(int i=0;i<MAX_SHELLS;i++){ Shell*s=&G.shells[i]; if(!s->active)continue;
        s->vel.y-=19.f*G.dt; int g=0; worldMove(&s->pos,vmul(s->vel,G.dt),0.04f,0.04f,&g);
        if(g){s->vel.y=-s->vel.y*0.3f;s->vel.x*=0.6f;s->vel.z*=0.6f;} s->spin+=G.dt*12.f; s->life-=G.dt; if(s->life<=0)s->active=0;
    }
    for(int i=0;i<MAX_PARTICLES;i++){ Particle*q=&G.particles[i]; if(!q->active)continue;
        q->vel.y-=16.f*G.dt; q->pos=vadd(q->pos,vmul(q->vel,G.dt)); q->life-=G.dt; if(q->life<=0)q->active=0;
    }

    if(keyHit(SDL_SCANCODE_R))weaponReload();
    int ml,mr,mlh,mrh; mouseButton(&ml,&mr,&mlh,&mrh);
    if(ml&&G.state==ST_PLAY&&!G.buyOpen&&!G.scoreOpen)weaponFire();
    if(mrh && G.p.slot==W_AWP){ /* scope handled in HUD via mr */ }
}

/* ---------- view model ---------- */
static void vbox(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
    glDisable(GL_TEXTURE_2D);
    glColor3f(r,g,b); glBegin(GL_QUADS);
    float x0=x,y0=y,z0=z,x1=x+sx,y1=y+sy,z1=z+sz;
    glNormal3f(0,0,1);glVertex3f(x0,y0,z1);glVertex3f(x1,y0,z1);glVertex3f(x1,y1,z1);glVertex3f(x0,y1,z1);
    glNormal3f(0,0,-1);glVertex3f(x1,y0,z0);glVertex3f(x0,y0,z0);glVertex3f(x0,y1,z0);glVertex3f(x1,y1,z0);
    glNormal3f(1,0,0);glVertex3f(x1,y0,z1);glVertex3f(x1,y0,z0);glVertex3f(x1,y1,z0);glVertex3f(x1,y1,z1);
    glNormal3f(-1,0,0);glVertex3f(x0,y0,z0);glVertex3f(x0,y0,z1);glVertex3f(x0,y1,z1);glVertex3f(x0,y1,z0);
    glNormal3f(0,1,0);glVertex3f(x0,y1,z1);glVertex3f(x1,y1,z1);glVertex3f(x1,y1,z0);glVertex3f(x0,y1,z0);
    glNormal3f(0,-1,0);glVertex3f(x0,y0,z0);glVertex3f(x1,y0,z0);glVertex3f(x1,y0,z1);glVertex3f(x0,y0,z1);
    glEnd();
}

void weaponDrawView(void){
    Player*p=&G.p; if(!p->alive)return;
    int w=p->slot;
    glClear(GL_DEPTH_BUFFER_BIT);
    Mat4 proj=mpersp(1.25f,4.f/3.f,0.01f,10.f);
    glMatrixMode(GL_PROJECTION); mload(proj);
    glMatrixMode(GL_MODELVIEW); Mat4 I=mident(); mload(I);
    glEnable(GL_LIGHTING);
    float bob=p->bob*2.f;
    glPushMatrix();
    glTranslatef(0.26f+bob*0.4f,-0.24f+fabsf(p->bob),-0.52f);
    if(p->reloading){ float t=1.f-p->reloadT/fmaxf(0.01f,WD[w].reload); glRotatef(sinf(t*3.14159f)*38.f,0,0,1); glTranslatef(0,-0.12f*sinf(t*3.14159f),0); }
    glRotatef(-(p->viewKick*180.f),1,0,0);
    glTranslatef(0,p->recoil*0.06f,p->recoil*0.18f);
    if(swingT>0){ float t=1.f-swingT/0.45f; glRotatef(sinf(t*3.14159f)*70.f,0.3f,1,0.2f); glTranslatef(-0.12f*sinf(t*3.14159f),0,0); }
    if(w==W_KNIFE){
        if(inspectT>0){ float t=1.6f-inspectT; glRotatef(t*220.f,0,0,1); glRotatef(sinf(t*5.f)*20.f,0,1,0); }
        vbox(-0.03f,-0.10f,-0.18f,0.03f,0.22f,0.03f,0.14f,0.14f,0.16f);
        vbox(0.02f,-0.10f,-0.18f,0.03f,0.22f,0.03f,0.14f,0.14f,0.16f);
        vbox(-0.02f,0.10f,-0.24f,0.05f,0.14f,0.012f,0.72f,0.75f,0.80f);
        vbox(0.0f,-0.05f,-0.19f,0.012f,0.06f,0.012f,0.55f,0.58f,0.62f);
        glPopMatrix(); glDisable(GL_LIGHTING); return;
    }
    if(w==W_PAN){
        vbox(-0.02f,-0.22f,-0.14f,0.035f,0.20f,0.035f,0.20f,0.16f,0.12f);
        vbox(-0.16f,0.02f,-0.16f,0.32f,0.30f,0.025f,0.28f,0.27f,0.25f);
        glPopMatrix();glDisable(GL_LIGHTING);return;
    }
    const WDef*d=&WD[w];
    float L=d->len,W=d->w,H=d->h;
    /* body */
    vbox(-W*0.5f,-H*0.5f,-L*0.5f,W,H,L,d->r,d->g,d->b);
    /* barrel */
    vbox(-W*0.16f,-H*0.16f,-L*0.5f-L*0.28f,W*0.32f,H*0.32f,L*0.29f,0.12f,0.13f,0.14f);
    if(w==W_M4A1S||w==W_USPS||w==W_MP5){ vbox(-W*0.20f,-H*0.20f,-L*0.5f-L*0.48f,W*0.40f,H*0.40f,L*0.20f,0.10f,0.11f,0.12f); }
    /* handguard */
    vbox(-W*0.62f,-H*0.42f,-L*0.28f,W*0.24f,H*0.84f,L*0.42f,0.26f,0.22f,0.16f);
    /* magazine */
    vbox(-W*0.30f,-H*0.5f-0.16f,-L*0.08f,W*0.6f,0.19f,L*0.20f,0.16f,0.15f,0.13f);
    /* stock */
    vbox(-W*0.42f,-H*0.40f,L*0.44f,W*0.84f,H*0.80f,L*0.20f,0.28f,0.23f,0.16f);
    /* grip */
    vbox(-W*0.16f,-H*0.5f-0.14f,L*0.20f,W*0.32f,0.17f,0.12f,0.14f,0.13f,0.11f);
    /* sights */
    vbox(-W*0.06f,H*0.5f,-L*0.34f,W*0.12f,0.045f,L*0.12f,0.09f,0.10f,0.11f);
    vbox(-W*0.06f,H*0.5f,L*0.30f,W*0.12f,0.06f,0.05f,0.09f,0.10f,0.11f);
    /* bolt / charging handle for AWP */
    if(d->zoom){ vbox(W*0.5f,H*0.1f,L*0.08f,0.05f,0.05f,L*0.22f,0.55f,0.56f,0.58f);
        /* scope */
        vbox(-W*0.14f,H*0.5f+0.02f,-L*0.12f,W*0.28f,0.09f,L*0.38f,0.10f,0.11f,0.12f); }
    if(G.muzzle>0){
        glDisable(GL_LIGHTING);glColor4f(1.f,0.82f,0.3f,G.muzzle);
        glBegin(GL_QUADS);
        glVertex3f(-0.08f,0.0f,-L*0.5f-L*0.5f);glVertex3f(0.08f,0,-L*0.5f-L*0.5f);
        glVertex3f(0.08f,0.16f,-L*0.5f-L*0.5f);glVertex3f(-0.08f,0.16f,-L*0.5f-L*0.5f);
        glEnd();
    }
    glPopMatrix();
    glDisable(GL_LIGHTING);
}

void drawWeaponWorld(int id,Vec3 pos,float yaw,float pitch){
    (void)pitch;
    const WDef*d=&WD[id];
    glDisable(GL_TEXTURE_2D);glEnable(GL_LIGHTING);
    glPushMatrix();glTranslatef(pos.x,pos.y,pos.z);glRotatef(-yaw*180.f/3.14159f,0,1,0);
    glColor3f(d->r,d->g,d->b);glBegin(GL_QUADS);
    float x0=-0.05f,x1=0.05f,y0=-0.05f,y1=0.05f,z0=-0.3f,z1=0.3f;
    glNormal3f(0,0,1);glVertex3f(x0,y0,z1);glVertex3f(x1,y0,z1);glVertex3f(x1,y1,z1);glVertex3f(x0,y1,z1);
    glNormal3f(0,1,0);glVertex3f(x0,y1,z1);glVertex3f(x1,y1,z1);glVertex3f(x1,y1,z0);glVertex3f(x0,y1,z0);
    glEnd();glPopMatrix();glDisable(GL_LIGHTING);
}
