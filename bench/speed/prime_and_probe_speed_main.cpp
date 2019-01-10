#include "prime_and_probe_speed_main.hpp"

#include "prime_and_probe_speed_cp1.hpp"
#include "prime_and_probe_speed_cp2.hpp"
#include "prime_and_probe_speed_cp3.hpp"
#include "prime_and_probe_speed_cp4.hpp"

#ifdef PRIME_AND_PROBE_BENCHMARK

void prime_and_probe_speed_main(uint64_t size) {

    std::ofstream csv_file("prime_and_probe_speed.csv");

    csv_file << std::fixed;
    csv_file << "channel,data,seq,speed,accuracy" << std::endl;

    prime_and_probe_speed_4(size, csv_file);
    prime_and_probe_speed_3(size, csv_file);
    prime_and_probe_speed_2(size, csv_file);
    prime_and_probe_speed_1(size, csv_file);
}
#else
void prime_and_probe_speed_main(uint64_t /*size*/) {}
#endif
