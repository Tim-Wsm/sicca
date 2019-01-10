#include "prime_and_probe_packet_loss_main.hpp"

#include "prime_and_probe_packet_loss_cp1.hpp"
#include "prime_and_probe_packet_loss_cp2.hpp"
#include "prime_and_probe_packet_loss_cp3.hpp"
#include "prime_and_probe_packet_loss_cp4.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK

void prime_and_probe_packet_loss_main(uint64_t packets) {

    std::ofstream csv_file("prime_and_probe_packet_loss.csv");

    csv_file << std::fixed;
    csv_file << "channel,data,seq,accuracy,bitflips,sync_errors,dropped,speed"
             << std::endl;

    prime_and_probe_packet_loss_1(packets, csv_file);
    prime_and_probe_packet_loss_2(packets, csv_file);
    prime_and_probe_packet_loss_3(packets, csv_file);
    prime_and_probe_packet_loss_4(packets, csv_file);
}
#else
void prime_and_probe_packet_loss_main(uint64_t /*packets*/) {}
#endif
