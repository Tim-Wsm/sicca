#pragma once

#include"flush_and_reload_packet_loss_def.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
#include<fstream>

void flush_and_reload_packet_loss_1(uint64_t packets ,std::ofstream &csv_file);
#endif
