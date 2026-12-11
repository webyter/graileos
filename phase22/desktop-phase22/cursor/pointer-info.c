/* Read-only XInput2 inspection. This program never requests input events. */
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/extensions/XInput2.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static void safe_name(const char *name) {
    for (; *name; ++name) {
        unsigned char c=(unsigned char)*name;
        putchar(c >=32 && c <127 ? c : '?');
    }
}
static void option(Display *display, int device, const char *name, int floating) {
    Atom expected=floating ? XInternAtom(display,"FLOAT",True) : XA_INTEGER;
    Atom prop=XInternAtom(display,name,True), actual=None;
    if (prop==None || expected==None) return;
    int format=0;
    unsigned long count=0, remaining=0;
    unsigned char *raw=NULL;
    int rc=XIGetProperty(display,device,prop,0,8,False,expected,&actual,&format,&count,&remaining,&raw);
    if (rc==Success && actual==expected && !remaining && count && raw &&
        ((floating && format==32 && count==1) || (!floating && format==8 && count<=4))) {
        if (floating) {
            float speed;
            memcpy(&speed,raw,sizeof speed);
            if (isfinite(speed)) printf("  %s=%.3f\n",name,(double)speed);
        } else {
            printf("  %s=",name);
            for (unsigned long i=0;i<count;i++) printf("%s%u",i?",":"",(unsigned)raw[i]);
            putchar('\n');
        }
    }
    if (raw) XFree(raw);
}
int main(int argc, char **argv) {
    if (argc!=1) { fprintf(stderr,"Usage: %s\n",argv[0]);return 2; }
    Display *display=XOpenDisplay(NULL);
    if (!display) { fputs("X11 pointer inspection unavailable: no accessible X display.\n",stderr);return 1; }
    int opcode,event,error,major=2,minor=2;
    if (!XQueryExtension(display,"XInputExtension",&opcode,&event,&error) ||
        XIQueryVersion(display,&major,&minor)!=Success || major<2) {
        fputs("X11 pointer inspection unavailable: XInput2 unsupported.\n",stderr);
        XCloseDisplay(display);return 1;
    }
    int count=0,pointers=0;
    XIDeviceInfo *devices=XIQueryDevice(display,XIAllDevices,&count);
    if (!devices) { fputs("Unable to query XInput2 devices.\n",stderr);XCloseDisplay(display);return 1; }
    printf("Backend: X11 / XInput %d.%d\n",major,minor);
    for (int i=0;i<count;i++) {
        XIDeviceInfo *device=&devices[i];
        int buttons=0,axes=0,scroll=0;
        for (int j=0;j<device->num_classes;j++) {
            const XIAnyClassInfo *class=device->classes[j];
            if(class->type==XIButtonClass) buttons=((const XIButtonClassInfo*)class)->num_buttons;
            if(class->type==XIValuatorClass) axes++;
            if(class->type==XIScrollClass) scroll++;
        }
        if (device->use!=XIMasterPointer && device->use!=XISlavePointer &&
            !(device->use==XIFloatingSlave && (buttons || axes))) continue;
        pointers++;
        const char *kind=device->use==XIMasterPointer ? "logical" :
                         !strncmp(device->name,"Virtual core XTEST ",19) ? "XTEST virtual" :
                         "server-reported";
        printf("id=%d kind=%s enabled=%s buttons=%d axes=%d scroll_axes=%d name=",device->deviceid,kind,
            device->enabled?"yes":"no",buttons,axes,scroll);
        safe_name(device->name);putchar('\n');
        if (device->use==XIMasterPointer) continue;
        option(display,device->deviceid,"libinput Accel Speed",1);
        option(display,device->deviceid,"libinput Accel Profile Enabled",0);
        option(display,device->deviceid,"libinput Left Handed Enabled",0);
        option(display,device->deviceid,"libinput Natural Scrolling Enabled",0);
    }
    printf("Pointers reported: %d. Settings shown only when the X11 driver exposes them.\n",pointers);
    XIFreeDeviceInfo(devices);XCloseDisplay(display);return 0;
}
