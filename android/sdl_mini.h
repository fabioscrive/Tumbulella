// Le poche funzioni di SDL che servono al gioco, rifatte per Android con i soli strumenti del sistema.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <strings.h>
#include <time.h>
typedef uint8_t Uint8; typedef uint32_t Uint32; typedef uint64_t Uint64;
#define SDLCALL
typedef int SDL_AudioDeviceID;
typedef struct{int x,y,w,h;}SDL_Rect;
typedef struct{int v;}SDL_atomic_t;
#define SDL_AtomicGet(a) __atomic_load_n(&(a)->v,__ATOMIC_SEQ_CST)
#define SDL_AtomicSet(a,n) __atomic_store_n(&(a)->v,(n),__ATOMIC_SEQ_CST)
#define SDL_AtomicAdd(a,n) __atomic_fetch_add(&(a)->v,(n),__ATOMIC_SEQ_CST)
typedef struct{pthread_mutex_t m;char agio[64];}SDL_mutex;
static SDL_mutex*SDL_CreateMutex(void){SDL_mutex*m=calloc(1,sizeof*m);if(m)pthread_mutex_init(&m->m,0);return m;}
#define SDL_LockMutex(x) pthread_mutex_lock(&(x)->m)
#define SDL_UnlockMutex(x) pthread_mutex_unlock(&(x)->m)
static SDL_mutex alk={PTHREAD_MUTEX_INITIALIZER,{0}};
#define SDL_LockAudioDevice(d) pthread_mutex_lock(&alk.m)
#define SDL_UnlockAudioDevice(d) pthread_mutex_unlock(&alk.m)
typedef struct{pthread_t t;int(*f)(void*);void*a;int staccato;}SDL_Thread;
static void*filo_(void*p){SDL_Thread*t=p;t->f(t->a);if(__atomic_exchange_n(&t->staccato,2,__ATOMIC_SEQ_CST)==1)free(t);return 0;}
static SDL_Thread*SDL_CreateThread(int(*f)(void*),const char*n,void*a){(void)n;SDL_Thread*t=calloc(1,sizeof*t);if(!t)return 0;t->f=f;t->a=a;if(pthread_create(&t->t,0,filo_,t)){free(t);return 0;}return t;}
static void SDL_WaitThread(SDL_Thread*t,int*r){(void)r;if(!t)return;pthread_join(t->t,0);free(t);}
static void SDL_DetachThread(SDL_Thread*t){pthread_detach(t->t);if(__atomic_exchange_n(&t->staccato,1,__ATOMIC_SEQ_CST)==2)free(t);}
static Uint64 SDL_GetPerformanceCounter(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (Uint64)t.tv_sec*1000000000u+(Uint64)t.tv_nsec;}
static Uint32 SDL_GetTicks(void){return (Uint32)(SDL_GetPerformanceCounter()/1000000u);}
#define SDL_strncasecmp strncasecmp
