#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "benchmark_misc.hpp"
#include "bit.hpp"

void write_to_csv(const std::vector<uint64_t> &one_timings,
                  const std::vector<uint64_t> &zero_timings, uint64_t channels,
                  uint64_t size, std::ofstream &csv_file);

void error_table_to_csv(const std::vector<uint64_t> &one_timings,
                        const std::vector<uint64_t> &zero_timings, uint64_t size,
                        uint64_t channels, std::ofstream &error_table_file,
                        std::ofstream &histogram_file);

std::vector<bool> gen_random_sequence(uint64_t entries);

template <typename Bit_T, size_t actual_size>
std::tuple<std::vector<uint64_t>, std::vector<uint64_t>>
measure_timings(uint64_t iterations, uint64_t start, uint64_t size,
                const std::array<Bit_T, actual_size> sender_bits,
                const std::array<Bit_T, actual_size> receiver_bits) {

    if (actual_size < size) {
        std::cerr << "size is to be less or equal than actual size" << std::endl;
        std::cerr << "actual size " << actual_size << " size " << size << std::endl;
        abort();
    }

    auto ground_truth = gen_random_bool_sequence(size * iterations);
    std::vector<uint64_t> true_timings;
    true_timings.reserve(size * iterations);
    std::vector<uint64_t> false_timings;
    false_timings.reserve(size * iterations);

    std::atomic<uint64_t> global_counter = 0;
    Barrier barrier(2);

    auto sender = std::thread([&] {
        for (auto i = 0ul; i < iterations; i++) {

            barrier.wait();
            // encode message
            for (auto reps = 0; reps < 100; reps++) {
                for (auto bit_pos = 0ul; bit_pos < size; bit_pos++) {
                    set_bit(sender_bits[start + bit_pos],
                            ground_truth[global_counter * size + bit_pos]);
                }
            }
            barrier.wait();
        }
        barrier.wait();
    });

    auto receiver = std::thread([&] {
        // warmup
        for (auto i = 0ul; i < 1000000 / size; i++) {
            for (auto bit_pos = 0ul; bit_pos < size; bit_pos++) {
                measure_bit(receiver_bits[start + bit_pos]);
            }
        }

        for (auto i = 0ul; i < iterations; i++) {
            // prime
            std::this_thread::yield();
            
            for (uint64_t reps = 0; reps < 100; reps++) {
                for (auto bit_pos = 0ul; bit_pos < size; bit_pos++) {
                    measure_bit(receiver_bits[start + bit_pos]);
                }
            }

            barrier.wait();
            barrier.wait();

            // probe
            for (auto bit_pos = 0ul; bit_pos < size; bit_pos++) {
                uint64_t timing = measure_bit(receiver_bits[start + bit_pos]);
                if (ground_truth[global_counter * size + bit_pos]) {
                    true_timings.push_back(timing);
                } else {
                    false_timings.push_back(timing);
                }
            }
            global_counter++;
        }
        barrier.wait();
    });

    sender.join();
    receiver.join();

    uint64_t ones = 0, zeros = 0;
    for (auto bit : ground_truth) {
        ones += static_cast<uint64_t>(bit);
        zeros += static_cast<uint64_t>(!bit);
    }

    if (ones + zeros != ground_truth.size()) {
        std::cerr << "expected " << ones + zeros << " entries,  but got "
                  << ground_truth.size() << std::endl;
        abort();
    }

    if (true_timings.size() != ones || false_timings.size() != zeros) {
        std::cerr << "expected " << ones << " ones,  but got " << true_timings.size()
                  << std::endl;
        std::cerr << "expected " << zeros << " zeros, but got " << false_timings.size()
                  << std::endl;
        abort();
    }
    /*
    std::cerr << std::endl << "true:" << std::endl;
    for (auto bit : true_timings) {
        std::cerr << bit << " ";
    }
    std::cerr << std::endl << "false:" << std::endl;
    for (auto bit : false_timings) {
        std::cerr << bit << " ";
    }
    std::cerr << std::endl << std::endl << std::endl;
    */

    return std::make_tuple(true_timings, false_timings);
}

template <typename Bit_T, size_t actual_size>
std::tuple<std::vector<uint64_t>, std::vector<uint64_t>>
measure_parallel_timings(uint64_t iterations, uint64_t size, uint64_t channels,
                         const std::array<Bit_T, actual_size> &sender_bits,
                         const std::array<Bit_T, actual_size> &receiver_bits) {
    std::vector<std::thread> threads;

    Barrier barrier(channels);
    std::mutex true_mutex;
    std::mutex false_mutex;

    std::vector<uint64_t> true_timings;
    std::vector<uint64_t> false_timings;

    auto size_per_channel = size / channels;

    for (auto channel_id = 0ul; channel_id < channels; channel_id++) {
        threads.push_back(std::thread([&, channel_id] {
            auto start = channel_id * size_per_channel;

            barrier.wait();
            auto [local_true_timings, local_false_timings] = measure_timings<Bit_T>(
                iterations, start, size_per_channel, sender_bits, receiver_bits);
            barrier.wait();

            true_mutex.lock();
            true_timings.insert(true_timings.end(), local_true_timings.begin(),
                                local_true_timings.end());
            true_mutex.unlock();
            false_mutex.lock();
            false_timings.insert(false_timings.end(), local_false_timings.begin(),
                                 local_false_timings.end());
            false_mutex.unlock();
        }));
    }

    for (auto channel_id = 0ul; channel_id < channels; channel_id++) {
        threads[channel_id].join();
    }

    return std::make_tuple(true_timings, false_timings);
}

template <typename Bit_T, size_t actual_size>
void rec_timings_to_csv(uint64_t iterations, uint64_t channels) {
    auto [sender_bits, receiver_bits] = get_sender_receiver_bits<Bit_T, actual_size>();

    // std::ofstream timings_file(exploit_name<Bit_T>() + "_timings.csv");
    // timings_file << "one,zero,channels,size" << std::endl;

    std::ofstream error_table_file(exploit_name<Bit_T>() + "_error_table.csv");
    error_table_file << "size,channels,error,threshold" << std::endl;

    std::ofstream histogram_file(exploit_name<Bit_T>() + "_histogram.csv");
    histogram_file << "size,channels,value,threshold,bucket,error" << std::endl;

    for (auto channel = 1u; channel <= channels; channel++) {
        for (auto size = channels * 2; size <= actual_size; size += channels * 2) {
            // for (auto size = channel * 2; size <= actual_size; size += channel * 2) {
            auto [one_timings, zero_timings] = measure_parallel_timings<Bit_T>(
                iterations, size, channel, sender_bits, receiver_bits);
            // write_to_csv(one_timings, zero_timings, size, channel, timings_file);
            error_table_to_csv(one_timings, zero_timings, size, channel, error_table_file,
                               histogram_file);
            std::cerr << "\r"
                      << "channel " << channel << " size " << size << std::endl;
        }
    }
}

template <typename Bit_T, size_t size>
void timings_to_csv(uint64_t iterations, uint64_t channels) {
    auto [sender_bits, receiver_bits] = get_sender_receiver_bits<Bit_T, size>();

    // std::ofstream timings_file(exploit_name<Bit_T>() + "_timings.csv");
    // timings_file << "one,zero,channels,size" << std::endl;

    std::ofstream error_table_file(exploit_name<Bit_T>() + "_error_table.csv");
    error_table_file << "size,channels,error,threshold" << std::endl;

    std::ofstream histogram_file(exploit_name<Bit_T>() + "_histogram.csv");
    histogram_file << "size,channels,value,threshold,bucket,error" << std::endl;

    auto [one_timings, zero_timings] = measure_parallel_timings<Bit_T>(
        iterations, size, channels, sender_bits, receiver_bits);
    // write_to_csv(one_timings, zero_timings, size, channel, timings_file);
    error_table_to_csv(one_timings, zero_timings, size, channels, error_table_file,
                       histogram_file);
    std::cerr << "\r"
              << "channel " << channels << " size " << size << std::endl;
}
