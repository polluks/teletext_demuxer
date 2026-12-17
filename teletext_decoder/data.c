/* recognition code for Teletext decoder objects */

#define SYSTEM_PRIVATE

#include <proto/intuition.h>
#include <proto/multimedia.h>
#include <clib/alib_protos.h>

#include "class_version.h"

const struct TagItem ClassTags[] = {
	{MMA_MediaType, MMT_PICTURE},
	{MMA_ClassType, MMCLASS_DEMUXER | MMCLASS_DECODER},
	{TAG_END, 0}
};


const struct TagItem* ClassAttributes(void)
{
	return ClassTags;
}
