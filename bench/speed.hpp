#pragma once

#include <cstdint>
#include <fstream>
#include <memory>

#include "benchmark_misc.hpp"
#include "data_link_layer.hpp"
#include "misc.hpp"
#include "physical_layer.hpp"

template <typename Sender_T, typename Receiver_T>
std::tuple<double, double> benchmark_speed(uint64_t size, Sender_T &sender,
                                           Receiver_T &receiver) {

    auto buffer = gen_random_uint8_sequence(size);
    auto recv_buffer = std::make_unique<char[]>(size);

    uint64_t duration, received_amount = 0;
    Barrier barrier(2);

    for (auto retries = 0; retries < 2; retries++) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        auto sender_thread = std::thread([&] {
            barrier.wait();
            sender.send(buffer.data(), size);
            barrier.wait();
        });

        auto receiver_thread = std::thread([&] {
            // wait for sender
            barrier.wait();

            auto start = std::chrono::steady_clock::now();
            received_amount = receiver.recv(recv_buffer.get(), size);

            // wait for sender
            barrier.wait();

            duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - start)
                           .count();
        });

        sender_thread.join();
        receiver_thread.join();

        std::remove("sender_trace.csv");
        std::remove("receiver_trace.csv");

        if (received_amount != size) {
            std::cerr << "expected " << size << " bits, but only received "
                      << received_amount << std::endl
                      << "RESTARTING" << std::endl;
            // wait for noise to stop
            std::this_thread::sleep_for(std::chrono::seconds(1));
        } else {
            uint64_t correct = 0;
            uint64_t error = 0;
            for (size_t i = 0; i < size; i++) {
                std::bitset<8> truth_byte(buffer[i]);
                std::bitset<8> result_byte(recv_buffer[i]);

                for (size_t j = 0; j < 8; j++) {
                    if (truth_byte[j] == result_byte[j]) {
                        correct++;
                    } else {
                        error++;
                    }
                }
            }

            auto accuracy = correct / static_cast<double>(correct + error);
            auto transmission_speed =
                (size / static_cast<double>(1 << 10)) / (duration / 1000.0);

            return std::make_tuple(transmission_speed, accuracy);
        }
    }

    return std::make_tuple(0, 0);
}

template <typename Bit_T, size_t channels, size_t data_length, size_t seq_nr_length>
void speed_to_csv(uint64_t size, std::ofstream &csv_file) {

    using Sender_T = ParallelSender<Bit_T, channels, data_length, seq_nr_length>;
    using Receiver_T = ParallelReceiver<Bit_T, channels, data_length, seq_nr_length>;

    std::unique_ptr<Sender_T> sender;
    std::unique_ptr<Receiver_T> receiver;

    auto sender_thread = std::thread([&] { sender = std::make_unique<Sender_T>(); });

    auto receiver_thread =
        std::thread([&] { receiver = std::make_unique<Receiver_T>(); });

    sender_thread.join();
    receiver_thread.join();

    std::cerr << "channels " << channels << " data_length " << data_length
              << " seq_nr_length " << seq_nr_length << std::endl;

    auto [transmission_speed, accuracy] = benchmark_speed(size, *sender, *receiver);

    std::cerr << "channels " << channels << " data_length " << data_length
              << " seq_nr_length " << seq_nr_length << std::endl;

    std::cerr << "parallel   sending duration for " << size << " bytes send with "
              << exploit_name<Bit_T>() << ": " << transmission_speed << " kb/s"
              << std::endl;

    std::cerr << "with an accuracy of " << accuracy << std::endl;

    csv_file << "\"" << channels << "\"," << data_length << "," << seq_nr_length << ","
             << transmission_speed << "," << accuracy << std::endl;
}

template <typename Bit_T, size_t channels, size_t data_length, size_t seq_nr_length>
void speed_to_csv_rec_seq_nr_length(uint64_t size, std::ofstream &csv_file) {

    get_static_factory<Bit_T>().reset();
    speed_to_csv<BitWrapper<Bit_T>, channels, data_length, seq_nr_length>(size, csv_file);

    if constexpr (3 < seq_nr_length) {
        speed_to_csv_rec_seq_nr_length<Bit_T, channels, data_length, seq_nr_length - 1>(
            size, csv_file);
    }
}

template <typename Bit_T, size_t channels, size_t data_length, size_t seq_nr_length>
void speed_to_csv_rec_data_length(uint64_t size, std::ofstream &csv_file) {

    speed_to_csv_rec_seq_nr_length<Bit_T, channels, data_length, seq_nr_length>(size,
                                                                                csv_file);

    if constexpr (1 < data_length) {
        speed_to_csv_rec_data_length<Bit_T, channels, data_length - 1, seq_nr_length>(
            size, csv_file);
    }
}

template <typename Bit_T, size_t channels, size_t data_length, size_t seq_nr_length>
void speed_to_csv_rec_channels(uint64_t size, std::ofstream &csv_file) {

    speed_to_csv_rec_data_length<Bit_T, channels, data_length, seq_nr_length>(size,
                                                                              csv_file);

    if constexpr (1 < channels) {
        speed_to_csv_rec_channels<Bit_T, channels - 1, data_length, seq_nr_length>(
            size, csv_file);
    }
}

template <typename Bit_T, size_t channels, size_t data_length, size_t seq_nr_length>
void speed_to_csv_rec(uint64_t size) {
    std::ofstream csv_file(exploit_name<Bit_T>() + "_speed.csv");
    csv_file << "channel,data,seq,speed,accuracy" << std::endl;

    speed_to_csv_rec_channels<Bit_T, channels, data_length, seq_nr_length>(size,
                                                                           csv_file);
}
