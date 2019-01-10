#include "prime_and_probe_packet_loss_cp1.hpp"

#include "packet_loss.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK
void prime_and_probe_packet_loss_1(uint64_t packets, std::ofstream &csv_file) {
    packet_loss_to_csv_rec_data_length<PrimeAndProbe, 1, MAX_BITS / 1>(packets, csv_file);
}
#endif
