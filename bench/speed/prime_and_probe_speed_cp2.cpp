#include "prime_and_probe_speed_cp2.hpp"

#include "speed.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_speed_2(uint64_t size, std::ofstream &csv_file) {
    speed_to_csv_rec_data_length<PrimeAndProbe, 2, MAX_BITS / 2, 3>(size, csv_file);
}
#endif
