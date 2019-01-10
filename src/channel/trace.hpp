/**
 * @file trace.hpp
 * @author Tim
 * @brief Holds a classes used to create an event trace.
 */

#pragma once

#include "sys_info.hpp"
#include <fstream>
#include <string>
#include <vector>

/**
 * @brief Captures an Event Trace in combination with the TSC Timestamp
 *
 * @tparam Event type of a single event of the trace
 *      (has to support std::string to_string())
 */
template <typename Event> class Trace {
  public:
    /**
     * @brief Construct a new Trace object
     *
     * @param path to the resulting csv file
     */
    explicit Trace(std::string path) : file_name(std::move(path)), vec(){};

    /**
     * @brief appends one event at the end of the trace
     *
     * @tparam T type to bind a universal reference to the event
     * @param event the event that is going to be added
     */
    template <typename T> void append(T &&event) {
        this->vec.emplace_back(std::make_pair(rdtsc(), event));
    };

    /**
     * @brief reserves memory for the trace in order to decrease reallocations
     *
     * @param count amount of elements for which place is reserved
     */
    void reserve(uint64_t count) { this->vec.reserve(count); };

    /**
     * @brief saves the trace the csv file specified in the constructor
     */
    void save_to_csv() {
        std::ofstream file(this->file_name, std::ofstream::out | std::ofstream::app);
        file << "t, e" << std::endl;
        for (auto [timestamp, event] : this->vec) {
            using namespace std; // NOLINT (to allow userdefined and std to_string)
            file << to_string(timestamp) << "," << to_string(event) << endl;
        }
    };

  private:
    /**
     * @brief location of the output csv file
     */
    std::string file_name;
    /**
     * @brief vector that stores the events in the order they occurred
     */
    std::vector<std::tuple<uint64_t, Event>> vec;
};

/**
 * @brief dummy type to insert if no trace should be created
 */
template <typename Event> class DummyTrace {
  public:
    /**
     * @brief Construct a new Dummy Trace object
     */
    explicit DummyTrace(std::string /*path*/){};
    /**
     * @brief does nothing
     *
     * @tparam T type of the event
     */
    template <typename T> void append(T && /*event*/){};
    /**
     * @brief does nothing
     */
    inline void reserve(uint64_t /*count*/){};
    /**
     * @brief does nothing
     */
    inline void save_to_csv(){};
};
