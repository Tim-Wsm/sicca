#include <cstring>
#include <fstream>
#include <iostream>

#include "data_link_layer.hpp"
#include "prime_and_probe.hpp"

// settings used for the attack
using Bit_T = PrimeAndProbe;
static const auto data_length = 16;
static const auto sequence_number_length = 3;
static const auto parallel_channel = 2;

void print_usage() { std::cout << "usage: send STRING | receive AMOUNT" << std::endl; }

int main(int argc, char *argv[]) {
    if (argc != 3) {
        print_usage();
        exit(EXIT_FAILURE);
    }

    std::string choice(argv[1]);
    if (choice == "send") {

        // determine size of the file which is going to be send
        std::ifstream file(argv[2], std::ios::binary | std::ios::in);
        std::vector<char> buffer((std::istreambuf_iterator<char>(file)),
                                 std::istreambuf_iterator<char>());
        uint64_t size = buffer.size() * sizeof(decltype(buffer.back()));

        if ((1ul << 30) < size) {
            std::cerr << "buffer is to big to send in one piece" << std::endl;
        }

        // initialize sender
        // this blocks until a connection with a receiver has been established
        ParallelSender<Bit_T, parallel_channel, data_length, sequence_number_length>
            sender;

        // send file size
        std::cerr << "sending size " << size << std::endl;
        sender.send(&size, sizeof(uint64_t));
        std::cerr << "sending " << size << " bytes of data" << std::endl;

        // send data
        sender.send(buffer.data(), size);

    } else if (choice == "receive") {
        // init receiver
        // this blocks until a connection with a sender has been established
        ParallelReceiver<Bit_T, parallel_channel, data_length, sequence_number_length>
            receiver;

        // receiver file size
        uint64_t size;
        receiver.recv(&size, sizeof(uint64_t));

        if ((1ul << 30) < size) {
            std::cerr << "buffer is to big to receive (" << size << " bytes)"
                      << std::endl;
        }

        std::cerr << "receiving " << size << " bytes of data" << std::endl;
        // init buffer with enough space and receive the data
        std::vector<char> buffer(size);
        receiver.recv(buffer.data(), size);

        // save the data to a file
        std::ofstream file(argv[2], std::ios::binary | std::ios::out);
        std::copy(buffer.begin(), buffer.end(), std::ostreambuf_iterator<char>(file));
    } else {
        print_usage();
        exit(EXIT_FAILURE);
    }
}
