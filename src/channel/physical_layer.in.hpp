#include <bitset>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>

#include "hadamard.hpp"
#include "misc.hpp"
#include "physical_layer.hpp"

template <typename Bit_T, size_t data_length, size_t sequence_number_length>
PhysicalPacket<Bit_T, data_length, sequence_number_length>::PhysicalPacket(
    const std::array<Bit_T, size> &bits) {
    std::move(bits.begin(), bits.begin() + data_length, data.begin());
    std::move(bits.begin() + data_length,
              bits.begin() + data_length + sequence_number_length,
              sequence_number.begin());
    std::move(bits.begin() + data_length + sequence_number_length, bits.end(),
              berger_code.begin());
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length>
void PhysicalPacket<Bit_T, data_length, sequence_number_length>::refresh() noexcept {
    for (size_t i = 0; i < data_length; i++) {
        load_bit(this->data[i]);
    }
    for (size_t i = 0; i < sequence_number_length; i++) {
        load_bit(this->sequence_number[i]);
    }
    for (size_t i = 0; i < berger_code_size; i++) {
        load_bit(this->berger_code[i]);
    }
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length>
void PhysicalPacket<Bit_T, data_length, sequence_number_length>::set(
    const void *buffer, uint64_t start, uint64_t end, uint64_t seq_nr) noexcept {
    uint64_t zeros = 0;
    const auto *data_ptr = reinterpret_cast<const uint8_t *>(buffer);

    for (uint32_t bit_pos = start; bit_pos < end; bit_pos++) {
        uint8_t byte = data_ptr[bit_pos / 8];
        bool bit = (byte & (1 << (bit_pos % 8))) != 0u;
        set_bit(this->data[bit_pos - start], bit);
        zeros += static_cast<uint64_t>(!bit);
    }

    for (uint32_t i = 0; i < sequence_number_length; i++) {
        set_bit(this->sequence_number[i], seq_nr & 1ul);
        zeros += static_cast<uint64_t>((seq_nr & 1ul) == 0ul);
        seq_nr = seq_nr >> 1ul;
    }

    for (uint32_t i = 0; i < berger_code_size; i++) {
        set_bit(this->berger_code[i], zeros & 1u);
        zeros = zeros >> 1u;
    }
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length>
PhysicalLayerError PhysicalPacket<Bit_T, data_length, sequence_number_length>::read(
    void *buffer, uint64_t start, uint64_t end, uint64_t &seq_nr) noexcept {
    int zeros = 0;

    for (uint32_t bit_pos = start; bit_pos < end; bit_pos++) {
        uint8_t *data_ptr = reinterpret_cast<uint8_t *>(buffer) + (bit_pos / 8);
        if (read_bit(this->data[bit_pos - start])) {
            *data_ptr |= 1u << (bit_pos % 8);
        } else {
            // encodes a 0 bit at bit_pos
            *data_ptr &= std::numeric_limits<uint8_t>::max() - (1u << (bit_pos % 8));
            zeros += 1ul;
        }
    }

    seq_nr = 0;
    for (uint32_t i = 0; i < sequence_number_length; i++) {
        if (read_bit(this->sequence_number[i])) {
            seq_nr += 1ul << i;
        } else {
            zeros += 1ul;
        }
    }

    for (uint32_t i = 0; i < berger_code_size; i++) {
        if (read_bit(this->berger_code[i])) {
            zeros -= 1ul << i;
        }
    }

    if (zeros != 0) {
        return PhysicalLayerError::Bitflip;
    }

    return PhysicalLayerError::None;
}

template <typename Bit_T, size_t sequence_number_length>
Request<Bit_T, sequence_number_length>::Request(const std::array<Bit_T, size> &bits)
    : sequence_number(1),
      hadamard_code(hadamard_encode<sequence_number_length>(this->sequence_number)),
      encoded_sequence_number(bits){};

template <typename Bit_T, size_t sequence_number_length>
void Request<Bit_T, sequence_number_length>::refresh() noexcept {
    for (uint32_t i = 0; i < (1u << sequence_number_length); i++) {
        set_bit(this->encoded_sequence_number[i], this->hadamard_code & (1ul << i));
    }
}

template <typename Bit_T, size_t sequence_number_length>
PhysicalLayerError Request<Bit_T, sequence_number_length>::syn(uint64_t seq_nr) noexcept {
    if (seq_nr != this->sequence_number) {
        return PhysicalLayerError::Bitflip;
    }
    this->step();
    return PhysicalLayerError::None;
}

template <typename Bit_T, size_t sequence_number_length>
PhysicalLayerError Request<Bit_T, sequence_number_length>::ack(int64_t &diff) noexcept {
    uint64_t hadamard_code = 0;
    for (uint64_t i = 0; i < (1ul << sequence_number_length); i++) {
        hadamard_code += read_bit(this->encoded_sequence_number[i]) << i;
    }

    uint64_t decoded_seq_nr;
    if (hadamard_decode<sequence_number_length>(hadamard_code, decoded_seq_nr) !=
            PhysicalLayerError::None ||
        (1u << sequence_number_length) <= decoded_seq_nr || decoded_seq_nr == 0) {
        return PhysicalLayerError::Bitflip;
    }

    // calculate difference
    if (this->sequence_number <= decoded_seq_nr) {
        diff = decoded_seq_nr - this->sequence_number;
    } else {
        diff = decoded_seq_nr + (1u << sequence_number_length) - this->sequence_number;
        if (decoded_seq_nr < (1u << (sequence_number_length - 1)) &&
            (1u << (sequence_number_length - 1)) < this->sequence_number) {
            diff -= 1;
        }
    }
    if (1u << (sequence_number_length - 1) < diff) {
        diff -= 1u << sequence_number_length;
    }
    
    this->sequence_number = decoded_seq_nr;
    return PhysicalLayerError::None;
}

template <typename Bit_T, size_t sequence_number_length>
uint64_t Request<Bit_T, sequence_number_length>::current_sequence_number() noexcept {
    return this->sequence_number;
}

template <typename Bit_T, size_t sequence_number_length>
uint64_t Request<Bit_T, sequence_number_length>::next_sequence_number() noexcept {
    if (this->sequence_number + 1 == 1u << sequence_number_length) {
        return 1;
    }
    return this->sequence_number + 1;
}

template <typename Bit_T, size_t sequence_number_length>
void Request<Bit_T, sequence_number_length>::step() noexcept {
    this->sequence_number = this->next_sequence_number();
    this->hadamard_code = hadamard_encode<sequence_number_length>(this->sequence_number);
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length,
          typename Trace_T>
void PhysicalSender<Bit_T, data_length, sequence_number_length, Trace_T>::send(
    const void *buffer, size_t size) noexcept {

    this->trace.reserve(10 * size);

    uint64_t start = 0;
    auto buffer_ptr = reinterpret_cast<uintptr_t>(buffer);
    uintptr_t end_ptr = reinterpret_cast<uintptr_t>(buffer) + size;
    uint64_t consecutive_errors = 0;

    while (buffer_ptr < end_ptr) {

        uint64_t end = start + data_length;
        if (end_ptr * 8 < buffer_ptr * 8 + end) {
            end = start + (end_ptr * 8) - (buffer_ptr * 8);
        }

        this->packet.set(reinterpret_cast<const void *>(buffer_ptr), start, end,
                         this->request.current_sequence_number());

        int64_t diff = 0;
        auto status = this->request.ack(diff);

        if (status != PhysicalLayerError::None) {
            if (1000000 < consecutive_errors++) {
                std::cerr << "sender timed out at byte "
                          << buffer_ptr - reinterpret_cast<uintptr_t>(buffer)
                          << std::endl;
                this->trace.append(PhysicalLayerError::Timeout);
                break;
            }
            continue;
        } else {
            if(diff != 0){
                this->trace.append(status);
            }
            consecutive_errors = 0;
        }

        if (0 < static_cast<int64_t>(start) + static_cast<int64_t>(data_length) * diff) {
            start += data_length * diff;
        } else {
            start = 0;
        }

        while (8 <= start) {
            start -= 8;
            buffer_ptr++;
        }
    }

    this->trace.save_to_csv();
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length,
          typename Trace_T>
PhysicalLayerError
PhysicalReceiver<Bit_T, data_length, sequence_number_length, Trace_T>::recv_next(
    void *data, uint64_t start, uint64_t end) noexcept {

    this->request.refresh();
    // takes same duration as sending one package
    this->packet.refresh(); 

    for (auto retries = 0; retries < 1000000; retries++) {

        uint64_t seq_nr;

        if (this->packet.read(data, start, end, seq_nr) == PhysicalLayerError::None) {
            if (this->request.syn(seq_nr) == PhysicalLayerError::None) {
                this->trace.append(PhysicalLayerError::None);
                return PhysicalLayerError::None;
            } else {
                this->trace.append(PhysicalLayerError::Synchronization);
            }
        } else {
            this->trace.append(PhysicalLayerError::Bitflip);
        }
        this->request.refresh();
    }

    this->trace.append(PhysicalLayerError::Timeout);
    return PhysicalLayerError::Timeout;
}

template <typename Bit_T, size_t data_length, size_t sequence_number_length,
          typename Trace_T>
size_t PhysicalReceiver<Bit_T, data_length, sequence_number_length, Trace_T>::recv(
    void *buffer, size_t size) noexcept {
    this->trace.reserve(10 * size);

    uint64_t start = 0;
    auto sliding_window = reinterpret_cast<uintptr_t>(buffer);
    uintptr_t end_ptr = reinterpret_cast<uintptr_t>(buffer) + size;

    while (sliding_window < end_ptr) {

        uint64_t end = start + data_length;
        if (end_ptr * 8 < sliding_window * 8 + end) {
            end = start + (end_ptr * 8) - (sliding_window * 8);
        }

        if (this->recv_next(reinterpret_cast<void *>(sliding_window), start, end) !=
            PhysicalLayerError::None) {
            size_t received_bytes = sliding_window - reinterpret_cast<uintptr_t>(buffer);
            std::cout << "receiver timed out at byte " << received_bytes << std::endl;
            this->trace.save_to_csv();
            return received_bytes;
        }

        start += data_length;

        while (8 <= start) {
            start -= 8;
            sliding_window += 1;
        }
    }

    for (auto i = 0; i < 10000; i++) {
        this->request.refresh();
    }

    this->trace.save_to_csv();

    return size;
}
