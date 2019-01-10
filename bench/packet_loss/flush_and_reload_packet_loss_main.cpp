#include "flush_and_reload_packet_loss_main.hpp"

#include "flush_and_reload_packet_loss_cp1.hpp"
#include "flush_and_reload_packet_loss_cp2.hpp"
#include "flush_and_reload_packet_loss_cp3.hpp"
#include "flush_and_reload_packet_loss_cp4.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
void flush_and_reload_packet_loss_main(uint64_t packets) {

    std::ofstream csv_file("flush_and_reload_packet_loss.csv");

    csv_file << std::fixed;
    csv_file << "channel,data,seq,accuracy,bitflips,sync_errors,dropped,speed"
             << std::endl;

    flush_and_reload_packet_loss_1(packets, csv_file);
    flush_and_reload_packet_loss_2(packets, csv_file);
    flush_and_reload_packet_loss_3(packets, csv_file);
    flush_and_reload_packet_loss_4(packets, csv_file);
}
#else
void flush_and_reload_packet_loss_main(uint64_t /*packets*/) {}
#endif
