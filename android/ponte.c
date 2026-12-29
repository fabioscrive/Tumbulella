// Ponte fra l'app Android (java/) e il gioco (sorgenti/main.c)
#define ANDROIDAPP
#include <jni.h>
#include <sys/mman.h>
#include <unistd.h>
#include "../sorgenti/main.c"
#define F(r,n) JNIEXPORT r JNICALL Java_it_fabiobisesti_tumbulella_Motore_##n
static int pronto;
F(jboolean,avvia)(JNIEnv*e,jclass k,jint fd,jlong off,jlong len,jstring dir,jboolean download){
    (void)k; if(pronto){SDL_LockMutex(lk);quit=0;if(virt)net_on();SDL_UnlockMutex(lk);return 1;}
    long pag=getpagesize(); jlong giu=off%pag; if(len<BLOBLEN)return 0;
    void*m=mmap(0,(size_t)(len+giu),PROT_READ,MAP_PRIVATE,fd,(off_t)(off-giu)); if(m==MAP_FAILED)return 0; blob=(const unsigned char*)m+giu;
    const char*d=(*e)->GetStringUTFChars(e,dir,0); if(!d)return 0; snprintf(path,sizeof path,"%.560s/partita.txt",d); (*e)->ReleaseStringUTFChars(e,dir,d); indownload=download;
    lk=SDL_CreateMutex(); SDL_LockMutex(lk); memset(own,-1,sizeof own); load(); if(!gid)gid=rnd(1000000000)+1; snap(); if(virt)net_on(); dev=1; mode=PTR; pronto=1; SDL_UnlockMutex(lk); return 1;
}
F(jint,quadro)(JNIEnv*e,jclass k,jintArray a,jfloat dt){ // un fotogramma; 1 = uscita, 2 = PDF salvato, 4 = apri il PDF
    (void)k; if(!pronto||quit)return 0; if(!(dt>=0))dt=0; if(dt>.1f)dt=.1f; SDL_LockMutex(lk);
    if(held&&(hrep-=dt)<=0){hrep=st==POT&&++hcnt>10?.03f:.11f;press(held);}
    step(dt); draw(); (*e)->SetIntArrayRegion(e,a,0,W*H,(const jint*)fb); int r=(quit?1:0)|pdfavviso; pdfavviso=0; if(quit){save();net_off();hush();st=TITLE;} SDL_UnlockMutex(lk); return r;
}
F(void,tocco)(JNIEnv*e,jclass k,jint az,jint x,jint y){ // 0 giu', 1 trascina, 2 su
    (void)e;(void)k; if(!pronto)return; SDL_LockMutex(lk); mode=PTR; typed=0; if(az==0)tap(x,y); else if(az==1){if(dragrow>=0)slide(x);} else{dragrow=-1;held=0;} SDL_UnlockMutex(lk);
}
F(jboolean,tasto)(JNIEnv*e,jclass k,jint b,jboolean giu){ // pad e tastiera; b=0 e' il tasto Indietro di Android: falso = si esce
    (void)e;(void)k; jboolean r=1; if(!pronto)return 0; SDL_LockMutex(lk);
    if(b==0){ if(giu){ if(st==TITLE)r=0; else press(st==GAME?START:st==NAME?BACK:B); } }
    else if(!giu)held=0;
    else{ mode=PAD; typed=0; if((b>=UP&&b<=RIGHT)||b==LB||b==RB)dirpress(b); else if(b<=BACK)press(b); }
    SDL_UnlockMutex(lk); return r;
}
F(void,audio)(JNIEnv*e,jclass k,jshortArray a,jint n){
    (void)k; static short o[4096]; if(n>4096)n=4096; if(pronto){pthread_mutex_lock(&alk.m);mix(0,(Uint8*)o,n*2);pthread_mutex_unlock(&alk.m);} else memset(o,0,sizeof o); (*e)->SetShortArrayRegion(e,a,0,n,o);
}
F(void,pausa)(JNIEnv*e,jclass k){ (void)e;(void)k; if(!pronto)return; SDL_LockMutex(lk); held=0; dragrow=-1; save(); SDL_UnlockMutex(lk); }
