#include "gtest/gtest.h"
#include <numeric>

#include "data_link_layer.hpp"
#include "flush_and_flush.hpp"
#include "flush_and_reload.hpp"
#include "prime_and_probe.hpp"

#include "benchmark_misc.hpp"
#include "misc.hpp"

using namespace std::literals::chrono_literals;

typedef ::testing::Types<TestBit> ChannelTypes;
// typedef ::testing::Types<TestBit, PrimeAndProbe, FlushAndReload, FlushAndFlush>
// ChannelTypes;

template <typename T> class TypedChannelTests : public ::testing::Test {};

TYPED_TEST_CASE(TypedChannelTests, ChannelTypes);

TYPED_TEST(TypedChannelTests, set_read_bit_test_single_thread) {

    static const auto bit_amount = 100;
    static const auto iterations = 10000;

    BitFactory<TypeParam> sender_factory(CommunicationSide::Sender);
    std::array<TypeParam, bit_amount> sender_bits;
    BitFactory<TypeParam> receiver_factory(CommunicationSide::Receiver);
    std::array<TypeParam, bit_amount> receiver_bits;

    auto sender_thread = std::thread(
        [&] { sender_bits = sender_factory.template generate_bits<bit_amount>(); });
    auto receiver_thread = std::thread(
        [&] { receiver_bits = receiver_factory.template generate_bits<bit_amount>(); });
    sender_thread.join();
    receiver_thread.join();

    auto error_count = 0;
    for (uint32_t i = 0; i < iterations; i++) {
        for (auto j = 0; j < bit_amount; j++) {
            set_bit(sender_bits[j], j % 2);
        }

        for (auto j = 0; j < bit_amount; j++) {
            if (j % 2 != read_bit(receiver_bits[j])) {
                error_count++;
            };
        }
    }

    auto accuracy = 1 - error_count / ((double)(iterations * bit_amount));
    EXPECT_TRUE(0.95 < accuracy) << "accuracy of " << accuracy;
}

TYPED_TEST(TypedChannelTests, set_read_bit_test_multi_thread) {
    static const auto iterations = 100000;
    static const auto bit_amount = 32;
    uint64_t error_count = 0;
    Barrier barrier(2);

    std::thread sender_thread([&] {
        BitFactory<TypeParam> factory(CommunicationSide::Sender);

        auto bits = factory.template generate_bits<bit_amount>();
        barrier.wait();

        for (uint32_t i = 0; i < iterations; i++) {
            for (auto j = 0; j < bit_amount; j++) {
                set_bit(bits[j], j % 2);
            }
            barrier.wait();
        }
    });

    std::thread receiver_thread([&] {
        BitFactory<TypeParam> factory(CommunicationSide::Receiver);

        auto bits = factory.template generate_bits<bit_amount>();
        barrier.wait();

        for (uint32_t i = 0; i < iterations; i++) {
            barrier.wait();
            for (auto j = 0; j < bit_amount; j++) {
                if (j % 2 != read_bit(bits[j])) {
                    error_count++;
                };
            }
        }
    });
    sender_thread.join();
    receiver_thread.join();

    auto accuracy = 1 - error_count / static_cast<double>(iterations * bit_amount);
    EXPECT_TRUE(0.99 < accuracy) << "accuracy of " << accuracy;
}

TYPED_TEST(TypedChannelTests, send_recv_test) {
    using TransType = uint8_t;
    // static const uint64_t iterations = 4096 * 10;
    static const uint64_t iterations = 10;
    static const auto channel_width = 12;
    static const auto bit_count = PhysicalSender<TypeParam, channel_width, 3>::size;

    std::srand(std::time(nullptr));
    std::vector<TransType> test_data;
    for (uint64_t i = 0; i < iterations; i++) {
        test_data.push_back(std::rand());
    }
    // std::vector<TransType> result(test_data.size() + 10);
    std::vector<TransType> result(test_data.size());
    size_t received_bytes = 0;

    std::thread sender_thread([&] {
        BitFactory<TypeParam> factory(CommunicationSide::Sender);

        // template is a keyword in this case
        auto bits = factory.template generate_bits<bit_count>();
        PhysicalSender<TypeParam, channel_width, 3> sender(bits);
        sender.send(&test_data[0], test_data.size() * sizeof(TransType));
    });

    std::thread receiver_thread([&] {
        BitFactory<TypeParam> factory(CommunicationSide::Receiver);

        // template is a keyword in this case
        auto bits = factory.template generate_bits<bit_count>();
        PhysicalReceiver<TypeParam, channel_width, 3> receiver(bits);
        received_bytes = receiver.recv(&result[0], result.size() * sizeof(TransType));
        EXPECT_EQ(test_data.size() * sizeof(TransType), received_bytes);
    });

    receiver_thread.join();

    uint32_t error_count = 0;
    for (size_t i = 0; i < test_data.size(); i++) {
        if (test_data.at(i) != result.at(i)) {
            error_count++;
        }
    }

    auto accuracy = 1 - error_count / ((double)iterations);
    EXPECT_TRUE(0.99 < accuracy) << "accuracy of " << accuracy;

    if (accuracy < 0.99) {
        for (auto data : test_data) {
            std::cout << std::bitset<sizeof(TransType) * 8>(data) << " ";
        }
        std::cout << std::endl;
        for (auto data : result) {
            std::cout << std::bitset<sizeof(TransType) * 8>(data) << " ";
        }
        std::cout << std::endl;
    }

    sender_thread.join();
}

TYPED_TEST(TypedChannelTests, parallel_send_recv_test) {

    using TransType = uint8_t;
    static const uint64_t data_amount = 4096 * 10;
    static const auto channel_count = 2;
    static const auto channel_width = 12;

    std::srand(std::time(nullptr));
    std::vector<TransType> test_data;
    for (uint64_t i = 0; i < data_amount; i++) {
        test_data.push_back(std::rand());
    }
    std::vector<TransType> result(test_data.size());
    size_t received_bytes = 0;

    std::thread sender_thread([&] {
        ParallelSender<TypeParam, channel_count, channel_width, 4> sender;
        sender.send(&test_data[0], test_data.size() * sizeof(TransType));
    });

    std::thread receiver_thread([&] {
        ParallelReceiver<TypeParam, channel_count, channel_width, 4> receiver;
        received_bytes = receiver.recv(&result[0], result.size() * sizeof(TransType));
        EXPECT_EQ(test_data.size() * sizeof(TransType), received_bytes);
    });

    receiver_thread.join();

    uint32_t error_count = 0;
    for (size_t i = 0; i < test_data.size(); i++) {
        if (test_data.at(i) != result.at(i)) {
            error_count++;
        }
    }

    auto accuracy = 1 - error_count / (static_cast<double>(data_amount));
    EXPECT_TRUE(0.99 < accuracy) << "accuracy of " << accuracy;
    sender_thread.join();
}
