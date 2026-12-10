// L1 tests for PinHasher (§E.4, DEC-023 C2). Each 20 000-iteration hash takes a few ms on
// the laptop; the real cost is measured on the Pi (N-8).
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>

#include "vigil/logic/PinHasher.hpp"

using namespace vigil;

namespace {

PinDigits pin(const char* digits) {
    PinDigits p;
    p.assign(digits, std::char_traits<char>::length(digits));
    return p;
}

std::array<std::uint8_t, 16> fixedSalt() {
    std::array<std::uint8_t, 16> s{};
    for (std::size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<std::uint8_t>(i);  // 00 01 02 ... 0f
    }
    return s;
}

std::string hex(const std::array<std::uint8_t, 32>& k) {
    static const char* d = "0123456789abcdef";
    std::string out;
    for (std::uint8_t b : k) {
        out.push_back(d[b >> 4]);
        out.push_back(d[b & 0x0F]);
    }
    return out;
}

}  // namespace

// H1 ---------------------------------------------------------------------------
TEST(PinHasher, MatchesIndependentReference) {
    // Reference computed outside OpenSSL, with Python:
    //   hashlib.pbkdf2_hmac('sha256', b'1234', bytes(range(16)), 20000, 32).hex()
    const PinHash h = PinHasher::derive(pin("1234"), fixedSalt(), 20000);
    EXPECT_EQ(hex(h.key), "dfada071ff247e6bec37736dbed1ba93a58af89aa081176a1a026cac038223be");
}

// H2 ---------------------------------------------------------------------------
TEST(PinHasher, VerifiesTheCorrectPin) {
    const PinHash h = PinHasher::hash(pin("4321"));
    EXPECT_EQ(h.iterations, PinHasher::kIterations);
    EXPECT_TRUE(PinHasher::verify(pin("4321"), h));
}

// H3 ---------------------------------------------------------------------------
TEST(PinHasher, RejectsAWrongPin) {
    const PinHash h = PinHasher::hash(pin("4321"));
    EXPECT_FALSE(PinHasher::verify(pin("4322"), h));
    EXPECT_FALSE(PinHasher::verify(pin("43210"), h));
    EXPECT_FALSE(PinHasher::verify(PinDigits{}, h));
}

// H4 ---------------------------------------------------------------------------
TEST(PinHasher, EachHashGetsANewSalt) {
    const PinHash a = PinHasher::hash(pin("1111"));
    const PinHash b = PinHasher::hash(pin("1111"));
    EXPECT_NE(a.salt, b.salt);  // same PIN, different stored values
    EXPECT_NE(a.key, b.key);
}

// H5 ---------------------------------------------------------------------------
TEST(PinHasher, FormatAndParseRoundTrip) {
    const PinHash h = PinHasher::hash(pin("5678"));
    const auto back = PinHasher::parse(PinHasher::format(h));
    ASSERT_TRUE(back.has_value());
    EXPECT_EQ(back->iterations, h.iterations);
    EXPECT_EQ(back->salt, h.salt);
    EXPECT_EQ(back->key, h.key);
    EXPECT_TRUE(PinHasher::verify(pin("5678"), *back));
}

// H6 ---------------------------------------------------------------------------
TEST(PinHasher, FormatIsTheStoredForm) {
    const PinHash h = PinHasher::derive(pin("1234"), fixedSalt(), 20000);
    EXPECT_EQ(PinHasher::format(h),
              "pbkdf2_sha256$20000$000102030405060708090a0b0c0d0e0f$"
              "dfada071ff247e6bec37736dbed1ba93a58af89aa081176a1a026cac038223be");
}

// H7 ---------------------------------------------------------------------------
TEST(PinHasher, ParseRejectsMalformedText) {
    const std::string salt = "000102030405060708090a0b0c0d0e0f";
    const std::string key = "dfada071ff247e6bec37736dbed1ba93a58af89aa081176a1a026cac038223be";
    EXPECT_TRUE(PinHasher::parse("pbkdf2_sha256$20000$" + salt + "$" + key).has_value());

    EXPECT_FALSE(PinHasher::parse("").has_value());
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha1$20000$" + salt + "$" + key).has_value());   // prefix
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$0$" + salt + "$" + key).has_value());     // 0 iterations
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$2000000$" + salt + "$" + key).has_value()); // too many
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$2x000$" + salt + "$" + key).has_value()); // not a number
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$20000$" + salt.substr(2) + "$" + key).has_value()); // short salt
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$20000$" + salt + "$" + key + "00").has_value());    // long hash
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$20000$" + salt + "$" + key.substr(0, 62) + "zz").has_value()); // not hex
    EXPECT_FALSE(PinHasher::parse("pbkdf2_sha256$20000$" + salt + key).has_value());      // missing '$'
}

// H8 ---------------------------------------------------------------------------
TEST(PinHasher, VerifyUsesTheStoredIterations) {
    // A hash stored with another iteration count still verifies after kIterations changes.
    const PinHash old = PinHasher::derive(pin("1234"), fixedSalt(), 1000);
    EXPECT_EQ(hex(old.key), "2240ea2a22754a3c4610356ef8e4d7acf25af2ac3d2d11866de97a8b7812c52c");
    EXPECT_TRUE(PinHasher::verify(pin("1234"), old));
    EXPECT_FALSE(PinHasher::verify(pin("1235"), old));
}
