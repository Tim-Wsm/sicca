#include "flush_and_flush_packet_loss_main.hpp"
#include "flush_and_reload_packet_loss_main.hpp"
#include "prime_and_probe_packet_loss_main.hpp"

#include "flush_and_flush_speed_main.hpp"
#include "flush_and_reload_speed_main.hpp"
#include "prime_and_probe_speed_main.hpp"

#include "packet_loss.hpp"
#include "speed.hpp"
#include "timings.hpp"

#include "flush_and_flush.hpp"
#include "flush_and_reload.hpp"
#include "physical_layer.hpp"
#include "prime_and_probe.hpp"

#include "send_recv_difference.hpp"

int main() {
    std::cout << "core count " << physical_core_count() << std::endl;
    print_cache_info();

    // std::cerr << "p&p:" << get_difference<PrimeAndProbe, 64, 3>() << std::endl;
    // std::cerr << "p&p:" << get_difference<PrimeAndProbe, 256, 3>() << std::endl;
    // std::cerr << "f&r:" << get_difference<FlushAndReload, 32, 3>() << std::endl;
    // std::cerr << "f&r:" << get_difference<FlushAndReload, 256, 3>() << std::endl;

    get_static_factory<PrimeAndProbe>().reserve<1100>();
    get_static_factory<PrimeAndProbe>().reset();

    prime_and_probe_speed_main(1 << 10);
    prime_and_probe_packet_loss_main(1 << 7);

    flush_and_flush_packet_loss_main(1 << 5);
    flush_and_flush_speed_main(1 << 9);

    flush_and_reload_speed_main(1 << 14);
    flush_and_reload_packet_loss_main(1 << 9);

    // rec_timings_to_csv<FlushAndReload, 4096>(1000, 6);
    // rec_timings_to_csv<FlushAndFlush, 4096> (1000, 6);

    // rec_timings_to_csv<FlushAndReload, 4096>(10000, 4);
    // rec_timings_to_csv<FlushAndFlush, 4096> (10000, 4);
    // rec_timings_to_csv<PrimeAndProbe, 512> (100, 4);

    // timings_to_csv<FlushAndReload, 1024>(10000, 1);
    // timings_to_csv<FlushAndFlush, 1024>(1, 1);
    // timings_to_csv<PrimeAndProbe, 64>(1000, 2);

    // std::ofstream out("/dev/null");
    // speed_to_csv<FlushAndReload, 2, 200, 3>(1<<21, out);
    // packet_loss_to_csv<FlushAndReload, 1, 419>(1 << 10, out);
    // packet_loss_to_csv<FlushAndReload, 1, 32>(1 << 10, out);
    // packet_loss_to_csv<FlushAndReload, 1, 419>(1 << 12, out);
    // packet_loss_to_csv<FlushAndFlush, 1, 16>(1<<10, out);
    // speed_to_csv<FlushAndFlush, 1, 16, 3>(amount, out);
    // speed_to_csv<TestBit, 4, 4, 3>(amount);

    // packet_loss_to_csv_rec<FlushAndReload, 2, 64>(amount);
    // speed_to_csv_rec<PrimeAndProbe, 1, 20, 3>(amount);
    // speed_to_csv_rec<FlushAndReload, 1, 100, 3>(amount);
    // speed_to_csv_rec<FlushAndFlush, 2, 47, 3>(amount);

    // packet_loss_to_csv_rec<PrimeAndProbe, 2, 47>(amount);
    // packet_loss_to_csv_rec<FlushAndFlush, 2, 47>(amount);

    // speed_to_csv_rec<FlushAndReload, 1, 8, 3>(amount);
    // speed_to_csv_rec<FlushAndFlush, 1, 8, 3>(amount);
    // speed_to_csv_rec<PrimeAndProbe, 1, 8, 3>(amount);

    // auto packages = 1 << 10;
    // packet_loss_to_csv_rec<FlushAndReload, 1, 8>(packages);
    // packet_loss_to_csv_rec<FlushAndFlush, 1, 8>(packages);
    // packet_loss_to_csv_rec<PrimeAndProbe, 1, 8>(packages);
}
