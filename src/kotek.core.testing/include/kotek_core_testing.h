#pragma once

// kotek.core.testing native contract (C++11/VS2013, bounded storage):
// - TEST/TEST_F/TEST_P, testing::Types + TYPED_TEST, fixtures, assertions,
//   streaming diagnostics, filters, repeat, deterministic shuffle, disabled
//   tests, Values/ValuesIn/Range/Bool/pairwise Combine (32 parameters maximum).
// - MOCK_METHOD with 0..4 arguments, ON_CALL/EXPECT_CALL, Times cardinalities,
//   InSequence/Sequence, WillOnce/WillRepeatedly/WillByDefault, RetiresOnSaturation.
//   Matchers: _, Eq/Ne/Lt/Le/Gt/Ge/Not, IsNull/NotNull, HasSubstr/StartsWith/
//   EndsWith. Actions: Return, Invoke, DoAll (2..4), SaveArg, SetArgPointee.
//   EXPECT_THAT/ASSERT_THAT use the same bounded matcher models.
// - EXPECT_DEATH/ASSERT_DEATH and EXPECT_EXIT/ASSERT_EXIT spawn the same binary
//   on Windows and Linux, wait at most 30 seconds, capture 8192 output bytes,
//   and support ExitedWithCode plus KilledBySignal on POSIX. Death-test children
//   disable only ASan/LSan leak detection so an intentional exit keeps its
//   status; the parent remains fully instrumented. The bounded regex
//   supports ^, $, ., *, +, ?, character classes, alternation and escapes;
//   capture groups/backreferences are not supported.
//
// Deliberately unsupported extensions: legacy MOCK_METHODn / MOCK_CONST_METHODn,
// MOCK_METHOD with more than four arguments or named argument declarations,
// TYPED_TEST_P and custom type-name generators, mock policies, additional
// matcher/action models, XML/JSON listeners, custom test environments/listeners,
// and death tests on non-Linux POSIX targets. No feature silently allocates when
// a fixed capacity is exceeded: registration/parameter expansion reports a test
// failure; oversized matcher/action models fail at compile time. Mock support is
// available explicitly through `include/kotek_mocking.h`.

#include "kotek_testing.h"
