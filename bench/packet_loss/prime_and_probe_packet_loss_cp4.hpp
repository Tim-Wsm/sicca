#pragma once

#include "prime_and_probe_packet_loss_def.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
#include<fstream>
void prime_and_probe_packet_loss_4(uint64_t packets ,std::ofstream &csv_file);
#endif
