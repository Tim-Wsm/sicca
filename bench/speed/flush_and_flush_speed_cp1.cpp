#include "flush_and_flush_speed_cp1.hpp"

#include "speed.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
void flush_and_flush_speed_1(uint64_t size, std::ofstream &csv_file) {
    // speed_to_csv_rec_data_length<FlushAndFlush, 1, MAX_BITS / 1, 3>(size, csv_file);
    speed_to_csv_rec_data_length<FlushAndFlush, 1, MAX_BITS / 1, 4>(size, csv_file);
}
#endif
