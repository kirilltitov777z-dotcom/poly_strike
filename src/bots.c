#include "game.h"

static float respawnT[MAX_BOTS];

void botsInit(void){
    memset(respawnT,0,sizeof respawnT);
    for(int i=0;i<MAX_BOTS;i++){
        Bot*b=&G.bots[i]; memset(b,0,sizeof *b);
        b->alive=0;
    }
    if(G.mode==MODE_DUMMY){
        for(int i=0;i<G.numBots;i++){
            Bot*b=&G.bots[i];
            b->alive=1;b->team=(G.side==TEAM_T)?TEAM_CT:TEAM_T;
            b->health=100;b->armor=0;b->weapon=W_AK;b->ammo=30;b->reserve=90;
            b->pos=v3(-8+i*2.2f,0,4+((i%3)*3)); b->yaw=0;b->state=B_PATROL;
        }
        return;
    }
    for(int i=0;i<G.numBots;i++){
        Bot*b=&G.bots[i];
        b->alive=1;b->team=(G.side==TEAM_T)?TEAM_CT:TEAM_T;
        b->health=100;b->armor=50;b->helmet=1;
        b->weapon=(i%3==0)?W_M4A1S:(i%3==1)?W_AK:W_MP5;
        b->ammo=30;b->reserve=90;b->state=B_PATROL;
        Vec3 sp;float y;worldSpawn(b->team,&sp,&y);
        b->pos=vadd(sp,v3((i%4-1.5f)*1.2f,0,(i/4)*1.2f));b->yaw=y;
    }
}

void botHurt(int i,float dmg,Vec3 from,int head){
    Bot*b=&G.bots[i]; if(!b->alive)return;
    float d=dmg;
    if(b->armor>0){ float a=d*0.5f; if(b->helmet&&head)a=d*0.6f; if(b->armor>a){b->armor-=(int)a;d-=a;}else{d-=(float)b->armor;b->armor=0;} }
    b->health-=d; b->damage+=dmg-d; b->state=B_ATTACK; b->target=0;
    sfx(head?SF_HEAD:SF_HIT);
    if(b->health<=0){
        b->health=0;b->alive=0;b->deaths++;b->state=B_DEAD;respawnT[i]=3.f;
        G.p.kills++; G.p.money+=300;
        G.p.style+=4;G.p.styleDecay=3.f;
        char m[48];snprintf(m,sizeof m,"KILL  %s",weaponName(G.p.slot));
        strcpy(G.msg,m);G.msgT=1.4f;
    }
}

static Vec3 botTarget(Bot*b){
    if(G.bomb.planted && b->team==TEAM_CT) return G.bomb.pos;
    Vec3 t=G.p.pos;
    if(!G.p.alive) return v3(0,0,0);
    return t;
}

void botsTick(void){
    for(int i=0;i<G.numBots;i++){
        Bot*b=&G.bots[i];
        if(!b->alive){
            if(G.mode==MODE_DM){ respawnT[i]-=G.dt; if(respawnT[i]<=0){ b->alive=1;b->health=100;b->armor=50;b->state=B_PATROL;
                Vec3 sp;float y;worldSpawn(b->team,&sp,&y);b->pos=sp;b->yaw=y; } }
            continue;
        }
        if(b->fireT>0)b->fireT-=G.dt;
        if(b->reloading){ b->reloadT-=G.dt; if(b->reloadT<=0){b->ammo=30;b->reloading=0;} }
        Vec3 tgt=botTarget(b);
        Vec3 eye=vadd(b->pos,v3(0,1.55f,0));
        Vec3 peye=vadd(G.p.pos,v3(0,1.55f,0));
        float dist=vdist(eye,peye);
        int los=worldVisible(eye,peye);

        if(G.mode==MODE_BOMB && G.bomb.planted && b->team==TEAM_CT){
            if(vdist(b->pos,G.bomb.pos)<1.8f){
                b->state=B_DEFUSE;
                static float defT=0;defT+=G.dt;
                if(defT>4.f){ defT=0;G.bomb.planted=0;G.bomb.ticking=0;G.scoreCT++;sfx(SF_DEFUSE);roundReset(); }
            } else b->state=B_DEFUSE;
        } else if(los && dist<42.f && G.p.alive) b->state=B_ATTACK;
        else b->state=B_PATROL;

        Vec3 goal=tgt;
        if(b->state==B_PATROL||!los){
            int n;Vec3*wps=worldWaypoints(&n);
            if(n>0){
                int best=0;float bd=1e9f;
                for(int k=0;k<n;k++){float d=vdist(wps[k],tgt);if(d<bd){bd=d;best=k;}}
                goal=wps[best];
                if(vdist(b->pos,goal)<1.5f){ b->wp=(b->wp+1)%n;goal=wps[b->wp]; }
            }
        } else {
            float want=(b->state==B_ATTACK)?9.f:1.f;
            if(dist>want) goal=tgt; else goal=b->pos;
        }
        Vec3 dir=vsub(goal,b->pos);dir.y=0;
        if(vlen(dir)>0.1f) dir=vnorm(dir); else dir=v3(sinf(b->yaw),0,-cosf(b->yaw));
        float speed=(G.difficulty==0?3.0f:G.difficulty==1?4.0f:5.0f);
        Vec3 wish=vmul(dir,speed);
        float cur=vdot(b->vel,dir),add=speed-cur; if(add>0)b->vel=vadd(b->vel,vmul(dir,fminf(add,14.f*G.dt)));
        (void)wish;
        b->vel.y-=19.f*G.dt;
        Vec3 old=b->pos;int g=0;
        worldMove(&b->pos,vmul(b->vel,G.dt),0.34f,1.8f,&g);
        if(g&&b->vel.y<0)b->vel.y=0;
        if(vdist(old,b->pos)<0.005f){ b->vel.x+= (randf()-0.5f)*4.f; b->vel.z+=(randf()-0.5f)*4.f; }
        if(vlen(dir)>0.05f) b->yaw=atan2f(dir.x,-dir.z);

        if(b->state==B_ATTACK && los && b->fireT<=0 && G.p.alive){
            b->fireT=0.18f+randf()*0.25f;
            float acc=(G.difficulty==0?0.25f:G.difficulty==1?0.5f:0.78f);
            int head=randf()<(G.difficulty==2?0.22f:0.07f);
            if(randf()<acc){
                float dmg=head?95.f:(12.f+randf()*10.f);
                sfx(b->weapon==W_M4A1S?SF_SILENCED:SF_SHOT);
                Vec3 pd=playerViewDir();(void)pd;
                playerHurt(dmg,1);
                sfx(SF_HIT);
            } else sfx(SF_SHOT);
            if(G.mode==MODE_DM && G.p.alive && G.p.health<=0){ /* handled by playerHurt */ }
        }
        b->bob+=G.dt*(g?vlen(b->vel):0.f)*2.f;
    }
}

static void bbox(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
    glDisable(GL_TEXTURE_2D);glColor3f(r,g,b);glBegin(GL_QUADS);
    float x0=x,y0=y,z0=z,x1=x+sx,y1=y+sy,z1=z+sz;
    glNormal3f(0,0,1);glVertex3f(x0,y0,z1);glVertex3f(x1,y0,z1);glVertex3f(x1,y1,z1);glVertex3f(x0,y1,z1);
    glNormal3f(0,1,0);glVertex3f(x0,y1,z1);glVertex3f(x1,y1,z1);glVertex3f(x1,y1,z0);glVertex3f(x0,y1,z0);
    glNormal3f(1,0,0);glVertex3f(x1,y0,z1);glVertex3f(x1,y0,z0);glVertex3f(x1,y1,z0);glVertex3f(x1,y1,z1);
    glEnd();
}

void botsDraw(void){
    glEnable(GL_LIGHTING);
    for(int i=0;i<G.numBots;i++){
        Bot*b=&G.bots[i]; if(!b->alive)continue;
        float T=b->team==TEAM_T?1.f:0.f, C=b->team==TEAM_CT?1.f:0.f;
        float r=0.25f+T*0.55f, g=0.28f, bl=0.32f+C*0.55f;
        float sway=sinf(b->bob)*0.03f;
        glPushMatrix();glTranslatef(b->pos.x,b->pos.y+sway,b->pos.z);glRotatef(-b->yaw*180.f/3.14159f,0,1,0);
        bbox(-0.3f,0.0f,-0.18f,0.6f,0.85f,0.36f,0.16f,0.17f,0.19f);   /* legs */
        bbox(-0.36f,0.80f,-0.20f,0.72f,0.65f,0.40f,r,g,bl);            /* torso */
        bbox(-0.15f,1.44f,-0.15f,0.30f,0.30f,0.30f,0.72f,0.60f,0.45f); /* head */
        bbox(-0.36f,1.12f,-0.22f,0.72f,0.10f,0.44f,0.12f,0.12f,0.14f);/* vest */
        /* gun */
        bbox(0.18f,1.05f,-0.55f,0.12f,0.12f,0.62f,0.20f,0.21f,0.23f);
        glPopMatrix();
    }
    glDisable(GL_LIGHTING);
}
