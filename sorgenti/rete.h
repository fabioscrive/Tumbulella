// Cartelle virtuali: un piccolo server web nella rete di casa. Telefoni e tablet aprono la pagina col codice QR,
// scelgono le cartelle, segnano i numeri e dichiarano le vincite, che il gioco controlla da solo. Acceso solo con "Cartelle virtuali".
// Tutti i dati della partita si leggono e si cambiano solo tenendo il lucchetto "lk".
static SDL_mutex*lk; static SOCK lsn=NOSOCK; static SDL_Thread*lth; static SDL_atomic_t nstop,ncli;
static int port; static char ips[6][20]; static int nip,curip; static char url[60];

// ---- codice QR: versione 3 (29x29), correzione L, maschera 0
static unsigned char qr[29][29];
static unsigned char gmul(int a,int b){int r=0;for(;b;b>>=1){if(b&1)r^=a;a=a<<1^(a&128?0x11d:0);}return (unsigned char)r;}
static void qrmake(const char*s){
    static unsigned char f[29][29]; unsigned char d[70]={0},g[16]={1}; int n=(int)strlen(s); if(n>53)n=53; memset(f,0,sizeof f); memset(qr,0,sizeof qr);
    d[0]=0x40|n>>4; d[1]=(unsigned char)(n<<4); for(int i=0;i<n;i++){d[1+i]|=(unsigned char)s[i]>>4;d[2+i]=(unsigned char)(s[i]<<4);}
    for(int i=n+2,k=0;i<55;i++,k++)d[i]=k&1?0x11:0xec;
    for(int i=0,r=1;i<15;i++,r=gmul(r,2))for(int j=i+1;j>0;j--)g[j]^=gmul(g[j-1],r);
    unsigned char e[70]; memcpy(e,d,70); for(int i=0;i<55;i++){int c=e[i];for(int j=0;j<16;j++)e[i+j]^=gmul(g[j],c);} memcpy(d+55,e+55,15);
    static const int F[3][2]={{3,3},{3,25},{25,3}};
    for(int k=0;k<3;k++)for(int y=-4;y<5;y++)for(int x=-4;x<5;x++){int r=F[k][0]+y,c=F[k][1]+x,m=abs(x)>abs(y)?abs(x):abs(y);if(r<0||c<0||r>28||c>28)continue;f[r][c]=1;qr[r][c]=m!=2&&m!=4;}
    for(int i=8;i<21;i++){f[6][i]=f[i][6]=1;qr[6][i]=qr[i][6]=!(i&1);}
    for(int y=-2;y<3;y++)for(int x=-2;x<3;x++){int m=abs(x)>abs(y)?abs(x):abs(y);f[22+y][22+x]=1;qr[22+y][22+x]=m!=1;}
    int b=1<<3|0,q=b<<10; for(int i=14;i>9;i--)if(q>>i&1)q^=0x537<<(i-10); q=(b<<10|q)^0x5412;
    for(int i=0;i<15;i++){int v=q>>i&1,r=i<6?i:i<8?i+1:14+i,c=i<8?28-i:i<9?7:14-i; f[r][8]=f[8][c]=1;qr[r][8]=v;qr[8][c]=v;} f[21][8]=qr[21][8]=1;
    int k=0; for(int c=28;c>0;c-=2){ if(c==6)c--; int up=((c+1)&2)==0; for(int j=0;j<29;j++)for(int i=0;i<2;i++){int x=c-i,y=up?28-j:j;if(f[y][x])continue;int v=k<560?d[k>>3]>>(7-(k&7))&1:0;k++;qr[y][x]=v^((x+y)%2==0);} }
}

// ---- cartelle e vincite
static void outs(char*s){memset(s,0,91);for(int i=0;i<drawn;i++)s[order[i]]=1;if(st==GAME&&ph==SHOW)s[cur]=1;}
static int rowof(int c,int p,const char*o){ // riga vincente della cartella per il premio p (3 = tutta), -1 se non c'e'
    int t=0,b=-1; for(int r=0;r<3;r++){int n=0;for(int q=0;q<9;q++)if(CARTE[c][r][q]&&o[CARTE[c][r][q]])n++;t+=n;if(p<2&&n>=NEED[p])b=r;} return p==2?(t==15?3:-1):b;
}
static int hasprize(int i,int p,int*card,int*row){char o[91];outs(o);for(int c=0;c<30;c++)if(own[c]==i){int r=rowof(c,p,o);if(r>=0){if(card)*card=c;if(row)*row=r;return 1;}}return 0;}
static int ncards(int i){int n=0;for(int c=0;c<30;c++)n+=own[c]==i;return n;}
static int online(void){int m=0;Uint32 t=SDL_GetTicks();for(int i=0;i<np;i++)if(seen[i]&&t-seen[i]<9000)m|=1<<i;return m;}
static int late(int v){return v<2&&started&&win[v]&&wdr[v]==drawn&&!(st==GAME&&ph!=IDLE);} // assegnata, ma finche' non esce un altro numero ci si puo' aggiungere
static int locked(void){return started&&(drawn||(st==GAME&&ph!=IDLE));}

// ---- risposte ai telefoni
typedef struct{char b[16000];size_t n;}Buf;
static void put(Buf*b,const char*f,...){va_list a;if(b->n+1>=sizeof b->b)return;va_start(a,f);int k=vsnprintf(b->b+b->n,sizeof b->b-b->n,f,a);va_end(a);if(k>0)b->n+=k;if(b->n>=sizeof b->b)b->n=sizeof b->b-1;}
static void pstr(Buf*b,const char*s){put(b,"\"");for(;*s;s++)if(*s=='"'||*s=='\\')put(b,"\\%c",*s);else if((unsigned char)*s>=32)put(b,"%c",*s);put(b,"\"");}
static int cantir(void){return started&&st==GAME&&ph==IDLE&&!clm.on&&!tirreq&&drawn<90;}
static void state(Buf*b,const char*err){
    int s=st==GAME&&ph==SHOW,n=s?cur:drawn?order[drawn-1]:0,on=online();
    put(b,"{\"tir\":%d,\"puo\":%d,\"g\":%u,\"via\":%d,\"fine\":%d,\"blocco\":%d,\"n\":%d,\"u\":[",tirmode&&started?tir:-1,cantir(),gid,started,win[2]!=0,locked(),n);
    for(int i=0;i<drawn;i++)put(b,"%s%d",i?",":"",order[i]); if(s)put(b,"%s%d",drawn?",":"",cur);
    put(b,"],\"a\":");pstr(b,n?smo(n,0):"");put(b,",\"b\":");pstr(b,n?smo(n,1):"");
    put(b,",\"pl\":[");for(int i=0;i<np;i++){put(b,"%s{\"n\":",i?",":"");pstr(b,pl[i].name);put(b,",\"a\":%d,\"o\":%d}",pl[i].av,on>>i&1);}
    put(b,"],\"own\":[");for(int i=0;i<30;i++)put(b,"%s%d",i?",":"",own[i]);
    put(b,"],\"win\":[%d,%d,%d],\"anche\":%d,\"pz\":[",win[0],win[1],win[2],late(0)|late(1)<<1);for(int i=0;i<3;i++){if(i)put(b,",");pstr(b,pot?eur(prizev(i)):"");}
    put(b,"]");
    if(clm.on){int k=0;put(b,",\"d\":{\"k\":%d,\"p\":%d,\"w\":%d,\"c\":[",clm.id,clm.prize,clm.who);
        for(int i=0,c,r;i<np;i++)if(clm.who>>i&1&&hasprize(i,clm.prize,&c,&r))put(b,"%s[%d,%d,%d]",k++?",":"",i,c,r); put(b,"]}");}
    put(b,",\"err\":");pstr(b,err?err:"");put(b,"}");
}
static int arg(const char*q,const char*k,int def){const char*p=strchr(q,'?');size_t n=strlen(k);while(p){p++;if(!strncmp(p,k,n)&&p[n]=='=')return p[n+1]>='0'&&p[n+1]<='9'?atoi(p+n+1):def;p=strchr(p,'&');}return def;}
static const char*take(int p,const char*q){ // il telefono manda l'elenco completo delle cartelle volute: c=1.5.7
    if(p<0||p>=np)return "Giocatore non trovato"; if(locked())return "La partita è già cominciata";
    unsigned want=0; int n=0; const char*s=strstr(q,"&c="); if(s)for(s+=3;*s>='0'&&*s<='9';){int c=0;while(*s>='0'&&*s<='9'){c=c*10+*s++-'0';if(c>99)c=99;}if(c<30&&!(want>>c&1)){want|=1u<<c;n++;}if(*s=='.')s++;}
    if(n>MAXC)return "Troppe cartelle"; for(int c=0;c<30;c++)if(want>>c&1&&own[c]>=0&&own[c]!=p)return "Una cartella è appena stata presa: scegline un'altra";
    for(int c=0;c<30;c++)if(want>>c&1)own[c]=p;else if(own[c]==p)own[c]=-1; save(); return 0;
}
static const char*claim(int p,int v){
    static const char*no[3]={"Respinta: la quaterna non c'è","Respinta: la cinquina non c'è","Respinta: la tombola non c'è"}; static float last[MAXP];
    if(p<0||p>=np||v<0||v>2)return "Giocatore non trovato"; if(!started)return "La partita è finita"; if(!ncards(p))return "Non hai cartelle"; if(win[v]&&!(late(v)&&!(win[v]>>p&1)))return "Questa vincita è già stata assegnata";
    if(!hasprize(p,v,0,0)){ if(st==GAME&&(!last[p]||clk-last[p]>8)){last[p]=clk;noo.p=p;noo.v=v;noo.t=clk;noosnd=1;} return no[v]; } if(clm.on&&clm.prize!=v)return "C'è già una vincita da confermare: aspetta un attimo";
    if(!clm.on){clm.on=1;clm.id++;clm.prize=v;clm.add=win[v]!=0;clm.who=win[v];clm.sel=0;clm.t=clk;}
    if(!(clm.who>>p&1)){clm.who|=1<<p;clm.t=clk;clm.sel=count(clm.who&((1<<p)-1));} return 0; // si mostra la cartella dell'ultimo che ha dichiarato
}
static const char*estrai(int p,int d){ // d = numeri gia' visti dal telefono: un doppio tocco non estrae due volte
    if(!tirmode||p<0||p!=tir)return "Non sei il tiratore"; if(d==drawn&&cantir())tirreq=1; return 0;
}
static int sendall(SOCK s,const void*d,size_t n){const char*p=d;while(n){int k=(int)send(s,p,n>65536?65536:(int)n,NOSIG);if(k<=0)return 0;p+=k;n-=k;}return 1;}
static void reply(SOCK s,const char*code,const char*type,const void*d,size_t n){
    char h[300];int k=snprintf(h,sizeof h,"HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n",code,type,(unsigned)n);
    if(sendall(s,h,k)&&n)sendall(s,d,n);
}
static int SDLCALL client(void*a){
    SOCK s=(SOCK)(intptr_t)a; char r[4096]; int n=0; r[0]=0; Uint32 t=SDL_GetTicks();
    while(n<(int)sizeof r-1&&!strstr(r,"\r\n\r\n")&&SDL_GetTicks()-t<8000){int k=(int)recv(s,r+n,sizeof r-1-n,0);if(k<=0)break;n+=k;r[n]=0;}
    if(strstr(r,"\r\n\r\n")){
        char l[400],q[320]="",m[8]=""; snprintf(l,sizeof l,"%s",r); l[strcspn(l,"\r\n")]=0; sscanf(l,"%7s %319s",m,q); int get=!strcmp(m,"GET"),post=!strcmp(m,"POST");
        // le azioni valgono solo se arrivano dalla nostra pagina, non da altri siti aperti sul telefono
        int ours=0; for(char*p=r;*p&&!ours;p++)ours=!SDL_strncasecmp(p,"\r\nX-Tumbulella:",15);
        size_t z=strcspn(q,"?"); char pa[20]; snprintf(pa,sizeof pa,"%.*s",(int)z,q);
        if(get&&!strcmp(pa,"/"))reply(s,"200 OK","text/html; charset=utf-8",blob+PAGE.off,PAGE.len);
        else if((get&&!strcmp(pa,"/stato"))||(post&&ours&&(!strcmp(pa,"/prendi")||!strcmp(pa,"/dichiara")||!strcmp(pa,"/estrai")))){
            Buf*b=malloc(sizeof*b); if(b){ b->n=0;b->b[0]=0; const char*e=0; int p=arg(q,"p",-1); SDL_LockMutex(lk);
                if(p>=0&&p<np){seen[p]=SDL_GetTicks();if(!seen[p])seen[p]=1;}
                if(pa[1]=='p')e=take(p,q); else if(pa[1]=='d')e=claim(p,arg(q,"v",-1)); else if(pa[1]=='e')e=estrai(p,arg(q,"d",-1));
                state(b,e); SDL_UnlockMutex(lk); reply(s,"200 OK","application/json; charset=utf-8",b->b,b->n); free(b); } }
        else reply(s,"404 Not Found","text/plain","",0);
    }
    shutdown(s,1); closesock(s); SDL_AtomicAdd(&ncli,-1); return 0;
}
static int SDLCALL listener(void*a){ (void)a;
    while(!SDL_AtomicGet(&nstop)){ fd_set f; FD_ZERO(&f); FD_SET(lsn,&f); struct timeval tv={0,200000}; if(select((int)lsn+1,&f,0,0,&tv)<=0)continue;
        SOCK c=accept(lsn,0,0); if(c==NOSOCK)continue; if(SDL_AtomicGet(&ncli)>=60){closesock(c);continue;}
#ifdef _WIN32
        DWORD to=5000; u_long z=0; ioctlsocket(c,FIONBIO,&z);
#else
        struct timeval to={5,0};
#endif
        setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,(void*)&to,sizeof to); setsockopt(c,SOL_SOCKET,SO_SNDTIMEO,(void*)&to,sizeof to);
        SDL_AtomicAdd(&ncli,1); SDL_Thread*t=SDL_CreateThread(client,"telefono",(void*)(intptr_t)c); if(t)SDL_DetachThread(t);else{SDL_AtomicAdd(&ncli,-1);closesock(c);} }
    return 0;
}
static void addip(struct in_addr a){ unsigned v=ntohl(a.s_addr); if(v>>24==127||v>>24==0||v>>16==0xa9fe)return; char t[20]; snprintf(t,sizeof t,"%u.%u.%u.%u",v>>24,v>>16&255,v>>8&255,v&255); for(int i=0;i<nip;i++)if(!strcmp(ips[i],t))return; if(nip<6)strcpy(ips[nip++],t); }
static void seturl(void){ if(curip>=nip)curip=0; url[0]=0; if(nip&&lsn!=NOSOCK){snprintf(url,sizeof url,"http://%s:%d",ips[curip],port);qrmake(url);} }
static void findips(void){ // il primo e' quello usato per uscire su Internet, di solito il Wi-Fi di casa
    char old[20]=""; if(curip<nip)strcpy(old,ips[curip]); nip=0; struct sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons(53); a.sin_addr.s_addr=htonl(0x08080808);
    SOCK s=socket(AF_INET,SOCK_DGRAM,0); if(s!=NOSOCK){ struct sockaddr_in b={0}; socklen_t z=sizeof b; if(!connect(s,(void*)&a,sizeof a)&&!getsockname(s,(void*)&b,&z))addip(b.sin_addr); closesock(s); } // non spedisce nulla
#ifdef _WIN32
    char h[256]; if(!gethostname(h,sizeof h)){struct hostent*e=gethostbyname(h);if(e&&e->h_addrtype==AF_INET)for(int i=0;e->h_addr_list[i];i++){struct in_addr x;memcpy(&x,e->h_addr_list[i],4);addip(x);}}
#else
    struct ifaddrs*l=0; if(!getifaddrs(&l)){for(struct ifaddrs*i=l;i;i=i->ifa_next)if(i->ifa_addr&&i->ifa_addr->sa_family==AF_INET&&i->ifa_flags&IFF_UP)addip(((struct sockaddr_in*)i->ifa_addr)->sin_addr);freeifaddrs(l);}
#endif
    curip=0; for(int i=0;i<nip;i++)if(!strcmp(ips[i],old))curip=i; seturl();
}
static void net_on(void){
    if(lsn!=NOSOCK){findips();return;}
#ifdef _WIN32
    static int w; if(!w){WSADATA d;if(WSAStartup(0x202,&d))return;w=1;}
#endif
    SOCK s=socket(AF_INET,SOCK_STREAM,0); if(s==NOSOCK)return; int on=1;
#ifdef _WIN32
    setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(void*)&on,sizeof on);
#else
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(void*)&on,sizeof on);
#endif
    struct sockaddr_in a={0}; a.sin_family=AF_INET; int ok=0; for(int i=0;i<10&&!ok;i++){port=8090+i;a.sin_port=htons((unsigned short)port);ok=!bind(s,(void*)&a,sizeof a)&&!listen(s,32);}
    if(!ok){closesock(s);return;} lsn=s; SDL_AtomicSet(&nstop,0); lth=SDL_CreateThread(listener,"rete",0); if(!lth){closesock(s);lsn=NOSOCK;} findips();
}
static void net_off(void){ if(lsn==NOSOCK)return; SDL_AtomicSet(&nstop,1); SDL_WaitThread(lth,0); closesock(lsn); lsn=NOSOCK; url[0]=0; memset(seen,0,sizeof seen); clm.on=0; }
