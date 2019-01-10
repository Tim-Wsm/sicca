#include "gtest/gtest.h"

#include "data_link_layer.hpp"
#include "misc.hpp"

using namespace std::literals::chrono_literals;

struct T0 {
    using TransType = uint64_t;
    static const uint64_t data_amount = 1;
    static const size_t channel_count = 2;
    static const size_t channel_width = 12;
    static const size_t result_vector_size_delta = 0;
};

struct T1 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 10 * (1 << 10);
    static const size_t channel_count = 4;
    static const size_t channel_width = 12;
    static const size_t result_vector_size_delta = 0;
};

struct T2 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 7 * (1 << 10);
    static const size_t channel_count = 4;
    static const size_t channel_width = 12;
    static const size_t result_vector_size_delta = 2;
};

struct T3 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 10 * (1 << 10);
    static const size_t channel_count = 2;
    static const size_t channel_width = 8;
    static const size_t result_vector_size_delta = 2;
};

struct T4 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 1234;
    static const size_t channel_count = 2;
    static const size_t channel_width = 8;
    static const size_t result_vector_size_delta = 0;
};

struct T5 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 3521;
    static const size_t channel_count = 2;
    static const size_t channel_width = 5;
    static const size_t result_vector_size_delta = 0;
};

struct T6 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 5434;
    static const size_t channel_count = 8;
    static const size_t channel_width = 8;
    static const size_t result_vector_size_delta = 0;
};

struct T7 {
    using TransType = uint8_t;
    static const uint64_t data_amount = 42;
    static const size_t channel_count = 4;
    static const size_t channel_width = 64;
    static const size_t result_vector_size_delta = 0;
};

typedef ::testing::Types<T0, T1, T2, T3, T4, T5, T6, T7> ChannelTypes;

template <typename T> class TypedDataLinkChannelTests : public ::testing::Test {};

TYPED_TEST_CASE(TypedDataLinkChannelTests, ChannelTypes);

TYPED_TEST(TypedDataLinkChannelTests, parallel_send_recv_test) {

    std::srand(std::time(nullptr));
    std::vector<typename TypeParam::TransType> test_data(TypeParam::data_amount);
    for (uint64_t i = 0; i < TypeParam::data_amount; i++) {
        test_data[i] = std::rand();
    }
    std::vector<typename TypeParam::TransType> result(test_data.size());
    size_t received_bytes = 0;

    std::thread sender_thread([&] {
        ParallelSender<TestBit, TypeParam::channel_count, TypeParam::channel_width, 3>
            sender;
        sender.send(&test_data[0],
                    test_data.size() * sizeof(typename TypeParam::TransType));
    });

    std::thread receiver_thread([&] {
        ParallelReceiver<TestBit, TypeParam::channel_count, TypeParam::channel_width, 3>
            receiver;
        received_bytes = receiver.recv(
            &result[0], result.size() * sizeof(typename TypeParam::TransType));
        EXPECT_EQ(test_data.size() * sizeof(typename TypeParam::TransType),
                  received_bytes);
    });

    receiver_thread.join();
    // if not all bits got received the sender may deadlock
    if (received_bytes != test_data.size() * sizeof(typename TypeParam::TransType) &&
        !sender_thread.joinable()) {
        std::this_thread::sleep_for(500ms);
        if (sender_thread.joinable()) {
            sender_thread.join();
        } else {
            std::cerr << "had to kill sender thread" << std::endl;
            sender_thread.~thread();
        }
    } else {
        sender_thread.join();
    }

    uint32_t error_count = 0;
    for (size_t i = 0; i < test_data.size(); i++) {
        if (test_data.at(i) != result.at(i)) {
            error_count++;
        }
    }

    auto accuracy = 1 - error_count / (static_cast<double>(TypeParam::data_amount));
    EXPECT_TRUE(0.99 < accuracy) << "accuracy of " << accuracy;

    if (accuracy < 0.95) {
        for (auto data : test_data) {
            std::cout << std::bitset<sizeof(typename TypeParam::TransType) * 8>(data);
        }

        std::cout << std::endl;
        for (auto data : result) {
            std::cout << std::bitset<sizeof(typename TypeParam::TransType) * 8>(data);
        }
        std::cout << std::endl;
    }
}
