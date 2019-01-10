#pragma once

#include <array>
#include <atomic>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "bit.hpp"

class TestBitImpl {
  public:
    explicit TestBitImpl(int new_id) : val(false), id(new_id){};

    mutable std::atomic<bool> val;
    int id;
};

using TestBit = std::shared_ptr<TestBitImpl>;

extern std::vector<TestBit> global_test_bits;
extern std::atomic<uint64_t> sender_current_position;
extern std::atomic<uint64_t> receiver_current_position;

extern std::mutex test_bit_mutex;

template <> void set_bit(const TestBit &bit, bool val) noexcept;
template <> void load_bit(const TestBit &bit) noexcept;
template <> uint64_t measure_bit(const TestBit &bit) noexcept;

template <> struct timings<TestBit> {
    const static uint64_t threshold = 5;
    const static uint64_t send_recv_diff = 0;
};

template <> class BitFactory<TestBit> {
  public:
    template <size_t amount> std::array<TestBit, amount> generate_bits();
    explicit BitFactory(CommunicationSide side) : side(side){};

    ~BitFactory() = default;
    BitFactory(const BitFactory &) = delete;
    BitFactory(const BitFactory &&) = delete;
    BitFactory operator=(const BitFactory &) = delete;
    BitFactory operator=(const BitFactory &&) = delete;

  private:
    CommunicationSide side = CommunicationSide::Testing;
};

template <size_t amount>
std::array<TestBit, amount> BitFactory<TestBit>::generate_bits() {
    std::array<TestBit, amount> bits;

    test_bit_mutex.lock();

    uint64_t current_position;
    if (side == CommunicationSide::Testing) {
        if (sender_current_position != receiver_current_position) {
            std::cerr << "cannot use TestBit factory in testing mode if previous test "
                         "has not been finished"
                      << std::endl;
            abort();
        }
        current_position = sender_current_position;
    } else if (side == CommunicationSide::Sender) {
        current_position = sender_current_position;
    } else {
        current_position = receiver_current_position;
    }

    for (size_t i = 0; i < amount; i++) {
        if (global_test_bits.size() <= i + current_position) {
            global_test_bits.push_back(
                std::make_shared<TestBitImpl>(i + current_position));
        }
        bits[i] = global_test_bits.at(i + current_position);
    }

    if (side == CommunicationSide::Testing) {
        sender_current_position += amount;
        receiver_current_position += amount;
    } else if (side == CommunicationSide::Sender) {
        sender_current_position += amount;
    } else {
        receiver_current_position += amount;
    }

    test_bit_mutex.unlock();
    return bits;
};

void spin_loop(uint64_t cycles);