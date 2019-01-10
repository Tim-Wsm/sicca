#include "prime_and_probe_speed_cp4.hpp"

#include "speed.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_speed_4(uint64_t size, std::ofstream &csv_file) {
    speed_to_csv_rec_data_length<PrimeAndProbe, 4, MAX_BITS / 4, 3>(size, csv_file);
}
#endif
