#include <bitset>
#include <fstream>
#include <iostream>

void print_usage() { std::cout << "USAGE: ./bitdiff FILE1 FILE2" << std::endl; }

int main(int argc, char *argv[]) {
    if (argc != 3) {
        print_usage();
        abort();
    }

    std::ifstream lhs_file(argv[1], std::ios::binary | std::ios::in);
    std::ifstream rhs_file(argv[2], std::ios::binary | std::ios::in);

    uint64_t error = 0;
    uint64_t correct = 0;
    while (true) {
        char lhs_byte;
        lhs_file.read(&lhs_byte, 1);

        char rhs_byte;
        rhs_file.read(&rhs_byte, 1);

        if (!lhs_file && !rhs_file) {
            break;
        }

        if (!lhs_file || !rhs_file) {
            error += 8;
            continue;
        }

        std::bitset<8> lhs_bitset(lhs_byte);
        std::bitset<8> rhs_bitset(rhs_byte);

        for (auto i = 0; i < 8; i++) {
            if (lhs_bitset[i] == rhs_bitset[i]) {
                correct++;
            } else {
                error++;
            }
        }
    }

    auto accuracy = correct / static_cast<double>(error + correct) * 100;
    std::cout << "the files differ in " << error << " bits" << std::endl;
    std::cout << "the files are " << accuracy << "% equal" << std::endl;
}
