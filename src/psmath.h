/* math.h - tiny vector/matrix helpers (header only, C99) */
#ifndef PS_MATH_H
#define PS_MATH_H
#include <math.h>

typedef struct { float x, y, z; } Vec3;

static inline Vec3 v3(float x, float y, float z){ Vec3 v={x,y,z}; return v; }
static inline Vec3 vadd(Vec3 a, Vec3 b){ return v3(a.x+b.x,a.y+b.y,a.z+b.z); }
static inline Vec3 vsub(Vec3 a, Vec3 b){ return v3(a.x-b.x,a.y-b.y,a.z-b.z); }
static inline Vec3 vmul(Vec3 a, float s){ return v3(a.x*s,a.y*s,a.z*s); }
static inline float vdot(Vec3 a, Vec3 b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
static inline Vec3 vcross(Vec3 a, Vec3 b){
    return v3(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x);
}
static inline float vlen(Vec3 a){ return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z); }
static inline Vec3 vnorm(Vec3 a){ float l=vlen(a); return l>1e-6f?vmul(a,1.f/l):v3(0,0,0); }
static inline float vdist(Vec3 a, Vec3 b){ return vlen(vsub(a,b)); }

typedef struct { float m[16]; } Mat4;

static inline Mat4 mident(void){
    Mat4 o; for(int i=0;i<16;i++) o.m[i]=0.f;
    o.m[0]=o.m[5]=o.m[10]=o.m[15]=1.f; return o;
}
static inline Mat4 mmul(Mat4 a, Mat4 b){
    Mat4 o;
    for(int c=0;c<4;c++) for(int r=0;r<4;r++){
        float s=0; for(int k=0;k<4;k++) s+=a.m[k*4+r]*b.m[c*4+k];
        o.m[c*4+r]=s;
    }
    return o;
}
static inline Mat4 mpersp(float fovy, float aspect, float n, float f){
    Mat4 o=mident(); float t=1.f/tanf(fovy*0.5f);
    o.m[0]=t/aspect; o.m[5]=t; o.m[10]=(f+n)/(n-f); o.m[11]=-1.f; o.m[14]=2.f*f*n/(n-f); o.m[15]=0.f;
    return o;
}
static inline Mat4 mortho(float l,float r,float b,float t,float n,float f){
    Mat4 o=mident();
    o.m[0]=2.f/(r-l); o.m[5]=2.f/(t-b); o.m[10]=-2.f/(f-n);
    o.m[12]=-(r+l)/(r-l); o.m[13]=-(t+b)/(t-b); o.m[14]=-(f+n)/(f-n);
    return o;
}
static inline Mat4 mrotY(float a){
    Mat4 o=mident(); float c=cosf(a),s=sinf(a);
    o.m[0]=c; o.m[2]=-s; o.m[8]=s; o.m[10]=c; return o;
}
static inline Mat4 mrotX(float a){
    Mat4 o=mident(); float c=cosf(a),s=sinf(a);
    o.m[5]=c; o.m[6]=s; o.m[9]=-s; o.m[10]=c; return o;
}
static inline Mat4 mrotZ(float a){
    Mat4 o=mident(); float c=cosf(a),s=sinf(a);
    o.m[0]=c; o.m[1]=s; o.m[4]=-s; o.m[5]=c; return o;
}
static inline Mat4 mtrans(Vec3 v){ Mat4 o=mident(); o.m[12]=v.x; o.m[13]=v.y; o.m[14]=v.z; return o; }
static inline Mat4 mscale(Vec3 v){ Mat4 o=mident(); o.m[0]=v.x; o.m[5]=v.y; o.m[10]=v.z; return o; }
static inline Mat4 mlookAt(Vec3 eye,Vec3 ctr,Vec3 up){
    Vec3 f=vnorm(vsub(ctr,eye)), s=vnorm(vcross(f,up)), u=vcross(s,f);
    Mat4 o=mident();
    o.m[0]=s.x;o.m[4]=s.y;o.m[8]=s.z;  o.m[12]=-vdot(s,eye);
    o.m[1]=u.x;o.m[5]=u.y;o.m[9]=u.z;  o.m[13]=-vdot(u,eye);
    o.m[2]=-f.x;o.m[6]=-f.y;o.m[10]=-f.z; o.m[14]=vdot(f,eye);
    return o;
}
static inline void mload(Mat4 m){ glLoadMatrixf(m.m); }
static inline void mmult(Mat4 m){ glMultMatrixf(m.m); }
static inline float clampf(float v,float a,float b){ return v<a?a:(v>b?b:v); }
static inline float lerpf(float a,float b,float t){ return a+(b-a)*t; }
static inline float randf(void){ return (float)rand()/(float)RAND_MAX; }
#endif
