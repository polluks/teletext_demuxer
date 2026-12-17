#define CLASSNAME "teletext.decoder"
#define VERSION 1
#define REVISION 1
#define DATE "17.12.2026"
#define VERS CLASSNAME " 1.1"
#define VSTRING VERS " (" DATE ") \xA9 2026 Stefan A. Haubenthal\r\n"
#define VERSTAG "\0$VER: " VSTRING/* recognition code for Teletext decoder frames */

#define SYSTEM_PRIVATE

#include <proto/intuition.h>
#include <proto/multimedia.h>
#include <clib/alib_protos.h>
