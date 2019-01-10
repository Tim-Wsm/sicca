#pragma once

#include <cstdint>
#include <fstream>
#include <memory>

#include "benchmark_misc.hpp"
#include "data_link_layer.hpp"
#include "misc.hpp"
#include "physical_layer.hpp"

template <typename Sender_T, typename Receiver_T>
std::pair<double, uint64_t> benchmark_packet_loss(uint64_t size, Sender_T &sender,
                                                  Receiver_T &receiver) {

    auto buffer = gen_random_uint8_sequence(size);
    auto recv_buffer = std::make_unique<char[]>(size);

    uint64_t duration, received_amount = 0, retries = 0;
    Barrier barrier(2);

    while (true) {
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

        if (received_amount != size) {
            std::cerr << "expected " << size << " bits, but only received "
                      << received_amount << std::endl
                      << "RESTARTING" << std::endl;
            std::remove("sender_trace.csv");
            std::remove("receiver_trace.csv");
            // wait for noise to stop
            std::this_thread::sleep_for(std::chrono::seconds(1));
            // if (2 < retries++) {
            if (0 < retries++) {
                return std::make_pair(0, 0);
            }
        } else {
            break;
        }
    }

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
    return std::make_pair(correct / static_cast<double>(correct + error), duration);
}

template <typename Bit_T, size_t channels, size_t data_length>
void packet_loss_to_csv(uint64_t packets, std::ofstream &csv_file) {

    using Sender_T =
        ParallelSender<Bit_T, channels, data_length, 3, Trace<PhysicalLayerError>>;
    using Receiver_T =
        ParallelReceiver<Bit_T, channels, data_length, 3, Trace<PhysicalLayerError>>;

    std::unique_ptr<Sender_T> sender;
    std::unique_ptr<Receiver_T> receiver;

    auto sender_thread = std::thread([&] { sender = std::make_unique<Sender_T>(); });

    auto receiver_thread =
        std::thread([&] { receiver = std::make_unique<Receiver_T>(); });

    sender_thread.join();
    receiver_thread.join();

    std::cerr << "channels " << channels << " data_length " << data_length
              << " seq_nr_length " << 3 << std::endl;

    const uint64_t buffer_size = packets * data_length;
    auto [accuracy, duration] = benchmark_packet_loss(buffer_size, *sender, *receiver);

    auto speed = (buffer_size / static_cast<double>(1 << 10)) / (duration / 1000.0);

    std::ifstream receiver_trace("receiver_trace.csv");

    uint64_t events = 0;
    uint64_t bitflips = 0;
    uint64_t sync_errors = 0;

    std::string line;
    std::getline(receiver_trace, line); // ignore first line

    while (std::getline(receiver_trace, line)) {
        events++;

        auto event = line.substr(line.find(',') + 1);
        if (event.compare("b" /*short for bitflip*/) == 0) {
            bitflips++;
        } else if (event.compare("s" /*short for sync*/) == 0) {
            sync_errors++;
        }
    }

    receiver_trace.close();

    std::cerr << "channels " << channels << " data_length " << data_length
              << " seq_nr_length " << 3 << std::endl;

    std::cerr << "accuracy:" << accuracy << std::endl;
    std::cerr << "total: " << events << std::endl;
    std::cerr << "bitflips: " << bitflips << std::endl;
    std::cerr << "sync errors: " << sync_errors << std::endl;
    std::cerr << "speed: " << speed << " kb/s" << std::endl << std::endl;

    csv_file << "\"" << channels << "\"," << data_length << ",3," << accuracy << ","
             << bitflips / static_cast<double>(events) << ","
             << sync_errors / static_cast<double>(events) << ","
             << (bitflips + sync_errors) / static_cast<double>(events) << "," << speed
             << std::endl;

    std::remove("sender_trace.csv");
    std::remove("receiver_trace.csv");
}

template <typename Bit_T, size_t channels, size_t data_length>
void packet_loss_to_csv_rec_data_length(uint64_t packets, std::ofstream &csv_file) {
    get_static_factory<Bit_T>().reset();
    packet_loss_to_csv<BitWrapper<Bit_T>, channels, data_length>(packets, csv_file);

    if constexpr (1 < data_length) {
        packet_loss_to_csv_rec_data_length<Bit_T, channels, data_length - 1>(packets,
                                                                             csv_file);
    }
}

template <typename Bit_T, size_t channels, size_t data_length>
void packet_loss_to_csv_rec_channels(uint64_t packets, std::ofstream &csv_file) {

    packet_loss_to_csv_rec_data_length<Bit_T, channels, data_length>(packets, csv_file);

    if constexpr (1 < channels) {
        packet_loss_to_csv_rec_channels<Bit_T, channels - 1, data_length>(packets,
                                                                          csv_file);
    }
}

template <typename Bit_T, size_t channels, size_t data_length>
void packet_loss_to_csv_rec(uint64_t packets) {
    std::ofstream csv_file(exploit_name<Bit_T>() + "_packet_loss.csv");
    csv_file << std::fixed;
    csv_file << "channel,data,seq,accuracy,bitflips,sync_errors,dropped,speed"
             << std::endl;
    packet_loss_to_csv_rec_channels<Bit_T, channels, data_length>(packets, csv_file);
}
