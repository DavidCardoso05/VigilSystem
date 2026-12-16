#pragma once
// PinStore: the single PIN_CONFIG row, which holds the PIN hash in its text form. Only a
// PinHash goes in or out, so an invalid text can never be stored; the text form belongs to
// PinHasher. The row is never published and its content is never logged.
//
// Errors: no public function throws. A failure is written to syslog and reported by the
// return value. Not thread-safe: used by one thread at a time, like its Database.

#include <optional>

#include "vigil/core/PinHash.hpp"
#include "vigil/storage/Database.hpp"

namespace vigil {

class PinStore {
public:
    // Keeps only the reference; the database must outlive the store.
    explicit PinStore(Database& db) : db_(db) {}

    // The stored hash. nullopt: no row yet, a malformed text, or the read failed.
    std::optional<PinHash> load() noexcept;

    // Stores `hash` as the one PIN (inserted the first time, replaced afterwards), stamped
    // with the current wall-clock time. Used for the default PIN and for a PIN change.
    bool save(const PinHash& hash) noexcept;

private:
    Database& db_;
};

}  // namespace vigil
