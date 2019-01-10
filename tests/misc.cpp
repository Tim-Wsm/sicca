#include "misc.hpp"
#include "sys_info.hpp"

std::vector<TestBit> global_test_bits; // NOLINT (is used only for tests)
std::atomic<uint64_t> sender_current_position = 0;
std::atomic<uint64_t> receiver_current_position = 0;
std::mutex test_bit_mutex;

template <> void set_bit(const TestBit &bit, bool val) noexcept {
    bit->val = val;
    std::this_thread::yield();
}
template <> void load_bit(const TestBit & /*bit*/) noexcept {}
template <> uint64_t measure_bit(const TestBit &bit) noexcept {
    std::this_thread::yield();
    bool tmp = bit->val;
    bit->val = true;
    if (!tmp) {
        return 0;
    } else {
        return 10;
    }
}

void spin_loop(uint64_t cycles) {
    auto end = rdtsc() + cycles;
    while (rdtsc() < end) {
        asm volatile("nop" :::);
    }
}
