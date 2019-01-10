/**
 * @file physical_layer.hpp
 * @author Tim 
 * @brief Holds functions and classes used for one individual channel.
 */

#pragma once

#include <cstdint>

#include "bit.hpp"
#include "hadamard.hpp"

#include "trace.hpp"

/**
 * @brief calculates log2 such that it can be used as a constexpr
 *
 * @param n the value
 * @return constexpr size_t the result of a log2 on the input value
 */
constexpr size_t log2(size_t n) noexcept { return ((n < 2) ? 0 : 1 + log2(n / 2)); }

/**
 * @brief statically returns a slice of an array
 *
 * @tparam start startpoint of the slice in the input array
 * @tparam end endpoint of the slice in the input array
 * @tparam T Type of the content of the array
 * @tparam N amount of elements in the array
 * @param array
 * @return std::array<T, end - start> slice of the input array
 */
template <size_t start, size_t end, typename T, size_t N>
std::array<T, end - start> split_array(std::array<T, N> const &array) {
    std::array<T, end - start> result{};
    std::move(array.begin() + start, array.begin() + end, result.begin());
    return result;
}

/**
 * @brief Represents the encoding of a single PhysicalPackage.
 *
 * @tparam Bit_T Type of a single bit in the package
 * @tparam data_length amount of bits that encode the data of the package
 * @tparam sequence_number_length amount of bits that encode the sequence number
 */
template <typename Bit_T, size_t data_length, size_t sequence_number_length>
class PhysicalPacket {
  public:
    /**
     * @brief amount of bits that are needed to encode the whole package
     */
    static constexpr size_t size = data_length + sequence_number_length +
                                   log2(data_length + sequence_number_length) + 1;

    /**
     * @brief Construct a new Physical Packet object
     *
     * @param bits array of bits that get modified to encode/decode the package
     */
    explicit PhysicalPacket(const std::array<Bit_T, size> &bits);

    /**
     * @brief encodes the package into the underlying bits
     *
     * @param buffer pointer to constant data that is going to be encoded
     * @param start position in the first byte in bits
     * @param end position in bits
     * @param seq_nr sequence number of the encoded package
     */
    void set(const void *buffer, uint64_t start, uint64_t end, uint64_t seq_nr) noexcept;

    /**
     * @brief decodes the package from the underlying bits
     *
     * @param pointer that will contain the decoded data in the lower bits
     * @param start position in the first byte in bits
     * @param end position in bits
     * @param seq_nr reference to memory that will contain the sequence number
     * @return PhysicalLayerError Bitflip if a bitflip gets detected else None
     */
    PhysicalLayerError read(void *buffer, uint64_t start, uint64_t end,
                            uint64_t &seq_nr) noexcept;

    void refresh() noexcept;

  private:
    /**
     * @brief array of bits that will get modified to encode the data
     */
    std::array<Bit_T, data_length> data;

    /**
     * @brief array of bits that will get modified to encode the sequence number
     */
    std::array<Bit_T, sequence_number_length> sequence_number;

    /**
     * @brief amount of bits that are needed to encode the berger code
     */
    static const size_t berger_code_size = log2(data_length + sequence_number_length) + 1;

    /**
     * @brief array of bits that will get modified to encode the berger code
     */
    std::array<Bit_T, berger_code_size> berger_code;
};

/**
 * @brief Represents the encoding of a single Request.
 *
 * @tparam Bit_T Type of a single bit in the package
 * @tparam sequence_number_length amount of bits that encode the sequence number
 */
template <typename Bit_T, size_t sequence_number_length> class Request {

    static_assert(1 < sequence_number_length,
                  "the sequence number needs at least two bits");

  public:
    /**
     * @brief amount of bits that are needed to encode the request
     *
     * The request only consists of the hadamard encoding of the sequence number.
     * For a sequence number consisting of k bits the encoding is 2^k bits long.
     */
    static const size_t size = 1u << sequence_number_length;

    /**
     * @brief Construct a new Request object
     *
     * @param bits array of bits that get modified to encode/decode the package
     */
    explicit Request(const std::array<Bit_T, size> &bits);

    /**
     * @brief Validates sequence number from the last package. On success the
     * next sequence number is encoded in the cache to request the next package.
     *
     * @param seq_nr holds the sequence number from the package
     * @return PhysicalLayerError
     */
    PhysicalLayerError syn(uint64_t seq_nr) noexcept;

    /**
     * @brief decodes the sequence number from the cache. On success the
     * difference to the current sequence number is returned.
     *
     * @param diff will hold the difference between the last and next sequence number
     * @return PhysicalLayerError
     */
    PhysicalLayerError ack(int64_t &diff) noexcept;

    /**
     * @brief refreshes the current request by modifying the bits again.
     */
    void refresh() noexcept;

    /**
     * @brief getter method for sequence number
     *
     * @return uint64_t  the current sequence number
     */
    uint64_t current_sequence_number() noexcept;

  private:
    /**
     * @brief returns the next sequence number
     *
     * @return uint64_t sequence_number + 1 or 1 if larger than 2^sequence_number_length
     */
    uint64_t next_sequence_number() noexcept;

    /**
     * @brief sets sequence number to next sequence number
     */
    void step() noexcept;

    /**
     * @brief plaintext of currently encoded sequence number
     */
    uint64_t sequence_number;

    /**
     * @brief hadamard encoding of current sequence number
     */
    uint64_t hadamard_code;

    /**
     * @brief Array of bits that will get modified to encode the request
     */
    std::array<Bit_T, size> encoded_sequence_number;
};

/**
 * @brief Builds a covert channel to send data.
 *
 * @tparam Bit_T Type of a single bit in the package
 * @tparam data_length amount of bits that encode the data of the package
 * @tparam sequence_number_length amount of bits that encode the sequence number
 * @tparam Trace_T the type of the trace, defaults to DummyTrace which does nothing
 */
template <typename Bit_T, size_t data_length, size_t sequence_number_length,
          typename Trace_T = DummyTrace<PhysicalLayerError>>
class PhysicalSender {
    using Packet_T = PhysicalPacket<Bit_T, data_length, sequence_number_length>;
    using Request_T = Request<Bit_T, sequence_number_length>;

  public:
    static const size_t size = Packet_T::size + Request_T::size;

    /**
     * @brief Construct a new PhysicalSender object
     *
     * @param bits array of bits that get modified to encode the message
     */
    explicit PhysicalSender(
        const std::array<Bit_T, Packet_T::size + Request_T::size> &bits)
        : packet(split_array<0, Packet_T::size>(bits)),
          request(split_array<Packet_T::size, Packet_T::size + Request_T::size>(bits)) {}

    /**
     * @brief send a fixed amount of packages
     *
     * @param buffer buffer which will get send
     * @param size of the buffer
     */
    void send(const void *buffer, size_t size) noexcept;

  private:
    /**
     * @brief encoding of the package
     */
    Packet_T packet;

    /**
     * @brief encoding of the request
     */
    Request_T request;

    /**
     * @brief tracks the behaviour of the sequence number during the send operation
     */
    Trace_T trace{"sender_trace.csv"};
};

/**
 * @brief Builds a covert channel in order to receive data.
 *
 * @tparam Bit_T Type of a single bit in the package
 * @tparam data_length amount of bits that encode the data of the package
 * @tparam sequence_number_length amount of bits that encode the sequence number
 * @tparam Trace_T the type of the trace, defaults to DummyTrace which does nothing
 */
template <typename Bit_T, size_t data_length, size_t sequence_number_length,
          typename Trace_T = DummyTrace<PhysicalLayerError>>
class PhysicalReceiver {
    using Packet_T = PhysicalPacket<Bit_T, data_length, sequence_number_length>;
    using Request_T = Request<Bit_T, sequence_number_length>;

  public:
    static const size_t size = Packet_T::size + Request_T::size;

    /**
     * @brief Construct a new Physical Receiver object
     *
     * @param bits array of bits that get measured to decode the message
     */
    explicit PhysicalReceiver(const std::array<Bit_T, size> &bits)
        : packet(split_array<0, Packet_T::size>(bits)),
          request(split_array<Packet_T::size, Packet_T::size + Request_T::size>(bits)),
          trace("receiver_trace.csv"){};

    /**
     * @brief receive a single package
     *
     * @param data pointer that will contain the decoded data in the lower bits
     * @param start position in the first byte in bits
     * @param end position in bits
     *
     * @return PhysicalLayerError if a timeout happens
     */
    PhysicalLayerError recv_next(void *data, uint64_t start, uint64_t end) noexcept;

    /**
     * @brief receive multiple packages
     *
     * @param buffer location where the  received data gets saved
     * @param size count of packages that will get received
     *
     * @return size_t the amount of received bytes
     */
    size_t recv(void *buffer, size_t size) noexcept;

  private:
    /**
     * @brief encoding of the package
     */
    Packet_T packet;

    /**
     * @brief encoding of the request
     */
    Request_T request;

    /**
     * @brief tracks events that happen during recv operation
     */
    Trace_T trace{"receiver_trace.csv"};
};

#include "physical_layer.in.hpp"
