/**
 * @file hadamard.hpp
 * @author Tim 
 * @brief Holds functions and structs used to generate Hadamard matrices at
 * compile time and use them for encoding and decoding at runtime.
 */
#pragma once
#include "bit.hpp"
#include "physical_layer.hpp"

#include <algorithm>
#include <array>

/*\cond */
template <size_t... Is> struct seq {};
template <size_t N, size_t... Is> struct gen_seq : gen_seq<N - 1, N - 1, Is...> {};
template <size_t... Is> struct gen_seq<0, Is...> : seq<Is...> {};

template <size_t size> using hadamard_t = std::array<uint64_t, size>;

template <typename T, size_t size, size_t... I1, size_t... I2>
constexpr std::array<T, size * 2>
merge_horizontal(const std::array<T, size> &a1, const std::array<T, size> &a2,
                 seq<I1...> /*unused*/, seq<I2...> /*unused*/) {
    return {a1[I1]..., a2[I2]...};
}

template <typename T, size_t size>
constexpr std::array<T, size * 2> merge_horizontal(const std::array<T, size> &a1,
                                                   const std::array<T, size> &a2) {
    return merge_horizontal(a1, a2, gen_seq<size>{}, gen_seq<size>{});
}

template <size_t size> constexpr uint64_t concat_code(uint64_t lhs, uint64_t rhs) {
    uint64_t out = lhs;
    for (size_t i = size; i != 0; i--) {
        out <<= 1;
        out += static_cast<bool>(rhs & (1ul << (i - 1)));
    }
    return out;
}

template <size_t size, size_t... Is>
constexpr std::array<uint64_t, size> merge_vertical(hadamard_t<size> const &lhs,
                                                    hadamard_t<size> const &rhs,
                                                    seq<Is...> /*unused*/) {
    return {{concat_code<size>(lhs[Is], rhs[Is])...}};
}

template <size_t size>
constexpr std::array<uint64_t, size> merge_vertical(hadamard_t<size> const &lhs,
                                                    hadamard_t<size> const &rhs) {
    return merge_vertical(lhs, rhs, gen_seq<size>{});
}

template <size_t size> constexpr uint64_t negate_code(uint64_t val) { return ~val; }

template <size_t size, size_t... Is>
constexpr hadamard_t<size> negate_matrix(hadamard_t<size> const &mat,
                                         seq<Is...> /* unused */) {
    return {{negate_code<size>(mat[Is])...}};
}

template <size_t size>
constexpr hadamard_t<size> negate_matrix(hadamard_t<size> const &mat) {
    return negate_matrix(mat, gen_seq<size>{});
}

/**
 * H(1) =   [1]
 * H(2) =   [1, 1]
 *          [1,-1]
 * H(2^k) = [H(2^(k-1)), H(2^(k-1))]
 *          [H(2^(k-1)),-H(2^(k-1))]
 */
template <size_t size> constexpr hadamard_t<size> hadamard() {
    static_assert((size & (size - 1)) == 0, "size has to be a power of two");
    return merge_horizontal(
        merge_vertical(hadamard<(size / 2)>(), hadamard<(size / 2)>()),
        merge_vertical(hadamard<(size / 2)>(), negate_matrix(hadamard<(size / 2)>())));
}

template <> constexpr hadamard_t<2> hadamard() { return hadamard_t<2>{0b11, 0b10}; }

template <> constexpr hadamard_t<1> hadamard() { return hadamard_t<1>{0b1}; }

/**
 * C = [ H ]
 *     [-H ]
 */
template <size_t size> constexpr std::array<uint64_t, size * 2> hadamard_codes() {
    return merge_horizontal(hadamard<size>(), negate_matrix(hadamard<size>()));
}
/*\endcond */

/**
 * @brief Hadamard encodes a value
 *
 * @tparam size of the Hadamard code
 * @param value that is going to be encoded
 * @return uint64_t the encoded value
 */
template <size_t size> uint64_t hadamard_encode(uint64_t value) noexcept {
    constexpr auto codes = hadamard_codes<(1ul << size)>();
    return codes[value];
}

/**
 * @brief decodes a Hadamard encoded value
 *
 * @tparam size of the Hadamard code
 * @param encoded_value
 * @param value will hold the decoded value if the operation was succesfull
 * @return PhysicalLayerError
 */
template <size_t size>
PhysicalLayerError hadamard_decode(uint64_t encoded_value, uint64_t &value) noexcept {
    constexpr auto codes = hadamard_codes<(1ul << size)>();
    auto iter = std::find(codes.begin(), codes.end(), encoded_value);
    if (iter == codes.end()) {
        return PhysicalLayerError::Bitflip;
    } else {
        value = std::distance(codes.begin(), iter);
        return PhysicalLayerError::None;
    }
}
