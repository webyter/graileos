/* GraileApp inspection. No subprocesses, loader invocation, ZIP extraction or networking. */
#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "x86-64 little-endian GraileOS");
static bool readat(int fd, void *buf, size_t count, uint64_t off, uint64_t size){
    if(off > size || count > size-off) return false;
    size_t done=0;
    while(done<count){
        ssize_t n=pread(fd,(char*)buf+done,count-done,(off_t)(off+done));
        if(n<0 && errno==EINTR) continue;
        if(n<=0) return false;
        done+=(size_t)n;
    }
    return true;
}
static bool suffix(const char *path,const char *ending){
    size_t a=strlen(path), b=strlen(ending);
    return a>=b && !strcasecmp(path+a-b,ending);
}
static void report(const char *format,const char *abi,const char *assessment,const char *detail){
    printf("Format: %s\nABI: %s\nStatus: %s\n%s\nNo code was executed or extracted.\n",
           format,abi,assessment,detail);
}
static int elf(int fd,uint64_t bytes,const unsigned char *data){
    Elf64_Ehdr h;
    const unsigned ai=(data[8]=='A' && data[9]=='I' && (data[10]==1 || data[10]==2)) ? data[10]:0;
    const char *kind=ai==1?"AppImage type 1 marker":ai==2?"AppImage type 2 marker":"Linux ELF";
    if(data[EI_CLASS]!=ELFCLASS64 || data[EI_DATA]!=ELFDATA2LSB){
        report(kind,"not little-endian ELF64","Not qualified","This Tide build targets x86-64.");
        return 3;
    }
    if(!readat(fd,&h,sizeof(h),0,bytes) || h.e_ident[EI_VERSION]!=EV_CURRENT ||
       h.e_version!=EV_CURRENT || h.e_ehsize!=sizeof(h)) return 2;
    if(h.e_machine!=EM_X86_64){
        report(kind,"not x86-64","Not qualified","An architecture-compatible runtime is not established.");
        return 3;
    }
    if((h.e_type!=ET_EXEC && h.e_type!=ET_DYN) || !h.e_phnum || h.e_phnum>4096 ||
       h.e_phentsize!=sizeof(Elf64_Phdr) || h.e_phoff<sizeof(h) || h.e_phoff>bytes ||
       (uint64_t)h.e_phnum*sizeof(Elf64_Phdr)>bytes-h.e_phoff) return 2;
    bool load=false;
    char interp[512]={0};
    for(unsigned i=0;i<h.e_phnum;i++){
        Elf64_Phdr p;
        if(!readat(fd,&p,sizeof(p),h.e_phoff+(uint64_t)i*sizeof(p),bytes)) return 2;
        if(p.p_type==PT_LOAD){
            if(p.p_filesz>p.p_memsz || p.p_offset>bytes || p.p_filesz>bytes-p.p_offset) return 2;
            load=true;
        }
        if(p.p_type!=PT_INTERP) continue;
        if(interp[0] || p.p_filesz<2 || p.p_filesz>sizeof(interp) ||
           !readat(fd,interp,p.p_filesz,p.p_offset,bytes) || interp[0]!='/' ||
           memchr(interp,0,p.p_filesz)!=interp+p.p_filesz-1) return 2;
        for(size_t j=0;j<p.p_filesz-1;j++)
            if((unsigned char)interp[j]<32 || (unsigned char)interp[j]>126) return 2;
    }
    if(!load) return 2;
    if(ai){
        report(kind,"x86-64","Runtime not qualified",
               "Only the format marker was detected. FUSE, the payload and signatures were not checked.");
        return 3;
    }
    if(!interp[0]){
        report(kind,"x86-64","Header recognized",
               "No ELF interpreter is declared; CPU features, object kind and execution are not verified.");
        return 0;
    }
    if(strcmp(interp,"/lib64/ld-linux-x86-64.so.2") && strcmp(interp,"/lib/ld-linux-x86-64.so.2")){
        report(kind,"x86-64","Other interpreter","The ELF requests an interpreter outside the Tide glibc paths.");
        return 3;
    }
    struct stat sb;
    if(stat(interp,&sb) || !S_ISREG(sb.st_mode) || access(interp,X_OK)){
        report(kind,"x86-64","Tide interpreter missing","The requested glibc loader does not resolve to an executable file.");
        return 3;
    }
    report(kind,"x86-64 glibc loader","Loader path present",
           "Shared libraries, symbol versions, sandbox permissions and behavior still need qualification.");
    return 0;
}
int main(int argc,char **argv){
    if(argc!=3 || strcmp(argv[1],"inspect")){
        fputs("Usage: graileapp inspect FILE\nExit: 0 recognized, 2 unreadable/malformed, 3 not qualified.\n",stderr);
        return 2;
    }
    struct stat s, probe;
    if(lstat(argv[2],&probe) || !S_ISREG(probe.st_mode)){
        fputs("GraileApp: choose a regular file; links and devices are not opened.\n",stderr);return 2;
    }
    int fd=open(argv[2],O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0 || fstat(fd,&s) || !S_ISREG(s.st_mode) || s.st_size<4 ||
       probe.st_dev!=s.st_dev || probe.st_ino!=s.st_ino){
        if(fd>=0)close(fd);
        fputs("GraileApp: file could not be safely inspected.\n",stderr);return 2;
    }
    uint64_t bytes=(uint64_t)s.st_size;
    unsigned char b[64]={0};
    if(!readat(fd,b,bytes<sizeof(b)?(size_t)bytes:sizeof(b),0,bytes)){close(fd);return 2;}
    int rc=3;
    if(!memcmp(b,ELFMAG,SELFMAG)){
        rc=elf(fd,bytes,b);
        if(rc==2) fputs("GraileApp: malformed or truncated ELF header.\n",stderr);
    }else if(!memcmp(b,"PK\003\004",4)){
        if(suffix(argv[2],".gpk")) report("ZIP with .gpk extension","unknown","Not verified",
                          "Obtain the repository from a trusted publisher and verify it in GrailePKG.");
        else if(suffix(argv[2],".apk")) report("ZIP with .apk extension","unknown","Not verified",
                          "Android runtime, application identity, signature and CPU ABI were not checked.");
        else report("ZIP archive","unknown","Not an executable","No application format was verified.");
    }else if(bytes>=64 && b[0]=='M' && b[1]=='Z'){
        uint32_t offset=(uint32_t)b[60]|(uint32_t)b[61]<<8|(uint32_t)b[62]<<16|(uint32_t)b[63]<<24;
        char sig[4];
        if(offset>=64 && readat(fd,sig,4,offset,bytes) && !memcmp(sig,"PE\000\000",4))
            report("Windows PE marker","unverified","Runtime not qualified","Wine is not shipped by this build.");
        else {fputs("GraileApp: missing Windows PE signature.\n",stderr);rc=2;}
    }else if(suffix(argv[2],".flatpakref"))
        report("Flatpak reference candidate","not an executable","Runtime not qualified","Repository and permission metadata have not been validated.");
    else report("Unknown","unknown","Not qualified","Unsupported or not recognized by the current inspector.");
    close(fd);
    return rc;
}
