#pragma once

#include "flush_and_flush_speed_def.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
#include<fstream>

void flush_and_flush_speed_2(uint64_t size,std::ofstream &csv_file);
#endif
