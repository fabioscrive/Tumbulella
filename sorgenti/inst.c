// INSTALLA: apre il gioco nella schermata di installazione
#include <unistd.h>
#include <string.h>
#include <stdio.h>
int main(void){ char p[4096]; ssize_t n=readlink("/proc/self/exe",p,sizeof p-32); if(n<0)return 1; p[n]=0; char*s=strrchr(p,'/'); if(!s)return 1; strcpy(s+1,"tumbulella"); execl(p,p,"--installa",(char*)0); perror(p); return 1; }
