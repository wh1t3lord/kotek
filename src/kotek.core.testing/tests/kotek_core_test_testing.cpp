#include <kotek.core.testing/include/kotek_core_testing.h>
#include <kotek.core.testing/include/kotek_mocking.h>
#include <csignal>
#ifdef _WIN32
	#include <windows.h>
#endif

namespace
{
	void zircon_test_write_death_marker(void)
	{
#ifdef _WIN32
		// Each statically linked CRT owns its stderr FILE*. Write through the
		// inherited OS handle so the parent captures markers from game DLLs too.
		const char marker[] = "fatal marker 42\n";
		DWORD written = 0;
		WriteFile(GetStdHandle(STD_ERROR_HANDLE), marker,
			static_cast<DWORD>(sizeof(marker) - 1), &written, nullptr);
#else
		std::fprintf(stderr, "fatal marker 42\n");
		std::fflush(stderr);
#endif
	}
}

TEST(KotekTesting, MessageFormatsBoundedDiagnostics)
{
	::testing::Message message;
	message << "value=" << 42 << ", flag=" << true;
	EXPECT_STREQ(message.c_str(), "value=42, flag=true");
}

TEST(KotekTesting, CStringAssertionsHandleNullLikeKotekTesting)
{
	const char* p_null = nullptr;
	EXPECT_TRUE(::testing::internal::CStrEqual(p_null, p_null));
	EXPECT_FALSE(::testing::internal::CStrEqual(p_null, "text"));
	EXPECT_TRUE(::testing::internal::CStrNotEqual(p_null, "text"));
}

TEST(KotekTesting, FloatingPointEqualityAcceptsSignedZero)
{
	EXPECT_FLOAT_EQ(0.0f, -0.0f);
	EXPECT_DOUBLE_EQ(0.0, -0.0);
}

TEST(KotekTesting, NearChecksAbsoluteTolerance)
{
	EXPECT_TRUE(::testing::internal::Near(1.0f, 1.1f, 0.2f));
	EXPECT_FALSE(::testing::internal::Near(1.0f, 1.3f, 0.2f));
	EXPECT_NEAR(HUGE_VALF, HUGE_VALF, 0.0f);
	EXPECT_NEAR(-HUGE_VALF, -HUGE_VALF, 0.0f);
}

TEST(KotekTesting, ParameterOverflowIsBounded)
{
	::testing::internal::ParamGenerator<int> values;
	for (int i = 0; i < KOTEK_DEF_TESTING_MAX_PARAMETERS + 1; ++i)
		values.Add(i);
	EXPECT_EQ(values.size(),
		static_cast<uint32_t>(KOTEK_DEF_TESTING_MAX_PARAMETERS + 1));
	EXPECT_EQ(values.get(KOTEK_DEF_TESTING_MAX_PARAMETERS), nullptr);
	const ::testing::internal::ParamGenerator<std::tuple<int, int>> combined =
		::testing::internal::Combine(values, values);
	EXPECT_EQ(combined.size(),
		static_cast<uint32_t>(KOTEK_DEF_TESTING_MAX_PARAMETERS + 1));
}

class KotekTestingFixture : public ::testing::Test
{
protected:
	void SetUp() override { m_value = 42; }
	void TearDown() override { m_value = 0; }
	int m_value;
};

TEST_F(KotekTestingFixture, SetUpRunsBeforeTestBody)
{
	EXPECT_EQ(m_value, 42);
}

TEST(KotekTesting, SuccessfulAssertionsAcceptStreaming)
{
	EXPECT_TRUE(true) << "streaming must not alter the result";
	ASSERT_TRUE(true) << "fatal overload uses the same diagnostics";
}

class KotekTestingParamFixture : public ::testing::TestWithParam<int>
{
};

TEST_P(KotekTestingParamFixture, AcceptsEveryGeneratedValue)
{
	EXPECT_EQ(GetParam() % 2, 0);
}

INSTANTIATE_TEST_SUITE_P(Even, KotekTestingParamFixture,
	::testing::internal::Values(2, 4, 6));

template <typename T>
class KotekTestingTypedFixture : public ::testing::Test
{
};

typedef ::testing::Types<int, float> KotekTestingTypes;
TYPED_TEST_SUITE(KotekTestingTypedFixture, KotekTestingTypes);

TYPED_TEST(KotekTestingTypedFixture, PreservesTheSelectedType)
{
	const TypeParam value = static_cast<TypeParam>(3);
	EXPECT_EQ(value, static_cast<TypeParam>(3));
	EXPECT_EQ(sizeof(TypeParam), sizeof(int));
}

class KotekMockInterface
{
public:
	virtual ~KotekMockInterface() {}
	virtual int Compute(int left, int right) = 0;
	virtual void Store(int value) = 0;
	virtual int Get() const = 0;
	virtual bool Accept(const char* p_text) = 0;
};

class KotekMock : public KotekMockInterface
{
public:
	MOCK_METHOD(int, Compute, (int, int), (override));
	MOCK_METHOD(void, Store, (int), (override));
	MOCK_METHOD(int, Get, (), (const, override));
	MOCK_METHOD(bool, Accept, (const char*), (override));
};

TEST(KotekMocking, ExpectationsActionsAndMatchersCompose)
{
	KotekMock mock;
	EXPECT_CALL(mock, Compute(::testing::Gt(2), 4))
		.Times(::testing::Exactly(2))
		.WillOnce(::testing::Return(7))
		.WillRepeatedly(::testing::Return(9));
	EXPECT_EQ(mock.Compute(3, 4), 7);
	EXPECT_EQ(mock.Compute(5, 4), 9);
}

TEST(KotekMocking, DefaultsApplyWhenExpectationHasNoAction)
{
	KotekMock mock;
	ON_CALL(mock, Get()).WillByDefault(::testing::Return(11));
	EXPECT_CALL(mock, Get()).Times(1);
	EXPECT_EQ(mock.Get(), 11);
}

TEST(KotekMocking, SequenceSpansSeveralExpectations)
{
	KotekMock mock;
	{
		::testing::InSequence sequence;
		EXPECT_CALL(mock, Store(1)).Times(1);
		EXPECT_CALL(mock, Store(2)).Times(1);
	}
	mock.Store(1);
	mock.Store(2);

	// The reverse destruction order must be safe too: expectations detach
	// from a sequence that outlives their owning mock.
	{
		::testing::Sequence sequence;
		{
			KotekMock nested_mock;
			EXPECT_CALL(nested_mock, Store(3)).InSequence(sequence).Times(1);
			nested_mock.Store(3);
		}
	}
}

TEST(KotekMocking, SaveArgObservesTheActualCall)
{
	KotekMock mock;
	int saved = 0;
	EXPECT_CALL(mock, Store(5)).WillOnce(::testing::SaveArg<0>(&saved));
	mock.Store(5);
	EXPECT_EQ(saved, 5);
}

TEST(KotekMocking, TextMatchersDoNotAllocate)
{
	KotekMock mock;
	EXPECT_CALL(mock, Accept(::testing::HasSubstr("core")))
		.WillOnce(::testing::Return(true));
	EXPECT_CALL(mock, Accept(::testing::StartsWith("kotek")))
		.WillOnce(::testing::Return(true));
	EXPECT_CALL(mock, Accept(::testing::EndsWith("testing")))
		.WillOnce(::testing::Return(true));
	EXPECT_TRUE(mock.Accept("my.core.text"));
	EXPECT_TRUE(mock.Accept("kotek.framework"));
	EXPECT_TRUE(mock.Accept("unit.testing"));
}

TEST(KotekMocking, DoAllRunsEveryActionInOrder)
{
	KotekMock mock;
	int first = 0;
	int second = 0;
	EXPECT_CALL(mock, Store(8))
		.WillOnce(::testing::DoAll(::testing::SaveArg<0>(&first),
			::testing::SaveArg<0>(&second)));
	mock.Store(8);
	EXPECT_EQ(first, 8);
	EXPECT_EQ(second, 8);
}

TEST(KotekMocking, ExpectThatUsesTheSameMatcherModels)
{
	EXPECT_THAT(5, ::testing::Gt(3));
	ASSERT_THAT("kotek", ::testing::StartsWith("ko"));
}

TEST(KotekDeathTests, DetectsAbortAndMatchesOutput)
{
	EXPECT_DEATH({
		zircon_test_write_death_marker();
		std::abort();
	}, "fatal [a-z]+ [0-9]+");
}

TEST(KotekDeathTests, ExitPredicateChecksTheStatus)
{
	EXPECT_EXIT(std::exit(7), ::testing::ExitedWithCode(7), ".*");
}

TEST(KotekDeathTests, SuccessfulChildExitStillMatchesOutput)
{
	EXPECT_EXIT(std::fprintf(stderr, "clean death\n"),
		::testing::ExitedWithCode(0), "clean [a-z]+");
}

TEST(KotekDeathTests, FatalVariantUsesTheSameSubprocessContract)
{
	ASSERT_DEATH(std::abort(), ".*");
}

#if !defined(_WIN32)
TEST(KotekDeathTests, SignalPredicateChecksTheTerminatingSignal)
{
	EXPECT_EXIT(std::raise(SIGABRT), ::testing::KilledBySignal(SIGABRT), ".*");
}
#endif

// Explicit empty registrar keeps this object file in static engine links.
void RegisterTests_Testing_ForModule_Core(void) {}
