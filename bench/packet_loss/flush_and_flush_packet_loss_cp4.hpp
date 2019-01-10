#pragma once

#include "flush_and_flush_packet_loss_def.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
#include<fstream>

void flush_and_flush_packet_loss_4(uint64_t packets,std::ofstream &csv_file);
#endif
