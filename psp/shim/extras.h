/* extras.h - stand-in for the Metrowerks MSL header that the DWC headers include.
   Written from scratch for this project; grows as needed. */
#ifndef PSP_SHIM_EXTRAS_H
#define PSP_SHIM_EXTRAS_H
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/types.h>
#ifndef stricmp
#define stricmp strcasecmp
#endif
#ifndef strnicmp
#define strnicmp strncasecmp
#endif
#endif
