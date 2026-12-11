#ifndef TMNT_CUSTOM_STAGE_H
#define TMNT_CUSTOM_STAGE_H

#include "stage_registry.h"

/* Start a custom stage. Unknown custom_ids turn the stage off. */
void custom_stage_start(uint8_t custom_id);

/* Stop the currently active custom stage. */
void custom_stage_stop(void);

/* Return the currently active custom stage definition, or NULL when off. */
const custom_stage_def *custom_stage_current(void);

#endif /* TMNT_CUSTOM_STAGE_H */
