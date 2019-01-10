#include <cstdint>

#include "bit.hpp"
#include "physical_layer.hpp"
#include "sys_info.hpp"

template <typename Bit_T, size_t data_length, size_t sequence_number_length>
int64_t get_difference() {
    using Packet_T = PhysicalPacket<Bit_T, data_length, sequence_number_length>;
    using Request_T = Request<Bit_T, sequence_number_length>;

    const auto repetitions = 100000;
    BitFactory<Bit_T> factory(CommunicationSide::Testing);
    Packet_T packet{factory.template generate_bits<Packet_T::size>()};
    Request_T request{factory.template generate_bits<Request_T::size>()};

    std::vector<uint8_t> buffer = gen_random_uint8_sequence(data_length * repetitions);

    uint64_t start = 0;
    auto buffer_ptr = reinterpret_cast<uintptr_t>(buffer.data());
    uintptr_t end_ptr = reinterpret_cast<uintptr_t>(buffer.data()) + buffer.size();

    uint64_t start_tsc = rdtsc();
    for (auto reps = 0; reps < repetitions; reps++) {

        uint64_t end = start + data_length;
        if (end_ptr * 8 < buffer_ptr * 8 + end) {
            end = start + (end_ptr * 8) - (buffer_ptr * 8);
        }
        packet.set(reinterpret_cast<const void *>(buffer_ptr), start, end,
                   request.current_sequence_number());
        start += data_length;

        while (8 <= start) {
            start -= 8;
            buffer_ptr++;
        }
    }
    uint64_t end_tsc = rdtsc();
    uint64_t send_time = (end_tsc - start_tsc) / repetitions;

    start_tsc = rdtsc();
    for (auto reps = 0; reps < repetitions; reps++) {
        int64_t diff = 0;
        request.ack(diff);
    }
    end_tsc = rdtsc();
    uint64_t ack_time = (end_tsc - start_tsc) / repetitions;

    start_tsc = rdtsc();
    for (auto reps = 0; reps < repetitions; reps++) {
        uint64_t seq_nr;
        packet.read(buffer.data(), 0, data_length, seq_nr);
    }
    end_tsc = rdtsc();
    uint64_t recv_time = (end_tsc - start_tsc) / repetitions;

    start_tsc = rdtsc();
    for (auto reps = 0; reps < repetitions; reps++) {
        if (request.syn(request.current_sequence_number()) != PhysicalLayerError::None)
            abort();
        request.refresh();
    }
    end_tsc = rdtsc();
    uint64_t syn_time = (end_tsc - start_tsc) / repetitions;

    start_tsc = rdtsc();
    for (auto reps = 0; reps < repetitions; reps++) {
        packet.refresh();
    }
    end_tsc = rdtsc();
    uint64_t refresh = (end_tsc - start_tsc) / repetitions;

    std::cerr << std::endl;
    std::cerr << "avg set     time " << send_time << std::endl;
    std::cerr << "avg read    time " << recv_time << std::endl;

    std::cerr << "avg ack     time " << ack_time << std::endl;
    std::cerr << "avg syn+re  time " << syn_time << std::endl;
    std::cerr << "avg refresh time " << refresh << std::endl;

    return (send_time + ack_time) - (recv_time + syn_time);
}
