// Prova automatica: pad virtuale + copione + fotografie. Non entra nell'app consegnata.
static SDL_Joystick*vj; static int vtalk;
static void frames(int n){while(n--){SDL_Event e;SDL_GameControllerUpdate();while(SDL_PollEvent(&e))event(&e);if(ch[0].pos<ch[0].s.len&&++vtalk>70){hush();vtalk=0;}step(1/60.f);}draw();}
static void btn(int b){SDL_JoystickSetVirtualButton(vj,b,1);frames(2);SDL_JoystickSetVirtualButton(vj,b,0);frames(2);}
static void shot(const char*n){draw();char p[200];snprintf(p,sizeof p,"shots/%s.bmp",n);SDL_Surface*s=SDL_CreateRGBSurfaceWithFormatFrom(fb,W,H,32,W*4,SDL_PIXELFORMAT_ARGB8888);SDL_SaveBMP(s,p);SDL_FreeSurface(s);}
static char*leggi(char*l){draw();SDL_UnlockMutex(lk);char*r=fgets(l,64,stdin);SDL_LockMutex(lk);return r;} // in attesa la rete lavora
static int test_main(void){
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,15,0);vj=SDL_JoystickOpen(id);char l[64],a[32];int n;SDL_StartTextInput();dst=(SDL_Rect){0,0,W,H};frames(5);
    while(leggi(l)){n=1;*a=0;if(l[0]=='s'){sscanf(l,"s %31s",a);shot(a);continue;}if(l[0]=='w'){sscanf(l,"w %d",&n);frames(n);continue;}
        if(l[0]=='t'){SDL_Event e={0};e.type=SDL_TEXTINPUT;l[strcspn(l,"\n")]=0;for(char*c=l+2;*c;c++){e.text.text[0]=*c;e.text.text[1]=0;event(&e);}continue;}
        if(l[0]=='c'||l[0]=='h'||l[0]=='r'){int x,y;sscanf(l+1,"%d %d",&x,&y);SDL_Event e={0};if(l[0]=='h'){e.type=SDL_MOUSEMOTION;e.motion.x=x;e.motion.y=y;event(&e);}else{e.type=SDL_MOUSEBUTTONDOWN;e.button.button=l[0]=='r'?3:1;e.button.x=x;e.button.y=y;event(&e);e.type=SDL_MOUSEBUTTONUP;event(&e);}frames(3);continue;}
        if(l[0]=='k'){SDL_Event e={0};int k=0;char n2[20]="";sscanf(l+1,"%19s",n2);k=SDL_GetKeyFromName(n2);e.type=SDL_KEYDOWN;e.key.keysym.sym=k;event(&e);if(k>=32&&k<127){e.type=SDL_TEXTINPUT;e.text.text[0]=k;e.text.text[1]=0;event(&e);}frames(3);continue;}
        if(l[0]=='?'){printf("st=%d ph=%d drawn=%d np=%d win=%d,%d,%d quit=%d nome=%s vol=%d/%d modo=%d\n",st,ph,drawn,np,win[0],win[1],win[2],quit,np?pl[np-1].name:"-",mvol,vvol,mode);continue;}
        if(l[0]=='E'){n=1;sscanf(l,"E %d",&n);while(n-->0){int d=drawn,g=0;btn(0);while((ph!=IDLE||drawn==d)&&g++<3000)frames(1);frames(30);}continue;}
        
        if(l[0]=='G'){int v[15];if(sscanf(l,"G %d %d %d %d %d",v,v+1,v+2,v+3,v+4)==5)for(int i=0;i<5;i++)for(int j=i;j<90;j++)if(order[j]==v[i]){order[j]=order[i];order[i]=v[i];break;}continue;} // sceglie i primi 5 numeri
        if(l[0]=='#'){printf("%s st=%d drawn=%d virt=%d clm=%d win=%d,%d,%d\n",url,st,drawn,virt,clm.on,win[0],win[1],win[2]);fflush(stdout);continue;}
        if(l[0]=='V'){printf("natural=%d len=%u\n",natural,ch[0].s.len);continue;}
        if(l[0]=='P'){printf("piatto %d = %d+%d+%d started=%d pend=%d\n",pot,part[0],part[1],part[2],started,pend);continue;}
        if(l[0]=='F'){ // partita completa: ogni numero una sola volta e tabellone sempre crescente
            char seen[91]={0};int bad=0;while(drawn<90){int d=drawn;btn(0);int g=0;while((ph!=IDLE||drawn==d)&&g++<3000)frames(1);if(drawn!=d+1){bad=1;break;}int z=order[d];if(seen[z]++)bad|=2;frames(40);
                int prev=-1;for(int v=1;v<=90;v++)if(seen[v]){int p=(int)tky[v]*1000+(int)tkx[v];if(p<=prev)bad|=4;prev=p;} if(d==30)shot("g31");}
            printf("completa bad=%d drawn=%d\n",bad,drawn);continue;}
        sscanf(l,"%31s %d",a,&n);static const char*N[]={"A","B","X","Y","BACK","GUIDE","START","LS","RS","LB","RB","U","D","L","R"};for(int i=0;i<15;i++)if(!strcmp(a,N[i]))while(n-->0)btn(i);
    }
    return 0;
}
