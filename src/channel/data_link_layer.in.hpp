#include "data_link_layer.hpp"
#include <algorithm>
#include <atomic>
#include <bitset>
#include <cmath>
#include <thread>

//#define DEBUG_PRINT_DATA_LAYER

#ifdef DEBUG_PRINT_DATA_LAYER
#include <mutex>
extern std::mutex test_bit_mutex;
#endif

template <size_t parallel_channels, size_t data_length>
std::tuple<void *, size_t> calculate_slice(size_t channel_id, const void *buffer,
                                           size_t size) {

    auto byte_count_per_channel = floor(size / static_cast<double>(parallel_channels));
    auto slice_start = byte_count_per_channel * channel_id;
    auto *slice_ptr = reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(buffer) +
                                               static_cast<uintptr_t>(slice_start));

    // last takes the rest
    size_t slice_size = (channel_id + 1 != parallel_channels)
                            ? byte_count_per_channel
                            : size - byte_count_per_channel * (parallel_channels - 1);

#ifdef DEBUG_PRINT_DATA_LAYER
    test_bit_mutex.lock();
    std::cerr << "------------- channel " << channel_id << "----------------"
              << std::endl;
    std::cerr << "slice start            " << slice_start << std::endl;
    std::cerr << "slice size             " << slice_size << std::endl;
    std::cerr << "byte count per channel " << byte_count_per_channel << std::endl
              << std::endl;
    test_bit_mutex.unlock();
#endif

    return std::make_tuple(slice_ptr, slice_size);
}

template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length, typename Trace_T>
ParallelSender<Bit_T, parallel_channels, data_length, sequence_number_length,
               Trace_T>::ParallelSender()
    : factory(CommunicationSide::Sender) {

    for (size_t i = 0; i < parallel_channels; i++) {
        channels.push_back(Sender_T{factory.template generate_bits<Sender_T::size>()});
#ifdef DEBUG_PRINT_DATA_LAYER
        std::cerr << "sender initalized channel " << i << std::endl;
#endif
    }
}

template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length, typename Trace_T>
void ParallelSender<Bit_T, parallel_channels, data_length, sequence_number_length,
                    Trace_T>::send(const void *buffer, size_t size) {

    std::vector<std::thread> threads;
    for (size_t channel_id = 0; channel_id < parallel_channels; channel_id++) {
        threads.push_back(std::thread([=] {
            // sender is on even core ids
            set_thread_affinity((channel_id * 2) % std::thread::hardware_concurrency());

            auto [slice_start, slice_size] =
                calculate_slice<parallel_channels, data_length>(channel_id, buffer, size);

            this->channels[channel_id].send(slice_start, slice_size);

#ifdef DEBUG_PRINT_DATA_LAYER
            std::cerr << "sender with id " << channel_id << " finished." << std::endl;
#endif
        }));
    }

    for (auto &thread : threads) {
        thread.join();
    }
}

template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length, typename Trace_T>
ParallelReceiver<Bit_T, parallel_channels, data_length, sequence_number_length,
                 Trace_T>::ParallelReceiver()
    : factory(CommunicationSide::Receiver) {

    for (size_t i = 0; i < parallel_channels; i++) {
        this->channels.push_back(
            Receiver_T{this->factory.template generate_bits<Receiver_T::size>()});

#ifdef DEBUG_PRINT_DATA_LAYER
        std::cerr << "receiver initalized channel " << i << std::endl;
#endif
    }
}

template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length, typename Trace_T>
size_t ParallelReceiver<Bit_T, parallel_channels, data_length, sequence_number_length,
                        Trace_T>::recv(void *buffer, size_t size) {

    std::vector<std::thread> threads;
    std::atomic<size_t> received_bytes = 0;
    for (size_t channel_id = 0; channel_id < parallel_channels; channel_id++) {
        threads.push_back(std::thread([=, &received_bytes] {
            // receiver is on odd core ids
            set_thread_affinity((channel_id * 2 + 1) %
                                std::thread::hardware_concurrency());

            auto [slice_start, slice_size] =
                calculate_slice<parallel_channels, data_length>(channel_id, buffer, size);

            received_bytes += this->channels[channel_id].recv(slice_start, slice_size);

#ifdef DEBUG_PRINT_DATA_LAYER
            std::cerr << "receiver with id " << channel_id << " finished." << std::endl;
#endif
        }));
    }

    for (auto &thread : threads) {
        thread.join();
    }

    return received_bytes;
}
