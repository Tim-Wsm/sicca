#include "benchmark_misc.hpp"

#include <algorithm>
#include <random>

std::mutex benchmark_bitfactory_sender_mutex;
std::mutex benchmark_bitfactory_receiver_mutex;

template <> std::string exploit_name<PrimeAndProbe>() {
    return std::string("Prime_and_Probe");
}
template <> std::string exploit_name<BitWrapper<PrimeAndProbe>>() {
    return std::string("Prime_and_Probe");
}
template <> std::string exploit_name<FlushAndReload>() {
    return std::string("Flush_and_Reload");
}
template <> std::string exploit_name<BitWrapper<FlushAndReload>>() {
    return std::string("Flush_and_Reload");
}
template <> std::string exploit_name<FlushAndFlush>() {
    return std::string("Flush_and_Flush");
}
template <> std::string exploit_name<BitWrapper<FlushAndFlush>>() {
    return std::string("Flush_and_Flush");
}

template <> std::string exploit_name<TestBit>() { return std::string("TestBit"); }

template <>
uint64_t
measure_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit) noexcept {
    return measure_bit(bit.bit);
};
template <>
void set_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit,
                                        bool val) noexcept {
    return set_bit(bit.bit, val);
};

template <>
void load_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit) noexcept {
    return load_bit(bit.bit);
};

template <>
uint64_t
measure_bit<BitWrapper<FlushAndReload>>(const BitWrapper<FlushAndReload> &bit) noexcept {
    return measure_bit(bit.bit);
};
template <>
void set_bit<BitWrapper<FlushAndReload>>(const BitWrapper<FlushAndReload> &bit,
                                         bool val) noexcept {
    return set_bit(bit.bit, val);
};
template <>
void load_bit<BitWrapper<FlushAndReload>>(
    const BitWrapper<FlushAndReload> &bit) noexcept {
    return load_bit(bit.bit);
};

template <>
uint64_t
measure_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit) noexcept {
    return measure_bit(bit.bit);
};
template <>
void set_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit,
                                        bool val) noexcept {
    return set_bit(bit.bit, val);
};
template <>
void load_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit) noexcept {
    return load_bit(bit.bit);
};

std::vector<uint8_t> gen_random_uint8_sequence(uint64_t amount) {
    std::random_device rand_dev; // only used as seed
    std::mt19937 mersenne_engine(rand_dev());
    std::uniform_int_distribution<uint8_t> distribution;

    std::vector<uint8_t> result(amount);
    std::generate(result.begin(), result.end(), [&distribution, &mersenne_engine]() {
        return distribution(mersenne_engine);
    });
    return result;
}

std::vector<bool> gen_random_bool_sequence(uint64_t amount) {
    std::random_device rand_dev; // only used as seed
    std::mt19937 mersenne_engine(rand_dev());
    std::uniform_int_distribution<uint8_t> distribution(0, 1);

    std::vector<bool> result(amount);
    std::generate(result.begin(), result.end(), [&distribution, &mersenne_engine]() {
        return (distribution(mersenne_engine) & 1) == 0;
    });
    return result;
}
