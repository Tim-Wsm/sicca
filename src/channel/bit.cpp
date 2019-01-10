#include "bit.hpp"

std::string to_string(PhysicalLayerError error) {
    switch (error) {
    case PhysicalLayerError::None:
        return "n"; // short for none
    case PhysicalLayerError::Timeout:
        return "t"; // short for timeout
    case PhysicalLayerError::Bitflip:
        return "b"; // short for bitflip
    case PhysicalLayerError::Synchronization:
        return "s"; // short for sync
    };
    return "";
}
