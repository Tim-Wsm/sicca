#pragma once

#include"flush_and_reload_speed_def.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
#include<fstream>

void flush_and_reload_speed_3(uint64_t size,std::ofstream &csv_file);
#endif
