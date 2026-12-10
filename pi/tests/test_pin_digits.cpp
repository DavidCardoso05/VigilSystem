// L1 tests for PinDigits (DEC-023, C1b).
// Not testable here, by design: the wipe in the destructor (reading an object after its
// destruction is undefined behaviour). It is guaranteed by explicit_bzero() in the code.
#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "vigil/core/PinDigits.hpp"

using namespace vigil;

namespace {
std::string text(const PinDigits& p) { return std::string(p.data(), p.size()); }
}  // namespace

// P1 ---------------------------------------------------------------------------
TEST(PinDigits, AssignAcceptsUpToEightDigitsOnly) {
    PinDigits p;
    EXPECT_TRUE(p.empty());
    EXPECT_TRUE(p.assign("12345678", 8));
    EXPECT_EQ(text(p), "12345678");

    PinDigits tooLong;
    EXPECT_FALSE(tooLong.assign("123456789", 9));
    EXPECT_TRUE(tooLong.empty());

    PinDigits notDigits;
    EXPECT_FALSE(notDigits.assign("12a4", 4));
    EXPECT_FALSE(notDigits.assign("12#4", 4));
    EXPECT_TRUE(notDigits.empty());  // nothing stored on failure
}

// P2 ---------------------------------------------------------------------------
TEST(PinDigits, CopyKeepsTheDigits) {
    PinDigits a;
    ASSERT_TRUE(a.assign("2468", 4));
    const PinDigits b = a;  // BlockingQueue::tryPush copies the Event
    EXPECT_EQ(text(a), "2468");
    EXPECT_EQ(text(b), "2468");
}

// P3 ---------------------------------------------------------------------------
TEST(PinDigits, MoveConstructionWipesTheSource) {
    PinDigits a;
    ASSERT_TRUE(a.assign("1357", 4));
    PinDigits b = std::move(a);
    EXPECT_EQ(text(b), "1357");
    EXPECT_TRUE(a.empty());  // NOLINT(bugprone-use-after-move): the wipe is what we test
    for (std::size_t i = 0; i < PinDigits::kMax; ++i) {
        EXPECT_EQ(a.data()[i], '\0');
    }
}

// P4 ---------------------------------------------------------------------------
TEST(PinDigits, MoveAssignmentWipesTheSource) {
    // BlockingQueue::takeLocked() does item = std::move(buffer_[head_]): the slot is the source.
    PinDigits slot;
    ASSERT_TRUE(slot.assign("9876", 4));
    PinDigits taken;
    taken = std::move(slot);
    EXPECT_EQ(text(taken), "9876");
    EXPECT_TRUE(slot.empty());  // NOLINT(bugprone-use-after-move)
    for (std::size_t i = 0; i < PinDigits::kMax; ++i) {
        EXPECT_EQ(slot.data()[i], '\0');
    }
}
