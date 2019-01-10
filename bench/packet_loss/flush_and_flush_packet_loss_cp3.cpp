#include "flush_and_flush_packet_loss_cp3.hpp"

#include "packet_loss.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
void flush_and_flush_packete_loss_3(uint64_t packets, std::ofstream &csv_file) {
    packet_loss_to_csv_rec_data_length<FlushAndFlush, 3, MAX_BITS / 3>(packets, csv_file);
}
#endif
