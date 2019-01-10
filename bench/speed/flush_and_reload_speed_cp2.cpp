#include "flush_and_reload_speed_cp2.hpp"

#include "speed.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
void flush_and_reload_speed_2(uint64_t size, std::ofstream &csv_file) {
    speed_to_csv_rec_data_length<FlushAndReload, 2, MAX_BITS / 2, 3>(size, csv_file);
}
#endif
