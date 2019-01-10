#pragma once

#include <array>
#include <condition_variable>
#include <mutex>
#include <string>

#include "bit.hpp"
#include "flush_and_flush.hpp"
#include "flush_and_reload.hpp"
#include "misc.hpp"
#include "prime_and_probe.hpp"

template <typename Bit_T> std::string exploit_name();
template <> std::string exploit_name<PrimeAndProbe>();
template <> std::string exploit_name<FlushAndReload>();
template <> std::string exploit_name<FlushAndFlush>();
template <> std::string exploit_name<TestBit>();

extern std::mutex benchmark_bitfactory_sender_mutex;
extern std::mutex benchmark_bitfactory_receiver_mutex;

template <typename Bit_T> class GlobalBenchmarkBitFactory {
  public:
    void reset() {
        benchmark_bitfactory_sender_mutex.lock();
        current_sender_position = 0;
        benchmark_bitfactory_sender_mutex.unlock();
        benchmark_bitfactory_receiver_mutex.lock();
        current_receiver_position = 0;
        benchmark_bitfactory_receiver_mutex.unlock();
    };

    template <size_t size> void reserve() {
        auto sender = std::thread([=] { generate_sender_bits<size>(); });
        auto receiver = std::thread([=] { generate_receiver_bits<size>(); });
        sender.join();
        receiver.join();
    }

    template <size_t size> std::array<Bit_T, size> generate_sender_bits() {
        std::array<Bit_T, size> sender_bits;

        benchmark_bitfactory_sender_mutex.lock();
        if (all_sender_bits.size() <= current_sender_position + size) {

            sender_bits = sender_factory.template generate_bits<size>();

            for (auto i = 0ul; i < size; i++) {
                all_sender_bits.push_back(sender_bits[i]);
            }
        } else {
            for (auto i = 0ul; i < size; current_sender_position++, i++) {
                sender_bits[i] = all_sender_bits.at(current_sender_position);
            }
        }
        benchmark_bitfactory_sender_mutex.unlock();

        return sender_bits;
    };

    template <size_t size> std::array<Bit_T, size> generate_receiver_bits() {
        std::array<Bit_T, size> receiver_bits;

        benchmark_bitfactory_receiver_mutex.lock();
        if (all_receiver_bits.size() <= current_receiver_position + size) {

            receiver_bits = receiver_factory.template generate_bits<size>();

            for (auto i = 0ul; i < size; i++) {
                all_receiver_bits.push_back(receiver_bits[i]);
            }
        } else {
            for (auto i = 0ul; i < size; current_receiver_position++, i++) {
                receiver_bits[i] = all_receiver_bits.at(current_receiver_position);
            }
        }
        benchmark_bitfactory_receiver_mutex.unlock();

        return receiver_bits;
    };

  private:
    BitFactory<Bit_T> sender_factory{CommunicationSide::Sender};
    BitFactory<Bit_T> receiver_factory{CommunicationSide::Receiver};
    std::vector<Bit_T> all_sender_bits;
    std::vector<Bit_T> all_receiver_bits;
    uint64_t current_sender_position = 0;
    uint64_t current_receiver_position = 0;
};

template <typename Bit_T> GlobalBenchmarkBitFactory<Bit_T> &get_static_factory() {
    static GlobalBenchmarkBitFactory<Bit_T> factory;
    return factory;
}

template <typename Bit_T, size_t size>
std::tuple<std::array<Bit_T, size>, std::array<Bit_T, size>> get_sender_receiver_bits() {
    static BitFactory<Bit_T> sender_factory(CommunicationSide::Sender);
    static BitFactory<Bit_T> receiver_factory(CommunicationSide::Receiver);

    std::array<Bit_T, size> sender_bits;
    std::array<Bit_T, size> receiver_bits;

    benchmark_bitfactory_sender_mutex.lock();

    auto sender_thread =
        std::thread([&] { sender_bits = sender_factory.template generate_bits<size>(); });
    auto receiver_thread = std::thread(
        [&] { receiver_bits = receiver_factory.template generate_bits<size>(); });

    sender_thread.join();
    receiver_thread.join();

    benchmark_bitfactory_sender_mutex.unlock();

    return std::make_tuple(sender_bits, receiver_bits);
}

template <typename Bit_T> struct BitWrapper {
    BitWrapper() = default;
    ~BitWrapper() = default;
    BitWrapper(const BitWrapper &) = default;
    BitWrapper(BitWrapper &&) = default;
    BitWrapper &operator=(const BitWrapper &) = default;
    BitWrapper &operator=(BitWrapper &&) = default;

    explicit BitWrapper(Bit_T bit) : bit(bit){};
    Bit_T bit;
};

template <>
uint64_t
measure_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit) noexcept;
template <>
void load_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit) noexcept;
template <>
void set_bit<BitWrapper<PrimeAndProbe>>(const BitWrapper<PrimeAndProbe> &bit,
                                        bool val) noexcept;
template <> struct timings<BitWrapper<PrimeAndProbe>> {
    const static uint64_t threshold = timings<PrimeAndProbe>::threshold;
};

template <>
uint64_t
measure_bit<BitWrapper<FlushAndReload>>(const BitWrapper<FlushAndReload> &bit) noexcept;
template <>
void set_bit<BitWrapper<FlushAndReload>>(const BitWrapper<FlushAndReload> &bit,
                                         bool val) noexcept;
template <>
void load_bit<BitWrapper<FlushAndReload>>(const BitWrapper<FlushAndReload> &bit) noexcept;
template <> struct timings<BitWrapper<FlushAndReload>> {
    const static uint64_t threshold = timings<FlushAndReload>::threshold;
};

template <>
uint64_t
measure_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit) noexcept;
template <>
void load_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit) noexcept;
template <>
void set_bit<BitWrapper<FlushAndFlush>>(const BitWrapper<FlushAndFlush> &bit,
                                        bool val) noexcept;
template <> struct timings<BitWrapper<FlushAndFlush>> {
    const static uint64_t threshold = timings<FlushAndFlush>::threshold;
};

template <typename Bit_T> class BitFactory<BitWrapper<Bit_T>> {
  public:
    explicit BitFactory(CommunicationSide side) : side(side){};

    template <size_t amount> std::array<BitWrapper<Bit_T>, amount> generate_bits() {
        std::array<Bit_T, amount> bits;

        if (side == CommunicationSide::Sender) {
            bits = get_static_factory<Bit_T>().template generate_sender_bits<amount>();
        }
        if (side == CommunicationSide::Receiver) {
            bits = get_static_factory<Bit_T>().template generate_receiver_bits<amount>();
        }

        std::array<BitWrapper<Bit_T>, amount> wrapped_bits;
        for (auto i = 0u; i < amount; i++) {
            wrapped_bits[i] = BitWrapper{bits[i]};
        }
        return wrapped_bits;
    };

    ~BitFactory() = default;

    BitFactory(const BitFactory &) = delete;
    BitFactory(const BitFactory &&) = delete;
    BitFactory operator=(const BitFactory &) = delete;
    BitFactory operator=(const BitFactory &&) = delete;

  private:
    CommunicationSide side;
};

std::vector<uint8_t> gen_random_uint8_sequence(uint64_t amount);
std::vector<bool> gen_random_bool_sequence(uint64_t amount);

class Barrier {
  public:
    explicit Barrier(uint64_t count) : count(count), count_reset_value(count){};

    void wait() {
        std::unique_lock<std::mutex> lock(mutex);

        uint64_t current_generation = generation;

        count -= 1;
        if (count == 0) {
            generation++;
            count = count_reset_value;
            cond.notify_all();
        } else {
            while (current_generation == generation) {
                cond.wait(lock);
            }
        }
    };

    Barrier(const Barrier &) = delete;
    Barrier(const Barrier &&) = delete;
    Barrier operator=(const Barrier &) = delete;
    Barrier operator=(const Barrier &&) = delete;

  private:
    std::mutex mutex;
    std::condition_variable cond;

    uint64_t count;
    uint64_t generation;
    uint64_t count_reset_value;
};
