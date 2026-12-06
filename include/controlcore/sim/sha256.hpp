#pragma once

// Compatibility header. SHA-256 is a shared cryptographic utility, not part of
// the simulator; the implementation lives in controlcore::crypto.
#include "controlcore/crypto/sha256.hpp"

namespace controlcore::sim {
using crypto::Sha256;
using crypto::sha256_hex;
}  // namespace controlcore::sim
