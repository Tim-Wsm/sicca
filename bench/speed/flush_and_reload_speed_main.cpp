#include "flush_and_reload_speed_main.hpp"

#include "flush_and_reload_speed_cp1.hpp"
#include "flush_and_reload_speed_cp2.hpp"
#include "flush_and_reload_speed_cp3.hpp"
#include "flush_and_reload_speed_cp4.hpp"

#ifdef FLUSH_AND_RELOAD_BENCHMARK
void flush_and_reload_speed_main(uint64_t size) {

    std::ofstream csv_file("flush_and_reload_speed.csv");

    csv_file << std::fixed;
    csv_file << "channel,data,seq,speed,accuracy" << std::endl;

    flush_and_reload_speed_1(size, csv_file);
    flush_and_reload_speed_2(size, csv_file);
    flush_and_reload_speed_3(size, csv_file);
    flush_and_reload_speed_4(size, csv_file);
}
#else
void flush_and_reload_speed_main(uint64_t /*size*/) {}
#endif
