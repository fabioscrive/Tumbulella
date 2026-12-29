# Compila la parte in C per Android senza NDK: clang, lld e le intestazioni ufficiali di bionic (la libreria C di Android).
# Ogni funzione di sistema usata viene cercata in libc.map.txt: se in Android 7 (API 24) non c'e', ci si ferma.
import subprocess,sys,re,os
QUI=os.path.dirname(os.path.abspath(__file__)); B,OUT=sys.argv[1],sys.argv[2]; API=24
def run(*a): return subprocess.run(a,check=True,capture_output=True,text=True).stdout
def simboli(p,arch):
    ok=set()
    for l in open(p):
        m=re.match(r'\s+([A-Za-z_]\w*);\s*(?:#\s*(.*))?$',l)
        if not m: continue
        t=(m[2] or '').split(); d=[int(x.split('=')[1]) for x in t if re.match(r'introduced(-%s)?=\d+$'%arch,x)]; ar={x for x in t if x in('arm','arm64','x86','x86_64','riscv64')}
        if (not ar or arch in ar) and all(x<=API for x in d) and not {'platform-only','apex','llndk','systemapi'}&set(t): ok.add(m[1])
    return ok
for abi,tri,arch,asm,x in(('arm64-v8a','aarch64-linux-android','arm64','asm-arm64',['-mno-outline-atomics']),('armeabi-v7a','armv7a-linux-androideabi','arm','asm-arm',['-mthumb','-mfpu=neon','-mfloat-abi=softfp']),('x86_64','x86_64-linux-android','x86_64','asm-x86',['-msse4.2'])):
    d=f'{OUT}/lib/{abi}'; os.makedirs(d,exist_ok=True); t=f'--target={tri}{API}'; o=f'{OUT}/{abi}.o'
    J=os.environ['JNI']; print(run('clang',t,'-std=gnu11','-O2','-fPIC','-fvisibility=hidden','-fstack-protector-strong','-fno-math-errno','-ffunction-sections','-Wall','-Wno-misleading-indentation','-Wno-unused-function','-Wno-unused-variable','-Wno-format-truncation','-Wno-unused-but-set-variable','-Wno-deprecated-non-prototype',*x,
        '-nostdlibinc','-isystem',f'{B}/libc/include','-isystem',f'{B}/libc/kernel/uapi/{asm}','-isystem',f'{B}/libc/kernel/uapi','-isystem',f'{B}/libc/kernel/android/uapi','-isystem',J,'-I',f'{QUI}/../sorgenti','-c',f'{QUI}/ponte.c','-o',o),end='')
    u=[l.split()[-1] for l in run('llvm-nm','-u',o).splitlines() if l.split() and l.split()[-1]!='_GLOBAL_OFFSET_TABLE_']
    C,M=simboli(f'{B}/libc/libc.map.txt',arch),simboli(f'{B}/libm/libm.map.txt',arch); lib={'c':[s for s in u if s in C],'m':[s for s in u if s in M and s not in C]}; manca=[s for s in u if s not in C|M]
    print(abi,'libc',len(lib['c']),'libm',lib['m'],'MANCANO' if manca else 'tutte presenti',manca)
    if manca: sys.exit(1)
    for k,L in lib.items():
        open(f'{OUT}/f.c','w').write('\n'.join(f'void {s}(void){{}}' if s!='__sF' else 'char __sF[1];' for s in L)); run('clang',t,'-w','-ffreestanding','-fno-builtin','-nostdlib','-shared','-fuse-ld=lld',f'-Wl,-soname,lib{k}.so',f'{OUT}/f.c','-o',f'{OUT}/lib{k}.so')
    run('clang',t,'-shared','-nostdlib','-fuse-ld=lld',o,f'{OUT}/libc.so',f'{OUT}/libm.so','-o',f'{d}/libtumbulella.so','-Wl,-soname,libtumbulella.so','-Wl,-z,max-page-size=16384','-Wl,-z,relro,-z,now,-z,noexecstack','-Wl,--gc-sections','-Wl,--no-undefined','-Wl,-s','-Wl,--build-id','-Wl,--hash-style=both')
