#include "prime_and_probe_packet_loss_cp3.hpp"

#include "packet_loss.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_packet_loss_3(uint64_t packets, std::ofstream &csv_file) {
    packet_loss_to_csv_rec_data_length<PrimeAndProbe, 3, MAX_BITS / 3>(packets, csv_file);
}
#endif
