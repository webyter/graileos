/* Read-only system health measurements. No logs, private files, secrets or privileged actions. */
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#include <unistd.h>

int main(int argc,char **argv){
    if(argc!=2 || strcmp(argv[1],"status")){
        fputs("Usage: grailedoctor status\n",stderr);return 2;
    }
    printf("GraileDoctor | Read-only system measurements\nDesktop user ID: %lu\n",(unsigned long)getuid());
    int rc=0,have_available=0;
    unsigned long long total=0,avail=0;
    char l[256];
    FILE *m=fopen("/proc/meminfo","r");
    if(m){
        while(fgets(l,sizeof(l),m)){
            unsigned long long val;
            if(sscanf(l,"MemTotal: %llu kB",&val)==1)total=val;
            if(sscanf(l,"MemAvailable: %llu kB",&val)==1){avail=val;have_available=1;}
        }
        fclose(m);
    }
    if(total && have_available && avail<=total)
        printf("RAM available: %llu of %llu MiB\n",(avail+512)/1024,(total+512)/1024);
    else {puts("RAM availability: unavailable");rc=1;}
    struct statvfs disk;
    if(statvfs("/",&disk)==0 && disk.f_frsize && disk.f_blocks){
        double f=(double)disk.f_frsize/1048576.0;
        printf("Root storage available: %.1f of %.1f MiB\n",disk.f_bavail*f,disk.f_blocks*f);
    }else {puts("Root storage availability: unavailable");rc=1;}
    struct sysinfo up;
    if(sysinfo(&up)==0) printf("Kernel uptime: %ld seconds\n",up.uptime);
    else {puts("Kernel uptime: unavailable");rc=1;}
    puts("No changes made; this report does not certify system health.");
    return rc;
}
