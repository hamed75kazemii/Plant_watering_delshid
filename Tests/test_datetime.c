#include <assert.h>
#include <stdio.h>

#include "lib/datetime.h"

static datetime_t make(uint16_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s)
{
    datetime_t dt = { y, mo, d, h, mi, s, WEEKDAY_SUNDAY };
    dt.weekday = datetime_weekday_of(y, mo, d);
    return dt;
}

int main(void)
{
    datetime_t dt;
    datetime_t back;

    /* Known weekdays. */
    assert(datetime_weekday_of(2000, 1, 1) == WEEKDAY_SATURDAY);
    assert(datetime_weekday_of(2024, 2, 29) == WEEKDAY_THURSDAY);
    assert(datetime_weekday_of(2026, 11, 29) == WEEKDAY_SUNDAY);
    assert(datetime_weekday_of(2099, 12, 31) == WEEKDAY_THURSDAY);

    assert(datetime_days_in_month(2024, 2) == 29U);
    assert(datetime_days_in_month(2026, 2) == 28U);
    assert(datetime_days_in_month(2026, 13) == 0U);

    dt = make(2026, 11, 29, 10, 19, 0);
    assert(datetime_is_valid(&dt));
    dt.day = 31;
    assert(!datetime_is_valid(&dt));
    dt = make(2026, 2, 29, 0, 0, 0);
    assert(!datetime_is_valid(&dt));
    dt = make(2026, 1, 1, 24, 0, 0);
    assert(!datetime_is_valid(&dt));
    dt = make(1999, 1, 1, 0, 0, 0);
    assert(!datetime_is_valid(&dt));
    assert(!datetime_is_valid(NULL));

    /* Seconds conversion: fixed points and a round trip over every day. */
    dt = make(2000, 1, 1, 0, 0, 0);
    assert(datetime_to_seconds(&dt) == 0U);
    dt = make(2000, 3, 1, 0, 0, 1);
    assert(datetime_to_seconds(&dt) == (60U * 86400U) + 1U);
    for (uint32_t day = 0U; day < 36525U; day += 1U)
    {
        const uint32_t seconds = (day * 86400U) + ((day * 7919U) % 86400U);
        assert(datetime_from_seconds(seconds, &back));
        assert(datetime_is_valid(&back));
        assert(datetime_to_seconds(&back) == seconds);
        assert(back.weekday == datetime_weekday_of(back.year, back.month, back.day));
    }
    assert(!datetime_from_seconds(UINT32_MAX, &back)); /* beyond 2099 */

    /* Adding seconds across a year boundary. */
    dt = make(2026, 12, 31, 23, 59, 55);
    assert(datetime_from_seconds(datetime_to_seconds(&dt) + 10U, &back));
    assert((back.year == 2027U) && (back.month == 1U) && (back.day == 1U) &&
           (back.hour == 0U) && (back.minute == 0U) && (back.second == 5U));

    dt = make(2026, 11, 30, 1, 2, 3); /* Monday */
    assert(datetime_second_of_week(&dt) == (1U * 86400U) + 3723U);

    /* Compiler __DATE__ / __TIME__ formats. */
    assert(datetime_parse_build_strings("Nov 29 2026", "10:19:05", &dt));
    assert((dt.year == 2026U) && (dt.month == 11U) && (dt.day == 29U) &&
           (dt.hour == 10U) && (dt.minute == 19U) && (dt.second == 5U) &&
           (dt.weekday == WEEKDAY_SUNDAY));
    assert(datetime_parse_build_strings("Jan  5 2027", "00:00:00", &dt));
    assert((dt.month == 1U) && (dt.day == 5U));
    assert(!datetime_parse_build_strings("Foo 29 2026", "10:19:05", &dt));
    assert(!datetime_parse_build_strings("Nov 31 2026", "10:19:05", &dt));
    assert(!datetime_parse_build_strings("Nov 29 2026", "25:19:05", &dt));
    assert(!datetime_parse_build_strings("Nov 29 26", "10:19:05", &dt));
    assert(!datetime_parse_build_strings(NULL, "10:19:05", &dt));
    /* The strings of this very compilation must parse. */
    assert(datetime_parse_build_strings(__DATE__, __TIME__, &dt));

    puts("Date/time tests passed");
    return 0;
}
