#pragma once
// openStorage(): the start-up procedure of the database (Master Context §E.7, steps 5-6). It
// always returns a usable database and a usable PIN: the alarm never refuses to start
// because of the SD card.
//
//   file good                    -> use it; armed state and PIN restored
//   no file (first boot)         -> directory and database created, default PIN stored
//   contents corrupt             -> moved to <path>.corrupt-<time>, new database, default PIN,
//                                   fault
//   cannot be opened or created  -> temporary database in memory, default PIN, fault; the file,
//                                   if any, is not touched (a full or read-only card does not
//                                   mean that the data is bad)
//   good, but no valid PIN       -> default PIN stored again
//
// Called once by main, before the threads exist. Writes to syslog; never the PIN itself.

#include <memory>
#include <string>

#include "vigil/core/PinDigits.hpp"
#include "vigil/core/PinHash.hpp"
#include "vigil/storage/Database.hpp"

namespace vigil {

struct Storage {
    std::unique_ptr<Database> db;  // never null
    PinHash pin;                   // the PIN in use
    bool armed = false;            // the last ARMED/DISARMED event was ARMED
    bool fault = false;            // main reports FAULT(DATABASE)
};

// Throws only if not even a database in memory can be created, or if the default PIN cannot be
// hashed (no random bytes, no memory): nothing can work then.
Storage openStorage(const std::string& path, const PinDigits& defaultPin);

}  // namespace vigil
