#include "prime_and_probe_packet_loss_cp4.hpp"

#include "packet_loss.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_packet_loss_4(uint64_t packets, std::ofstream &csv_file) {
    packet_loss_to_csv_rec_data_length<PrimeAndProbe, 4, MAX_BITS / 4>(packets, csv_file);
}
#endif
