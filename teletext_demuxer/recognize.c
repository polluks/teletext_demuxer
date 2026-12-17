/* recognition code for Teletext frame objects */

#define SYSTEM_PRIVATE

#include <proto/intuition.h>
#include <proto/multimedia.h>
#include <clib/alib_protos.h>

#include "class_version.h"

#define TELETEXT_FRAME_SIZE 960


ULONG Recognize(struct DtCodeContext *dcc, ULONG recog_type);


const struct TagItem ClassTags[] = {
	{MMA_RecognizeCode, (ULONG)Recognize},
	{MMA_MediaType, MMT_PICTURE},
	{MMA_ClassType, MMCLASS_DEMUXER},
	{TAG_END, 0}
};


const struct TagItem* ClassAttributes(void)
{
	return ClassTags;
}


ULONG Recognize(struct DtCodeContext *dcc, ULONG recog_type)
{
	struct Library *IntuitionBase = dcc->dcc_IntuitionBase;
	struct Library *MultimediaBase = dcc->dcc_MultimediaBase;
	LONG probability = 0;
	ULONG teletext_sig[2];

	if (DoMethod(dcc->dcc_Source, MMM_Peek, dcc->dcc_Port, (ULONG)teletext_sig, 8) == 8)
	{
		UQUAD stream_length;

		probability += 9500;

		MLOG(LOG_INFO, "Detected teletext frame data.");

		stream_length = MediaGetPort64(dcc->dcc_Source, dcc->dcc_Port, MMA_StreamLength);

		if (stream_length > 0 && (stream_length % TELETEXT_FRAME_SIZE) == 0)
			probability += 500;
	}
	else MLOG(LOG_ERRORS, "Unexpected end of data.");

	DoMethod(dcc->dcc_Source, MMM_Restore);
	return probability;
}
