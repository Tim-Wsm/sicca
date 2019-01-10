#include "flush_and_flush_speed_cp3.hpp"

#include "speed.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
void flush_and_flush_speed_3(uint64_t size, std::ofstream &csv_file) {
    // speed_to_csv_rec_data_length<FlushAndFlush, 3, MAX_BITS / 3, 3>(size, csv_file);
    speed_to_csv_rec_data_length<FlushAndFlush, 3, MAX_BITS / 3, 4>(size, csv_file);
}
#endif
