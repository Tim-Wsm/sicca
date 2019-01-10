#pragma once

#include "flush_and_reload_speed_def.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
#include<fstream>

void flush_and_reload_speed_4(uint64_t speed,std::ofstream &csv_file);
#endif
