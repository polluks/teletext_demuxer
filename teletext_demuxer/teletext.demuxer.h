#ifndef TELETEXT_DEMUXER_H
#define TELETEXT_DEMUXER_H

/*
 * teletext.demuxer.h - public interface of the Teletext frame
 * Reggae demuxer plugin.
 *
 * Exposes the parsed frame state (struct TeletextInfo), the Reggae
 * library/class entry points, and the frame parser API for host-side
 * use.
 */

#ifndef __NOLIBBASE__
#define __NOLIBBASE__
#endif

#include <exec/types.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <utility/tagitem.h>
#include <intuition/classes.h>
#include <classes/multimedia/multimedia.h>

/* Teletext frame geometry: 24 rows of 40 cell codes, 960 bytes per
 * frame. See AGENTS.md for the frame format. */
#define TELETEXT_FRAME_SIZE  960
#define TELETEXT_FRAME_COLS   40
#define TELETEXT_FRAME_ROWS   24
#define TELETEXT_MAX_FRAMES   4096

/* Parsed teletext data (owned by the object, reachable via
 * MMA_ExtraData). */
struct TeletextInfo
{
	UBYTE *frames;      /* concatenation of all frames */
	ULONG  frame_count;
};

/* Instance data, passed via INST_DATA(cl, obj). */
struct ObjData
{
	BOOL      have_header;
	BOOL      renderer_ready;

	UBYTE    *raw_data;
	ULONG     raw_len;

	struct TeletextInfo info;
};

/* ---- parser API ---- */
BOOL parse_teletext_frames(struct ObjData *d);
ULONG teletext_frame_count(const struct ObjData *d);

/* ---- Reggae library entry points ---- */
struct Library *LibInit(struct Library *unused, APTR seglist, struct Library *sysbase);
struct Library *LibOpen(void);
ULONG LibClose(void);
APTR LibExpunge(void);
ULONG LibReserved(void);
Class *GetClass(void);
LONG ClassDispatcher(void);
LONG dummy_function(void);

extern char VTag[];
extern ULONG InputFormats[];
extern ULONG OutputFormats[];

#endif /* TELETEXT_DEMUXER_H */
