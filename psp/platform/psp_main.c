/* psp_main.c - PSP entry point and stub handlers. PSP-type context: do NOT include Nintendo headers here. */
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("POKEPLAT", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(512);
PSP_HEAP_SIZE_KB(-1024);

/* Memory the DS linker script normally provides; referenced via --defsym (see defsyms.flags). */

extern void NitroMain(void);

static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp)
{
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}

static void log_line(const char *kind, const char *name)
{
    FILE *f = fopen("ms0:/pokeplat_trap.log", "a");
    if (f) { fprintf(f, "%s %s\n", kind, name); fclose(f); }
}

#define MAX_SEEN 1024
static const char *seen[MAX_SEEN];
static int nseen;

int psp_stub_silent(const char *name)
{
    for (int i = 0; i < nseen; i++) if (seen[i] == name) return 0;
    if (nseen < MAX_SEEN) seen[nseen++] = name;
    log_line("silent", name);
    return 0;
}

void psp_stub_trap(const char *name) __attribute__((noreturn));
void psp_stub_trap(const char *name)
{
    pspDebugScreenPrintf("\n\nUNIMPLEMENTED: %s\n", name);
    log_line("TRAP", name);
    for (;;) sceKernelDelayThread(1000000);
}

void psp_fatal(const char *msg) __attribute__((noreturn));
void psp_fatal(const char *msg)
{
    pspDebugScreenPrintf("\n\nFATAL: %s\n", msg);
    log_line("FATAL", msg);
    for (;;) sceKernelDelayThread(1000000);
}

int main(int argc, char **argv)
{
    int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
    scePowerSetClockFrequency(333, 333, 166);
    { FILE *lf = fopen("ms0:/pokeplat_trap.log", "w"); if (lf) fclose(lf); }   /* fresh log each run */
    pspDebugScreenInit();
    pspDebugScreenPrintf("pokeplatinum PSP port - entering NitroMain\n");
    NitroMain();
    pspDebugScreenPrintf("NitroMain returned\n");
    sceKernelSleepThread();
    return 0;
}
