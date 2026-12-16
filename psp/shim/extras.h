/* extras.h - placeholder for the CodeWarrior MSL header that the DWC headers include.
   Grows as needed; for now just the usual non-ISO string helpers. */
#ifndef PSP_SHIM_EXTRAS_H
#define PSP_SHIM_EXTRAS_H
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#ifndef stricmp
#define stricmp strcasecmp
#endif
#ifndef strnicmp
#define strnicmp strncasecmp
#endif
#endif
