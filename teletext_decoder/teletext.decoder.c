#define __NOLIBBASE__
#define SYSTEM_PRIVATE

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/multimedia.h>
#include <proto/query.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <clib/alib_protos.h>
#include <clib/debug_protos.h>
#include <classes/multimedia/multimedia.h>

#define SUPERCLASS "multimedia.class"

#include "class_version.h"
#include "../teletext_demuxer/teletext.demuxer.h"

struct Library *SysBase, *IntuitionBase, *UtilityBase, *MultimediaBase;

struct ClassBase
{
	struct Library          LibNode;
	Class                  *LibClass;
	APTR                    Seglist;
	struct SignalSemaphore  BaseLock;
	BOOL                    InitFlag;
	const struct TagItem   *Attributes;
};

ULONG InputFormats[] = {MMF_STREAM, 0};
ULONG OutputFormats[] = {MMFC_VIDEO_ARGB32, 0};

/* ---- teletext frame parser ---- */

BOOL parse_teletext_frames(struct ObjData *d)
{
	struct TeletextInfo *info = &d->info;

	info->frames = NULL;
	info->frame_count = 0;

	if (d->raw_len == 0 || (d->raw_len % TELETEXT_FRAME_SIZE) != 0)
		return FALSE;

	if (d->raw_len / TELETEXT_FRAME_SIZE > TELETEXT_MAX_FRAMES)
		return FALSE;

	info->frames = d->raw_data;
	info->frame_count = d->raw_len / TELETEXT_FRAME_SIZE;
	return TRUE;
}

ULONG teletext_frame_count(const struct ObjData *d)
{
	if (!d->info.frames)
		return 0;
	return d->info.frame_count;
}

/* One output byte of the ARGB32 video stream. Frames are 960 cells
 * (40x24); each cell becomes one pixel: A=255, R=G=B=cell value. */
static UBYTE teletext_video_byte(const struct ObjData *d, ULONG out_off)
{
	ULONG frame_bytes = TELETEXT_FRAME_SIZE * 4;
	ULONG frame = out_off / frame_bytes;
	ULONG cell = frame * TELETEXT_FRAME_SIZE + ((out_off % frame_bytes) / 4);
	UBYTE v = d->info.frames[cell];

	if ((out_off % 4) == 0) return 255;
	return v;
}

/* ---- Reggae interface ---- */

inline ULONG xget(Object *obj, ULONG attr)
{
	ULONG val;
	DoMethod(obj, OM_GET, attr, (ULONG)&val);
	return val;
}

#define OBJNAME(obj) xget(obj, MMA_ObjectName)
#define GET_DATA struct ObjData *d = (struct ObjData*)INST_DATA(cl, obj)

struct Library *LibInit(struct Library *unused, APTR seglist, struct Library *sysb);
struct ClassBase *lib_init(struct ClassBase *cb, APTR seglist, struct Library *SysBase);
APTR lib_expunge(struct ClassBase *cb);
struct Library *LibOpen(void);
ULONG LibClose(void);
APTR LibExpunge(void);
ULONG LibReserved(void);
Class *GetClass(void);
LONG ClassDispatcher(void);
LONG dummy_function(void);
Class *init_class(struct ClassBase *cb);
BOOL InitResources(struct ClassBase *cb);
void FreeResources(struct ClassBase *cb);
LONG New(Class *cl, Object *obj, struct opSet *msg);
LONG Dispose(Class *cl, Object *obj, Msg msg);
LONG Set(Class *cl, Object *obj, struct opSet *msg);
LONG Get(Class *cl, Object *obj, struct opGet *msg);
LONG Pull(Class *cl, Object *obj, struct mmopData *msg);
BOOL GetHeader(Class *cl, Object *obj);
BOOL InitRenderer(Class *cl, Object *obj);

LONG dummy_function(void)
{
	return -1;
}

const char LibName[] = CLASSNAME;
char VTag[] = VERSTAG;

static const struct TagItem RTags[] =
{
	{QUERYINFOATTR_NAME, (ULONG)LibName},
	{QUERYINFOATTR_IDSTRING, (ULONG)&VTag[1]},
	{QUERYINFOATTR_DESCRIPTION, (ULONG)"Teletext frame decoder"},
	{QUERYINFOATTR_COPYRIGHT, (ULONG)"\xA9 2026 Stefan Haubenthal"},
	{QUERYINFOATTR_AUTHOR, (ULONG)"Stefan A. Haubenthal"},
	{QUERYINFOATTR_DATE, (ULONG)DATE},
	{QUERYINFOATTR_VERSION, VERSION},
	{QUERYINFOATTR_REVISION, REVISION},
	{QUERYINFOATTR_SUBTYPE, QUERYSUBTYPE_LIBRARY},
	{QUERYINFOATTR_CLASS, QUERYCLASS_MULTIMEDIA},
	{QUERYINFOATTR_SUBCLASS, QUERYSUBCLASS_MULTIMEDIA_DEMUXER},
	{MMA_MediaType, MMT_PICTURE},
	{MMA_SupportedFormats, (ULONG)InputFormats},
	{TAG_END, 0}
};

struct Resident ROMTag =
{
	RTC_MATCHWORD,
	&ROMTag,
	&ROMTag + 1,
	RTF_EXTENDED | RTF_PPC,
	VERSION,
	NT_LIBRARY,
	0,
	(STRPTR)LibName,
	VSTRING,
	(APTR)LibInit,
	REVISION,
	(struct TagItem *)RTags
};

APTR JumpTable[] =
{
	(APTR)FUNCARRAY_32BIT_NATIVE,
	(APTR)LibOpen,
	(APTR)LibClose,
	(APTR)LibExpunge,
	(APTR)LibReserved,
	(APTR)GetClass,
	(APTR)0xFFFFFFFF
};

static const struct EmulLibEntry ClassDispatcher_gate =
{
	TRAP_LIB,
	0,
	(void(*)(void))ClassDispatcher
};

Class *init_class(struct ClassBase *cb)
{
	Class *cl = NULL;

	if ((cl = MakeClass(LibName, SUPERCLASS, NULL, sizeof(struct ObjData), 0L)))
	{
		cl->cl_Dispatcher.h_Entry = (HOOKFUNC)&ClassDispatcher_gate;
		cl->cl_UserData = (ULONG)cb;
		AddClass(cl);
	}
	cb->LibClass = cl;

	return cl;
}

BOOL InitResources(struct ClassBase *cb)
{
	if (!(IntuitionBase = OpenLibrary("intuition.library", 50))) return FALSE;
	if (!(UtilityBase = OpenLibrary("utility.library", 50))) return FALSE;
	if (!(MultimediaBase = OpenLibrary("Multimedia/multimedia.class", 50))) return FALSE;
	if (!(init_class(cb))) return FALSE;
	return TRUE;
}

void FreeResources(struct ClassBase *cb)
{
	cb = cb;

	if (MultimediaBase) CloseLibrary(MultimediaBase);
	if (UtilityBase) CloseLibrary(UtilityBase);
	if (IntuitionBase) CloseLibrary(IntuitionBase);
}

struct ClassBase *lib_init(struct ClassBase *cb, APTR seglist, struct Library *sysbase)
{
	InitSemaphore(&cb->BaseLock);
	cb->Seglist = seglist;
	cb->Attributes = 0;
	sysbase = sysbase;
	return cb;
}

struct Library *LibInit(struct Library *unused, APTR seglist, struct Library *sysbase)
{
	unused = unused;
	SysBase = sysbase;

	return (NewCreateLibraryTags(
		LIBTAG_FUNCTIONINIT, (ULONG)JumpTable,
		LIBTAG_LIBRARYINIT,  (ULONG)lib_init,
		LIBTAG_MACHINE,      MACHINE_PPC,
		LIBTAG_BASESIZE,     sizeof(struct ClassBase),
		LIBTAG_SEGLIST,      (ULONG)seglist,
		LIBTAG_TYPE,         NT_LIBRARY,
		LIBTAG_NAME,         (ULONG)ROMTag.rt_Name,
		LIBTAG_IDSTRING,     (ULONG)ROMTag.rt_IdString,
		LIBTAG_FLAGS,        LIBF_CHANGED | LIBF_SUMUSED,
		LIBTAG_VERSION,      VERSION,
		LIBTAG_REVISION,     REVISION,
		LIBTAG_PUBLIC,       TRUE,
	TAG_END));
}

struct Library *LibOpen(void)
{
	struct ClassBase *cb = (struct ClassBase*)REG_A6;
	struct Library *lib = (struct Library*)cb;

	ObtainSemaphore(&cb->BaseLock);

	if (!cb->InitFlag)
	{
		if (InitResources(cb)) cb->InitFlag = TRUE;
		else
		{
			FreeResources(cb);
			lib = NULL;
		}
	}

	if (lib)
	{
		cb->LibNode.lib_Flags &= ~LIBF_DELEXP;
		cb->LibNode.lib_OpenCnt++;
	}

	ReleaseSemaphore(&cb->BaseLock);
	return lib;
}

ULONG LibClose(void)
{
	struct ClassBase *cb = (struct ClassBase*)REG_A6;
	ULONG ret = 0;

	ObtainSemaphore(&cb->BaseLock);
	if (--cb->LibNode.lib_OpenCnt == 0)
	{
		if (cb->LibNode.lib_Flags & LIBF_DELEXP) ret = (ULONG)lib_expunge(cb);
	}
	ReleaseSemaphore(&cb->BaseLock);

	return ret;
}

APTR LibExpunge(void)
{
	struct ClassBase *cb = (struct ClassBase*)REG_A6;

	return(lib_expunge(cb));
}

APTR lib_expunge(struct ClassBase *cb)
{
	APTR seglist = NULL;

	ObtainSemaphore(&cb->BaseLock);

	if (cb->LibNode.lib_OpenCnt == 0)
	{
		if (!cb->LibClass || FreeClass(cb->LibClass))
		{
			cb->LibClass = NULL;
			Forbid();
			Remove((struct Node*)cb);
			Permit();
			FreeResources(cb);
			seglist = cb->Seglist;
			FreeMem((UBYTE*)cb - cb->LibNode.lib_NegSize, cb->LibNode.lib_NegSize + cb->LibNode.lib_PosSize);
			cb = NULL;
		}
		if (cb && cb->LibClass) AddClass(cb->LibClass);
	}
	else cb->LibNode.lib_Flags |= LIBF_DELEXP;

	if (cb) ReleaseSemaphore(&cb->BaseLock);
	return seglist;
}

ULONG LibReserved(void)
{
	return 0;
}

Class *GetClass(VOID)
{
	struct ClassBase *cb = (struct ClassBase*)REG_A6;

	return cb->LibClass;
}

BOOL GetHeader(Class *cl, Object *obj)
{
	GET_DATA;
	BOOL result = FALSE;
	UBYTE hdr[8];

	if (DoMethod(obj, MMM_Pull, 0, (ULONG)&hdr, 8) == 8)
	{
		UQUAD zero = 0;
		ULONG stream_len;
		ULONG total = 0;

		DoMethod(obj, MMM_Seek, 0, MMM_SEEK_BYTES, &zero);

		stream_len = MediaGetPortFwd(obj, 0, MMA_StreamLength);
		if (stream_len == 0 || stream_len % TELETEXT_FRAME_SIZE != 0 ||
		    stream_len > 2 * 1024 * 1024) {
			MLOG(LOG_ERRORS, "Invalid teletext frame data.");
			return FALSE;
		}

		d->raw_data = (UBYTE *)AllocVec(stream_len, MEMF_ANY);
		if (!d->raw_data) {
			MLOG(LOG_ERRORS, "Out of memory reading teletext frames.");
			return FALSE;
		}

		while (total < stream_len) {
			ULONG chunk = stream_len - total;
			ULONG rd;

			if (chunk > 65536) chunk = 65536;
			rd = DoMethod(obj, MMM_Pull, 0,
				(ULONG)(d->raw_data + total), chunk);
			if (rd == 0) break;
			total += rd;
		}
		d->raw_len = total;

		MLOGV(LOG_INFO, "Read %lu bytes of teletext frame data.", (unsigned long)d->raw_len);

		result = TRUE;
	}
	else
	{
		seterr(MMERR_END_OF_DATA);
		MLOG(LOG_ERRORS, "Unexpected end of data.");
	}

	return result;
}

BOOL InitRenderer(Class *cl, Object *obj)
{
	GET_DATA;

	if (!d->raw_data || d->raw_len == 0)
		return FALSE;

	memset(&d->info, 0, sizeof(struct TeletextInfo));

	if (!parse_teletext_frames(d)) {
		MLOG(LOG_ERRORS, "Failed to parse teletext frames.");
		return FALSE;
	}

	return TRUE;
}

LONG New(Class *cl, Object *obj, struct opSet *msg)
{
	LONG newobj = 0;

	if ((obj = (Object*)DoSuperMethodA(cl, obj, (Msg)msg)))
	{
		DoMethod(obj, MMM_LockObject);

		DoMethod(obj, MMM_AddPort, 0);
		DoMethod(obj, MMM_SetPort, 0, MMA_Port_Type, MDP_TYPE_INPUT);
		DoMethod(obj, MMM_SetPort, 0, MMA_Port_FormatsTable, (ULONG)InputFormats);
		DoMethod(obj, MMM_SetPort, 0, MMA_Port_Format, MMF_STREAM);

		DoMethod(obj, MMM_AddPort, 1);
		DoMethod(obj, MMM_SetPort, 1, MMA_Port_Type, MDP_TYPE_OUTPUT);
		DoMethod(obj, MMM_SetPort, 1, MMA_Port_FormatsTable, (ULONG)OutputFormats);
		DoMethod(obj, MMM_SetPort, 1, MMA_Port_Format, MMFC_VIDEO_ARGB32);

		newobj = (LONG)obj;

		DoMethod(obj, MMM_UnlockObject);
	}

	if (!newobj) CoerceMethod(cl, obj, OM_DISPOSE);
	else MLOGV(LOG_INFO, "Object \"%s\" created.", OBJNAME((Object*)newobj));

	return newobj;
}

LONG Dispose(Class *cl, Object *obj, Msg msg)
{
	GET_DATA;

	DoMethod(obj, MMM_LockObject);
	MLOGV(LOG_INFO, "Object \"%s\" disposed.", OBJNAME(obj));

	if (d->raw_data) {
		FreeVec(d->raw_data);
		d->raw_data = NULL;
	}

	DoMethod(obj, MMM_UnlockObject);
	return DoSuperMethodA(cl, obj, msg);
}

LONG GetPort(Class *cl, Object *obj, struct mmopGetPort *msg)
{
	switch (msg->Attribute)
	{
	case MMA_DataFormat:
		case MMA_MediaType:
		case MMA_ExtraData:
			return DoMethod(obj, OM_GET, msg->Attribute, (ULONG)msg->Storage);
	}
	return (DoSuperMethodA(cl, obj, (Msg)msg));
}

LONG Get(Class *cl, Object *obj, struct opGet *msg)
{
	GET_DATA;

	switch (msg->opg_AttrID)
	{
		case MMA_DataFormat:
			*msg->opg_Storage = (LONG)"Teletext frame decoder";
			return TRUE;

		case MMA_MediaType:
			*msg->opg_Storage = MMT_PICTURE;
			return TRUE;

		case MMA_ExtraData:
			*msg->opg_Storage = (LONG)&(d->info);
			return TRUE;

		default:
			return DoSuperMethodA(cl, obj, (Msg)msg);
	}
}

LONG Pull(Class *cl, Object *obj, struct mmopData *msg)
{
	GET_DATA;
	ULONG bytes_pulled = 0;

	MLOGV(LOG_VERBOSE, "-> Pull on port %lu of '%s', %lu bytes.",
		msg->Port, OBJNAME(obj), msg->Length);

	DoMethod(obj, MMM_LockObject);
	seterr(0);

	if (msg->Buffer && msg->Length)
	{
		switch (msg->Port)
		{
			case 0:
				bytes_pulled = DoSuperMethodA(cl, obj, (Msg)msg);
			break;

			case 1:
			{
				UBYTE *buf;
				ULONG len, pos;

				if (!d->renderer_ready)
				{
					seterr(MMERR_WRONG_DATA);
					break;
				}

				buf = (UBYTE *)msg->Buffer;
				len = msg->Length;
				pos = 0;

				while (pos < len) {
					ULONG remain = len - pos;
					ULONG copy = remain;
					ULONG frame_bytes = TELETEXT_FRAME_SIZE * 4;

					if (copy > frame_bytes) copy = frame_bytes;

					{
						ULONG i;

						for (i = 0; i < copy; i++)
							buf[pos + i] = teletext_video_byte(d, pos + i);
					}
					pos += copy;
				}

				bytes_pulled = pos;
			}
			break;

			default:
				seterr(MMERR_WRONG_ARGUMENTS);
				MLOGV(LOG_ERRORS, "'%s' has no port %lu.", OBJNAME(obj), msg->Port);
			break;
		}
	}
	else
	{
		MLOG(LOG_ERRORS, "NULL buffer or zero length.");
		seterr(MMERR_WRONG_ARGUMENTS);
	}

	DoMethod(obj, MMM_UnlockObject);

	MLOGV(LOG_VERBOSE, "<- Pull on port %lu of '%s' finished, %lu bytes delivered.",
		msg->Port, OBJNAME(obj), bytes_pulled);

	return bytes_pulled;
}

LONG Setup(Class *cl, Object *obj, struct mmopPort *msg)
{
	GET_DATA;
	LONG rv = 0;

	MLOGV(LOG_VERBOSE, "Setup for port %lu.", msg->Port);

	if (msg->Port == 0)
	{
		if (!d->have_header)
		{
			rv = GetHeader(cl, obj);
			if (rv) {
				d->have_header = TRUE;
				rv = InitRenderer(cl, obj);
				if (rv) {
					d->renderer_ready = TRUE;
				}
			}
		}
	}
	else if (msg->Port == 1)
	{
		rv = d->renderer_ready;
	}
	else
	{
		MLOGV(LOG_ERRORS, "Setup on non existing port %ld.", msg->Port);
	}

	return rv;
}

LONG ClassDispatcher(void)
{
	Class *cl = (Class*)REG_A0;
	Object *obj = (Object*)REG_A2;
	Msg msg = (Msg)REG_A1;

	switch(msg->MethodID)
	{
		case OM_NEW:                return New(cl, obj, (struct opSet*)msg);
		case OM_DISPOSE:            return Dispose(cl, obj, msg);
		case OM_GET:                return Get(cl, obj, (struct opGet*)msg);
		case MMM_Pull:              return Pull(cl, obj, (struct mmopData*)msg);
		case MMM_Setup:             return Setup(cl, obj, (struct mmopPort*)msg);
		case MMM_GetPort:           return GetPort(cl, obj, (struct mmopGetPort*)msg);
		default:                    return DoSuperMethodA(cl, obj, msg);
	}
}
