#include "timings.hpp"

void write_to_csv(const std::vector<uint64_t> &one_timings,
                  const std::vector<uint64_t> &zero_timings, uint64_t size,
                  uint64_t channels, std::ofstream &csv_file) {

    if (one_timings.size() != zero_timings.size()) {
        std::cerr << "write_to_csv expects vectors with the same length" << std::endl
                  << "one timings size:  " << one_timings.size() << std::endl
                  << "zero timings size: " << zero_timings.size() << std::endl
                  << "size " << size << " channels " << channels << std::endl;
        abort();
    }

    for (auto i = 0ul; i < one_timings.size(); i++) {
        csv_file << one_timings.at(i) << "," << zero_timings.at(i) << "," << channels
                 << "," << size << std::endl;
    }
}

std::vector<uint64_t> gen_bucket_list(const std::vector<uint64_t> &timings) {
    std::vector<uint64_t> bucket_list;
    for (auto timing : timings) {
        if (timing < 5000) {
            while (bucket_list.size() <= timing) {
                bucket_list.push_back(0ul);
            }
            bucket_list.at(timing) = bucket_list.at(timing) + 1;
        }
    }

    return bucket_list;
}

std::vector<double> gen_errors_one(const std::vector<uint64_t> &bucket_list) {
    uint64_t total_measurements = 0;

    for (auto bucket : bucket_list) {
        total_measurements += bucket;
    }

    std::vector<double> error(bucket_list.size());

    uint64_t smaller_equal_measurements = 0;
    for (uint64_t threshold = 0; threshold < bucket_list.size(); threshold++) {
        smaller_equal_measurements += bucket_list.at(threshold);
        error.at(threshold) =
            smaller_equal_measurements / static_cast<double>(total_measurements);
    }

    return error;
}

std::vector<double> gen_errors_zero(const std::vector<uint64_t> &bucket_list) {
    uint64_t total_measurements = 0;

    for (auto bucket : bucket_list) {
        total_measurements += bucket;
    }

    std::vector<double> error(bucket_list.size());

    uint64_t bigger_measurements = 0;
    for (int64_t threshold = bucket_list.size() - 1; 0 <= threshold; threshold--) {
        error.at(threshold) =
            bigger_measurements / static_cast<double>(total_measurements);
        bigger_measurements += bucket_list.at(threshold);
    }

    return error;
}

void error_table_to_csv(const std::vector<uint64_t> &one_timings,
                        const std::vector<uint64_t> &zero_timings, uint64_t size,
                        uint64_t channels, std::ofstream &error_table_file,
                        std::ofstream & /*histogram_file*/) {
    std::vector<uint64_t> one_bucket_list;
    std::vector<uint64_t> zero_bucket_list;
    std::vector<double> one_errors;
    std::vector<double> zero_errors;

    auto one_thread = std::thread([&] {
        one_bucket_list = gen_bucket_list(one_timings);
        one_errors = gen_errors_one(one_bucket_list);
    });

    auto zero_thread = std::thread([&] {
        zero_bucket_list = gen_bucket_list(zero_timings);
        zero_errors = gen_errors_zero(zero_bucket_list);
    });
    one_thread.join();
    zero_thread.join();

    std::vector<double> combined_errors;
    uint64_t i = 0;
    for (; i < one_errors.size() && i < zero_errors.size(); i++) {
        combined_errors.push_back((one_errors.at(i) + zero_errors.at(i)) / 2.0);
    }
    for (; i < one_errors.size(); i++) {
        combined_errors.push_back(one_errors.at(i) / 2.0);
    }
    for (; i < zero_errors.size(); i++) {
        combined_errors.push_back((zero_errors.at(i) + 1.0) / 2.0);
    }

    double smallest_error = 10.0;
    uint64_t best_threshold = 0;
    for (uint64_t threshold = 0; threshold < combined_errors.size(); threshold++) {
        if (combined_errors.at(threshold) < smallest_error) {
            smallest_error = combined_errors.at(threshold);
            best_threshold = threshold;
        }
    }

    error_table_file << size << ",\"" << channels << "\"," << smallest_error << ","
                     << best_threshold << std::endl;

    /*
    for (uint64_t threshold = 0; threshold < one_bucket_list.size(); threshold++) {
        histogram_file << size << "," << channels << ",\"one\"," << threshold << ","
                       << one_bucket_list.at(threshold) << "," << one_errors.at(threshold)
                       << std::endl;
    }
    for (uint64_t threshold = 0; threshold < zero_bucket_list.size(); threshold++) {
        histogram_file << size << "," << channels << ",\"zero\"," << threshold << ","
                       << zero_bucket_list.at(threshold) << ","
                       << zero_errors.at(threshold) << std::endl;
    }
    for (uint64_t threshold = 0;
         threshold < zero_bucket_list.size() && threshold < one_bucket_list.size();
         threshold++) {
        histogram_file << size << "," << channels << ",\"combined\"," << threshold << ","
                       << zero_bucket_list.at(threshold) + one_bucket_list.at(threshold)
                       << "," << combined_errors.at(threshold) << std::endl;
    }
    */
}
