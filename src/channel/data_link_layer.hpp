/**
 * @file data_link_layer.hpp
 * @author Tim 
 * @brief Holds the components of the channel which enable concurrent sending and
 * receiving.
 */
#pragma once

#include "physical_layer.hpp"
#include <vector>

/**
 * @brief Calculates how the data gets sliced between all channels.
 *
 * @tparam parallel_channels amount of channels
 * @tparam data_length width of each channel
 * @param channel_id id of the current channel
 * @param buffer pointer to the buffer
 * @param size size of the buffer
 * @return std::tuple<void *, size_t> pointer to the start of the
 *         slice, size of the slice
 */
template <size_t parallel_channels, size_t data_length>
std::tuple<void *, size_t> calculate_slice(size_t channel_id, const void *buffer,
                                           size_t size);

/**
 * @brief Sender of a simultaneous cache-based covert-channel.
 *
 * @tparam Bit_T type of a single bit that is used for encoding
 * @tparam parallel_channels amount of channels that will run in parallel
 * @tparam data_length amount of bits that will be used by a single channel to encode data
 * @tparam sequence_number_length amount of bits that will be used by a single channel to
 *                                encode the sequence number
 * @tparam Trace_T the type of the trace, defaults to DummyTrace which does nothing
 */
template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length,
          typename Trace_T = DummyTrace<PhysicalLayerError>>
class ParallelSender {
    /**
     * @brief type of a single sender which compose the simultaneous channel
     */
    using Sender_T = PhysicalSender<Bit_T, data_length, sequence_number_length, Trace_T>;

  public:
    /**
     * @brief total amount of bits needed for the simultaneous cache-based covert-channel
     */
    static const size_t size = Sender_T::size * parallel_channels;

    /**
     * @brief Construct a new Parallel Sender object
     * The constructor will block until a connection with a receiver has been established.
     */
    explicit ParallelSender();

    /**
     * @brief send a buffer over the simultaneous cache-based covert-channel
     *
     * @param buffer the data that is going to be send
     * @param size of the buffer that is going to be send
     */
    void send(const void *buffer, size_t size);

  private:
    /**
     * @brief holds the individual senders
     */
    std::vector<Sender_T> channels;
    /**
     * @brief holds the bits as their lifetime is bound to the lifetime of the factory
     */
    BitFactory<Bit_T> factory;
};

/**
 * @brief Receiver of a simultaneous cache-based covert-channel.
 *
 * @tparam Bit_T type of a single bit that is used for encoding
 * @tparam parallel_channels amount of channels that will run in parallel
 * @tparam data_length amount of bits that will be used by a single channel to encode data
 * @tparam sequence_number_length amount of bits that will be used by a single channel to
 *                                encode the sequence number
 * @tparam Trace_T the type of the trace, defaults to DummyTrace which does nothing
 */
template <typename Bit_T, size_t parallel_channels, size_t data_length,
          size_t sequence_number_length,
          typename Trace_T = DummyTrace<PhysicalLayerError>>
class ParallelReceiver {
    using Receiver_T =
        PhysicalReceiver<Bit_T, data_length, sequence_number_length, Trace_T>;

  public:
    /**
     * @brief total amount of bits needed for the simultaneous cache-based covert-channel
     */
    static const size_t size = Receiver_T::size * parallel_channels;

    /**
     * @brief Construct a new Parallel Receiver object
     * The constructor will block until a connection with a sender has been established.
     */
    explicit ParallelReceiver();

    /**
     * @brief receive data over the simultaneous cache-based covert-channel
     *
     * @param buffer location where the result will be written
     * @param size maximum amount of bytes read from the channel
     * @return size_t the actual amount of bytes received
     */
    size_t recv(void *buffer, size_t size);

  private:
    /**
     * @brief holds the individual receivers
     */
    std::vector<Receiver_T> channels;
    /**
     * @brief holds the bits as their lifetime is bound to the lifetime of the factory
     */
    BitFactory<Bit_T> factory;
};

#include "data_link_layer.in.hpp"
