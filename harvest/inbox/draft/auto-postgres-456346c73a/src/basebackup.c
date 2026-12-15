// AUTO-DRAFT from postgres/postgres PR #3b4301fce33ff8813f1c202a83f1609fc312d3c8
 * NB: The buffer size is required to be a multiple of the system block
 * size, so use that value instead if it's bigger than our preference.
 */
#define SINK_BUFFER_LENGTH			Max(32768, BLCKSZ)

typedef struct
{
