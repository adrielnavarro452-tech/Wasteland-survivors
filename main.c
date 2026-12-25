#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("Wasteland Survivors", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define PI 3.14159265f
#define MAX_ENEMIES 3
#define BUF_SIZE (512 * 1024)

static unsigned int __attribute__((aligned(16))) list[BUF_SIZE / 4];
static unsigned int __attribute__((aligned(16))) zbuf[512 * 272];
static unsigned int __attribute__((aligned(16))) fb0[512 * 272];
static unsigned int __attribute__((aligned(16))) fb1[512 * 272];

typedef struct { unsigned int color; float x,y,z; } Vertex;
typedef struct { unsigned int count; Vertex *v; } Mesh;
typedef struct { float x,z, hp, attack_cd; } Enemy;

static Mesh playerMesh, enemyMesh, canMesh, palletMesh, barrierMesh;
static float px=0.0f, pz=2.5f, yaw=0.0f, health=100.0f, stamina=100.0f;
static float attackTimer=0.0f, worldTime=0.0f;
static int kills=0;
static Enemy enemies[MAX_ENEMIES] = {
    {-4.0f,-5.0f,60.0f,0}, {4.0f,-7.0f,60.0f,0}, {0.0f,-11.0f,60.0f,0}
};

static int loadMesh(const char *path, Mesh *m) {
    FILE *f=fopen(path,"rb");
    if(!f) return 0;
    char magic[4]; unsigned int n=0;
    if(fread(magic,1,4,f)!=4 || memcmp(magic,"PSPM",4)!=0 || fread(&n,4,1,f)!=1) { fclose(f); return 0; }
    if(n==0 || n>50000) { fclose(f); return 0; }
    m->v=(Vertex*)malloc(sizeof(Vertex)*n);
    if(!m->v) { fclose(f); return 0; }
    m->count=n;
    for(unsigned int i=0;i<n;i++) {
        float x,y,z; unsigned int c;
        if(fread(&x,4,1,f)!=1 || fread(&y,4,1,f)!=1 || fread(&z,4,1,f)!=1 || fread(&c,4,1,f)!=1) {
            fclose(f); free(m->v); m->v=0; m->count=0; return 0;
        }
        m->v[i].color=c; m->v[i].x=x; m->v[i].y=y; m->v[i].z=z;
    }
    fclose(f); return 1;
}
static void drawMesh(Mesh *m) {
    if(!m || !m->v) return;
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,
                    m->count, 0, m->v);
}
static void drawGround(void) {
    Vertex v[] = {
        {0xff45413a,-40,0,-40},{0xff45413a,40,0,-40},{0xff45413a,40,0,40},
        {0xff45413a,-40,0,-40},{0xff45413a,40,0,40},{0xff45413a,-40,0,40}
    };
    sceGumDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,6,0,v);
}
static void drawRoad(void) {
    Vertex v[] = {
        {0xff303030,-2.8f,0.012f,-35},{0xff303030,2.8f,0.012f,-35},{0xff303030,2.8f,0.012f,35},
        {0xff303030,-2.8f,0.012f,-35},{0xff303030,2.8f,0.012f,35},{0xff303030,-2.8f,0.012f,35}
    };
    sceGumDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,6,0,v);
}
static void drawActor(Mesh *m,float x,float z,float rot,float scale) {
    ScePspFVector3 p={x,0,z};
    sceGumPushMatrix();
    sceGumTranslate(&p);
    sceGumRotateY(rot);
    sceGumScale(&(ScePspFVector3){scale,scale,scale});
    drawMesh(m);
    sceGumPopMatrix();
}
static void setup3D(void) {
    sceGuStart(GU_DIRECT,list);
    sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);
    sceGuDispBuffer(480,272,(void*)0x88000,512);
    sceGuDepthBuffer((void*)0x110000,512);
    sceGuOffset(2048-240,2048-136);
    sceGuViewport(2048,2048,480,272);
    sceGuDepthRange(65535,0);
    sceGuScissor(0,0,480,272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuClearColor(0xff8797a1);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}
static void render(void) {
    sceGuStart(GU_DIRECT,list);
    sceGuClearColor(0xff8797a1);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f,16.0f/9.0f,0.5f,120.0f);
    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    ScePspFVector3 eye={px+7.0f*sinf(yaw),5.2f,pz+7.0f*cosf(yaw)};
    ScePspFVector3 target={px,1.0f,pz-1.0f};
    ScePspFVector3 up={0,1,0};
    sceGumLookAt(&eye,&target,&up);
    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();
    drawGround(); drawRoad();

    drawActor(&barrierMesh,-3.6f,-4.0f,0,1.0f);
    drawActor(&barrierMesh,3.6f,-9.0f,0,1.0f);
    drawActor(&palletMesh,-5.0f,-9.0f,0,1.0f);
    drawActor(&canMesh,4.6f,-3.5f,0.3f,1.4f);
    drawActor(&canMesh,-4.8f,-2.2f,-0.6f,1.4f);

    for(int i=0;i<MAX_ENEMIES;i++) if(enemies[i].hp>0)
        drawActor(&enemyMesh,enemies[i].x,enemies[i].z,0,1.0f);
    drawActor(&playerMesh,px,pz,yaw,1.0f);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}
static float dist2(float x1,float z1,float x2,float z2) {
    float x=x1-x2,z=z1-z2; return x*x+z*z;
}
static void update(float dt, SceCtrlData *pad) {
    worldTime+=dt;
    float ax=0,az=0;
    if(pad->Buttons & PSP_CTRL_UP) az-=1;
    if(pad->Buttons & PSP_CTRL_DOWN) az+=1;
    if(pad->Buttons & PSP_CTRL_LEFT) ax-=1;
    if(pad->Buttons & PSP_CTRL_RIGHT) ax+=1;
    // Analog stick also works; digital input remains available.
    if(pad->Lx>30 && pad->Lx<220) ax+=(pad->Lx-128)/92.0f;
    if(pad->Ly>30 && pad->Ly<220) az+=(pad->Ly-128)/92.0f;
    float len=sqrtf(ax*ax+az*az);
    if(len>1.0f){ax/=len;az/=len;}
    if(len>0.08f) {
        px+=ax*3.2f*dt; pz+=az*3.2f*dt;
        yaw=atan2f(ax,az);
    }
    if(px>18)px=18;if(px< -18)px=-18;if(pz>18)pz=18;if(pz< -22)pz=-22;
    if(attackTimer>0) attackTimer-=dt;
    if((pad->Buttons & PSP_CTRL_CROSS) && attackTimer<=0) {
        attackTimer=0.42f;
        for(int i=0;i<MAX_ENEMIES;i++) {
            if(enemies[i].hp>0 && dist2(px,pz,enemies[i].x,enemies[i].z)<8.0f) {
                enemies[i].hp-=25.0f;
                if(enemies[i].hp<=0) kills++;
            }
        }
    }
    for(int i=0;i<MAX_ENEMIES;i++) if(enemies[i].hp>0) {
        float dx=px-enemies[i].x,dz=pz-enemies[i].z;
        float d=sqrtf(dx*dx+dz*dz);
        if(d>0.9f && d>0.001f) {
            enemies[i].x+=(dx/d)*1.25f*dt;
            enemies[i].z+=(dz/d)*1.25f*dt;
        } else {
            enemies[i].attack_cd-=dt;
            if(enemies[i].attack_cd<=0) {
                health-=8.0f; enemies[i].attack_cd=0.85f;
            }
        }
    }
    if(pad->Buttons & PSP_CTRL_START) { health=100.0f; kills=0; px=0;pz=2.5f;
        enemies[0]=(Enemy){-4,-5,60,0}; enemies[1]=(Enemy){4,-7,60,0}; enemies[2]=(Enemy){0,-11,60,0}; }
}
int main(void) {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    loadMesh("assets/knight.pspm",&playerMesh);
    loadMesh("assets/rogue.pspm",&enemyMesh);
    loadMesh("assets/jerrycan.pspm",&canMesh);
    loadMesh("assets/pallets.pspm",&palletMesh);
    loadMesh("assets/barrier.pspm",&barrierMesh);
    setup3D();
    unsigned int last=sceKernelGetSystemTimeLow();
    while(1) {
        SceCtrlData pad; sceCtrlReadBufferPositive(&pad,1);
        unsigned int now=sceKernelGetSystemTimeLow();
        float dt=(now-last)/1000000.0f; last=now;
        if(dt>0.05f)dt=0.05f;
        update(dt,&pad);
        render();
        pspDebugScreenSetXY(1,1);
        pspDebugScreenSetTextColor(0xffffffff);
        pspDebugScreenPrintf("WASTELAND SURVIVORS  |  DAY 01\n");
        pspDebugScreenPrintf("HP: %3d   ENEMIES DOWN: %d/3\n",(int)health,kills);
        pspDebugScreenPrintf("D-PAD/ANALOG: MOVE   X: MELEE   START: RESTART\n");
        if(health<=0) pspDebugScreenPrintf("\nYOU WERE OVERRUN! PRESS START TO TRY AGAIN.");
    }
    sceKernelExitGame();
    return 0;
}
