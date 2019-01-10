#include "prime_and_probe_speed_cp3.hpp"

#include "speed.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_speed_3(uint64_t size, std::ofstream &csv_file) {
    speed_to_csv_rec_data_length<PrimeAndProbe, 3, MAX_BITS / 3, 3>(size, csv_file);
}
#endif
