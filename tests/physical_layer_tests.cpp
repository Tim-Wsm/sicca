#include <atomic>
#include <iostream>
#include <thread>

#include "benchmark_misc.hpp"
#include "misc.hpp"
#include "physical_layer.hpp"
#include "gtest/gtest.h"

TEST(physical_channel_test, PhysicalPacket_test) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<21>();
    PhysicalPacket<TestBit, 8, 8> packet(bits);

    for (auto i = 0; i < 256; i++) {
        packet.set(&i, 0, 8, i);

        uint64_t data = 0;
        uint64_t seq_nr;
        EXPECT_EQ(PhysicalLayerError::None, packet.read(&data, 0, 8, seq_nr));
        EXPECT_EQ(i, data);
        EXPECT_EQ(i, seq_nr);
    }
}

TEST(physical_channel_test, PhysicalPacket_test_irregular_size) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<28>();
    PhysicalPacket<TestBit, 15, 8> packet(bits);

    for (uint16_t i = 0; i < (1 << 15) - 1; i++) {
        packet.set(&i, 0, 15, i % 8);

        uint16_t data = 0;
        uint64_t seq_nr;
        EXPECT_EQ(PhysicalLayerError::None, packet.read(&data, 0, 15, seq_nr));
        EXPECT_EQ(i, data);
        EXPECT_EQ(i % 8, seq_nr);
    }
}

TEST(physical_channel_test, PhysicalPacket_test_offset) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<21>();
    PhysicalPacket<TestBit, 8, 8> packet(bits);

    for (uint8_t shift = 0; shift < 8; shift++) {
        for (uint16_t i = 0; i < 0xff; i++) {
            uint16_t send_data = i << shift;
            packet.set(&send_data, shift, 8 + shift, i % 8);

            uint16_t recv_data = 0;
            uint64_t seq_nr;
            EXPECT_EQ(PhysicalLayerError::None,
                      packet.read(&recv_data, shift, shift + 8, seq_nr));
            EXPECT_EQ(send_data, recv_data);
            EXPECT_EQ(i % 8, seq_nr);
        }
    }
}

TEST(physical_channel_test, Request_test) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<8>();
    Request<TestBit, 3> send_request(bits);
    Request<TestBit, 3> receive_request(bits);

    for (auto j = 0; j < 100; j++) {
        for (auto i = 1; i < 8; i++) {
            EXPECT_EQ(i, send_request.current_sequence_number());
            EXPECT_EQ(i, receive_request.current_sequence_number());
            EXPECT_EQ(PhysicalLayerError::None, receive_request.syn(i));
            receive_request.refresh();
            int64_t diff;
            EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
            EXPECT_EQ(1, diff);
        }
    }
}

TEST(physical_channel_test, Threaded_Request_test) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<8>();
    Barrier barrier(2);

    std::thread sender_thread([&bits, &barrier] {
        Request<TestBit, 3> send_request(bits);
        for (auto i = 1; i < 8; i++) {
            EXPECT_EQ(i, send_request.current_sequence_number());
            barrier.wait();
            barrier.wait();
            int64_t diff;
            EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
            EXPECT_EQ(1, diff);
        }
    });

    std::thread receiver_thread([&bits, &barrier] {
        Request<TestBit, 3> receive_request(bits);
        for (auto i = 1; i < 8; i++) {
            EXPECT_EQ(i, receive_request.current_sequence_number());
            barrier.wait();
            EXPECT_EQ(PhysicalLayerError::None, receive_request.syn(i));
            receive_request.refresh();
            barrier.wait();
        }
    });

    sender_thread.join();
    receiver_thread.join();
}

TEST(physical_channel_test, Request_out_of_order_test) {
    static const auto seq_len = 4;
    using Request_T = Request<TestBit, seq_len>;
    for (auto i = 1; i < (1 << seq_len) - 1; i++) {
        BitFactory<TestBit> factory(CommunicationSide::Testing);
        auto bits = factory.generate_bits<Request_T::size>();

        Request_T send_request(bits);
        Request_T receive_request(bits);

        for (auto j = 1; j <= i; j++) {
            EXPECT_EQ(PhysicalLayerError::None, receive_request.syn(j));
            receive_request.refresh();
        }

        int64_t diff;
        if (i <= (1 << seq_len) / 2) {
            EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
            EXPECT_EQ(i, diff);
        } else {
            EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
            EXPECT_EQ(i - (1 << seq_len), diff);
        }
    }

    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<Request_T::size>();

    Request_T send_request(bits);
    Request_T receive_request(bits);

    for (auto j = 1; j < 12; j++) {
        EXPECT_EQ(PhysicalLayerError::None, receive_request.syn(j));
        receive_request.refresh();
    }
    int64_t diff;
    EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
    EXPECT_EQ(-5, diff);
    for (auto j = 12; j < 1 << seq_len; j++) {
        EXPECT_EQ(PhysicalLayerError::None, receive_request.syn(j));
        receive_request.refresh();
    }
    EXPECT_EQ(PhysicalLayerError::None, send_request.ack(diff));
    EXPECT_EQ(4, diff);
}

TEST(physical_channel_test, Send_Receive_test) {
    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<23>();
    uint64_t test_data = std::rand();

    std::thread sender_thread([bits, test_data] {
        PhysicalSender<TestBit, 8, 3> sender(bits);
        sender.send(&test_data, sizeof(test_data));
    });

    std::thread receiver_thread([bits, test_data] {
        PhysicalReceiver<TestBit, 8, 3> receiver(bits);
        uint64_t result = 0;
        receiver.recv(&result, sizeof(result));
        EXPECT_EQ(test_data, result);
    });

    sender_thread.join();
    receiver_thread.join();
}

TEST(physical_channel_test, Send_Receive_test_irregular_size) {
    const uint64_t AMOUNT = 4096 / 8;

    using Sender_T = PhysicalSender<TestBit, 13, 3>;
    using Receiver_T = PhysicalReceiver<TestBit, 13, 3>;

    BitFactory<TestBit> factory(CommunicationSide::Testing);
    auto bits = factory.generate_bits<Sender_T::size>();
    std::vector<uint8_t> test_data = gen_random_uint8_sequence(AMOUNT);

    std::thread sender_thread([bits, test_data] {
        Sender_T sender(bits);
        sender.send(test_data.data(), AMOUNT);
    });

    std::thread receiver_thread([bits, test_data, AMOUNT] {
        Receiver_T receiver(bits);

        uint8_t result[AMOUNT];
        EXPECT_EQ(AMOUNT, receiver.recv(result, AMOUNT));

        for (uint64_t i = 0; i < AMOUNT; i++) {
            EXPECT_EQ(test_data[i], result[i]) << "at position " << i;
        }
    });

    sender_thread.join();
    receiver_thread.join();
}

TEST(physical_channel_test, Hadamard_test) {
    constexpr std::array<uint64_t, 32> H16 = {
        0b1111111111111111, 0b1010101010101010, 0b1100110011001100, 0b1001100110011001,
        0b1111000011110000, 0b1010010110100101, 0b1100001111000011, 0b1001011010010110,
        0b1111111100000000, 0b1010101001010101, 0b1100110000110011, 0b1001100101100110,
        0b1111000000001111, 0b1010010101011010, 0b1100001100111100, 0b1001011001101001,
        0b0000000000000000, 0b0101010101010101, 0b0011001100110011, 0b0110011001100110,
        0b0000111100001111, 0b0101101001011010, 0b0011110000111100, 0b0110100101101001,
        0b0000000011111111, 0b0101010110101010, 0b0011001111001100, 0b0110011010011001,
        0b0000111111110000, 0b0101101010100101, 0b0011110011000011, 0b0110100110010110};
    constexpr auto size = 16;
    constexpr auto hadamard_matrix = hadamard_codes<size>();

    for (auto i = 0; i < size; i++) {
        EXPECT_EQ(H16[i], hadamard_matrix[i]);
    }
}