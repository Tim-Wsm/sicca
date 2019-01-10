#pragma once

#include "prime_and_probe_speed_def.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
#include<fstream>
void prime_and_probe_speed_4(uint64_t size,std::ofstream &csv_file);
#endif
