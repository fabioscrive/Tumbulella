// 'A tumbulella! - di Fabio Bisesti
// Tombola napoletana per Steam Deck e Windows. C + SDL2, schermo interno 320x200.
#ifdef ANDROIDAPP
#include "../android/sdl_mini.h"
#else
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define RECTWIN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET SOCK;
#define NOSOCK INVALID_SOCKET
#define closesock closesocket
#define NOSIG 0
#include <wchar.h>
#undef RGB
// percorsi UTF-8, anche con nomi utente accentati
static FILE*uopen(const char*p,const wchar_t*m){wchar_t w[700];return MultiByteToWideChar(CP_UTF8,0,p,-1,w,700)?_wfopen(w,m):0;}
#define UOPEN(p,m) uopen(p,L##m)
static int urename(const char*a,const char*b){wchar_t x[700],y[700];MultiByteToWideChar(CP_UTF8,0,a,-1,x,700);MultiByteToWideChar(CP_UTF8,0,b,-1,y,700);return !MoveFileExW(x,y,MOVEFILE_REPLACE_EXISTING);}
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <ifaddrs.h>
#include <net/if.h>
typedef int SOCK;
#define NOSOCK (-1)
#define closesock close
#define NOSIG MSG_NOSIGNAL
#define UOPEN fopen
#define urename rename
#endif
#include "assets.h"
#ifdef ANDROIDAPP
static const unsigned char*blob; // letto dal pacchetto dell'app, vedi android/ponte.c
static int pdfavviso,indownload=1;
#else
#ifdef _WIN32
__asm__(".section .rdata,\"dr\"\n.balign 16\n.globl blob\nblob:\n.incbin \"assets.bin\"\n.text\n");
#else
__asm__(".section .rodata\n.balign 16\n.global blob\nblob:\n.incbin \"assets.bin\"\n.previous\n");
#endif
extern const unsigned char blob[];
#endif

#define W 320
#define H 200
typedef unsigned U32;
static U32 fb[W*H];
#define PI 3.14159265f
#define RGB(r,g,b) (0xff000000u|((r)<<16)|((g)<<8)|(b))
enum{ INK=RGB(28,14,28), CREAM=RGB(255,240,208), GOLD=RGB(255,216,96), REDC=RGB(200,24,40), GREY=RGB(168,152,160), GREEN=RGB(96,216,104), WHITE=RGB(255,255,255), DARK=RGB(48,24,48), PLUM=RGB(88,40,80) };

// ---------------------------------------------------------------- grafica
static void px(int x,int y,U32 c){ if((unsigned)x<W&&(unsigned)y<H) fb[y*W+x]=c; }
static void rect(int x,int y,int w,int h,U32 c){ for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)px(i,j,c); }
static void blit(Img m,int x,int y){
    const U32*s=(const U32*)(blob+m.off);
    for(int j=0;j<m.h;j++)for(int i=0;i<m.w;i++){U32 c=s[j*m.w+i]; if(c>>24)px(x+i,y+j,c);}
}
// ingrandimento "mode 7": centro (cx,cy), dimensioni finali w x h
static void blits(Img m,float cx,float cy,float w,float h){
    int iw=(int)(w+.5f),ih=(int)(h+.5f); if(iw<1||ih<1)return;
    const U32*s=(const U32*)(blob+m.off); int x0=(int)floorf(cx-iw/2.f+.5f),y0=(int)floorf(cy-ih/2.f+.5f);
    for(int j=0;j<ih;j++)for(int i=0;i<iw;i++){U32 c=s[(j*m.h/ih)*m.w+i*m.w/iw]; if(c>>24)px(x0+i,y0+j,c);}
}
static void dim(int k){ for(int i=0;i<W*H;i++){U32 c=fb[i]; int r=(c>>16&255)*k>>8,g=(c>>8&255)*k>>8,b=(c&255)*k>>8; fb[i]=RGB(r&0xf8,g&0xf8,(b+6)&0xf8);} }
static void box(int x,int y,int w,int h){
    rect(x,y,w,h,INK); rect(x+1,y+1,w-2,h-2,RGB(136,80,24)); rect(x+1,y+1,w-2,1,GOLD); rect(x+1,y+1,1,h-2,GOLD);
    rect(x+3,y+3,w-6,h-6,INK);
    for(int j=y+4;j<y+h-4;j++){int t=(j-y)*3/h; rect(x+4,j,w-8,1,t==0?RGB(80,32,72):t==1?RGB(64,24,64):RGB(48,16,56));}
}
static int gidx(const char**s){ // un carattere UTF-8 -> indice
    const unsigned char*p=(const unsigned char*)*s; if(*p<128){(*s)++; return *p>=32&&*p<127?*p-32:0;}
    static const unsigned char t[]={0xa0,0xa8,0xa9,0xac,0xb2,0xb9,0x80,0x88,0x89,0x8c,0x92,0x99};
    int r='?'-32; if(*p==0xe2&&p[1]==0x82&&p[2]==0xac)r=107; if(*p==0xc3)for(int i=0;i<12;i++)if(p[1]==t[i])r=95+i;
    (*s)++; while((**s&0xc0)==0x80)(*s)++; return r;
}
typedef struct{unsigned off;short w,h,adv;}Gl;
static Gl gl(int f,int i){ Gl g; if(f==0)memcpy(&g,&F0[i],sizeof g); else if(f==1)memcpy(&g,&F1[i],sizeof g); else memcpy(&g,&F2[i],sizeof g); return g; }
static int tw(int f,const char*s){int w=0; while(*s)w+=gl(f,gidx(&s)).adv; return w;}
static void txr(int f,int x,int y,const char*s,U32 c){
    while(*s){Gl g=gl(f,gidx(&s)); for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++)if(blob[g.off+j*g.w+i])px(x+i-1,y+j-3,c); x+=g.adv;}
}
static void tx(int f,int x,int y,const char*s,U32 c){ // con contorno scuro
    for(int j=-1;j<2;j++)for(int i=-1;i<2;i++)if(i||j)txr(f,x+i,y+j,s,INK);
    if(f==2)txr(f,x+1,y+2,s,INK);
    txr(f,x,y,s,c);
}
// scritta ingrandita con sfumatura dorata e lettere che ondeggiano
static void txbig(int cx,int y,const char*s,int k,float wave){
    int x0=cx-tw(2,s)*k/2;
    for(int pass=0;pass<2;pass++){const char*q=s;int x=x0,n=0; while(*q){Gl g=gl(2,gidx(&q));int dy=(int)(sinf(wave+n++*.55f)*2.5f);
        for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++)if(blob[g.off+j*g.w+i]){int X=x+(i-1)*k,Y=y+dy+(j-3)*k;
            if(!pass)rect(X-2,Y-2,k+4,k+5,INK); else rect(X,Y,k,k,j<8?RGB(255,248,200):j<11?RGB(255,216,96):j<15?RGB(255,168,48):RGB(240,112,40));}
        x+=g.adv*k;}}
}
static void txc(int f,int cx,int y,const char*s,U32 c){tx(f,cx-tw(f,s)/2,y,s,c);}

// ---------------------------------------------------------------- audio
static struct{Snd s;volatile unsigned pos;float g;}ch[6]; // 0 = voce
static volatile int mvol=5,vvol=8;            // volumi da 0 a 10
static int track; static unsigned mpos; static float mg=.0f; static int music=1; static SDL_AudioDeviceID dev;
static int gapn;
static void SDLCALL mix(void*u,Uint8*out,int len){
    (void)u; short*o=(short*)out; int n=len/2;
    int talk=ch[0].pos<ch[0].s.len; float tgt=!music?0:(talk?.10f:.34f)*mvol/5;
    for(int i=0;i<n;i++){
        float v=0; mg+=(tgt-mg)*(tgt<mg?.0006f:.00006f);
        if(gapn>0)gapn--; else { const short*m=(const short*)(blob+MUS[track].off);
            v+=m[mpos]*mg; if(++mpos>=MUS[track].len){mpos=0;track=(track+1)%NMUS;gapn=24000;} }
        for(int c=0;c<6;c++)if(ch[c].pos<ch[c].s.len)v+=((const short*)(blob+ch[c].s.off))[ch[c].pos++]*ch[c].g*(c?1:vvol/8.f);
        v/=32768; if(v>.8f)v=.8f+.2f*tanhf((v-.8f)*4); if(v<-.8f)v=-.8f+.2f*tanhf((v+.8f)*4);
        o[i]=(short)(v*32700);
    }
}
static void say(Snd s){SDL_LockAudioDevice(dev);ch[0].s=s;ch[0].pos=0;ch[0].g=1;SDL_UnlockAudioDevice(dev);}
static int natural=1; // voce scelta nel menu': 1 napoletano (voce di Fabio), 0 italiano (sintetica)
static void sayn(int i){ // 1-90 numeri, 91-93 vincite; se manca la registrazione usa quella italiana
    Snd v=natural?V_nat[i]:(Snd){0,0}; say(v.len?v:i>90?V_win[i-91]:V_num[i]);
}
static void hush(void){SDL_LockAudioDevice(dev);ch[0].pos=ch[0].s.len;SDL_UnlockAudioDevice(dev);}
static void sfx(Snd s,float g){static int k; SDL_LockAudioDevice(dev);k=k%5+1;ch[k].s=s;ch[k].pos=0;ch[k].g=g;SDL_UnlockAudioDevice(dev);}

// ---------------------------------------------------------------- stato
#define MAXP 10
#define NAV 16
#define NLEN 10
typedef struct{char name[40];int av;}Player;
static Player pl[MAXP]; static int np;
static int order[90],drawn;         // ordine di estrazione, quanti estratti
static int win[3];                  // maschera dei vincitori per premio
static int started;
static const char*PRZ[3]={"Quaterna","Cinquina","Tombola"};
static const int NEED[3]={4,5,15};  // numeri estratti necessari per dichiarare
#define MAXPOT 9999                  // importi in decine di centesimi: niente monete da 1, 2 e 5 cent
static int pot,part[3];             // piatto e sua divisione (somma sempre = piatto)
static int pend;                    // giocatori spuntati, in attesa di conferma
// quaterna <= 4/5 della cinquina, cinquina <= 4/5 della tombola: le quote minime stanno come 16:20:25 (61 parti)
static void split(void){
    for(int q=pot*16/61;;q--){ int c=(5*q+3)/4,t=pot-q-c; if(q<=0||5*c<=4*t){part[0]=q;part[1]=c;part[2]=t;return;} }
}
static const char*eur(int v){static char b[8][20];static int k;k=(k+1)&7;snprintf(b[k],20,"%d,%d0 €",v/10,v%10);return b[k];}
static int count(int m){int n=0;for(;m;m&=m-1)n++;return n;}
// quaterna e cinquina: divise in monete da 10 cent, l'avanzo passa alla tombola
static int prizev(int p){ int v=part[p]; if(p==2)for(int i=0;i<2;i++){ if(win[i])v+=part[i]%count(win[i]); else if(win[2])v+=part[i]; } return v; }
static const char*cents(int c){static char b[4][20];static int k;k=(k+1)&3;snprintf(b[k],20,"%d,%02d €",c/100,c%100);return b[k];}
static float tkx[91],tky[91];
// cartelle virtuali: 0 = cartelle reali (di carta), 1 = sui telefoni
#define MAXC 3                       // cartelle al massimo per giocatore
static int virt; static signed char own[30]; static unsigned gid; static Uint32 seen[MAXP]; // di chi e' ogni cartella (-1 libera), numero della partita, ultimo contatto
static struct{int on,id,prize,who,add,sel;float t;}clm; // vincita dichiarata da un telefono: il gioco la controlla da solo
static int wdr[3]={-1,-1,-1};        // numeri usciti quando la vincita e' stata assegnata
static struct{int p,v;float t;}noo={0,0,-99}; // ultima dichiarazione respinta, da mostrare
static int noosnd;
static int tirmode=1,tir=-1,tirreq; static float tirt=-99; // tiratore: sorteggiato a ogni partita, estrae dal telefono (solo cartelle virtuali)
static const char*smo(int n,int it){ // con la voce napoletana la scritta segue quello che si sente
    static const struct{int n;const char*t[2];}N[]={{43,{"'Onna Pereta affacciata 'o barcone","donna Pereta affacciata al balcone"}},{67,{"'O purpo int' 'a chitarra","il polpo nella chitarra"}},{77,{"'E riavulille","i diavoletti"}},{82,{"'A tavula apparicchiata","la tavola apparecchiata"}}};
    if(natural)for(unsigned i=0;i<sizeof N/sizeof*N;i++)if(N[i].n==n&&V_nat[n].len)return N[i].t[it];
    if(natural)return SMO[n][it];
    if(it)return SMO[n][0]; // in italiano: significato in grande, napoletano sotto
    static char c[80]; snprintf(c,sizeof c,"%s",SMO[n][1]); if(c[0]>='a'&&c[0]<='z')c[0]-=32; return c;
}

enum{TITLE,PLAYERS,AVATAR,NAME,GAME,DECL,PICK,PARTY,CONFIRM,POT,ENDQ,FINALE,OPT,CARDS,INST,CTYPE,LOBBY,CLAIM};
enum{IDLE,SPIN,DROP,SHOW,FLY};
static int st=TITLE,ph=IDLE,cur,quit; static float t0; static float clk;
static int curT,curP,curD,curW,curK,curM,curE,curO,curV,lobfrom,optback,typed,edit; static int prize; static Player ed;
static float fx0,fy0;
static float egg=-1; // il 10: spunta il personaggio con la maglia numero 10

static char path[600];
static void save(void){
    char tmp[620]; snprintf(tmp,sizeof tmp,"%s.tmp",path); FILE*f=UOPEN(tmp,"wb"); if(!f)return;
    fprintf(f,"tumbulella 1\nmusica %d\ngiocatori %d\n",music,np);
    for(int i=0;i<np;i++)fprintf(f,"%d %s\n",pl[i].av,pl[i].name);
    fprintf(f,"partita %d %d %d %d %d\n",started,drawn,win[0],win[1],win[2]);
    for(int i=0;i<90;i++)fprintf(f,"%d ",order[i]);
    fprintf(f,"\npiatto %d %d %d\nvoce %d\nvolumi %d %d\n",pot,part[0],part[1],natural,mvol,vvol); fprintf(f,"cartelle %d %u",virt,gid); for(int i=0;i<30;i++)fprintf(f," %d",own[i]); fprintf(f,"\ntiratore %d %d\n",tirmode,tir); int ok=!ferror(f); if(fclose(f)==0&&ok)urename(tmp,path);
}
static void load(void){
    FILE*f=UOPEN(path,"rb"); if(!f)return; int v,n=0,m=1,s,d,w[3],o[90]; char l[128];
    if(fscanf(f,"tumbulella %d musica %d giocatori %d ",&v,&m,&n)!=3||n<0||n>MAXP){fclose(f);return;}
    music=!!m; int k=0;
    for(int i=0;i<n;i++){ if(!fgets(l,sizeof l,f))break; l[strcspn(l,"\n")]=0; char*e; long a=strtol(l,&e,10); if(*e==' ')e++; if(a<0||a>=NAV||!*e)continue; pl[k].av=(int)a; snprintf(pl[k].name,sizeof pl[k].name,"%s",e); k++; }
    np=k;
    if(k==n&&fscanf(f," partita %d %d %d %d %d",&s,&d,w,w+1,w+2)==5&&d>=0&&d<=90){
        char seen[91]={0}; int ok=1; for(int i=0;i<90;i++){ if(fscanf(f,"%d",o+i)!=1||o[i]<1||o[i]>90||seen[o[i]]){ok=0;break;} seen[o[i]]=1; }
        if(ok){ memcpy(order,o,sizeof o); drawn=d; started=s; for(int i=0;i<3;i++)win[i]=w[i]&((1<<np)-1); if(win[2])started=0; }
        int a,q,c; if(fscanf(f," piatto %d %d %d",&a,&q,&c)==3&&a>=0&&a<=MAXPOT&&q>=0&&c>=0&&q+c<=a){pot=a;part[0]=q;part[1]=c;part[2]=a-q-c;}
        if(fscanf(f," voce %d",&a)==1)natural=!!a;
        if(fscanf(f," volumi %d %d",&a,&q)==2){if(a>=0&&a<=10)mvol=a;if(q>=0&&q<=10)vvol=q;}
        unsigned g; if(fscanf(f," cartelle %d %u",&a,&g)==2){ virt=a==1; gid=g; int h[MAXP]={0}; for(int i=0;i<30;i++){ if(fscanf(f,"%d",&a)!=1)break; own[i]=a>=0&&a<np&&h[a]++<MAXC?a:-1; } if(fscanf(f," tiratore %d %d",&a,&q)==2){tirmode=a!=0;tir=q>=0&&q<np?q:-1;} }
    }
    fclose(f);
}
static unsigned rnd(unsigned n){ // casuale uniforme dal sistema
    unsigned v,lim=0xffffffffu-0xffffffffu%n;
#ifdef _WIN32
    static int (WINAPI*gen)(void*,ULONG); static int t; if(!t){t=1;HMODULE h=LoadLibraryA("advapi32.dll");if(h)gen=(int(WINAPI*)(void*,ULONG))(void*)GetProcAddress(h,"SystemFunction036");}
#define RND4 (gen&&(gen(&v,4)&0xff))
#else
    static FILE*u; if(!u)u=fopen("/dev/urandom","rb");
#define RND4 (u&&fread(&v,4,1,u)==1)
#endif
    do{ if(!RND4)v=((unsigned)rand()<<16)^(unsigned)rand()^(unsigned)SDL_GetPerformanceCounter(); }while(v>=lim); return v%n;
}
static void slot(int n,int*x,int*y){int q=(n-1)%10,r=(n-1)/10;*x=123+q*19+q/5*2;*y=6+r*17+r/3;} // posto fisso sul cartellone
static void snap(void){for(int i=0;i<drawn;i++){int x,y;slot(order[i],&x,&y);tkx[order[i]]=x;tky[order[i]]=y;}}
static void newgame(void){
    for(int i=0;i<90;i++)order[i]=i+1;
    for(int i=89;i>0;i--){int j=(int)rnd(i+1),t=order[i];order[i]=order[j];order[j]=t;}
    drawn=0;win[0]=win[1]=win[2]=0;started=1;ph=IDLE;gid=rnd(1000000000)+1;clm.on=0;tir=-1;tirreq=0;wdr[0]=wdr[1]=wdr[2]=-1;save();
}
// ---- cartelle in PDF: nella cartella Download
static char pdfp[760]; static int pdfok;
static int isdir(const char*p){
#ifdef _WIN32
    wchar_t w[760];MultiByteToWideChar(CP_UTF8,0,p,-1,w,760);DWORD a=GetFileAttributesW(w);return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat t; return !stat(p,&t)&&S_ISDIR(t.st_mode);
#endif
}
#if !defined _WIN32&&!defined ANDROIDAPP
// cartelle utente con il nome nella lingua del sistema (es. Scaricati, Scrivania)
static void userdir(const char*key,const char*def,char*o,size_t z){
    const char*h=getenv("HOME"),*x=getenv("XDG_CONFIG_HOME"); if(!h)h="."; char p[600],l[600]; if(x&&*x)snprintf(p,sizeof p,"%s/user-dirs.dirs",x); else snprintf(p,sizeof p,"%s/.config/user-dirs.dirs",h);
    snprintf(o,z,"%s/%s",h,def); FILE*f=fopen(p,"r"); if(!f)return; size_t n=strlen(key);
    while(fgets(l,sizeof l,f))if(!strncmp(l,key,n)&&l[n]=='='){ char*a=strchr(l,'"'),*e=a?strrchr(l,'"'):0; if(!a||e<=a)continue; *e=0; a++; if(!strncmp(a,"$HOME",5))snprintf(o,z,"%s%s",h,a+5); else snprintf(o,z,"%s",a); }
    fclose(f);
}
#endif
static void savepdf(void){
    char d[700]="";
#ifdef _WIN32
    static const GUID dl={0x374DE290,0x123F,0x4565,{0x91,0x64,0x39,0xC4,0x92,0x5E,0x46,0x7B}}; HMODULE m=LoadLibraryA("shell32.dll"),o=LoadLibraryA("ole32.dll");
    long(WINAPI*k)(const GUID*,DWORD,HANDLE,wchar_t**)=m?(long(WINAPI*)(const GUID*,DWORD,HANDLE,wchar_t**))(void*)GetProcAddress(m,"SHGetKnownFolderPath"):0; void(WINAPI*fr)(void*)=o?(void(WINAPI*)(void*))(void*)GetProcAddress(o,"CoTaskMemFree"):0;
    wchar_t*w=0; if(k&&k(&dl,0,0,&w)>=0&&w)WideCharToMultiByte(CP_UTF8,0,w,-1,d,sizeof d,0,0); if(w&&fr)fr(w);
#elif !defined ANDROIDAPP
    userdir("XDG_DOWNLOAD_DIR","Downloads",d,sizeof d); if(!isdir(d))snprintf(d,sizeof d,"%s",getenv("HOME")?getenv("HOME"):".");
#endif
    if(!isdir(d)){ snprintf(d,sizeof d,"%s",path); char*q=strstr(d,"partita.txt"); if(q&&q>d)q[-1]=0; }
    pdfok=0; for(int i=1;i<10&&!pdfok;i++){ // se il file e' aperto in un altro programma prova un altro nome
        if(i==1)snprintf(pdfp,sizeof pdfp,"%s/Tumbulella-cartelle.pdf",d); else snprintf(pdfp,sizeof pdfp,"%s/Tumbulella-cartelle-%d.pdf",d,i);
        FILE*f=UOPEN(pdfp,"wb"); if(!f)continue; size_t n=fwrite(blob+PDFC.off,1,PDFC.len,f); pdfok=fclose(f)==0&&n==PDFC.len; }
#ifdef ANDROIDAPP
    if(pdfok)pdfavviso|=2; // l'app lo copia in Download
#endif
}
static void openpdf(void){
#ifdef ANDROIDAPP
    pdfavviso|=4;
#elif defined _WIN32
    HMODULE m=LoadLibraryA("shell32.dll"); void*(WINAPI*x)(HWND,const wchar_t*,const wchar_t*,const wchar_t*,const wchar_t*,int)=m?(void*(WINAPI*)(HWND,const wchar_t*,const wchar_t*,const wchar_t*,const wchar_t*,int))(void*)GetProcAddress(m,"ShellExecuteW"):0;
    wchar_t w[760]; MultiByteToWideChar(CP_UTF8,0,pdfp,-1,w,760); if(x)x(0,L"open",w,0,0,1);
#else
    char u[2300]="file://"; size_t n=7; for(const unsigned char*p=(unsigned char*)pdfp;*p&&n<sizeof u-4;p++){ if((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||strchr("/-_.",*p))u[n++]=*p; else n+=sprintf(u+n,"%%%02X",*p); } u[n]=0; SDL_OpenURL(u);
#endif
}
// ---- installazione su Steam Deck, senza terminale
static int instmode,inst,ins_ok,ins_steam,ins_art,curI;
#if !defined _WIN32&&!defined ANDROIDAPP
static int copyf(const char*a,const char*b,int mode){
    char t[900]; snprintf(t,sizeof t,"%s.tmp",b); FILE*f=fopen(a,"rb"); if(!f)return 0; FILE*g=fopen(t,"wb"); if(!g){fclose(f);return 0;}
    static char buf[1<<16]; size_t n; int ok=1; while((n=fread(buf,1,sizeof buf,f))>0)if(fwrite(buf,1,n,g)!=n){ok=0;break;} if(ferror(f))ok=0; fclose(f); if(fclose(g))ok=0;
    if(ok)ok=!chmod(t,mode)&&!rename(t,b); if(!ok)remove(t); return ok;
}
static int hasin(const char*p,const char*k){ // il gioco e' gia' nella libreria di Steam?
    FILE*f=fopen(p,"rb"); if(!f)return 0; fseek(f,0,SEEK_END); long n=ftell(f); rewind(f); char*b=n>0?malloc(n):0; int r=0; size_t z=strlen(k);
    if(b&&fread(b,1,n,f)==(size_t)n)for(long i=0;i+(long)z<=n&&!r;i++)r=!memcmp(b+i,k,z); free(b); fclose(f); return r;
}
// numero che Steam ha dato al gioco (appid), letto da shortcuts.vdf; 0 se non c'e'
static unsigned appid(const char*p){
    FILE*f=fopen(p,"rb"); if(!f)return 0; fseek(f,0,SEEK_END); long n=ftell(f); rewind(f); unsigned char*b=n>0?malloc(n):0; unsigned r=0,cur_=0;
    if(b&&fread(b,1,n,f)==(size_t)n)for(long i=0;i<n&&!r;i++){
        if(b[i]==2&&i+11<=n&&!strncasecmp((char*)b+i+1,"appid",5)&&!b[i+6])cur_=b[i+7]|b[i+8]<<8|b[i+9]<<16|(unsigned)b[i+10]<<24;
        else if(i+18<=n&&(!memcmp(b+i,"Tumbulella/tumbule",18)||!memcmp(b+i,"tumbulella.desktop",18)))r=cur_; }
    free(b); fclose(f); return r;
}
static int copyf(const char*a,const char*b,int mode);
// copertina, banner, sfondo e logo nella libreria di Steam, per ogni utente
static int steamart(const char*h,const char*dir){
    char u[700],a[900],b[900]; snprintf(u,sizeof u,"%s/.local/share/Steam/userdata",h); DIR*d=opendir(u); if(!d)return 0; struct dirent*e; int done_=0;
    static const char*const F[4][2]={{"copertina","p"},{"banner",""},{"sfondo","_hero"},{"logo","_logo"}};
    while((e=readdir(d))){ if(e->d_name[0]=='.')continue; snprintf(a,sizeof a,"%s/%.40s/config/shortcuts.vdf",u,e->d_name); unsigned id=appid(a); if(!id)continue;
        snprintf(b,sizeof b,"%s/%.40s/config/grid",u,e->d_name); mkdir(b,0755); int ok=1;
        for(int i=0;i<4;i++){ snprintf(a,sizeof a,"%s/immagini-steam/%s.png",dir,F[i][0]); snprintf(b,sizeof b,"%s/%.40s/config/grid/%u%s.png",u,e->d_name,id,F[i][1]); ok&=copyf(a,b,0644); } done_|=ok; }
    closedir(d); return done_;
}
static int run2(const char*a,const char*b){ pid_t p=fork(); if(p==0){execlp(a,a,b,(char*)0);_exit(127);} if(p<0)return 0; int st_=0; for(int i=0;i<100;i++){pid_t q=waitpid(p,&st_,WNOHANG); if(q==p)return WIFEXITED(st_)&&WEXITSTATUS(st_)==0; if(q<0)return 0; SDL_Delay(100);} return 1; }
static int desk(const char*file,const char*dir){
    FILE*f=fopen(file,"w"); if(!f)return 0;
    fprintf(f,"[Desktop Entry]\nType=Application\nName='A tumbulella!\nComment=La tombola napoletana di Fabio Bisesti\nExec=\"%s/tumbulella\"\nPath=%s\nIcon=%s/icona.png\nTerminal=false\nCategories=Game;\n",dir,dir,dir);
    int ok=!ferror(f); if(fclose(f))ok=0; chmod(file,0755); return ok;
}
static void install(void){
    const char*h=getenv("HOME"); if(!h)h="."; char src[600]="",d[640],a[900],b[900],app[900]; char*bp=SDL_GetBasePath(); snprintf(src,sizeof src,"%s",bp?bp:"./"); SDL_free(bp); size_t l=strlen(src); if(l>1&&src[l-1]=='/')src[l-1]=0;
    snprintf(d,sizeof d,"%s/Applications",h); mkdir(d,0755); snprintf(d,sizeof d,"%s/Applications/Tumbulella",h); mkdir(d,0755); snprintf(a,sizeof a,"%s/lib",d); mkdir(a,0755);
    ins_ok=1; struct stat x,y; if(!(stat(src,&x)==0&&stat(d,&y)==0&&x.st_dev==y.st_dev&&x.st_ino==y.st_ino)){
        snprintf(a,sizeof a,"%s/immagini-steam",d); mkdir(a,0755);
        static const char*F[]={"lib/libSDL2-2.0.so.0","icona.png","LEGGIMI.txt","immagini-steam/copertina.png","immagini-steam/banner.png","immagini-steam/sfondo.png","immagini-steam/logo.png","immagini-steam/icona.png","tumbulella"}; for(int i=0;i<9;i++){snprintf(a,sizeof a,"%s/%s",src,F[i]);snprintf(b,sizeof b,"%s/%s",d,F[i]);if(!copyf(a,b,i==0||i==8?0755:0644))ins_ok=0;} }
    if(!ins_ok)return;
    snprintf(a,sizeof a,"%s/.local",h);mkdir(a,0755);snprintf(a,sizeof a,"%s/.local/share",h);mkdir(a,0755);snprintf(a,sizeof a,"%s/.local/share/applications",h);mkdir(a,0755);
    snprintf(app,sizeof app,"%s/tumbulella.desktop",a); desk(app,d); userdir("XDG_DESKTOP_DIR","Desktop",b,600); if(isdir(b)&&strcmp(b,h)){strcat(b,"/tumbulella.desktop");desk(b,d);}
    // Steam: niente doppioni se si reinstalla
    snprintf(a,sizeof a,"%s/.local/share/Steam/userdata",h); DIR*u=opendir(a); ins_steam=0; if(u){ struct dirent*e; while((e=readdir(u))){ if(e->d_name[0]=='.')continue; snprintf(b,sizeof b,"%s/%.40s/config/shortcuts.vdf",a,e->d_name); if(hasin(b,"Applications/Tumbulella/tumbulella")||hasin(b,"tumbulella.desktop"))ins_steam=2; } closedir(u); }
    if(!ins_steam&&run2("steamos-add-to-steam",app))ins_steam=1;
    for(int i=0;i<(ins_steam==1?80:1)&&!ins_art;i++){ if(i)SDL_Delay(100); ins_art=steamart(h,d); } // Steam puo' metterci qualche secondo a registrare il gioco
}
#else
static void install(void){ins_ok=0;}
#endif
static void go(int s){st=s;t0=clk;}
#include "rete.h"
static void begin(void){newgame();lobfrom=0;if(virt)net_on();go(virt?LOBBY:GAME);}

// zone toccabili
typedef struct{int x,y,w,h,id;}Hit; static Hit hits[64]; static int nh;
static void hit(int x,int y,int w,int h,int id){if(nh<64)hits[nh++]=(Hit){x,y,w,h,id};}

static int items[7],nit;
static void titems(void){nit=0; if(started&&(drawn||win[0]||win[1]||win[2]))items[nit++]=1; items[nit++]=0;items[nit++]=2;items[nit++]=4;items[nit++]=6;items[nit++]=5;items[nit++]=3; if(curT>=nit)curT=nit-1;}

enum{UP=1,DOWN,LEFT,RIGHT,A,B,X,Y,START,LB,RB,BACK};
static void beep(void){sfx(S_move,.5f);}
static int wrap(int v,int n){return n?(v+n)%n:0;}
static const char*KEY[33]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","'","è","ò","ù","Spazio","Cancella","Fatto"};
static int nchars(const char*s){int n=0;for(;*s;s++)if((*s&0xc0)!=0x80)n++;return n;}
static void addch(const char*c){
    if(nchars(ed.name)>=NLEN){sfx(S_back,.5f);return;}
    size_t n=strlen(ed.name); if(*c==' '&&(!n||ed.name[n-1]==' '))return;
    char b[8]; snprintf(b,sizeof b,"%s",c); int first=!n||ed.name[n-1]==' '||ed.name[n-1]=='\'';
    if(first&&b[0]>='a'&&b[0]<='z')b[0]-=32; if(!first&&b[0]>='A'&&b[0]<='Z')b[0]+=32;
    strcat(ed.name,b); beep();
}
static void delch(void){size_t n=strlen(ed.name); while(n){n--; if((ed.name[n]&0xc0)!=0x80)break;} ed.name[n]=0; beep();}
static void done(void){
    size_t n=strlen(ed.name); while(n&&ed.name[n-1]==' ')ed.name[--n]=0;
    if(!n)strcpy(ed.name,AVN[ed.av]);
    pl[edit]=ed; if(edit==np)np++; save(); sfx(S_ok,.6f); curP=np<MAXP?np:edit; go(PLAYERS);
}
static void removep(int k){
    for(int i=k;i<np-1;i++)pl[i]=pl[i+1]; np--;
    for(int i=0;i<3;i++){int lo=win[i]&((1<<k)-1),hi=win[i]>>(k+1);win[i]=lo|hi<<k;}
    for(int i=0;i<30;i++)if(own[i]==k)own[i]=-1;else if(own[i]>k)own[i]--; for(int i=k;i<MAXP-1;i++)seen[i]=seen[i+1]; seen[MAXP-1]=0; clm.on=0; if(tir==k)tir=-1;else if(tir>k)tir--;
    if(curP>np)curP=np; save(); sfx(S_back,.6f);
}
static void draw_number(void){ if(drawn>=90){sfx(S_back,.6f);return;} cur=order[drawn]; ph=SPIN; t0=clk; sfx(S_rattle,.8f); }
static void settle(void){ // il numero va al suo posto
    hush(); fx0=160;fy0=66; ph=FLY; t0=clk; drawn++; int x,y; slot(cur,&x,&y); tkx[cur]=x;tky[cur]=y; save();
}
static void grid_nav(int b,int*c,int n){ // 2 colonne x 5
    int o=*c; if(b==UP&&o>=2)o-=2; if(b==DOWN&&o+2<n)o+=2; if(b==LEFT&&o%2)o--; if(b==RIGHT&&o%2==0&&o+1<n)o++;
    if(o!=*c){*c=o;beep();}
}
static void potadd(int d){
    if(!curM){ int o=pot; pot+=d; if(pot<0)pot=0; if(pot>MAXPOT)pot=MAXPOT; if(o!=pot){split();beep();} return; }
    int k=curM-1,j=k<2?2:1; // la somma resta uguale al piatto: compensa la tombola (o la cinquina)
    if(d>part[j])d=part[j]; if(-d>part[k])d=-part[k]; if(d){part[k]+=d;part[j]-=d;beep();}
}
static void finish(void){ // tombola confermata: la partita e' finita
    win[2]=pend; started=0; save(); sfx(S_tomb,.8f); sayn(93); go(FINALE);
}
#define CHK 6.f // secondi del controllo: chi ha vinto con lo stesso numero fa in tempo ad aggiungersi
static void claimok(void){ // controllo superato
    pend=clm.who; prize=clm.prize; clm.on=0; if(prize==2)finish(); else{win[prize]=pend;wdr[prize]=drawn;save();sfx(S_win,.7f);sayn(91+prize);go(PARTY);}
}
static void press(int b){
    if(b==Y&&st!=NAME&&st!=AVATAR&&st!=ENDQ){music=!music;if(music&&!mvol)mvol=5;save();return;}
    switch(st){
    case TITLE: titems();
        if(b==UP||b==DOWN){curT=wrap(curT+(b==UP?-1:1),nit);beep();}
        if(b==A||b==START){ sfx(S_ok,.6f); switch(items[curT]){
            case 1: snap();ph=IDLE;go(GAME);break;
            case 0: if(items[0]==1){curW=1;go(CONFIRM);}else begin();break;
            case 2: curP=np<MAXP?np:0;go(PLAYERS);break;
            case 4: curM=0;go(POT);break;
            case 6: curV=virt;go(CTYPE);break;
            case 5: curO=0;optback=TITLE;go(OPT);break;
            case 3: quit=1; } }
        break;
    case CONFIRM:
        if(b==UP||b==DOWN||b==LEFT||b==RIGHT){curW=!curW;beep();}
        if(b==B){sfx(S_back,.6f);go(TITLE);}
        if(b==A){ if(curW==0){sfx(S_ok,.6f);begin();}else{sfx(S_back,.6f);go(TITLE);} }
        break;
    case OPT:
        if(b==UP||b==DOWN){curO=wrap(curO+(b==UP?-1:1),4);beep();}
        if(b==LEFT||b==RIGHT||b==A){ int d=b==LEFT?-1:1;
            if(curO==0&&b!=A){int v=(music?mvol:0)+d;if(v<0)v=0;if(v>10)v=10;mvol=v;music=v>0;beep();}
            if(curO==1&&b!=A){int v=vvol+d;if(v<0)v=0;if(v>10)v=10;vvol=v;sayn(48);}
            if(curO==1&&b==A)sayn(48);
            if(curO==2){natural=!natural;sayn(48);}
            if(curO==3&&b==A)b=B; }
        if(b==B||b==START){hush();save();sfx(S_back,.6f);go(optback);} break;
    case CARDS: if(b==A&&pdfok)openpdf(); else if(b==A||b==B||b==START){sfx(S_back,.6f);go(CTYPE);} break;
    case CTYPE:
        if(b==UP||b==DOWN){curV=wrap(curV+(b==UP?-1:1),4+virt);beep();}
        if(b==B||b==START||(b==A&&curV==3+virt)){sfx(S_back,.6f);go(TITLE);}
        else if(virt&&curV==2&&(b==A||b==LEFT||b==RIGHT)){tirmode=!tirmode;tir=-1;save();beep();}
        else if(b==A){ sfx(S_ok,.6f); if(curV==0){virt=0;net_off();save();} if(curV==1){virt=1;net_on();save();} if(curV==2+virt){if(virt){net_on();lobfrom=1;go(LOBBY);}else{savepdf();go(CARDS);}} } break;
    case LOBBY:
        if(b==X&&nip>1){curip=wrap(curip+1,nip);seturl();beep();}
        if((b==A||b==START)&&!np){sfx(S_ok,.6f);curP=0;go(PLAYERS);}
        else if((b==A||b==START)&&lobfrom!=1){sfx(S_ok,.6f);go(GAME);}
        else if(b==A||b==B||b==START){sfx(S_back,.6f);if(!lobfrom)curT=0;go(lobfrom==2?DECL:lobfrom?CTYPE:TITLE);} break;
    case CLAIM:
        if(b==LEFT||b==RIGHT){clm.sel=wrap(clm.sel+(b==LEFT?-1:1),count(clm.who));clm.t=clk-CHK+2;beep();} break;
    case INST:
        if(b==UP||b==DOWN||b==LEFT||b==RIGHT){curI=!curI;beep();}
        if(b==B)quit=1;
        if(b==A||b==START){ sfx(S_ok,.6f); if(curI)quit=1; else if(inst==0)inst=1; else if(ins_ok){curT=0;go(TITLE);} else quit=1; } break;
    case POT:
        if(b==UP||b==DOWN){curM=wrap(curM+(b==UP?-1:1),4);beep();}
        if(b==LEFT)potadd(-1); if(b==RIGHT)potadd(1); if(b==LB)potadd(-10); if(b==RB)potadd(10);
        if(b==X){split();sfx(S_ok,.5f);}
        if(b==A||b==B||b==START){save();sfx(S_ok,.6f);go(TITLE);} break;
    case ENDQ:
        if(b==UP||b==DOWN){curE=!curE;beep();}
        if(b==B){sfx(S_back,.6f);go(PICK);}
        if(b==A){ if(curE==0)finish(); else{sfx(S_back,.6f);go(PICK);} }
        break;
    case FINALE: if((b==A||b==START)&&clk-t0>3.f){hush();sfx(S_ok,.6f);curT=0;go(TITLE);} break;
    case PLAYERS: { int n=np<MAXP?np+1:np; grid_nav(b,&curP,n);
        if(b==A){ edit=curP; if(edit<np)ed=pl[edit]; else{ memset(&ed,0,sizeof ed); for(int a=0;a<NAV;a++){int u=0;for(int i=0;i<np;i++)u|=pl[i].av==a; if(!u){ed.av=a;break;}} } sfx(S_ok,.6f); go(AVATAR); }
        if(b==X&&curP<np)removep(curP);
        if(b==B||b==START){sfx(S_back,.6f);curT=0;go(TITLE);} break; }
    case AVATAR: { int o=ed.av; if(b==LEFT)o=wrap(o-1,NAV); if(b==RIGHT)o=wrap(o+1,NAV); if(b==UP||b==DOWN)o=(o+8)%16; if(o!=ed.av){ed.av=o;beep();}
        if(b==A||b==START){sfx(S_ok,.6f);curK=0;go(NAME);} if(b==B){sfx(S_back,.6f);go(PLAYERS);} break; }
    case NAME: if(b==BACK){sfx(S_back,.6f);go(AVATAR);break;} { int r=curK<30?curK/10:3,c=curK<30?curK%10:(curK-30)*4; int o=curK;
        if(b==LEFT)o=r<3?r*10+wrap(c-1,10):30+wrap(curK-31,3); if(b==RIGHT)o=r<3?r*10+wrap(c+1,10):30+wrap(curK-29,3);
        if(b==UP||b==DOWN){r=wrap(r+(b==UP?-1:1),4); o=r<3?r*10+c:30+(c<4?0:c<7?1:2);}
        if(o!=curK){curK=o;beep();}
        if(b==A){ if(curK<30){addch(KEY[curK]);}else if(curK==30)addch(" ");else if(curK==31)delch();else done(); }
        if(b==X)delch(); if(b==B){ if(ed.name[0])delch(); else{sfx(S_back,.6f);go(AVATAR);} } if(b==START)done(); break; }
    case GAME:
        if(b==A){ if(ph==IDLE)draw_number(); else if(ph==SHOW&&clk-t0>.35f){ if(cur!=10||(egg>=0&&clk-egg>2.4f))settle(); else if(egg<0)hush(); } }
        if(b==X&&ph==IDLE&&drawn)sayn(order[drawn-1]);
        if(b==START&&ph==IDLE){hush();sfx(S_ok,.6f);curD=0;go(DECL);}
        break;
    case DECL:
        if(b==UP||b==DOWN){curD=wrap(curD+(b==UP?-1:1),5+virt);beep();}
        if(b==B||b==START){sfx(S_back,.6f);go(GAME);}
        if(b==A){ if(virt&&curD==4){sfx(S_ok,.6f);net_on();lobfrom=2;go(LOBBY);} else if(curD==4+virt){sfx(S_back,.6f);curT=0;go(TITLE);} else if(curD==3){sfx(S_ok,.6f);curO=0;optback=DECL;go(OPT);} else if(!np||drawn<NEED[curD])sfx(S_back,.6f); else{prize=curD;curW=0;pend=win[curD];sfx(S_ok,.6f);go(PICK);} }
        break;
    case PICK: grid_nav(b,&curW,np);
        if(b==B){sfx(S_back,.6f);go(DECL);}
        if(b==A){pend^=1<<curW;beep();}
        if(b==START){
            if(prize==2){ if(pend){curE=0;sfx(S_ok,.6f);go(ENDQ);} else sfx(S_back,.6f); }
            else if(pend){win[prize]=pend;save();sfx(S_win,.7f);sayn(91+prize);go(PARTY);}
            else if(win[prize]){win[prize]=0;save();sfx(S_back,.6f);go(DECL);} else sfx(S_back,.6f); }
        break;
    case PARTY: if((b==A||b==B||b==START)&&clk-t0>.6f)go(GAME); break;
    }
}
static void dirpress(int b);
static int dragrow=-1;
static void slide(int x){ // volume dal punto toccato
    int v=x<174?0:(x-176)/8+1; if(v<0)v=0; if(v>10)v=10;
    if(dragrow==0){if(v!=(music?mvol:0)){mvol=v;music=v>0;beep();}} else if(v!=vvol){vvol=v;sayn(48);}
}
static void hover(int x,int y){ // il mouse evidenzia la voce sotto la freccia
    for(int i=nh-1;i>=0;i--){Hit h=hits[i]; if(x<h.x||y<h.y||x>=h.x+h.w||y>=h.y+h.h)continue; int id=h.id>=2000?h.id-2000:h.id; if(id>=1000)return;
        int*c=0; switch(st){case TITLE:c=&curT;break;case CONFIRM:case PICK:c=&curW;break;case ENDQ:c=&curE;break;case POT:c=&curM;break;case PLAYERS:c=&curP;break;case DECL:c=&curD;break;case OPT:c=&curO;break;case INST:c=&curI;break;case CTYPE:c=&curV;break;case NAME:c=&curK;break;} if(c)*c=id; return;}
}
static void tap(int x,int y){
    for(int i=nh-1;i>=0;i--){Hit h=hits[i]; if(x<h.x||y<h.y||x>=h.x+h.w||y>=h.y+h.h)continue;
        if(h.id>=2000){dragrow=curO=h.id-2000;slide(x);return;}
        if(h.id>=1000){int b=h.id-1000; if(b==LEFT||b==RIGHT||b==LB||b==RB)dirpress(b);else press(b);return;}
        switch(st){case TITLE:curT=h.id;break;case CONFIRM:case PICK:curW=h.id;break;case ENDQ:curE=h.id;break;case POT:curM=h.id;beep();return;case FINALE:break;case PLAYERS:curP=h.id;break;case DECL:curD=h.id;break;case OPT:if(curO!=h.id&&h.id<2){curO=h.id;beep();return;}curO=h.id;break;case INST:curI=h.id;break;case CTYPE:curV=h.id;break;case CARDS:break;case NAME:curK=h.id;break;
            case AVATAR: if(ed.av!=h.id){ed.av=h.id;beep();return;} break;}
        press(A);return;}
}

// ---------------------------------------------------------------- disegno
static void menuitem(int x,int y,int w,const char*s,int sel,int id){
    if(sel){rect(x,y,w,17,INK);rect(x+1,y+1,w-2,15,REDC);rect(x+1,y+1,w-2,1,RGB(255,120,104));rect(x+1,y+15,w-2,1,RGB(128,8,32));}
    txc(2,x+w/2,y-1,s,sel?WHITE:CREAM); hit(x,y,w,17,id);
}
// cosa sta usando chi gioca: decide le scritte sui pulsanti
enum{PAD,KEYB,PTR}; static int mode=PAD;
static const char*glyph(int b){
    if(mode==PTR)return ""; int k=mode==KEYB;
    switch(b){case A:return k?"Invio":"A";case B:return k?"Esc":"B";case X:return k?(st==NAME?"Canc":"X"):"X";case Y:return "Y";case START:return k?"Tab":"START";case LB:return k?"PagGiù":"LB";case RB:return k?"PagSu":"RB";} return "";
}
static void button(int x,int y,int w,int h,int id,const char*t,int on){
    const char*g=glyph(id); rect(x,y,w,h,INK); rect(x+1,y+1,w-2,h-2,on?PLUM:RGB(56,40,56)); rect(x+1,y+1,w-2,1,on?RGB(168,96,144):RGB(80,64,80)); rect(x+1,y+h-2,w-2,1,RGB(48,16,48));
    int gap=*g?4:0,f=1; if(tw(1,g)+gap+tw(1,t)>w-5)f=0; int q=tw(f,g)+gap+tw(f,t),X0=x+(w-q)/2,Y0=y+h/2-(f?7:5);
    tx(f,X0,Y0,g,on?GOLD:GREY); tx(f,X0+q-tw(f,t),Y0,t,on?CREAM:GREY); if(on)hit(x-1,y-2,w+2,h+4,1000+id);
}
typedef struct{int id;const char*t;}Btn;
static void bar(int y,int n,const Btn*b){ // riga di pulsanti centrata
    int w[6],tot=(n-1)*5; for(int i=0;i<n;i++){const char*g=glyph(b[i].id); w[i]=tw(1,g)+(*g?4:0)+tw(1,b[i].t)+14; if(w[i]<44)w[i]=44; tot+=w[i];}
    int x=160-tot/2; for(int i=0;i<n;i++){button(x,y,w[i],15,b[i].id,b[i].t,1);x+=w[i]+5;}
}
#define BAR(y,...) do{const Btn q_[]={__VA_ARGS__};bar(y,sizeof q_/sizeof*q_,q_);}while(0)
static void winners(int m,char*b,size_t z);
static void card(int i,int sel,int plus,int mark){
    int x=6+i%2*156,y=24+i/2*32; rect(x,y,152,31,INK); rect(x+1,y+1,150,29,sel?REDC:PLUM); rect(x+1,y+1,150,1,sel?RGB(255,120,104):RGB(136,72,120));
    if(plus){txc(1,x+76,y+9,"+ Aggiungi giocatore",sel?WHITE:GREY);}
    else{Img a=I_av[pl[i].av]; blits(a,x+17,y+15.5f,29,29); tx(2,x+38,y+5,pl[i].name,sel?WHITE:CREAM); if(mark>=0){int X=x+130,Y=y+8;rect(X,Y,15,15,INK);rect(X+1,Y+1,13,13,mark?GOLD:CREAM);rect(X+2,Y+2,11,11,mark?RGB(32,136,56):RGB(56,24,56));if(mark)for(int j=0;j<3;j++){for(int i=0;i<3;i++)px(X+4+i,Y+6+i+j,WHITE);for(int i=0;i<5;i++)px(X+6+i,Y+8-i+j,WHITE);}}}
    hit(x,y,152,31,i);
}
static void bulbs(void){ static const U32 c[4][2]={{RGB(255,64,64),RGB(120,16,32)},{RGB(255,216,64),RGB(136,88,16)},{RGB(96,232,96),RGB(24,96,40)},{RGB(96,176,255),RGB(24,56,136)}};
    for(unsigned i=0;i<sizeof BULB/sizeof*BULB;i++){int x=BULB[i][0],y=BULB[i][1]+1,on=((int)(clk*2)+i)%3!=0;U32 k=c[i%4][!on];
        rect(x-1,y,3,4,INK);rect(x-2,y+1,5,2,INK);rect(x-1,y+1,3,3,k);px(x,y+4,k);if(on)px(x-1,y+1,WHITE);}
}
static void tokens(int hide){for(int i=0;i<drawn;i++){int n=order[i]; if(n!=hide)blit(I_small[n-1],(int)(tkx[n]+.5f),(int)(tky[n]+.5f));}}
static void strip(void){
    for(int p=0;p<3;p++){int x=3+p*106,y=167; rect(x,y,102,32,INK); rect(x+1,y+1,100,30,win[p]?REDC:RGB(56,28,36)); rect(x+1,y+1,100,1,win[p]?GOLD:RGB(104,56,48)); rect(x+1,y+30,100,1,win[p]?RGB(136,80,24):RGB(40,16,28));
        const char*e=eur(prizev(p));
        if(!win[p]){ if(pot){txc(2,x+51,y+1,PRZ[p],RGB(136,96,88));txc(1,x+51,y+18,e,RGB(200,152,88));} else txc(2,x+51,y+7,PRZ[p],RGB(136,96,88)); continue; }
        int n=0,last=0; for(int i=0;i<np;i++)if(win[p]>>i&1){n++;last=i;}
        if(n==1){blits(I_av[pl[last].av],x+15,y+16,26,26); tx(1,x+32,y+(pot?0:4),pl[last].name,WHITE); if(pot){tx(1,x+32,y+10,PRZ[p],GOLD);tx(1,x+32,y+20,e,CREAM);} else tx(2,x+31,y+13,PRZ[p],GOLD);}
        else{int k=0,s=n<4?26:n<6?18:72/(n-1); for(int i=0;i<np;i++)if(win[p]>>i&1){blits(I_av[pl[i].av],x+13+k*s,y+11,18,18);k++;} char q[48]; if(pot)snprintf(q,sizeof q,"%s %s x%d",PRZ[p],p==2?cents(prizev(2)*10/n):eur(part[p]/n),n); else snprintf(q,sizeof q,"%s",PRZ[p]); txc(tw(1,q)>98?0:1,x+51,y+20,q,GOLD);}
    }
}
static U32 shade(U32 c,int k){return RGB(((c>>16&255)*k>>8)&0xf8,((c>>8&255)*k>>8)&0xf8,((c&255)*k>>8)&0xf8);}
static void mixpx(int x,int y,U32 c,int thr){static const unsigned char m[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5}; if(m[(y&3)*4+(x&3)]<thr)px(x,y,c);}
#define NFW 5
#define FWP 1.5f
static void fireworks(float t){
    static const U32 col[6]={RGB(255,80,80),RGB(255,224,96),RGB(112,240,120),RGB(112,192,255),RGB(255,128,216),RGB(255,255,255)};
    for(int k=0;k<NFW;k++){ float q=t-.5f-k*FWP/NFW; if(q<0)continue; int c=(int)(q/FWP); float u=q/FWP-c; unsigned h=(unsigned)(c*NFW+k+1)*2654435761u; h^=h>>15; h*=2246822519u; h^=h>>13;
        float x=(h&1)?20+(h>>4)%80:220+(h>>4)%80,y=18+(h>>12)%62; U32 cc=col[(h>>20)%6];
        if(u<.22f){float v=u/.22f; for(int j=0;j<7;j++)px((int)x,(int)(200+(y-200)*v)+j*2,shade(GOLD,256-j*30)); continue;}
        float v=(u-.22f)/.78f,R=(26+(h>>24)%18)*(1-(1-v)*(1-v)*(1-v)); int K=v<.5f?256:(int)(256*(1-v)*2);
        for(int ring=0;ring<2;ring++)for(int i=0;i<22;i++){float a=i*2*PI/22+ring*.14f,rr=R*(ring?.58f:1); int X=(int)(x+cosf(a)*rr),Y=(int)(y+sinf(a)*rr*.92f+v*v*16); U32 z=shade(ring?col[(h>>8)%6]:cc,K); if(K>40){px(X,Y,z);px(X+1,Y,z);if(v<.6f){px(X,Y+1,z);px((int)(x+cosf(a)*rr*.86f),(int)(y+sinf(a)*rr*.8f+v*v*13),shade(cc,K/2));}}}
    }
}
static void confetti(float t,int n){ static const U32 c[5]={RGB(255,64,64),RGB(255,216,64),RGB(96,232,96),RGB(96,176,255),RGB(255,112,184)};
    for(int i=0;i<n;i++){unsigned h=(i+1)*2654435761u; float x=h%320+8*sinf(clk*2+i),y=fmodf((h>>9)%200+t*(40+(h>>20)%40),210)-6; rect((int)x,(int)y,2,(int)(clk*6+i)%3+1,c[i%5]);}}
static void winners(int m,char*b,size_t z){ int n=count(m),k=0; b[0]=0; for(int i=0;i<np;i++)if(m>>i&1){ size_t l=strlen(b); snprintf(b+l,z-l,"%s%s",k==0?"":k==n-1?" e ":", ",pl[i].name); k++; } }
static void finale(float t){
    char b[520],e[80]; blit(I_title,0,0); dim(150);
    // raggi rotanti dietro al vincitore
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){ float dx=x-160,dy=(y-100)*1.05f,d=dx*dx+dy*dy; float a=atan2f(dy,dx)+t*.45f; int on=((int)floorf(a*9/PI)&1); int rr=(int)(sqrtf(d)); if(rr>40+(int)(t*260))continue; int thr=9-rr/20; if(thr>0)mixpx(x,y,on?RGB(232,64,72):RGB(255,192,72),on?thr:thr-1); }
    fireworks(t); confetti(t,130);
    float z=t<.55f?3.2f-2.2f*sinf(t/.55f*PI/2):1+.035f*sinf(clk*6); blits(I_tomb,160,25,I_tomb.w*z,I_tomb.h*z);
    int m=win[2],n=count(m); if(!n)return;
    if(t>.7f){ float u=(t-.7f)/.5f; if(u>1)u=1; float by=u<1?-70+154*u*u:84-fabsf(sinf((t-1.2f)*4))*7*expf(-(t-1.2f)*.5f); int s=n==1?64:n<4?48:n<7?32:26,k=0,g=s+6; 
        for(int i=0;i<np;i++)if(m>>i&1){ int x=160-(n*g-6)/2+k*g+s/2,y=(int)by; int blink=((int)(clk*8)+k)&1; rect(x-s/2-3,y-s/2-3,s+6,s+6,INK); rect(x-s/2-2,y-s/2-2,s+4,s+4,blink?WHITE:GOLD); blits(I_av[pl[i].av],x,y,s,s); k++; } }
    if(t>1.3f){ winners(m,b,sizeof b); int k=tw(2,b)*2<=300?2:1; if(k==2)txbig(160,122,b,2,clk*5); else if(tw(2,b)<=310)txbig(160,130,b,1,clk*5); else txc(1,160,134,b,GOLD); }
    if(t>1.9f&&pot){ int v=prizev(2)*10,q=v/n,a=v%n; if(n==1)snprintf(e,sizeof e,"vince %s",cents(v)); else if(a)snprintf(e,sizeof e,"%d da %s e %d da %s",a,cents(q+1),n-a,cents(q)); else snprintf(e,sizeof e,"%s a testa",cents(q)); txc(2,160,154,e,WHITE); }
    if(t>2.4f){ rect(0,174,W,26,INK); rect(0,174,W,1,GOLD); for(int p=0;p<2;p++){ int x=p?162:4; if(!win[p]){snprintf(e,sizeof e,pot?"%s: va alla Tombola":"%s: nessuno",PRZ[p]);tx(1,x,175,e,GREY);continue;} winners(win[p],b,sizeof b); char l[600]; int c=count(win[p]); if(c>1&&pot)snprintf(l,sizeof l,"%s: %d da %s",PRZ[p],c,eur(part[p]/c)); else if(c>1)snprintf(l,sizeof l,"%s: %d vincitori",PRZ[p],c); else if(pot)snprintf(l,sizeof l,"%s: %s, %s",PRZ[p],b,eur(part[p])); else snprintf(l,sizeof l,"%s: %s",PRZ[p],b); tx(1,x,175,l,CREAM);} }
    if(t>3.f)button(100,186,120,13,A,"menù iniziale",1);
}
static void stampato(int x,int y,int n){ // cifre strette e alte, come stampate sul cartone
    static const unsigned char R[11]={0,0,1,1,2,3,3,4,5,6,6}; char b[4]; snprintf(b,4,"%d",n); int w=(int)strlen(b)*7-1; x-=w/2;
    for(const char*s=b;*s;x+=7){ Gl g=gl(1,gidx(&s)); int t=0; for(int k=0;k<g.w*g.h&&!blob[g.off+k];k++)t=(k+1)/g.w; for(int j=0;j<11;j++)for(int i=0;i<g.w;i++)if(t+R[j]<g.h&&blob[g.off+(t+R[j])*g.w+i]){px(x+i-1,y+j,RGB(168,152,144));px(x+i,y+j,RGB(168,152,144));} }
}
static void cartellone(void){ // 90 numeri stampati in grigio: sei cartelle da 15 (3 file da 5), una accanto all'altra
    const U32 B=RGB(184,32,48),L=RGB(216,184,144); rect(121,5,194,156,B);
    for(int k=0;k<6;k++){ int x0=k%2?220:123,y0=6+k/2*52; rect(x0,y0+1,93,49,RGB(248,232,200)); for(int i=1;i<5;i++)rect(x0-1+i*19,y0+1,1,49,L); for(int i=1;i<3;i++)rect(x0,y0+i*17,93,1,L); }
    for(int n=1;n<91;n++){ int x,y; slot(n,&x,&y); stampato(x+8,y+3,n); }
}
static void scene_game(void){
    blit(I_game,0,0); char b[40];
    { // bandiera appesa al muro: tricolore in italiano, azzurra in napoletano; si muove appena
        Img f=I_flag[natural]; const U32*s=(const U32*)(blob+f.off); int X=73,Y=20;
        for(int pass=0;pass<2;pass++)for(int i=-1;i<=f.w;i++){ int q=i<0?0:i>=f.w?f.w-1:i; float a=q*.33f-clk*2.6f,amp=q/(float)f.w; int o=(int)floorf(sinf(a)*1.6f*amp+.5f); float sh=cosf(a)*amp;
            for(int j=-1;j<=f.h;j++){ if(!pass){px(X+i+2,Y+j+o+2,RGB(104,48,48));continue;} if(i<0||j<0||i==f.w||j==f.h){px(X+i,Y+j+o,INK);continue;}
                U32 z=s[j*f.w+i]; int K=sh>.45f?290:sh<-.45f?205:256; int r=(z>>16&255)*K>>8,g=(z>>8&255)*K>>8,l=(z&255)*K>>8; if(r>248)r=248;if(g>248)g=248;if(l>248)l=248; px(X+i,Y+j+o,RGB(r,g,l)); } }
        for(int j=0;j<2;j++){int y=Y+1+j*(f.h-4); rect(X-3,y,4,3,INK); rect(X-2,y+1,2,1,GOLD);}
    }
    snprintf(b,sizeof b,"Estratti %d/90",drawn); txc(1,58,2,b,CREAM);
    int fr=0; float lift=0,sx=0; float t=clk-t0;
    if(st==GAME&&(ph==SPIN||ph==DROP)){fr=(int)((ph==SPIN?t:t+REL/28.f)*28); if(fr>=NFR)fr=0; float u=fr/28.f; if(fr){lift=fr<8?fr/8.f:fr>62?(NFR-fr)/16.f:1; if(fr>8&&fr<46)sx=5*sinf(u*13);} }
    blit(I_pana[fr],2+(int)sx,36-(int)(lift*14)); blit(I_tavg,0,108); // la tavola a fine cenone
    cartellone(); tokens(ph==FLY&&st==GAME?cur:0);
    strip();
}
static void bigtoken(int n,float cx,float cy,float s,float flip){Img m=I_big[n-1]; blits(m,cx,cy,m.w*s,m.h*s*fabsf(flip));}
static void draw(void){
    nh=0; float t=clk-t0; char b[80];
    switch(st){
    case TITLE: case CONFIRM: titems();
        blit(I_title,0,0); bulbs(); blit(I_idle[(int)(clk*14)%40],26,78); blit(I_tavt,0,144); blit(I_logo,(W-I_logo.w)/2,16+(int)(1.5f*sinf(clk*1.6f)));
        txc(2,82,63,"di Fabio Bisesti",CREAM);
        if(st==TITLE){ int y=nit>6?73:80,PIT=nit>6?16:17; box(152,y-7,160,nit*PIT+13); for(int i=0;i<nit;i++){ const char*s=items[i]==0?"Nuova partita":items[i]==1?"Continua partita":items[i]==2||items[i]==4||items[i]==5?b:items[i]==6?(virt?"Cartelle: virtuali":"Cartelle: reali"):"Esci"; if(items[i]==5)strcpy(b,"Opzioni"); if(items[i]==2)snprintf(b,sizeof b,"Giocatori (%d)",np); if(items[i]==4){if(pot)snprintf(b,sizeof b,"Piatto: %s",eur(pot));else strcpy(b,"Piatto");}; menuitem(158,y+i*PIT,148,s,i==curT,i);}
            button(30,184,104,15,Y,music?"musica: sì":"musica: no",1);
        } else { dim(110); nh=0; box(40,60,240,86); txc(2,160,66,"Nuova partita?",GOLD); txc(1,160,86,"La partita in corso andrà persa.",CREAM); menuitem(54,112,100,"Sì",curW==0,0); menuitem(166,112,100,"No",curW==1,1); }
        break;
    case OPT: {
        blit(I_title,0,0); dim(90); box(30,24,260,146); txc(2,160,30,"Opzioni",GOLD); static const char*o[4]={"Volume musica","Volume voci","Voce","Indietro"};
        for(int i=0;i<4;i++){ int y=56+i*26,sel=i==curO; rect(40,y,240,19,INK); rect(41,y+1,238,17,sel?REDC:PLUM); rect(41,y+1,238,1,sel?RGB(255,120,104):RGB(136,72,120)); hit(40,y,240,19,i);
            if(i>2){txc(2,160,y+1,o[i],sel?WHITE:CREAM);continue;} tx(2,48,y+1,o[i],sel?WHITE:CREAM);
            if(i==2)txc(2,222,y+1,natural?"Napoletano":"Italiano",sel?WHITE:GOLD);
            else{ int v=i?vvol:music?mvol:0; for(int k=0;k<10;k++){int h=4+k; rect(176+k*8,y+15-h,6,h+1,INK); rect(177+k*8,y+15-h,5,h,k<v?(k<6?GREEN:k<8?GOLD:RGB(255,120,64)):RGB(96,64,88));} snprintf(b,sizeof b,"%d",v); txc(1,268,y+4,b,sel?WHITE:CREAM);
                hit(168,y,94,19,2000+i); } }
        if(mode==PTR)BAR(176,{B,"indietro"}); else if(curO<3)BAR(176,{LEFT,"< > regola"},{B,"indietro"}); else BAR(176,{A,"scegli"},{B,"indietro"}); break; }
    case CARDS: {
        blit(I_title,0,0); dim(90); box(16,30,288,124); txc(2,160,37,pdfok?"Cartelle salvate!":"Non riesco a salvare",GOLD);
        if(pdfok){ txc(1,160,58,"30 cartelle (3 per foglio A4) e il cartellone",CREAM); txc(1,160,70,"con tutti i 90 numeri: 11 pagine da stampare.",CREAM); 
#ifdef ANDROIDAPP
            txc(1,160,90,indownload?"Il file è nella cartella Download:":"Aprilo per leggerlo o stamparlo:",GREY);
#else
            txc(1,160,90,"Il file è nella cartella Download:",GREY);
#endif

            const char*n=strrchr(pdfp,'/'); txc(1,160,102,n?n+1:pdfp,WHITE); menuitem(60,126,200,"Apri il PDF",1,0); }
        else txc(1,160,80,"Controlla lo spazio libero sul disco.",CREAM);
        if(pdfok&&mode!=PTR)BAR(162,{A,"apri"},{B,"indietro"}); else BAR(162,{B,"indietro"}); break; }
    case CTYPE: {
        blit(I_title,0,0); dim(90); box(30,12,260,164); txc(2,160,16,"Cartelle",GOLD); static const char*o[2]={"Cartelle reali","Cartelle virtuali"}; int n=4+virt;
        for(int i=0;i<n;i++){ int y=38+i*21+(i>1?4:0),sel=i==curV; rect(42,y,236,19,INK); rect(43,y+1,234,17,sel?REDC:PLUM); rect(43,y+1,234,1,sel?RGB(255,120,104):RGB(136,72,120)); hit(42,y,236,19,i);
            if(i<2){ int on=i==virt; rect(50,y+4,11,11,INK); rect(51,y+5,9,9,on?GOLD:CREAM); rect(52,y+6,7,7,on?RGB(32,136,56):RGB(56,24,56)); tx(2,70,y+1,o[i],sel?WHITE:on?GOLD:CREAM); }
            else txc(2,160,y+1,virt&&i==2?(tirmode?"Tiratore: a sorteggio":"Tiratore: solo dalla TV"):i==n-1?"Indietro":virt?"Mostra il codice QR":"Stampa il PDF",sel?WHITE:CREAM); }
        txc(1,160,149,virt?"Ognuno usa il suo telefono o tablet,":"Si gioca con le cartelle di carta:",CREAM); txc(1,160,161,virt?"collegato allo stesso Wi-Fi":"30 cartelle e il cartellone in PDF",GREY);
        BAR(180,{A,"scegli"},{B,"indietro"}); break; }
    case LOBBY: {
        blit(I_title,0,0); dim(90);
        if(fmodf(clk,1.2f)<.85f){txc(1,160,0,"Dovete essere tutti sullo stesso Wi-Fi...",GOLD); txc(1,160,11,"compreso il gioco",GOLD);} // lampeggia
        if(!url[0]){ box(30,40,260,90); txc(2,160,50,"Rete non trovata",GOLD); txc(1,160,76,"Collega questo dispositivo al Wi-Fi",CREAM); txc(1,160,88,"di casa e riapri questa schermata.",CREAM); BAR(180,{START,lobfrom==1?"indietro":"gioca"}); break; }
        rect(5,24,150,150,INK); rect(6,25,148,148,WHITE); for(int y=0;y<29;y++)for(int x=0;x<29;x++)if(qr[y][x])rect(22+x*4,41+y*4,4,4,RGB(0,0,0));
        rect(160,24,155,150,INK); rect(161,25,153,148,RGB(56,24,64)); rect(161,25,153,1,GOLD);
        txc(1,237,25,"Inquadra il codice o apri",CREAM); txc(tw(2,url+7)<=148?2:1,237,36,url+7,GOLD);
        if(!np){txc(1,237,80,"Aggiungi prima i giocatori",WHITE);} int on=online();
        for(int i=0;i<np;i++){ int y=57+i*23/2,n=ncards(i); blits(I_av[pl[i].av],170,y+5.5f,11,11); tx(1,179,y-2,pl[i].name,on>>i&1?WHITE:GREY); if(n){snprintf(b,sizeof b,n==1?"1 cartella":"%d cartelle",n);tx(1,310-tw(1,b),y-2,b,GOLD);} else if(on>>i&1){tx(1,310-tw(1,"sceglie..."),y-2,"sceglie...",GREEN);} }
        const char*go_=!np?"giocatori":lobfrom==1?0:drawn?"torna alla partita":"comincia";
        Btn q[3]; int n=0; if(go_)q[n++]=(Btn){START,go_}; if(nip>1)q[n++]=(Btn){X,"altro indirizzo"}; q[n++]=(Btn){B,"indietro"}; bar(181,n,q); break; }
    case INST: {
        blit(I_title,0,0); bulbs(); blit(I_logo,(W-I_logo.w)/2,16); dim(200); box(24,72,272,112);
        if(inst<2){ txc(2,160,78,"Installazione",GOLD); txc(1,160,98,inst?"Sto installando, attendi qualche secondo...":"Copio il gioco, creo le icone",CREAM); if(!inst){txc(1,160,110,"e lo aggiungo alla libreria di Steam.",CREAM); menuitem(40,130,240,"Installa",curI==0,0); menuitem(40,152,240,"Annulla",curI==1,1);} }
        else if(ins_ok){ txc(2,160,78,"Installato!",GOLD); txc(1,160,97,"Trovi l'icona sul desktop e nel menù Giochi.",CREAM); txc(1,160,109,ins_steam?"In modalità gioco: Libreria, Non di Steam.":"Steam: tasto destro sull'icona, Aggiungi a Steam.",ins_steam?CREAM:GOLD); if(ins_steam)txc(1,160,121,ins_art?"Copertina e sfondo: li vedi al riavvio di Steam.":"Per la copertina apri di nuovo INSTALLA.",ins_art?GREY:GOLD); menuitem(40,136,240,"Gioca subito",curI==0,0); menuitem(40,156,240,"Chiudi",curI==1,1); }
        else{ txc(2,160,78,"Qualcosa è andato storto",GOLD); txc(1,160,100,"Estrai tutta la cartella dall'archivio",CREAM); txc(1,160,112,"e controlla lo spazio libero, poi riprova.",CREAM); menuitem(40,140,240,"Chiudi",1,1); }
        break; }
    case POT: {
        blit(I_title,0,0); dim(90); box(30,20,260,158); txc(2,160,26,"Piatto",GOLD); txc(1,160,44,"Il totale raccolto, diviso fra le tre vincite",CREAM);
        static const char*l[4]={"Totale","Quaterna","Cinquina","Tombola"};
        for(int i=0;i<4;i++){ int y=62+i*24+(i?6:0),v=i?part[i-1]:pot,sel=i==curM; rect(42,y,236,21,INK); rect(43,y+1,234,19,sel?REDC:PLUM); rect(43,y+1,234,1,sel?RGB(255,120,104):RGB(136,72,120));
            tx(2,52,y+2,l[i],sel?WHITE:CREAM); txc(2,216,y+2,eur(v),sel?WHITE:i?GOLD:CREAM); hit(42,y,236,21,i);
            if(sel){ for(int k=0;k<2;k++){int X0=k?250:158; rect(X0,y+2,24,17,INK); rect(X0+1,y+3,22,15,RGB(136,16,48)); rect(X0+1,y+3,22,1,RGB(255,152,136)); txc(2,X0+12,y+1,k?"+":"-",WHITE);} hit(150,y,42,21,1000+LEFT); hit(242,y,40,21,1000+RIGHT);} }
        txc(1,160,163,curM==0?"I tre premi si calcolano da soli":curM==3?"La differenza va alla Cinquina":"La differenza va alla Tombola",GREY);
        BAR(183,{LB,"-1 €"},{RB,"+1 €"},{X,"dividi"},{A,"fatto"}); break; }
    case FINALE: finale(t); nh=0; hit(0,0,W,H,1000+A); break;
    case PLAYERS: case PICK: case ENDQ:
        blit(I_title,0,0); dim(90);
        if(st==PLAYERS){ txc(2,160,3,"Giocatori",GOLD); for(int i=0;i<np;i++)card(i,i==curP,0,-1); if(np<MAXP)card(np,curP==np,1,-1); if(curP<np)BAR(185,{A,"modifica"},{X,"togli"},{B,"indietro"}); else BAR(185,{A,"aggiungi"},{B,"indietro"}); }
        else { snprintf(b,sizeof b,"%s! Chi ha vinto?",PRZ[prize]); txc(2,160,3,b,GOLD); for(int i=0;i<np;i++)card(i,i==curW,0,pend>>i&1); if(virt)for(int i=0;i<np;i++)if(ncards(i)){static const char*ha[3]={"ha la quaterna","ha la cinquina","ha la tombola"};int h=hasprize(i,prize,0,0);tx(0,44+i%2*156,45+i/2*32,h?ha[prize]:"non ancora",h?GREEN:GREY);} if(mode==PTR)BAR(185,{START,"conferma"},{B,"indietro"}); else BAR(185,{A,"spunta"},{START,"conferma"},{B,"indietro"}); }
        if(st==ENDQ){ dim(100); nh=0; box(30,36,260,102); txc(2,160,41,"Tombola?",GOLD); char w[520]; winners(pend,w,sizeof w); if(tw(1,w)>240)snprintf(w,sizeof w,"%d vincitori",count(pend)); txc(1,160,60,w,WHITE); txc(1,160,72,"La partita finisce qui.",CREAM);
            menuitem(44,88,232,"Sì, festeggia!",curE==0,0); menuitem(44,108,232,"No, torna indietro",curE==1,1); }
        break;
    case AVATAR:
        blit(I_title,0,0); dim(90); txc(2,160,4,"Scegli l'avatar",GOLD);
        for(int i=0;i<NAV;i++){int x=16+i%8*36,y=28+i/8*37; if(i==ed.av){rect(x-2,y-2,40,40,INK);rect(x-1,y-1,38,38,(int)(clk*4)&1?GOLD:WHITE);} rect(x+1,y+1,34,34,INK); blit(I_av[i],x+2,y+2); hit(x,y,36,36,i);}
        rect(126,107,68,68,INK); rect(127,108,66,66,GOLD); blits(I_av[ed.av],160,141,64,64); tx(2,202,132,AVN[ed.av],WHITE); hit(126,107,68,68,1000+A); BAR(182,{A,"conferma"},{B,"indietro"});
        break;
    case NAME:
        blit(I_title,0,0); dim(90); txc(2,160,4,"Scrivi il nome",GOLD);
        rect(20,25,36,36,INK); rect(21,26,34,34,GOLD); blit(I_av[ed.av],22,27);
        rect(64,30,236,25,INK); rect(65,31,234,23,CREAM); if(ed.name[0])txr(2,72,34,ed.name,RGB(136,16,48)); else txr(2,72,34,AVN[ed.av],RGB(208,184,160));
        if(((int)(clk*2)&1)&&nchars(ed.name)<NLEN)rect(73+tw(2,ed.name),50,9,2,INK);
        for(int i=0;i<33;i++){int x,y,w,h=24; if(i<30){x=10+i%10*30;y=68+i/10*28;w=28;}else{static const int xs[3]={10,130,220},ws[3]={118,88,88};x=xs[i-30];w=ws[i-30];y=152;}
            int s=i==curK; rect(x,y,w,h,INK); rect(x+1,y+1,w-2,h-2,s?REDC:PLUM); rect(x+1,y+1,w-2,1,s?RGB(255,120,104):RGB(136,72,120)); txc(2,x+w/2,y+3,KEY[i],s?WHITE:CREAM); hit(x,y,w,h,i);}
        if(mode==PAD)BAR(182,{A,"scrivi"},{X,"cancella"},{START,"fatto"}); else if(mode==KEYB)BAR(182,{X,"cancella"},{A,typed||!ed.name[0]?"fatto":"scrivi"},{B,"indietro"}); else BAR(182,{BACK,"cambia avatar"});
        break;
    case CLAIM: {
        static const char*D[3]={"dichiara Quaterna!","dichiara Cinquina!","dichiara Tombola!"}; static const char*DD[3]={"dichiarano Quaterna!","dichiarano Cinquina!","dichiarano Tombola!"};
        scene_game(); dim(80); int n=count(clm.who),k=0,who=0,c=0,r=0; if(clm.sel>=n)clm.sel=0; for(int i=0;i<np;i++)if(clm.who>>i&1&&k++==clm.sel)who=i;
        char w[520]; winners(clm.who,w,sizeof w); if(tw(2,w)>300)snprintf(w,sizeof w,"%d giocatori",n); txc(2,160,2,w,WHITE); txc(2,160,19,n>1?DD[clm.prize]:D[clm.prize],GOLD);
        if(hasprize(who,clm.prize,&c,&r)){ static const U32 sc[5]={RGB(200,24,40),RGB(24,96,176),RGB(24,128,72),RGB(184,96,8),RGB(136,40,128)}; char o[91]; outs(o); U32 k=sc[c/6]; rect(38,40,244,86,INK); rect(39,41,242,84,k);
            blits(I_av[pl[who].av],50,49,14,14); tx(1,60,42,pl[who].name,WHITE); snprintf(b,sizeof b,"Serie %c - Cartella %d",'A'+c/6,c+1); tx(1,277-tw(1,b),42,b,WHITE);
            float u=clk-clm.t; int k_=0,tot=clm.prize==2?15:NEED[clm.prize],vis=u<.8f?0:(int)((u-.8f)*6)+1,fine=vis>tot+1;
            for(int y=0;y<3;y++)for(int x=0;x<9;x++){ int X0=43+x*26,Y0=56+y*22,v=CARTE[c][y][x],h=(r==3||r==y)&&v&&o[v]&&k_++<vis; rect(X0,Y0,26,22,INK); rect(X0+1,Y0+1,24,20,v?(h?GOLD:WHITE):RGB(224,208,216)); if(!v)continue; snprintf(b,sizeof b,"%d",v); txr(2,X0+13-tw(2,b)/2,Y0+2,b,h?RGB(184,16,32):RGB(120,104,120)); }
            if(fine){ float s=clk-clm.t-.8f-(tot+1)/6.f; int w=(int)(124*(s<.15f?s/.15f:1)); rect(160-w/2-2,134,w+4,30,INK); rect(160-w/2,136,w,26,RGB(32,136,56)); rect(160-w/2,136,w,1,GREEN); if(s>.15f)txc(2,160,140,"VALIDA!",WHITE); }
            else txc(2,160,140,(int)(clk*3)&1?"Controllo...":"Controllo.. ",CREAM); }
        if(n>1)BAR(182,{RIGHT,mode==PTR?"altra cartella":"< > altra cartella"}); break; }
    case GAME: case DECL: case PARTY:
        scene_game();
        if(st==GAME){ if(ph==IDLE){
                int on=(int)(clk*2.2f)%4!=0; rect(1,138,114,15,INK); rect(2,139,112,13,RGB(64,24,64)); rect(2,139,112,1,GOLD);
                if(drawn>=90)txc(1,58,139,"Numeri finiti!",GOLD);
                else if(virt&&tir>=0){ snprintf(b,sizeof b,"Tira %s",pl[tir].name); int w=tw(1,b)+15,x=58-w/2; blits(I_av[pl[tir].av],x+6,145.5f,12,12); tx(1,x+15,139,b,on?GREEN:CREAM); }
                else if(mode==PTR)txc(1,58,139,"Estrai numariello",on?GREEN:CREAM);
                else{ const char*p="A - estrai numariello"; int x=58-tw(1,p)/2; tx(1,x,139,p,CREAM); tx(1,x,139,"A",on?GREEN:RGB(40,136,64)); }
                hit(0,14,115,139,1000+A); button(1,153,57,12,START,"vincite",1); button(59,153,56,12,X,"ripeti",drawn>0); hit(0,166,320,34,1000+START);
            }
            float mx=2+MOUTHX,my=36-14+MOUTHY;
            if(ph==DROP){ // cade, rimbalza, poi vola al centro ingrandendosi
                float x,y,s,f; if(t<.32f){float u=t/.32f;x=mx+6*u;y=my+(136-my)*u*u;s=.2f;f=cosf(u*7);} else if(t<.62f){float u=(t-.32f)/.3f;x=mx+6+10*u;y=136-22*4*u*(1-u);s=.2f;f=cosf(u*9);} else {float u=(t-.62f)/.45f;if(u>1)u=1;float e=u*u*(3-2*u);x=mx+16+(160-mx-16)*e;y=136+(66-136)*e-26*sinf(u*PI);s=.2f+.9f*e;f=cosf((1-u)*(1-u)*12.56f);}
                bigtoken(cur,x,y,s,f);
            }
            if(ph==SHOW){ dim(120); float s=1.1f+.05f*sinf(clk*5);
                for(int i=0;i<16;i++){float a=i*PI/8+clk*.6f; for(int r=56;r<74+(i&1)*8;r++){px(160+(int)(cosf(a)*r),64+(int)(sinf(a)*r*.86f),(r+i)&1?GOLD:RGB(255,168,64));}}
                bigtoken(cur,160,66,s,1); int w=tw(2,smo(cur,0)),w2=tw(1,smo(cur,1)); if(w2>w)w=w2; w+=28; box(160-w/2,121,w,40); txc(2,160,125,smo(cur,0),GOLD); txc(1,160,145,smo(cur,1),CREAM); hit(0,0,W,H,1000+A);
                if(cur==10&&egg>=0){ float u=clk-egg,k=u<.16f?u/.16f:u<3.8f?1:u<4.f?1-(u-3.8f)/.2f:0; k=k*(2-k); int y=H+5-(int)((I_p10.h+5)*k)+4-(u>.16f&&u<.3f?3:0)-(u>=.3f&&u<3.8f?(int)(3*fabsf(sinf(u*9))):0); if(k>0)blit(I_p10,W-I_p10.w+(int)((1-k)*40),y);
                    if(u>.12f&&u<3.8f)txbig(150,168,"OLE' Diego!",1,clk*14); }
            }
            if(ph==FLY){ float u=t/.42f; if(u>1)u=1; float e=u*u*(3-2*u); bigtoken(cur,fx0+(tkx[cur]+8.5f-fx0)*e,fy0+(tky[cur]+9-fy0)*e-20*sinf(u*PI),1.1f+(.2f-1.1f)*e,1); }
        }
        if(st==GAME&&virt&&tir>=0&&clk-tirt<4.f&&clk-noo.t>3.5f){ char q[80]; snprintf(q,sizeof q,"Il tiratore è %s!",pl[tir].name); int w=tw(2,q)+44; rect(160-w/2,4,w,28,INK); rect(161-w/2,5,w-2,26,RGB(32,136,56)); rect(161-w/2,5,w-2,1,GREEN); blits(I_av[pl[tir].av],160-w/2+16,18,22,22); tx(2,160-w/2+32,9,q,WHITE); }
        if(st==GAME&&clk-noo.t<3.5f&&noo.p<np){ static const char*const D[3]={"la quaterna non c'è!","la cinquina non c'è!","la tombola non c'è!"}; char q[80]; snprintf(q,sizeof q,"%s, %s",pl[noo.p].name,D[noo.v]); int w=tw(2,q)+44,sx=clk-noo.t<.5f?(int)(4*sinf(clk*50)):0; rect(160-w/2+sx,4,w,28,INK); rect(161-w/2+sx,5,w-2,26,REDC); rect(161-w/2+sx,5,w-2,1,RGB(255,120,104)); blits(I_av[pl[noo.p].av],160-w/2+16+sx,18,22,22); tx(2,160-w/2+32+sx,9,q,WHITE); }
        if(st==DECL){ dim(110); nh=0; const char*o[6]={"Dichiara Quaterna","Dichiara Cinquina","Dichiara Tombola","Opzioni",virt?"Codice QR":"Menù iniziale","Menù iniziale"}; int n=5+virt,y0=virt?38:46,z=virt?17:18; if(virt)box(62,12,196,146);else box(62,20,196,136); txc(2,160,virt?17:25,"Vincite",GOLD);
            for(int i=0;i<n;i++){int off=i<3&&(!np||drawn<NEED[i]); menuitem(72,y0+i*z+(i>2?4:0),176,o[i],i==curD,i); if(off){ if(i==curD){rect(73,y0+1+i*z,174,15,RGB(96,80,96));} txc(2,160,y0-1+i*z,o[i],RGB(152,128,152)); }}
            if(!np)txc(1,160,virt?145:141,"Aggiungi i giocatori dal menù iniziale",CREAM); else if(curD<3&&drawn<NEED[curD]){snprintf(b,sizeof b,"Servono almeno %d numeri estratti",NEED[curD]);txc(1,160,virt?145:141,b,GOLD);} button(92,160,136,15,B,"torna alla partita",1); }
        if(st==PARTY){ dim(100); nh=0;
            confetti(t,90);
            int m=win[prize],n=count(m),k=0; char w[520]; winners(m,w,sizeof w); float s=t<.3f?t/.3f:1; int full=n==1?90:n<4?64:n<7?42:26,z=(int)(full*s),g=full+6;
            for(int i=0;i<np;i++)if(m>>i&1){int x=160-(n*g-6)/2+k*g+full/2; rect(x-z/2-2,72-z/2-2,z+4,z+4,INK); rect(x-z/2-1,72-z/2-1,z+2,z+2,GOLD); blits(I_av[pl[i].av],x,72,z,z); k++;}
            snprintf(b,sizeof b,"%s!",PRZ[prize]); txc(2,160,5,b,GOLD); int f=tw(2,w)<=280?2:1; if(tw(f,w)>300)snprintf(w,sizeof w,"%d vincitori",n); int bw=tw(f,w)+28; box(160-bw/2,122,bw,24); txc(f,160,f==2?125:128,w,WHITE);
            if(pot&&n){ int v=part[prize]; if(n==1)snprintf(b,sizeof b,"vince %s",eur(v)); else snprintf(b,sizeof b,"%s a testa",eur(v/n)); txc(2,160,146,b,GOLD); if(v%n){snprintf(b,sizeof b,"avanzano %s: vanno alla Tombola",eur(v%n)); int q=tw(1,b)+12; rect(160-q/2,166,q,14,INK); rect(160-q/2,166,q,1,GOLD);txc(1,160,166,b,WHITE);} }
            hit(0,0,W,H,1000+A); }
        break;
    }
}
static int talking(void);
static void step(float dt){
    clk+=dt; float t=clk-t0;
    if(st==GAME){
        if(ph==SPIN&&t>=REL/28.f){ph=DROP;t0=clk;sfx(S_pop,.5f);}
        else if(ph==DROP){ static int bn; if(t<.3f)bn=0; if(t>.32f&&bn==0){bn=1;sfx(S_bounce,.6f);} if(t>.62f&&bn==1){bn=2;sfx(S_pop,.4f);} if(t>=1.12f){ph=SHOW;t0=clk;egg=-1;sayn(cur);} }
        else if(ph==SHOW){ static float q; if(talking())q=clk; if(t>1.2f&&clk-q>.45f){ if(cur==10&&egg<0){egg=clk;sfx(S_stadio,vvol/8.f);} else if(cur!=10||clk-egg>4.2f)settle(); } }
        else if(ph==FLY&&t>=.42f){ph=IDLE;t0=clk;sfx(S_place,.7f);}
    }
    if(st==INST&&inst==1&&t>.0f){ static float w; w+=dt; if(w>.35f){install();inst=2;curI=0;} }
    if(st==PARTY&&t>5.5f)go(GAME);
    if(st==LOBBY){ static float w; w+=dt; if(w>4){w=0;findips();} } // il Wi-Fi puo' arrivare dopo
    if(clm.on){ if(!virt||!started||(win[clm.prize]&&!clm.add)){clm.on=0;if(st==CLAIM)go(GAME);} else if(st==GAME&&ph==IDLE){hush();sfx(S_win,.35f);go(CLAIM);clm.t=clk;} else if(st==CLAIM){ static int k0; float u=clk-clm.t; int k=u<.8f?0:(int)((u-.8f)*6)+1; if(k>15)k=15; if(k<k0)k0=0; if(k>k0){k0=k; if(k<=(clm.prize==2?15:NEED[clm.prize]))sfx(S_place,.4f);} if(u>CHK)claimok(); } }
    if(virt&&tirmode&&started&&st==GAME&&tir<0){ // sorteggio fra chi e' collegato e ha le cartelle
        int m=online(),c[MAXP],n=0; for(int i=0;i<np;i++)if(m>>i&1&&ncards(i))c[n++]=i; if(n){tir=c[rnd(n)];tirt=clk;sfx(S_ok,.6f);save();} }
    if(tirreq){ tirreq=0; if(st==GAME&&ph==IDLE&&!clm.on&&drawn<90)draw_number(); }
    if(noosnd){noosnd=0;sfx(S_ue,.8f);}
    if(st==FINALE){ static int last; int k=t<.5f?0:(int)((t-.5f-.22f*FWP)/(FWP/NFW)+1); if(t<.3f)last=0; if(k!=last){last=k; if(k>0)sfx(S_boom,k%2?.35f:.22f);} }
    for(int i=0;i<drawn;i++){int n=order[i],x,y;slot(n,&x,&y); float k=1-expf(-dt*14); tkx[n]+=(x-tkx[n])*k; tky[n]+=(y-tky[n])*k; if(fabsf(x-tkx[n])<.4f)tkx[n]=x; if(fabsf(y-tky[n])<.4f)tky[n]=y;}
}
static int talking(void){return dev&&ch[0].pos<ch[0].s.len;}

// ---------------------------------------------------------------- ingresso
#ifndef ANDROIDAPP
static SDL_GameController*pads[8];
#endif
static int held,hcnt; static float hrep;
static void dirpress(int b){held=b;hcnt=0;hrep=.34f;press(b);}
static SDL_Rect dst;
#ifndef ANDROIDAPP // su Android tocco, schermo e suono sono in android/
static void event(SDL_Event*e){
    static int skiptext; int s0=st;
    switch(e->type){
    case SDL_QUIT:quit=1;break;
    case SDL_CONTROLLERDEVICEADDED:for(int i=0;i<8;i++)if(!pads[i]){pads[i]=SDL_GameControllerOpen(e->cdevice.which);break;}break;
    case SDL_CONTROLLERDEVICEREMOVED:for(int i=0;i<8;i++)if(pads[i]&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[i]))==e->cdevice.which){SDL_GameControllerClose(pads[i]);pads[i]=0;}break;
    case SDL_CONTROLLERBUTTONDOWN:mode=PAD;typed=0;SDL_ShowCursor(0);switch(e->cbutton.button){
        case SDL_CONTROLLER_BUTTON_A:press(A);break;case SDL_CONTROLLER_BUTTON_B:press(B);break;case SDL_CONTROLLER_BUTTON_X:press(X);break;case SDL_CONTROLLER_BUTTON_Y:press(Y);break;
        case SDL_CONTROLLER_BUTTON_START:press(START);break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:dirpress(LB);break;case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:dirpress(RB);break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:dirpress(UP);break;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:dirpress(DOWN);break;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:dirpress(LEFT);break;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:dirpress(RIGHT);break;}break;
    case SDL_CONTROLLERBUTTONUP:if(e->cbutton.button>=SDL_CONTROLLER_BUTTON_LEFTSHOULDER&&e->cbutton.button<=SDL_CONTROLLER_BUTTON_DPAD_RIGHT)held=0;break;
    case SDL_CONTROLLERAXISMOTION:{static int ax[2];int a=e->caxis.axis;if(a>1)break;int v=e->caxis.value,o=ax[a];int n=v>19000?1:v<-19000?-1:abs(v)<11000?0:o; if(n!=o){ax[a]=n;mode=PAD;typed=0;if(n)dirpress(a?(n>0?DOWN:UP):(n>0?RIGHT:LEFT));else held=0;}break;}
    case SDL_TEXTINPUT:if(skiptext){skiptext=0;break;}if(st==NAME){mode=KEYB;typed=1;const char*s=e->text.text;unsigned char c=s[0];if((c|32)>='a'&&(c|32)<='z'){char k[2]={(char)c,0};addch(k);}else if(c==' '||c=='\'')addch(c==' '?" ":"'");else if(c==0xc3&&strlen(s)==2){const char*q=s;if(gidx(&q)>=95)addch(s);}}break;
    case SDL_KEYDOWN:{int k=e->key.keysym.sym; skiptext=0; mode=KEYB; SDL_ShowCursor(0); if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_LEFT||k==SDLK_RIGHT)typed=0; if(k==SDLK_F11&&!e->key.repeat){SDL_Window*w=SDL_GetWindowFromID(e->key.windowID);SDL_SetWindowFullscreen(w,SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN_DESKTOP?0:SDL_WINDOW_FULLSCREEN_DESKTOP);break;}
        if(k==SDLK_UP)press(UP);else if(k==SDLK_DOWN)press(DOWN);else if(k==SDLK_LEFT)press(LEFT);else if(k==SDLK_RIGHT)press(RIGHT);else if(k==SDLK_PAGEUP)press(RB);else if(k==SDLK_PAGEDOWN)press(LB);
        else if(st==NAME){ if(k==SDLK_BACKSPACE)press(X); else if(e->key.repeat)break; else if(k==SDLK_RETURN||k==SDLK_KP_ENTER)press(typed||!ed.name[0]?START:A); else if(k==SDLK_ESCAPE){ed.name[0]=0;press(B);} else if(k==SDLK_TAB)press(START); }
        else if(e->key.repeat)break;
        else if(k==SDLK_RETURN||k==SDLK_KP_ENTER||k==SDLK_SPACE||k==SDLK_a)press(A);
        else if(k==SDLK_ESCAPE)press(st==GAME?START:B); else if(k==SDLK_BACKSPACE||k==SDLK_b)press(B);
        else if(k==SDLK_TAB||k==SDLK_s)press(START); else if(k==SDLK_x)press(X); else if(k==SDLK_y||k==SDLK_m)press(Y); if(s0!=NAME&&st==NAME&&k>=32&&k<127)skiptext=1; break;} // la lettera che apre la schermata non va nel nome
    case SDL_MOUSEMOTION:if(!dst.w)break; else{int x=(e->motion.x-dst.x)*W/dst.w,y=(e->motion.y-dst.y)*H/dst.h; static int lx,ly;
        if(dragrow>=0){slide(x);break;} if(e->motion.which==SDL_TOUCH_MOUSEID||(abs(x-lx)<2&&abs(y-ly)<2))break; lx=x;ly=y;mode=PTR;SDL_ShowCursor(1);hover(x,y);break;}
    case SDL_MOUSEBUTTONUP:dragrow=-1;held=0;break;
    case SDL_MOUSEWHEEL:{int v=e->wheel.y; if(!v)break; mode=PTR; if(st==POT||(st==OPT&&curO<2))press(v>0?RIGHT:LEFT); else if(st!=GAME&&st!=AVATAR&&st!=NAME)press(v>0?UP:DOWN); break;}
    case SDL_MOUSEBUTTONDOWN:if(!dst.w)break; mode=PTR;typed=0;SDL_ShowCursor(e->button.which!=SDL_TOUCH_MOUSEID);
        if(e->button.button==1)tap((e->button.x-dst.x)*W/dst.w,(e->button.y-dst.y)*H/dst.h); else if(e->button.button==3)press(st==GAME?START:B); break; // tasto destro: indietro
    }
}
#ifdef TEST
#include "test.h"
#endif
int main(int argc,char**argv){
    for(int i=1;i<argc;i++)if(!strcmp(argv[i],"--installa"))instmode=1;
    SDL_SetMainReady(); SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS,"permonitorv2"); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"nearest"); SDL_SetHint(SDL_HINT_APP_NAME,"'A tumbulella!");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"'A tumbulella!",SDL_GetError(),0);return 1;}
#ifdef _WIN32
    char*pp=SDL_GetPrefPath("Fabio Bisesti","Tumbulella"); snprintf(path,sizeof path,"%.560spartita.txt",pp?pp:""); SDL_free(pp);
#else
    const char*x=getenv("XDG_DATA_HOME"),*h=getenv("HOME"); char d[500];
    if(x&&*x)snprintf(d,sizeof d,"%s",x); else{snprintf(d,sizeof d,"%s/.local",h?h:".");mkdir(d,0755);snprintf(d,sizeof d,"%s/.local/share",h?h:".");}
    mkdir(d,0755); snprintf(path,sizeof path,"%.480s/tumbulella",d); mkdir(path,0755); snprintf(path,sizeof path,"%.480s/tumbulella/partita.txt",d);
#endif
    lk=SDL_CreateMutex(); SDL_LockMutex(lk); memset(own,-1,sizeof own); load(); if(!gid)gid=rnd(1000000000)+1; snap(); if(instmode)st=INST; else if(virt)net_on();
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)==0){SDL_AudioSpec w={0};w.freq=24000;w.format=AUDIO_S16SYS;w.channels=1;w.samples=1024;w.callback=mix;dev=SDL_OpenAudioDevice(0,0,&w,0,0);if(dev)SDL_PauseAudioDevice(dev,0);}
#ifdef TEST
    return test_main();
#endif
    SDL_DisplayMode dm; if(SDL_GetDesktopDisplayMode(0,&dm)||dm.w<320||dm.h<200){dm.w=1280;dm.h=800;}
    SDL_Window*win_=SDL_CreateWindow("'A tumbulella!",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,dm.w,dm.h,SDL_WINDOW_FULLSCREEN_DESKTOP|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer*r=win_?SDL_CreateRenderer(win_,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC|SDL_RENDERER_TARGETTEXTURE):0; if(win_&&!r)r=SDL_CreateRenderer(win_,-1,SDL_RENDERER_SOFTWARE);
    if(!r){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"'A tumbulella!",SDL_GetError(),win_);return 1;}
    {int g=0;for(int i=0;i<SDL_NumJoysticks();i++)g|=SDL_IsGameController(i);mode=g?PAD:KEYB;SDL_ShowCursor(!g);} SDL_DisableScreenSaver(); SDL_StartTextInput();
    SDL_Texture*tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H),*big=0; int bk=0;
    Uint64 last=SDL_GetPerformanceCounter(),fq=SDL_GetPerformanceFrequency();
    while(!quit){
        SDL_Event e; while(SDL_PollEvent(&e)){
            // sullo schermo le coordinate della finestra possono differire dai pixel
            if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEMOTION){int ww,wh,rw,rh;SDL_GetWindowSize(win_,&ww,&wh);SDL_GetRendererOutputSize(r,&rw,&rh);if(ww&&wh){if(e.type==SDL_MOUSEMOTION){e.motion.x=e.motion.x*rw/ww;e.motion.y=e.motion.y*rh/wh;}else{e.button.x=e.button.x*rw/ww;e.button.y=e.button.y*rh/wh;}}}
            event(&e);}
        Uint64 n=SDL_GetPerformanceCounter(); float dt=(float)(n-last)/fq; last=n; if(dt>.1f)dt=.1f;
        if(held&&(hrep-=dt)<=0){hrep=st==POT&&++hcnt>10?.03f:.11f;press(held);}
        step(dt); draw(); SDL_UpdateTexture(tex,0,fb,W*4);
        int ow,oh; SDL_GetRendererOutputSize(r,&ow,&oh); float s=fminf((float)ow/W,(float)oh/H); dst=(SDL_Rect){(ow-(int)(W*s))/2,(oh-(int)(H*s))/2,(int)(W*s),(int)(H*s)};
        SDL_SetRenderDrawColor(r,16,8,24,255); int k=(int)ceilf(s);
        if(k-s<.001f||k<1){SDL_RenderClear(r);SDL_RenderCopy(r,tex,0,&dst);}
        else{ // pixel nitidi anche a scale non intere (TV 1080p)
            if(k!=bk){if(big)SDL_DestroyTexture(big);SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"linear");big=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,W*k,H*k);bk=k;}
            if(big){SDL_SetRenderTarget(r,big);SDL_RenderCopy(r,tex,0,0);SDL_SetRenderTarget(r,0);} SDL_RenderClear(r);SDL_RenderCopy(r,big?big:tex,0,&dst);
        }
        SDL_UnlockMutex(lk); SDL_RenderPresent(r); if((float)(SDL_GetPerformanceCounter()-n)/fq<.004f)SDL_Delay(8); SDL_Delay(1); SDL_LockMutex(lk);
    }
    save(); net_off(); if(dev)SDL_CloseAudioDevice(dev); SDL_Quit(); return 0;
}
#endif
