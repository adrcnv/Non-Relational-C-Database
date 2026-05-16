#ifndef SEG_BAKER_H
#define SEG_BAKER_H

#include "accumulate/term_accumulator.h"
#include "../segment/segment.h"
#include "../utils/fst.h"

// Bake accumulated data into a serialized segment buffer
buffer_std* seg_baker_bake(term_acc* acc, allocator* alloc);

#endif
