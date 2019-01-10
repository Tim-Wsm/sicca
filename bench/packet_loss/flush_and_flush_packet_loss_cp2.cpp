#include "flush_and_flush_packet_loss_cp2.hpp"

#include "packet_loss.hpp"

#ifdef FLUSH_AND_FLUSH_BENCHMARK
void flush_and_flush_packet_loss_2(uint64_t packets, std::ofstream &csv_file) {
    packet_loss_to_csv_rec_data_length<FlushAndFlush, 2, MAX_BITS / 2>(packets, csv_file);
}
#endif
