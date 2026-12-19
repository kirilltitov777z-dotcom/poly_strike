#include "game.h"
GLuint g_tex[TEX_COUNT];

static unsigned char *make(int n){
    unsigned char *p = (unsigned char*)malloc((size_t)n*4);
    return p;
}
static void px(unsigned char *p,int n,int x,int y,int r,int g,int b){
    int i=(y*n+x)*4; p[i]=(unsigned char)r; p[i+1]=(unsigned char)g; p[i+2]=(unsigned char)b; p[i+3]=255;
}
static int h(int x,int y,int s){ return (int)((((unsigned)x*73856093u)^((unsigned)y*19349663u)^(unsigned)s)&255u); }

static unsigned char* sand(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int v=h(x/2,y/2,1)*0.35+h(x/8,y/8,2)*0.35+h(x,y,3)*0.3;
        int w=(x%32<1)||(y%32<1);
        px(p,N,x,y,w?138:150+v*0.28, w?118:128+v*0.26, w?84:92+v*0.22);
    } return p;
}
static unsigned char* brick(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int row=y/16, off=(row&1)?8:0, bx=(x+off)%16, by=y%16;
        int mortar=(by<2)||(bx<2);
        int g=h((x+off)/16,row,7)*0.25;
        if(mortar) px(p,N,x,y,168,160,142);
        else px(p,N,x,y,108+g,52+g,38+g);
    } return p;
}
static unsigned char* plaster(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int v=h(x/4,y/4,11)*0.4+h(x,y,12)*0.2;
        px(p,N,x,y,186+v*0.2,180+v*0.2,164+v*0.18);
    } return p;
}
static unsigned char* wood(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int grain=(int)(6*sinf(x*0.5f+h(0,y/6,5)*0.05f));
        int seam=(x%16<1), v=h(x/3,y,9)*0.15;
        int c=118+v+grain;
        px(p,N,x,y,seam?62:c, seam?40:(c*0.66f), seam?22:(c*0.36f));
    } return p;
}
static unsigned char* metal(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int br=(x%8<1), v=h(x,y,21)*0.12;
        px(p,N,x,y,br?70:96+v,br?74:102+v,br?80:108+v);
    } return p;
}
static unsigned char* flr(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int tile=(x%32<2)||(y%32<2), v=h(x/6,y/6,31)*0.2;
        px(p,N,x,y,tile?84:112+v,tile?78:106+v,tile?68:92+v);
    } return p;
}
static unsigned char* dirt(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int v=h(x/3,y/3,41)*0.5+h(x,y,42)*0.2;
        px(p,N,x,y,110+v*0.3,100+v*0.26,76+v*0.2);
    } return p;
}
static unsigned char* grate(void){
    const int N=64; unsigned char*p=make(N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int bar=(x%8)<2||(y%8)<2;
        px(p,N,x,y,bar?60:26,bar?66:30,bar?72:34);
    } return p;
}

static void upload(GLuint t,unsigned char*d){
    glBindTexture(GL_TEXTURE_2D,t);
    int n=64;
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,n,n,0,GL_RGBA,GL_UNSIGNED_BYTE,d);
    unsigned char *src=d;
    /* manual mip chain: 2x2 box filter, no GLU and no GL extension needed */
    for(int lvl=1;n>1;lvl++){
        int m=n/2; unsigned char *nd=malloc((size_t)m*m*4);
        for(int y=0;y<m;y++)for(int x=0;x<m;x++)for(int c=0;c<4;c++){
            int i0=((y*2)*n+x*2)*4+c, i1=((y*2)*n+x*2+1)*4+c;
            int i2=((y*2+1)*n+x*2)*4+c, i3=((y*2+1)*n+x*2+1)*4+c;
            nd[(y*m+x)*4+c]=(unsigned char)((src[i0]+src[i1]+src[i2]+src[i3])/4);
        }
        glTexImage2D(GL_TEXTURE_2D,lvl,GL_RGBA,m,m,0,GL_RGBA,GL_UNSIGNED_BYTE,nd);
        free(src); src=nd; n=m;
    }
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    free(src);
}

void texInit(void){
    glGenTextures(TEX_COUNT,g_tex);
    upload(g_tex[TEX_SAND],sand());
    upload(g_tex[TEX_BRICK],brick());
    upload(g_tex[TEX_PLASTER],plaster());
    upload(g_tex[TEX_WOOD],wood());
    upload(g_tex[TEX_METAL],metal());
    upload(g_tex[TEX_FLOOR],flr());
    upload(g_tex[TEX_DIRT],dirt());
    upload(g_tex[TEX_GRATE],grate());
}
