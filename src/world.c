#include "game.h"
#include <stdlib.h>

#define MAXB 800
static Box boxes[MAXB];
static int nb = 0;
static GLuint dlist[TEX_COUNT];
static RadarSeg segs[512]; static int nseg;
static Vec3 wps[MAX_WAYPOINTS]; static int nwp;
static Vec3 sp[2]; static float spy[2];
static Box sites[2];

static void addbox(float x,float y,float z,float sx,float sy,float sz,int tex,int solid){
    if(nb>=MAXB) return;
    Box *b=&boxes[nb++];
    b->mn=v3(x,y,z); b->mx=v3(x+sx,y+sy,z+sz);
    b->tex=tex; b->solid=solid; b->alive=1; b->hp=0; b->crate=0;
}
static void crate(float x,float y,float z,float s){
    addbox(x,y,z,s,s,s,TEX_WOOD,1);
    boxes[nb-1].crate=1; boxes[nb-1].hp=4;
}
static void wall(float x,float y,float z,float sx,float sy,float sz){ addbox(x,y,z,sx,sy,sz,TEX_PLASTER,1); }
static void sand(float x,float y,float z,float sx,float sy,float sz){ addbox(x,y,z,sx,sy,sz,TEX_SAND,1); }
static void wood(float x,float y,float z,float sx,float sy,float sz){ addbox(x,y,z,sx,sy,sz,TEX_WOOD,1); }
static void metal(float x,float y,float z,float sx,float sy,float sz){ addbox(x,y,z,sx,sy,sz,TEX_METAL,1); }
static void wp(float x,float y,float z){ if(nwp<MAX_WAYPOINTS) wps[nwp++]=v3(x,y,z); }
static Box addboxRange(float x0,float y0,float z0,float x1,float y1,float z1);

/* ---------------- geometry ---------------- */
static void buildMirage(void){
    addbox(-34,-1,-34,68,1,68,TEX_FLOOR,1);
    /* outer walls */
    sand(-34,0,-34,68,9,1); sand(-34,0,33,68,9,1);
    sand(-34,0,-34,1,9,68); sand(33,0,-34,1,9,68);
    /* T spawn back wall and cover */
    wall(-11,0,29,22,5,1); wood(-6,0,24,3,2.2f,3); wood(3,0,24,3,2.2f,3);
    /* CT spawn */
    wall(-11,0,-32,22,5,1); wood(-4,0,-27,3,2.2f,3); wood(4,0,-27,3,2.2f,3);
    /* mid corridor walls with door gaps */
    sand(-6,0,-20,1,6,14); sand(-6,0,-3,1,6,11); sand(-6,0,10,1,6,12);
    sand(5,0,-20,1,6,14); sand(5,0,-3,1,6,11); sand(5,0,10,1,6,12);
    /* arches at mid doors */
    sand(-6,6,-6,1,2,5); sand(5,6,-6,1,2,5); sand(-6,6,9,1,2,3); sand(5,6,9,1,2,3);
    /* mid cover */
    crate(-1.5f,0,4,3); crate(-1.5f,0,7,3); addbox(-2,0,-8,4,1.2f,2,TEX_SAND,1);
    /* A site (left) */
    wall(-24,0,-26,18,6,1); wall(-32,0,-26,1,6,24); wall(-32,0,-3,8,6,1);
    sand(-16,0,-20,1,5,7); sand(-16,0,-9,1,5,6);
    crate(-27,0,-22,3); crate(-23,0,-23,3); crate(-26,0,-16,3);
    crate(-20,0,-13,3); crate(-29,0,-9,3);
    /* balcony + ramp on A */
    wood(-14,3.2f,-18,8,0.4f,7);
    wood(-14,0,-18,0.4f,3.2f,7);
    for(int i=0;i<8;i++) addbox(-8+i*0.8f, i*0.4f, -18, 0.9f, 0.41f, 5, TEX_SAND,1);
    wall(-22,0,-18,1,3,4); wall(-14,0,-11,8,2,0.5f);
    /* B site (right) */
    wall(14,0,-26,18,6,1); wall(31,0,-26,1,6,24); wall(24,0,-3,8,6,1);
    sand(15,0,-20,1,5,7); sand(15,0,-9,1,5,6);
    crate(20,0,-22,3); crate(24,0,-23,3); crate(27,0,-17,3);
    crate(18,0,-13,3); crate(29,0,-10,3);
    /* B ramp */
    for(int i=0;i<7;i++) addbox(12+i*0.9f, i*0.42f, -7, 1.0f, 0.43f, 4, TEX_SAND,1);
    metal(19,2.9f,-7,6,0.4f,5);
    /* arches between mid and sites */
    sand(-7,0,-14,2,5,2); sand(-9,0,-14,2,5,2);
    sand(6,0,-14,2,5,2); sand(8,0,-14,2,5,2);
    /* windows / cover mid */
    wall(-4,0,16,3,2,1); wall(2,0,16,3,2,1);
    /* decorative pillars */
    for(int i=0;i<4;i++){ sand(-30+i*1.5f,0,28,0.8f,7,0.8f); sand(28-i*1.5f,0,28,0.8f,7,0.8f); }

    sp[0]=v3(-4,0,26); spy[0]=0.f;
    sp[1]=v3(4,0,-29); spy[1]=3.14159f;
    sites[0]=addboxRange(-30,-3,-27,-14,4,-10);
    sites[1]=addboxRange(16,-3,-25,30,4,-9);
    /* waypoints */
    wp(-4,0,26); wp(-3,0,18); wp(0,0,10); wp(0,0,2); wp(0,0,-6);
    wp(-3,0,-12); wp(-10,0,-14); wp(-16,0,-16); wp(-24,0,-18); wp(-27,0,-22);
    wp(4,0,-12); wp(12,0,-14); wp(20,0,-18); wp(26,0,-20);
    wp(4,0,-29); wp(-4,0,-29); wp(6,0,4); wp(-8,0,4);
}
/* site bounding box helper */
static Box addboxRange(float x0,float y0,float z0,float x1,float y1,float z1){
    Box b; b.mn=v3(x0,y0,z0); b.mx=v3(x1,y1,z1); return b;
}

static void buildBhop(void){
    addbox(-8,-1,-70,16,1,140,TEX_FLOOR,1);
    sand(-9,0,-70,1,4,140); sand(8,0,-70,1,4,140);
    sand(-9,0,70,18,4,1);
    /* platforms with gaps to jump */
    for(int i=0;i<14;i++){
        float z=58-i*9;
        addbox(-4,0,z-3,8,0.6f,6,TEX_SAND,1);
        if(i%2==0){ crate(-2,0.6f,z,2); crate(1,0.6f,z,2); }
        else { addbox(-4,0.6f,z-0.5f,8,1.6f,1,TEX_PLASTER,1); }
    }
    /* finish ramp */
    for(int i=0;i<10;i++) addbox(-4,i*0.4f,-52+i*0.9f,8,0.42f,1,TEX_SAND,1);
    sp[0]=v3(0,0,62); spy[0]=0.f;
    sp[1]=v3(0,0,62); spy[1]=0.f;
    sites[0]=addboxRange(-4,-1,-55,4,5,-45);
    sites[1]=addboxRange(-4,-1,-55,4,5,-45);
    for(int i=0;i<14;i++) wp(0,0,58-i*9);
}

static void buildSurf(void){
    addbox(-30,-1,-34,60,1,70,TEX_FLOOR,1);
    sand(-30,0,-34,1,10,70); sand(29,0,-34,1,10,70);
    sand(-30,0,35,60,10,1); sand(-30,0,-34,60,10,1);
    /* big surf ramps: staircase approximation with sloped-looking faces */
    for(int i=0;i<18;i++){
        float y=i*0.45f;
        addbox(-26+i*1.2f, y, -20, 1.3f, y+0.45f, 30, TEX_GRATE,1);
        addbox(10-i*1.2f, y, -20, 1.3f, y+0.45f, 30, TEX_METAL,1);
    }
    sand(-28,0,10,56,2,1);
    sp[0]=v3(0,0,28); spy[0]=0.f;
    sp[1]=v3(0,0,28); spy[1]=0.f;
    sites[0]=addboxRange(-20,-1,-10,20,8,10);
    sites[1]=addboxRange(-20,-1,-10,20,8,10);
    wp(0,0,28); wp(0,0,10); wp(0,0,-10);
}

void worldInit(int map){
    nb=0; nseg=0; nwp=0;
    if(map==MAP_MIRAGE) buildMirage();
    else if(map==MAP_BHOP) buildBhop();
    else buildSurf();
    worldRebuild();
}

void worldRebuild(void){
    for(int t=0;t<TEX_COUNT;t++){
        if(dlist[t]) glDeleteLists(dlist[t],1);
        dlist[t]=glGenLists(1);
        glNewList(dlist[t],GL_COMPILE);
        glBindTexture(GL_TEXTURE_2D,g_tex[t]);
        for(int i=0;i<nb;i++){
            Box *b=&boxes[i];
            if(!b->alive || b->tex!=t) continue;
            float x0=b->mn.x,y0=b->mn.y,z0=b->mn.z,x1=b->mx.x,y1=b->mx.y,z1=b->mx.z;
            float su=(x1-x0)*0.5f, sv=(y1-y0)*0.5f, sw=(z1-z0)*0.5f;
            glBegin(GL_QUADS);
            /* +X */
            glNormal3f(1,0,0); glTexCoord2f(0,0);glVertex3f(x1,y0,z0); glTexCoord2f(sw,0);glVertex3f(x1,y0,z1);
            glTexCoord2f(sw,sv);glVertex3f(x1,y1,z1); glTexCoord2f(0,sv);glVertex3f(x1,y1,z0);
            /* -X */
            glNormal3f(-1,0,0); glTexCoord2f(0,0);glVertex3f(x0,y0,z1); glTexCoord2f(sw,0);glVertex3f(x0,y0,z0);
            glTexCoord2f(sw,sv);glVertex3f(x0,y1,z0); glTexCoord2f(0,sv);glVertex3f(x0,y1,z1);
            /* +Y */
            glNormal3f(0,1,0); glTexCoord2f(0,0);glVertex3f(x0,y1,z0); glTexCoord2f(su,0);glVertex3f(x1,y1,z0);
            glTexCoord2f(su,sw);glVertex3f(x1,y1,z1); glTexCoord2f(0,sw);glVertex3f(x0,y1,z1);
            /* -Y */
            glNormal3f(0,-1,0); glTexCoord2f(0,0);glVertex3f(x0,y0,z1); glTexCoord2f(su,0);glVertex3f(x1,y0,z1);
            glTexCoord2f(su,sw);glVertex3f(x1,y0,z0); glTexCoord2f(0,sw);glVertex3f(x0,y0,z0);
            /* +Z */
            glNormal3f(0,0,1); glTexCoord2f(0,0);glVertex3f(x1,y0,z1); glTexCoord2f(su,0);glVertex3f(x0,y0,z1);
            glTexCoord2f(su,sv);glVertex3f(x0,y1,z1); glTexCoord2f(0,sv);glVertex3f(x1,y1,z1);
            /* -Z */
            glNormal3f(0,0,-1); glTexCoord2f(0,0);glVertex3f(x0,y0,z0); glTexCoord2f(su,0);glVertex3f(x1,y0,z0);
            glTexCoord2f(su,sv);glVertex3f(x1,y1,z0); glTexCoord2f(0,sv);glVertex3f(x0,y1,z0);
            glEnd();
        }
        glEndList();
    }
    nseg=0;
    for(int i=0;i<nb;i++){
        Box*b=&boxes[i];
        if(!b->alive || b->mx.y-b->mn.y<1.2f) continue;
        if(nseg+4>512) break;
        RadarSeg s;
        s.x1=b->mn.x;s.z1=b->mn.z;s.x2=b->mx.x;s.z2=b->mn.z; segs[nseg++]=s;
        s.x1=b->mx.x;s.z1=b->mn.z;s.x2=b->mx.x;s.z2=b->mx.z; segs[nseg++]=s;
        s.x1=b->mx.x;s.z1=b->mx.z;s.x2=b->mn.x;s.z2=b->mx.z; segs[nseg++]=s;
        s.x1=b->mn.x;s.z1=b->mx.z;s.x2=b->mn.x;s.z2=b->mn.z; segs[nseg++]=s;
    }
}

void worldRender(void){
    for(int t=0;t<TEX_COUNT;t++) glCallList(dlist[t]);
}

/* ---------------- collision ---------------- */
static int blocked(Vec3 p,float r,float h){
    for(int i=0;i<nb;i++){
        Box*b=&boxes[i];
        if(!b->alive||!b->solid) continue;
        if(p.x+r>b->mn.x&&p.x-r<b->mx.x&&p.z+r>b->mn.z&&p.z-r<b->mx.z&&p.y<b->mx.y&&p.y+h>b->mn.y) return 1;
    }
    return 0;
}

int worldMove(Vec3 *pos,Vec3 delta,float r,float h,int *ground){
    float len=vlen(delta); int steps=len>0.35f?(int)ceilf(len/0.35f):1; if(steps<1)steps=1;
    Vec3 st=vmul(delta,1.f/steps);
    for(int s=0;s<steps;s++){
        /* X */
        Vec3 old=*pos; pos->x+=st.x;
        if(blocked(*pos,r,h)){
            pos->x=old.x;
            if(*ground){
                Vec3 t=*pos; t.y+=0.55f;
                if(!blocked(t,r,h)){ t.x+=st.x; if(!blocked(t,r,h)) *pos=t; }
            }
        }
        /* Z */
        old=*pos; pos->z+=st.z;
        if(blocked(*pos,r,h)){
            pos->z=old.z;
            if(*ground){
                Vec3 t=*pos; t.y+=0.55f;
                if(!blocked(t,r,h)){ t.z+=st.z; if(!blocked(t,r,h)) *pos=t; }
            }
        }
        /* Y */
        pos->y+=st.y;
        for(int i=0;i<nb;i++){
            Box*b=&boxes[i];
            if(!b->alive||!b->solid) continue;
            if(pos->x+r>b->mn.x&&pos->x-r<b->mx.x&&pos->z+r>b->mn.z&&pos->z-r<b->mx.z&&pos->y<b->mx.y&&pos->y+h>b->mn.y){
                if(st.y<=0){ pos->y=b->mx.y; *ground=1; }
                else pos->y=b->mn.y-h;
            }
        }
    }
    return *ground;
}

int worldRay(Vec3 o,Vec3 d,float maxd,Vec3 *hit,Vec3 *nrm,int *tex,float *dist){
    float best=maxd; int bi=-1; Vec3 bn=v3(0,1,0);
    d=vnorm(d);
    for(int i=0;i<nb;i++){
        Box*b=&boxes[i];
        if(!b->alive) continue;
        float t0=0.f,t1=best, ax=0, sign=1;
        int ok=1;
        float oo[3],dd[3],mn[3],mx[3];
        oo[0]=o.x;oo[1]=o.y;oo[2]=o.z; dd[0]=d.x;dd[1]=d.y;dd[2]=d.z;
        mn[0]=b->mn.x;mn[1]=b->mn.y;mn[2]=b->mn.z; mx[0]=b->mx.x;mx[1]=b->mx.y;mx[2]=b->mx.z;
        for(int a=0;a<3&&ok;a++){
            if(fabsf(dd[a])<1e-6f){ if(oo[a]<mn[a]||oo[a]>mx[a]) ok=0; continue; }
            float inv=1.f/dd[a]; float ta=(mn[a]-oo[a])*inv, tb=(mx[a]-oo[a])*inv; int sg=1;
            if(ta>tb){ float q=ta;ta=tb;tb=q; sg=-1; }
            if(ta>t0){ t0=ta; ax=a; sign=sg; }
            if(tb<t1) t1=tb;
            if(t0>t1) ok=0;
        }
        if(ok&&t0>0.001f&&t0<best){ best=t0; bi=i; bn=v3(0,0,0); if(ax==0)bn.x=sign; else if(ax==1)bn.y=sign; else bn.z=sign; }
    }
    if(bi<0) return 0;
    *hit=vadd(o,vmul(d,best)); if(nrm)*nrm=bn; if(tex)*tex=boxes[bi].tex; if(dist)*dist=best;
    return 1;
}

int worldVisible(Vec3 a,Vec3 b){
    Vec3 d=vsub(b,a); float len=vlen(d); if(len<0.1f)return 1;
    Vec3 h,n; int t; float dist;
    if(!worldRay(a,d,len,&h,&n,&t,&dist)) return 1;
    return dist>=len-0.25f;
}

void worldSpawn(int team,Vec3 *pos,float *yaw){ *pos=sp[team?1:0]; *yaw=spy[team?1:0]; }
Vec3* worldWaypoints(int *count){ *count=nwp; return wps; }

void worldHitBox(Vec3 p,int dmg){
    for(int i=0;i<nb;i++){
        Box*b=&boxes[i];
        if(!b->alive||!b->crate) continue;
        if(p.x>=b->mn.x-0.1f&&p.x<=b->mx.x+0.1f&&p.y>=b->mn.y-0.1f&&p.y<=b->mx.y+0.1f&&p.z>=b->mn.z-0.1f&&p.z<=b->mx.z+0.1f){
            b->hp-=dmg;
            for(int k=0;k<6;k++){
                Particle *pt=&G.particles[((int)(G.time*1000)+k)%MAX_PARTICLES];
                pt->active=1; pt->pos=vadd(p,vmul(v3(randf()-0.5f,randf()*0.5f,randf()-0.5f),0.7f));
                pt->vel=v3(randf()-0.5f,randf()*2.f,randf()-0.5f); pt->life=0.5f+randf()*0.4f; pt->size=0.08f;
                pt->r=0.55f;pt->g=0.38f;pt->b=0.20f;
            }
            if(b->hp<=0){ b->alive=0; worldRebuild(); sfx(SF_EXPLODE); }
            return;
        }
    }
}

int worldRadar(RadarSeg *out,int max){
    int n=nseg<max?nseg:max; memcpy(out,segs,(size_t)n*sizeof(RadarSeg)); return n;
}
int worldInSite(Vec3 p,int *site){
    for(int i=0;i<2;i++) if(p.x>=sites[i].mn.x&&p.x<=sites[i].mx.x&&p.z>=sites[i].mn.z&&p.z<=sites[i].mx.z){ if(site)*site=i; return 1; }
    return 0;
}
