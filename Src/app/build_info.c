/*
 * The build systems recompile this file on every build (see CMakeLists.txt
 * and Makefile), so the timestamp is the time of the build that produced the
 * firmware image, not the time this file was last edited.
 */
#include "app/build_info.h"

static const char s_build_date[] = __DATE__;
static const char s_build_time[] = __TIME__;

bool build_info_datetime(datetime_t *out)
{
    return datetime_parse_build_strings(s_build_date, s_build_time, out);
}

uint32_t build_info_stamp(void)
{
    datetime_t built;

    return build_info_datetime(&built) ? datetime_to_seconds(&built) : 0U;
}
