#include "game.h"
#include <stdio.h>

Game G;

static void vmouse(float *x,float *y){
    int mx,my,w,h; SDL_GetMouseState(&mx,&my); SDL_GetWindowSize(g_win,&w,&h);
    if(w<=0)w=800;
    if(h<=0)h=600;
    *x=(float)mx*800.f/w; *y=600.f-(float)my*600.f/h;
}

void roundReset(void){
    Player*p=&G.p;
    worldSpawn(p->team,&p->pos,&p->yaw);p->pitch=0;p->vel=v3(0,0,0);
    p->health=100;p->armor=p->hasKit?100:0;p->helmet=p->helmet?1:1;p->alive=1;
    p->reloading=0;p->reloadT=0;p->flash=0;p->bhopCombo=0;
    p->slot=p->primary;p->fireT=0;p->recoil=0;
    p->ammo[p->primary]=p->primary==W_AWP?5:(p->primary==W_P90?50:30);
    p->reserve[p->primary]=p->primary==W_AWP?35:90;
    p->ammo[p->secondary]=p->secondary==W_USPS?12:7;
    p->reserve[p->secondary]=p->secondary==W_USPS?48:35;
    memset(G.nades,0,sizeof G.nades);
    memset(G.tracers,0,sizeof G.tracers);
    memset(G.shells,0,sizeof G.shells);
    G.bomb.planted=0;G.bomb.ticking=0;G.bomb.timer=40.f;
    G.roundTime=105;G.smokeT=0;G.state=ST_PLAY;
    if(G.mode==MODE_DM){ p->money+=200; }
    G.p.style*=0.5f;
    botsInit();
}

void gameInit(void){
    memset(&G,0,sizeof G);
    G.state=ST_MENU;G.map=MAP_MIRAGE;G.mode=MODE_BOMB;G.numBots=4;
    G.difficulty=1;G.side=TEAM_T;G.quality=1;G.fpsCap=60;G.sens=1.f;G.volume=0.6f;
    G.menuSel=0;G.subMenu=0;
    G.p.hasKit=0;G.p.helmet=1;
    worldInit(G.map);
    playerInit();
    botsInit();
    G.round=1;G.scoreT=0;G.scoreCT=0;G.roundTime=105;
}

static void endRound(int winner){
    if(G.state!=ST_PLAY)return;
    G.state=ST_ROUNDEND;G.introT=3.5f;
    inputLock(0);
    if(winner==TEAM_T)G.scoreT++;else G.scoreCT++;
    if(winner==G.p.team){ G.p.money+=3250;G.p.style+=10; }
    else G.p.money+=1400;
    strcpy(G.msg,winner==TEAM_T?"TERRORISTS WIN":"COUNTER-TERRORISTS WIN");
    G.msgT=3.5f;sfx(SF_DIE);
}

static int buyItem(int k){
    Player*p=&G.p;
    const int price[]={1000,350,400,300,200,300,2700,3100,4750,1250,700,1250};
    if(k<0||k>=12)return 0;
    if(p->money<price[k]){strcpy(G.msg,"NOT ENOUGH MONEY");G.msgT=1.2f;return 0;}
    p->money-=price[k];sfx(SF_BUY);
    switch(k){
    case 0:p->armor=100;break;
    case 1:p->helmet=1;break;
    case 2:p->hasKit=1;break;
    case 3:p->nades[N_HE]++;break;
    case 4:p->nades[N_FLASH]++;break;
    case 5:p->nades[N_SMOKE]++;break;
    case 6:p->primary=W_AK;p->slot=W_AK;break;
    case 7:p->primary=W_M4A1S;p->slot=W_M4A1S;break;
    case 8:p->primary=W_AWP;p->slot=W_AWP;break;
    case 9:p->primary=W_MP5;p->slot=W_MP5;break;
    case 10:p->secondary=W_DEAGLE;p->slot=W_DEAGLE;break;
    case 11:p->primary=W_UZI;p->slot=W_UZI;break;
    }
    return 1;
}

static void menuInput(void){
    int up=keyHit(SDL_SCANCODE_UP)||keyHit(SDL_SCANCODE_W);
    int dn=keyHit(SDL_SCANCODE_DOWN)||keyHit(SDL_SCANCODE_S);
    int enter=keyHit(SDL_SCANCODE_RETURN)||keyHit(SDL_SCANCODE_SPACE);
    int ml,mr,mlh,mrh;mouseButton(&ml,&mr,&mlh,&mrh);
    float mx,my;vmouse(&mx,&my);
    int n=7;
    if(up)G.menuSel=(G.menuSel+n-1)%n;
    if(dn)G.menuSel=(G.menuSel+1)%n;

    if(G.subMenu==1){ /* map select */
        if(keyHit(SDL_SCANCODE_ESCAPE))G.subMenu=0;
        if(keyHit(SDL_SCANCODE_1)){G.map=MAP_MIRAGE;G.subMenu=0;}
        if(keyHit(SDL_SCANCODE_2)){G.map=MAP_BHOP;G.subMenu=0;}
        if(keyHit(SDL_SCANCODE_3)){G.map=MAP_SURF;G.subMenu=0;}
        if(mlh){ if(my>250&&my<300)G.map=MAP_MIRAGE; if(my>305&&my<355)G.map=MAP_BHOP; if(my>360&&my<410)G.map=MAP_SURF; G.subMenu=0; }
        return;
    }
    if(G.subMenu==2){ /* bot settings */
        if(keyHit(SDL_SCANCODE_ESCAPE))G.subMenu=0;
        if(keyHit(SDL_SCANCODE_LEFT)||keyHit(SDL_SCANCODE_A))G.numBots=(G.numBots+7)%9;
        if(keyHit(SDL_SCANCODE_RIGHT)||keyHit(SDL_SCANCODE_D))G.numBots=(G.numBots+1)%9;
        if(keyHit(SDL_SCANCODE_1))G.difficulty=0;
        if(keyHit(SDL_SCANCODE_2))G.difficulty=1;
        if(keyHit(SDL_SCANCODE_3))G.difficulty=2;
        if(keyHit(SDL_SCANCODE_TAB))G.mode=(G.mode+1)%3;
        if(mlh)G.subMenu=0;
        return;
    }
    if(G.subMenu==3){ /* loadout */
        if(keyHit(SDL_SCANCODE_ESCAPE))G.subMenu=0;
        if(keyHit(SDL_SCANCODE_1))G.side=TEAM_T;
        if(keyHit(SDL_SCANCODE_2))G.side=TEAM_CT;
        if(keyHit(SDL_SCANCODE_3))G.side=2;
        if(keyHit(SDL_SCANCODE_4))G.p.primary=W_AK;
        if(keyHit(SDL_SCANCODE_5))G.p.primary=W_AWP;
        if(keyHit(SDL_SCANCODE_6))G.p.primary=W_MP5;
        if(mlh)G.subMenu=0;
        return;
    }
    if(G.subMenu==4){ /* settings */
        if(keyHit(SDL_SCANCODE_ESCAPE)||(mlh&&my>500))G.subMenu=0;
        if(keyHit(SDL_SCANCODE_LEFT)){
            if(G.settingsSel==0)G.sens=fmaxf(0.1f,G.sens-0.1f);
            if(G.settingsSel==1)G.volume=fmaxf(0.f,G.volume-0.1f);
            if(G.settingsSel==2)G.quality=fmaxf(0,G.quality-1);
            if(G.settingsSel==3)G.fpsCap=G.fpsCap==60?30:60;
            if(G.settingsSel==4)G.fullscreen=!G.fullscreen;
        }
        if(keyHit(SDL_SCANCODE_RIGHT)){
            if(G.settingsSel==0)G.sens=fminf(5.f,G.sens+0.1f);
            if(G.settingsSel==1)G.volume=fminf(1.f,G.volume+0.1f);
            if(G.settingsSel==2)G.quality=fminf(2,G.quality+1);
            if(G.settingsSel==3)G.fpsCap=G.fpsCap==60?144:60;
            if(G.settingsSel==4)G.fullscreen=!G.fullscreen;
        }
        if(up)G.settingsSel=(G.settingsSel+5-1)%5;
        if(dn)G.settingsSel=(G.settingsSel+1)%5;
        return;
    }
    if(mlh){
        if(my>180&&my<230)G.menuSel=0;
        else if(my>235&&my<285)G.menuSel=1;
        else if(my>290&&my<340)G.menuSel=2;
        else if(my>345&&my<395)G.menuSel=3;
        else if(my>400&&my<450)G.menuSel=4;
        else if(my>455&&my<505)G.menuSel=5;
        else if(my>510&&my<560)G.menuSel=6;
        enter=1;
    }
    if(enter){
        switch(G.menuSel){
        case 0:
            if(G.side==2)G.side=randf()<0.5f?TEAM_T:TEAM_CT;
            worldInit(G.map);playerInit();botsInit();G.round=1;G.scoreT=0;G.scoreCT=0;
            G.state=ST_PLAY;G.buyOpen=1;inputLock(0);break;
        case 1:G.subMenu=1;break;
        case 2:G.subMenu=2;break;
        case 3:G.subMenu=3;break;
        case 4:G.buyOpen=1;break;
        case 5:G.subMenu=4;break;
        case 6:SDL_Quit();exit(0);
        }
    }
}

static void playInput(void){
    Player*p=&G.p;
    if(keyHit(SDL_SCANCODE_ESCAPE)){
        if(G.buyOpen){G.buyOpen=0;inputLock(1);}
        else if(G.scoreOpen){/* nothing */}
        else {G.state=ST_PAUSE;inputLock(0);}
    }
    if(G.state!=ST_PLAY)return;
    if(keyHit(SDL_SCANCODE_B)){G.buyOpen=!G.buyOpen;inputLock(!G.buyOpen);}
    G.scoreOpen=keyDown(SDL_SCANCODE_TAB);
    if(G.buyOpen){
        for(int k=0;k<12;k++) if(keyHit(SDL_SCANCODE_1+k)||keyHit(SDL_SCANCODE_KP_1+k))buyItem(k);
        return;
    }
    inputLock(1);

    /* weapon slots */
    static const int slots[]={W_AK,W_M4A1S,W_AWP,W_MP5,W_DEAGLE,W_USPS,W_KNIFE,W_PAN};
    for(int i=0;i<8;i++) if(keyHit(SDL_SCANCODE_1+i)){
        int w=slots[i];
        if(w==p->primary||w==p->secondary||w==W_KNIFE||w==W_PAN){p->slot=w;sfx(SF_BUY);}
        if(i>=6)p->slot=w;
    }
    int mx,my,ml,mr,mlh,mrh;
    mouseDelta(&mx,&my);mouseButton(&ml,&mr,&mlh,&mrh);
    if(my!=0){
        static int acc=0;acc+=my;
        if(acc>90){acc=0;int idx=0;for(int i=0;i<8;i++)if(slots[i]==p->slot)idx=i;p->slot=slots[(idx+1)%8];}
        if(acc<-90){acc=0;int idx=0;for(int i=0;i<8;i++)if(slots[i]==p->slot)idx=i;p->slot=slots[(idx+7)%8];}
    }
    if(keyHit(SDL_SCANCODE_7)){p->selNade=N_HE;strcpy(G.msg,"HE GRENADE");G.msgT=0.8f;}
    if(keyHit(SDL_SCANCODE_8)){p->selNade=N_FLASH;strcpy(G.msg,"FLASHBANG");G.msgT=0.8f;}
    if(keyHit(SDL_SCANCODE_9)){p->selNade=N_SMOKE;strcpy(G.msg,"SMOKE");G.msgT=0.8f;}
    if(keyHit(SDL_SCANCODE_G))grenadeThrow(p->selNade);

    /* plant / defuse */
    if(keyHit(SDL_SCANCODE_E)){
        int site;
        if(worldInSite(p->pos,&site)){
            if(p->team==TEAM_T&&!G.bomb.planted){
                G.bomb.planted=1;G.bomb.ticking=1;G.bomb.timer=40;G.bomb.pos=p->pos;G.bomb.site=site;
                strcpy(G.msg,"BOMB PLANTED - 40s");G.msgT=2.f;sfx(SF_PLANT);
            }
        }
    }
    if(G.bomb.planted&&p->team==TEAM_CT&&vdist(p->pos,G.bomb.pos)<2.f&&keyDown(SDL_SCANCODE_E)){
        p->defusing++;
        if(p->defusing>240){G.bomb.planted=0;G.bomb.ticking=0;endRound(TEAM_CT);}
    } else p->defusing=0;
}

/* tiny wrapper to avoid name clash with worldInSite in source order */

void gameTick(void){
    G.dt=fminf(G.dt,0.05f);
    if(G.state==ST_MENU){menuInput();return;}
    if(G.state==ST_PAUSE){
        if(keyHit(SDL_SCANCODE_ESCAPE)||keyHit(SDL_SCANCODE_RETURN)){G.state=ST_PLAY;inputLock(1);}
        if(keyHit(SDL_SCANCODE_Q)){G.state=ST_MENU;inputLock(0);}
        return;
    }
    if(G.state==ST_ROUNDEND){
        G.introT-=G.dt;
        if(G.introT<=0){ G.round++;roundReset(); }
        return;
    }
    playInput();
    if(G.state!=ST_PLAY)return;
    if(!G.buyOpen&&!G.scoreOpen){
        playerTick();
        weaponsTick();
        botsTick();
    }

    if(G.mode==MODE_BOMB){
        if(!G.buyOpen){
            G.roundTime-=G.dt;
            if(G.bomb.ticking){
                G.bomb.timer-=G.dt;
                float iv=G.bomb.timer>10?1.f:G.bomb.timer>5?0.5f:0.25f;
                static float last=0; if(G.bomb.timer<40.f&&G.time-last>iv){last=G.time;sfx(SF_BEEP);}
                if(G.bomb.timer<=0){
                    G.bomb.planted=0;G.bomb.ticking=0;
                    sfx(SF_EXPLODE);endRound(TEAM_T);
                }
            }
            if(G.roundTime<=0&&!G.bomb.planted)endRound(TEAM_CT);
            int alive=0;for(int i=0;i<G.numBots;i++)if(G.bots[i].alive)alive++;
            if(alive==0&&G.mode!=MODE_DM)endRound(TEAM_T);
            if(!G.p.alive)endRound(TEAM_CT);
        }
    } else if(G.mode==MODE_DM){
        if(!G.p.alive){
            static float rt=0;rt+=G.dt;
            if(rt>2.f){rt=0;G.p.alive=1;G.p.health=100;G.p.armor=50;worldSpawn(G.p.team,&G.p.pos,&G.p.yaw);playerInit();}
        }
    }
    if(G.p.style>100.f){ G.p.style-=100.f;G.p.money+=150;strcpy(G.msg,"STYLE BONUS +$150");G.msgT=1.5f; }
}
