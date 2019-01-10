#pragma once

#include <cstdint>
#include "packet_loss_def.hpp"

#ifdef I3_5005U
// const uint64_t MAX_BITS = 256;
const uint64_t MAX_BITS = 128;
#elif defined I5_6500
// const uint64_t MAX_BITS = 2048;
const uint64_t MAX_BITS = 256;
#elif defined E3_1231_V3
// const uint64_t MAX_BITS = 1024;
const uint64_t MAX_BITS = 512;
#else
#warning "no MAX_BITS for prime and probe available: using fallback"
const uint64_t MAX_BITS = 256;
#endif
