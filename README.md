# Motivation

This is an implementation of a simultaneous cache-based covert channel attack
(SiCCA). 


# Code Structure

The code is split into four parts.
1. The implementation of a SiCCA located in [src/](./src/):  
   A generic simultaneous cache based covert channel is implemented in
   [src/channel](./src/channel) based on generic bits defined in
   [src/channel/bits.hpp](./src/channel/bits.hpp). Furthermore the
   implementation of the SiCCA can be varied in the amount of parallel channels,
   the package size and the amounts of bits used for the sequence number.
   Concrete implementations for generic bits can be found in found in
   [src/channel](./src/exploit), which are for the Prime&Probe, the
   Flush&Reload, and the Flush&Flush approach. A small example program which
   conducts a SiCCA is located in [src/main.cpp](./src/main.cpp)

1. Benchmarks for the evaluation of the implementation in [bench/](./bench/):  
   This code is used for the evaluation of the implementation. Four different
   aspects can be analyzed. The memory latency behavior of the different
   approaches, the raw transmission speed, the dropped packages, and the timing
   behavior of different parts of the send and receive functions.
   

1. Unit and integration tests for the implementation in [test/](./test/):  
   The tests were mainly used during development and are based on the gtest
   framework. A known bug is that the tests can only be executed individually
   due to certain unresolved race conditions.

1. Various scripts used to configure the system and for the evaluation in
   [tools/](./tools/):  
   The folder contains Bash and Python scripts used for preparing the system
   before the benchmarks. Additionally, it holds R scripts for visualizing the
   csv data produced by the benchmarks

# Compilation

In order to compile the code the following dependencies have to be installed:
* c++ compiler with c++17 support 
* cmake and make
* git (for fetching the gtest source files)
* doxygen (for generating the documentation)

Initially, to generate the make file and to fetch gtest, cmake has to be
executed:
```
cmake .
```
Now the following build targets are available:

|target   |action                                       |
|---------|---------------------------------------------|
|SiCCA.out| builds the executable for the example attack|
|bench.out| builds the executable for the evaluation    |
|tests.out| builds the executable for the tests         |
|format   | formats all source files                    |
|tidy     | analyses the source code with clang-tidy    |
|doc      | generates the documentation with doxygen    |
