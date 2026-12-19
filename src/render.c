#include "game.h"
#include <stdio.h>

static int W=800,H=600;

void renderInit(void){
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);
    GLfloat amb[]={0.46f,0.47f,0.50f,1.f};glLightModelfv(GL_LIGHT_MODEL_AMBIENT,amb);
    GLfloat dif[]={0.78f,0.75f,0.66f,1.f};glLightfv(GL_LIGHT0,GL_DIFFUSE,dif);
    GLfloat spec[]={0.32f,0.32f,0.30f,1.f};glLightfv(GL_LIGHT0,GL_SPECULAR,spec);
    GLfloat pos[]={0.45f,1.f,0.25f,0.f};glLightfv(GL_LIGHT0,GL_POSITION,pos);
    glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT,GL_AMBIENT_AND_DIFFUSE);
    GLfloat ms[]={0.22f,0.22f,0.22f,1.f};glMaterialfv(GL_FRONT,GL_SPECULAR,ms);
    glMaterialf(GL_FRONT,GL_SHININESS,32.f);
    glEnable(GL_FOG);
    GLfloat fc[]={0.50f,0.52f,0.49f,1.f};glFogfv(GL_FOG_COLOR,fc);
    glFogf(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,28.f);glFogf(GL_FOG_END,95.f);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.45f,0.48f,0.47f,1.f);
    SDL_GetWindowSize(g_win,&W,&H);
    if(W<100)W=800;
    if(H<100)H=600;
}

/* ---------- 2D primitives (caller sets ortho) ---------- */
float textWidth(const char*s,float sz){ return (float)strlen(s)*6.f*sz; }

void drawRect(float x,float y,float w,float h,float r,float g,float b,float a){
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);
    glColor4f(r,g,b,a);glBegin(GL_QUADS);
    glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
    glEnable(GL_TEXTURE_2D);
}

void drawText(float x,float y,float sz,const char*s,float r,float g,float b,float a){
    glDisable(GL_LIGHTING);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,g_fontTex);
    glColor4f(r,g,b,a);glBegin(GL_QUADS);
    for(const char*c=s;*c;c++){
        unsigned char ch=(unsigned char)*c;
        if(ch<32||ch>126){x+=6*sz;continue;}
        int i=ch-32,cx=i%16,cy=i/16;
        float u0=cx*8.f/128.f,u1=(cx*8.f+8.f)/128.f;
        float v0=cy*8.f/48.f,v1=(cy*8.f+8.f)/48.f;
        glTexCoord2f(u0,v0);glVertex2f(x,y);
        glTexCoord2f(u1,v0);glVertex2f(x+8*sz,y);
        glTexCoord2f(u1,v1);glVertex2f(x+8*sz,y+8*sz);
        glTexCoord2f(u0,v1);glVertex2f(x,y+8*sz);
        x+=6*sz;
    }
    glEnd();
}

static void line2(float x1,float y1,float x2,float y2,float r,float g,float b,float a){
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glColor4f(r,g,b,a);
    glBegin(GL_LINES);glVertex2f(x1,y1);glVertex2f(x2,y2);glEnd();
    glEnable(GL_TEXTURE_2D);
}

/* ---------- world-space effects ---------- */
static void drawEffects(void){
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_FOG);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    glBegin(GL_LINES);
    for(int i=0;i<MAX_TRACERS;i++){Tracer*t=&G.tracers[i];if(!t->active)continue;
        float a=t->life/0.09f;glColor4f(1.f,0.85f,0.45f,a);
        glVertex3f(t->a.x,t->a.y,t->a.z);glVertex3f(t->b.x,t->b.y,t->b.z);}
    glEnd();
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING);
    for(int i=0;i<MAX_SHELLS;i++){Shell*s=&G.shells[i];if(!s->active)continue;
        glPushMatrix();glTranslatef(s->pos.x,s->pos.y,s->pos.z);glRotatef(s->spin,0,1,0);
        glColor3f(0.72f,0.62f,0.28f);glBegin(GL_QUADS);
        glVertex3f(-.03f,0,-.05f);glVertex3f(.03f,0,-.05f);glVertex3f(.03f,0,.05f);glVertex3f(-.03f,0,.05f);glEnd();glPopMatrix();}
    glDisable(GL_LIGHTING);
    glPointSize(3.f);glBegin(GL_POINTS);
    for(int i=0;i<MAX_PARTICLES;i++){Particle*q=&G.particles[i];if(!q->active)continue;
        glColor4f(q->r,q->g,q->b,fminf(1.f,q->life*3.f));glVertex3f(q->pos.x,q->pos.y,q->pos.z);}
    glEnd();
    /* grenades */
    glEnable(GL_LIGHTING);
    for(int i=0;i<MAX_NADES;i++){Nade*n=&G.nades[i];if(!n->active)continue;
        glPushMatrix();glTranslatef(n->pos.x,n->pos.y,n->pos.z);
        glColor3f(n->type==N_HE?0.18f:n->type==N_FLASH?0.85f:0.22f,
                  n->type==N_HE?0.28f:n->type==N_FLASH?0.85f:0.42f,0.22f);
        glBegin(GL_QUADS);glVertex3f(-.06f,0,-.06f);glVertex3f(.06f,0,-.06f);glVertex3f(.06f,.12f,-.06f);glVertex3f(-.06f,.12f,-.06f);glEnd();glPopMatrix();}
    /* planted bomb */
    if(G.bomb.planted){
        glPushMatrix();glTranslatef(G.bomb.pos.x,G.bomb.pos.y,G.bomb.pos.z);
        glColor3f(.16f,.17f,.18f);glBegin(GL_QUADS);
        glVertex3f(-.25f,0,-.18f);glVertex3f(.25f,0,-.18f);glVertex3f(.25f,.18f,-.18f);glVertex3f(-.25f,.18f,-.18f);glEnd();
        float blink=G.bomb.timer<5?((int)(G.time*8)&1)?1.f:0.1f:((int)(G.time*2)&1)?1.f:0.15f;
        glDisable(GL_LIGHTING);glColor3f(1.f*blink,0.1f*blink,0.1f);glPointSize(7.f);
        glBegin(GL_POINTS);glVertex3f(.18f,.14f,-.19f);glEnd();glEnable(GL_LIGHTING);glPopMatrix();
    }
    /* smoke: a few soft billboards */
    if(G.smokeT>0){
        glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glDepthMask(GL_FALSE);
        glColor4f(0.52f,0.55f,0.54f,0.16f);
        for(int k=0;k<6;k++){
            float a=k*1.047f;Vec3 c=vadd(G.smokePos,v3(cosf(a)*1.3f,0.9f+0.3f*sinf(a*2),sinf(a)*1.3f));
            glPushMatrix();glTranslatef(c.x,c.y,c.z);
            glBegin(GL_QUADS);glVertex3f(-1.4f,-1.4f,0);glVertex3f(1.4f,-1.4f,0);glVertex3f(1.4f,1.4f,0);glVertex3f(-1.4f,1.4f,0);glEnd();glPopMatrix();
        }
        glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);
    }
    glEnable(GL_FOG);glEnable(GL_TEXTURE_2D);
}

/* ---------- HUD ---------- */
void hudDraw(void){
    glMatrixMode(GL_PROJECTION);glLoadMatrixf(mortho(0,800,0,600,0.1f,10.f).m);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);glDisable(GL_CULL_FACE);
    float acc=(G.p.style>60||G.p.bhopCombo>4)?1.f:0.f;
    float ar=0.95f,ag=0.62f+acc*0.12f,ab=0.18f;
    Player*p=&G.p;

    /* crosshair */
    if(G.state==ST_PLAY&&p->alive){
        float gap=5.f+p->recoil*6.f+sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z)*0.8f+(p->onGround?0:3.f);
        float cx=400,cy=300;
        line2(cx-gap,cy,cx-3,cy,0.95f,0.96f,0.97f,0.95f);
        line2(cx+3,cy,cx+gap,cy,0.95f,0.96f,0.97f,0.95f);
        line2(cx,cy-gap,cx,cy-3,0.95f,0.96f,0.97f,0.95f);
        line2(cx,cy+3,cx,cy+gap,0.95f,0.96f,0.97f,0.95f);
        if(G.hitMarker>0){
            float a=G.hitMarker*4.f;
            line2(cx-8,cy-8,cx-3,cy-3,1,0.2f,0.2f,a);line2(cx+8,cy-8,cx+3,cy-3,1,0.2f,0.2f,a);
            line2(cx-8,cy+8,cx-3,cy+3,1,0.2f,0.2f,a);line2(cx+8,cy+8,cx+3,cy+3,1,0.2f,0.2f,a);
        }
    }
    /* AWP scope */
    int l,mr,mlh,mrh;mouseButton(&l,&mr,&mlh,&mrh);
    if(p->slot==W_AWP&&mr&&p->alive){
        drawRect(0,0,800,210,0,0,0,1);drawRect(0,390,800,210,0,0,0,1);
        drawRect(0,210,280,180,0,0,0,1);drawRect(520,210,280,180,0,0,0,1);
        line2(400,290,400,310,0.05f,0.05f,0.05f,1);line2(390,300,410,300,0.05f,0.05f,0.05f,1);
        for(int i=1;i<8;i++){float d=i*18;line2(400-d,300,400-d,303,0.05f,0.05f,0.05f,1);line2(400+d,300,400+d,303,0.05f,0.05f,0.05f,1);}
    }
    /* top bar */
    drawRect(0,560,800,40,0.05f,0.06f,0.08f,0.72f);
    char s[64];
    snprintf(s,sizeof s,"%d",G.scoreT);drawText(250,572,2.f,s,1.f,0.68f,0.22f,1);
    snprintf(s,sizeof s,"%d",G.scoreCT);drawText(540,572,2.f,s,0.45f,0.72f,1.f,1);
    snprintf(s,sizeof s,"T  %d   :   %d  CT",G.scoreT,G.scoreCT);
    drawText(360,572,1.4f,s,0.8f,0.84f,0.88f,0.9f);
    int rt=G.roundTime; if(rt<0)rt=0;
    snprintf(s,sizeof s,"%02d:%02d",rt/60,rt%60);drawText(382,548,1.5f,s,0.92f,0.94f,0.96f,1);
    if(G.bomb.planted){
        snprintf(s,sizeof s,"C4 %.1f",G.bomb.timer);
        drawText(360,520,2.f,s,G.bomb.timer<10?1.f:0.95f,G.bomb.timer<10?0.2f:0.65f,0.2f,1);
    }
    /* top-left FPS */
    snprintf(s,sizeof s,"FPS %d",(int)G.fps);
    drawText(10,574,1.4f,s,0.75f,0.9f,0.75f,1);
    /* speedometer */
    snprintf(s,sizeof s,"SPD %.0f",G.speed);
    drawText(10,22,1.6f,s,p->bhopCombo>2?ar:0.85f,p->bhopCombo>2?ag:0.9f,0.9f,1);
    /* style meter */
    if(p->style>1.f||p->bhopCombo>2){
        char st[48];snprintf(st,sizeof st,"STYLE %3.0f  x%d",p->style,p->bhopCombo);
        drawText(10,545,1.5f,st,ar,ag,ab,1);
        drawRect(10,538,fminf(180.f,p->style*0.7f),3,ar,ag,ab,0.9f);
    }
    /* bottom right ammo / hp */
    char am[32];snprintf(am,sizeof am,"%02d / %d",p->ammo[p->slot],p->reserve[p->slot]);
    drawText(700,24,2.f,am,1,1,1,1);
    drawText(700,8,1.1f,weaponName(p->slot),0.8f,0.85f,0.9f,1);
    char hp[32];snprintf(hp,sizeof hp,"HP %d  AR %d",p->health,p->armor);
    drawText(620,52,1.4f,hp,p->health<35?1.f:0.9f,0.9f,0.9f,1);
    char money[32];snprintf(money,sizeof money,"$%d",p->money);
    drawText(700,560,1.6f,money,0.55f,0.9f,0.5f,1);
    /* nades */
    snprintf(s,sizeof s,"HE %d  FL %d  SM %d [ %d ]",p->nades[0],p->nades[1],p->nades[2],p->selNade+1);
    drawText(300,24,1.2f,s,0.85f,0.88f,0.9f,1);
    /* message */
    if(G.msgT>0){G.msgT-=G.dt;drawText(400-textWidth(G.msg,1.8f)/2.f,360,1.8f,G.msg,ar,ag,ab,1);}
    /* damage flash */
    if(p->flash>0)drawRect(0,0,800,600,1,1,1,fminf(0.92f,p->flash*0.6f));
    if(p->health<35&&p->alive){float a=(0.18f+0.1f*sinf(G.time*6.f))*(1.f-p->health/35.f);
        drawRect(0,0,800,600,0.5f,0,0,a);}

    /* radar */
    drawRect(630,430,160,140,0.03f,0.05f,0.07f,0.75f);
    RadarSeg segs[512];int ns=worldRadar(segs,512);
    float sc=1.6f,rx=710,ry=500;
    for(int i=0;i<ns;i++){
        float x1=rx+(segs[i].x1-p->pos.x)*sc,z1=ry+(segs[i].z1-p->pos.z)*sc;
        float x2=rx+(segs[i].x2-p->pos.x)*sc,z2=ry+(segs[i].z2-p->pos.z)*sc;
        if(x1>632&&x1<788&&x2>632&&x2<788&&z1>432&&z1<568&&z2>432&&z2<568)
            line2(x1,z1,x2,z2,0.42f,0.50f,0.55f,0.75f);
    }
    for(int i=0;i<G.numBots;i++){Bot*b=&G.bots[i];if(!b->alive)continue;
        float x=rx+(b->pos.x-p->pos.x)*sc,z=ry+(b->pos.z-p->pos.z)*sc;
        line2(x-3,z,x+3,z,b->team==TEAM_T?1.f:0.2f,0.2f,b->team==TEAM_CT?1.f:0.2f,1);
        line2(x,z-3,x,z+3,b->team==TEAM_T?1.f:0.2f,0.2f,b->team==TEAM_CT?1.f:0.2f,1);
    }
    drawRect(rx-3,ry-3,6,6,1,0.9f,0.2f,1);
    if(G.bomb.planted){float x=rx+(G.bomb.pos.x-p->pos.x)*sc,z=ry+(G.bomb.pos.z-p->pos.z)*sc;
        drawRect(x-3,z-3,6,6,1,0.1f,0.1f,1);}

    /* scoreboard */
    if(G.scoreOpen){
        drawRect(120,90,560,420,0.04f,0.06f,0.09f,0.94f);
        drawText(150,470,2.f,"SCOREBOARD",1,0.7f,0.2f,1);
        snprintf(s,sizeof s,"T %d    -    %d CT",G.scoreT,G.scoreCT);drawText(150,440,1.6f,s,0.9f,0.9f,0.9f,1);
        drawText(150,415,1.2f,"NAME",0.7f,0.7f,0.7f,1);
        drawText(330,415,1.2f,"K",0.7f,0.7f,0.7f,1);
        drawText(370,415,1.2f,"D",0.7f,0.7f,0.7f,1);
        drawText(410,415,1.2f,"DMG",0.7f,0.7f,0.7f,1);
        snprintf(s,sizeof s,"YOU");drawText(150,390,1.3f,s,1,0.9f,0.4f,1);
        snprintf(s,sizeof s,"%d",p->kills);drawText(330,390,1.3f,s,1,1,1,1);
        snprintf(s,sizeof s,"%d",p->deaths);drawText(370,390,1.3f,s,1,1,1,1);
        snprintf(s,sizeof s,"%d",p->damage);drawText(410,390,1.3f,s,1,1,1,1);
        for(int i=0;i<G.numBots;i++){Bot*b=&G.bots[i];
            snprintf(s,sizeof s,"BOT-%d",i+1);drawText(150,360-i*24,1.3f,s,0.8f,0.8f,0.9f,1);
            snprintf(s,sizeof s,"%d",b->kills);drawText(330,360-i*24,1.3f,s,1,1,1,1);
            snprintf(s,sizeof s,"%d",b->deaths);drawText(370,360-i*24,1.3f,s,1,1,1,1);
            snprintf(s,sizeof s,"%d",(int)b->damage);drawText(410,360-i*24,1.3f,s,1,1,1,1);
        }
    }
    /* buy menu */
    if(G.buyOpen){
        drawRect(90,70,620,470,0.04f,0.06f,0.09f,0.94f);
        drawText(115,500,2.f,"BUY MENU",1,0.7f,0.2f,1);
        char line[64];snprintf(line,sizeof line,"$%d",p->money);drawText(600,500,1.6f,line,0.6f,0.9f,0.5f,1);
        const char *items[]={"1 KEVLAR","2 HELMET","3 DEFUSE KIT","4 HE GRENADE","5 FLASHBANG","6 SMOKE","7 AK-47","8 M4A1-S","9 AWP","0 MP5","- DESERT EAGLE","= UZI"};
        const int price[]={1000,350,400,300,200,300,2700,3100,4750,1250,700,1250};
        for(int i=0;i<12;i++){
            float x=120+(i%2)*300,y=470-(i/2)*62;
            snprintf(line,sizeof line,"%s   $%d",items[i],price[i]);
            drawText(x,y,1.3f,line,p->money>=price[i]?0.9f:0.45f,p->money>=price[i]?0.9f:0.45f,p->money>=price[i]?0.9f:0.45f,1);
        }
        drawText(120,85,1.1f,"PRESS B TO CLOSE",0.7f,0.7f,0.7f,1);
    }
    if(G.state==ST_ROUNDEND){
        drawRect(0,0,800,600,0,0,0,0.35f);
        drawText(400-textWidth(G.msg,3.f)/2.f,300,3.f,G.msg,ar,ag,ab,1);
    }
    glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
}

/* ---------- main menu ---------- */
void menuDraw(void){
    glMatrixMode(GL_PROJECTION);glLoadMatrixf(mortho(0,800,0,600,0.1f,10.f).m);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);glDisable(GL_CULL_FACE);
    drawRect(0,0,800,600,0.035f,0.045f,0.06f,1.f);
    for(int i=0;i<12;i++) drawRect(0,i*50,800,1,0.08f,0.10f,0.12f,0.5f);
    drawText(60,520,4.f,"POLY STRIKE",0.95f,0.68f,0.2f,1);
    drawText(62,492,1.2f,"TACTICAL FPS / BHOP  -  32-BIT OPENGL 2.1 BUILD",0.6f,0.65f,0.7f,1);

    if(G.subMenu==0){
        const char*it[]={"PLAY","MAP SELECT","BOT SETTINGS","LOADOUT","BUY MENU","SETTINGS","QUIT"};
        for(int i=0;i<7;i++){
            float y=205-i*55;
            if(i==G.menuSel){drawRect(45,y-6,710,34,0.16f,0.11f,0.05f,0.95f);
                drawRect(45,y-6,4,34,0.95f,0.65f,0.2f,1);}
            drawText(70,y,2.f,it[i],i==G.menuSel?1.f:0.7f,i==G.menuSel?0.72f:0.72f,0.75f,1);
        }
    } else if(G.subMenu==1){
        drawText(200,480,2.4f,"SELECT MAP",1,0.75f,0.25f,1);
        const char*m[]={"1  de_mirage  (bomb defusal)","2  bhop_track  (parkour)","3  surf_arena  (surf)"};
        for(int i=0;i<3;i++) drawText(200,400-i*55,1.7f,m[i],G.map==i?1.f:0.7f,G.map==i?0.8f:0.7f,0.7f,1);
        drawText(200,180,1.2f,"ESC - BACK",0.6f,0.6f,0.6f,1);
    } else if(G.subMenu==2){
        drawText(200,480,2.4f,"BOT SETTINGS",1,0.75f,0.25f,1);
        char t[64];snprintf(t,sizeof t,"BOTS: %d   (LEFT/RIGHT)",G.numBots);
        drawText(200,410,1.8f,t,0.9f,0.9f,0.9f,1);
        snprintf(t,sizeof t,"DIFFICULTY: %s  (1/2/3)",G.difficulty==0?"EASY":G.difficulty==1?"NORMAL":"HARD");
        drawText(200,370,1.8f,t,0.9f,0.9f,0.9f,1);
        snprintf(t,sizeof t,"MODE: %s  (TAB)",G.mode==MODE_BOMB?"BOMB DEFUSAL":G.mode==MODE_DM?"BOT DEATHMATCH":"DUMMIES");
        drawText(200,330,1.8f,t,0.9f,0.9f,0.9f,1);
        drawText(200,180,1.2f,"ESC - BACK",0.6f,0.6f,0.6f,1);
    } else if(G.subMenu==3){
        drawText(200,480,2.4f,"LOADOUT",1,0.75f,0.25f,1);
        const char*t[]={"1  TERRORIST","2  COUNTER-TERRORIST","3  RANDOM SIDE","4  PRIMARY: AK-47","5  PRIMARY: AWP","6  PRIMARY: MP5"};
        for(int i=0;i<6;i++)drawText(200,420-i*50,1.6f,t[i],0.85f,0.85f,0.9f,1);
        drawText(200,150,1.2f,"ESC - BACK",0.6f,0.6f,0.6f,1);
    } else if(G.subMenu==4){
        drawText(200,510,2.4f,"SETTINGS",1,0.75f,0.25f,1);
        char t[80];
        snprintf(t,sizeof t,"SENSITIVITY   %.1f",G.sens);drawText(200,440,1.6f,t,G.settingsSel==0?1.f:0.75f,G.settingsSel==0?0.75f:0.75f,0.75f,1);
        snprintf(t,sizeof t,"VOLUME        %.1f",G.volume);drawText(200,400,1.6f,t,G.settingsSel==1?1.f:0.75f,0.75f,0.75f,1);
        snprintf(t,sizeof t,"QUALITY       %s",G.quality==0?"LOW":G.quality==1?"MED":"HIGH");drawText(200,360,1.6f,t,G.settingsSel==2?1.f:0.75f,0.75f,0.75f,1);
        snprintf(t,sizeof t,"FPS CAP       %d",G.fpsCap);drawText(200,320,1.6f,t,G.settingsSel==3?1.f:0.75f,0.75f,0.75f,1);
        snprintf(t,sizeof t,"FULLSCREEN    %s",G.fullscreen?"YES":"NO");drawText(200,280,1.6f,t,G.settingsSel==4?1.f:0.75f,0.75f,0.75f,1);
        drawText(200,150,1.2f,"UP/DOWN SELECT  LEFT/RIGHT CHANGE  ESC BACK",0.6f,0.6f,0.6f,1);
    }
    drawText(60,30,1.1f,"WASD MOVE  MOUSE LOOK  SPACE JUMP/WALL-KICK  SHIFT CROUCH  R RELOAD  F KNIFE  E C4  B BUY  TAB SCORE  G NADE",0.55f,0.6f,0.65f,1);
    glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
}

/* ---------- frame ---------- */
void renderFrame(void){
    SDL_GetWindowSize(g_win,&W,&H);
    if(W<100)W=800;
    if(H<100)H=600;
    glViewport(0,0,W,H);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    if(G.state==ST_MENU){ menuDraw(); SDL_GL_SwapWindow(g_win); return; }

    Player*p=&G.p;
    float fov=1.25f;
    int l,mr,mlh,mrh;mouseButton(&l,&mr,&mlh,&mrh);
    if(G.p.slot==W_AWP&&mr)fov=0.55f;
    glMatrixMode(GL_PROJECTION);glLoadMatrixf(mpersp(fov,(float)W/H,0.04f,320.f).m);
    glMatrixMode(GL_MODELVIEW);
    Vec3 eye=vadd(p->pos,v3(0,(p->onGround?1.62f:1.58f)+p->bob+p->viewKick,0));
    Vec3 dir=playerViewDir();
    mload(mlookAt(eye,vadd(eye,dir),v3(0,1,0)));
    glColor3f(1.f,1.f,1.f);
    worldRender();
    botsDraw();
    drawEffects();
    weaponDrawView();
    hudDraw();
    if(G.state==ST_PAUSE){
        glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);
        glMatrixMode(GL_PROJECTION);glLoadMatrixf(mortho(0,800,0,600,0.1f,10.f).m);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        drawRect(0,0,800,600,0,0,0,0.6f);
        drawText(330,320,3.f,"PAUSED",1,0.7f,0.2f,1);
        drawText(280,270,1.5f,"ESC - RESUME   Q - MAIN MENU",0.9f,0.9f,0.9f,1);
        glEnable(GL_DEPTH_TEST);
    }
    SDL_GL_SwapWindow(g_win);
}
