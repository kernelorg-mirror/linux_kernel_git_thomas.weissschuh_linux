// SPDX-License-Identifier: GPL-2.0

#include <linux/clocksource.h>
#include <linux/module.h>
#include <linux/types.h>

#include <kunit/test.h>

#include "timekeeping.h"

static ktime_t tk_aux_mono_conv_error(ktime_t kt)
{
	return div_u64(kt, tk_aux_mono_shifted(1) >> 1);
}

struct mono_conv_test_case {
	ktime_t	mono_base;
	ktime_t	aux_base;
	s8	speed_difference_percentage;
	struct {
		ktime_t mono, aux;
	}	timestamps[8];
};

static const struct mono_conv_test_case mono_conv_test_cases[] = {
	/* Identical clocks */
	{
		.mono_base			= 0,
		.aux_base			= 0,
		.speed_difference_percentage	= 0,
		.timestamps			= {
			{ .mono = 50,		.aux = 50 },
			{ .mono = 100,		.aux = 100 },
			{ .mono = 110,		.aux = 110 },
			{ .mono = 120,		.aux = 120 },
			{ .mono = 130,		.aux = 130 },
			{ .mono = 1000000000,	.aux = 1000000000 },
			{ .mono = 20000000000,	.aux = 20000000000 },
			{ .mono = 300000000000,	.aux = 300000000000 },
		},
	},
	/* Different bases */
	{
		.mono_base			= 100,
		.aux_base			= 150,
		.speed_difference_percentage	= 0,
		.timestamps			= {
			{ .mono = 50,		.aux = 100 },
			{ .mono = 100,		.aux = 150 },
			{ .mono = 110,		.aux = 160 },
			{ .mono = 120,		.aux = 170 },
			{ .mono = 130,		.aux = 180 },
			{ .mono = 1000000000,	.aux = 1000000050 },
			{ .mono = 20000000000,	.aux = 20000000050 },
			{ .mono = 300000000000,	.aux = 300000000050 },
		},
	},
	/* Aux clock runs faster */
	{
		.mono_base			= 100,
		.aux_base			= 150,
		.speed_difference_percentage	= 10,
		.timestamps			= {
			{ .mono = 50,		.aux = 95 },
			{ .mono = 100,		.aux = 150 },
			{ .mono = 110,		.aux = 161 },
			{ .mono = 120,		.aux = 172 },
			{ .mono = 130,		.aux = 183 },
			{ .mono = 1000000000,	.aux = 1100000040 },
			{ .mono = 20000000000,	.aux = 22000000040 },
			{ .mono = 300000000000,	.aux = 330000000040 },
		},
	},
	/* Aux clock runs slower */
	{
		.mono_base			= 100,
		.aux_base			= 150,
		.speed_difference_percentage	= -10,
		.timestamps			= {
			{ .mono = 50,		.aux = 105 },
			{ .mono = 100,		.aux = 150 },
			{ .mono = 110,		.aux = 159 },
			{ .mono = 120,		.aux = 168 },
			{ .mono = 130,		.aux = 177 },
			{ .mono = 1000000000,	.aux = 900000060 },
			{ .mono = 20000000000,	.aux = 18000000060 },
			{ .mono = 300000000000,	.aux = 270000000060 },
		},
	},
	/* Aux clock runs much faster */
	{
		.mono_base			= 100,
		.aux_base			= 150,
		.speed_difference_percentage	= 60,
		.timestamps			= {
			{ .mono = 50,		.aux = 70 },
			{ .mono = 100,		.aux = 150 },
			{ .mono = 110,		.aux = 166 },
			{ .mono = 120,		.aux = 182 },
			{ .mono = 130,		.aux = 198 },
			{ .mono = 1000000000,	.aux = 1599999990 },
			{ .mono = 20000000000,	.aux = 31999999990 },
			{ .mono = 300000000000,	.aux = 479999999990 },
		},
	},
	/* Aux clock runs much slower */
/*
	{
		.mono_base			= 100,
		.aux_base			= 150,
		.speed_difference_percentage	= -60,
		.timestamps			= {
			{ .mono = 50,		.aux = 130 },
			{ .mono = 100,		.aux = 150 },
			{ .mono = 110,		.aux = 154 },
			{ .mono = 120,		.aux = 158 },
			{ .mono = 130,		.aux = 162 },
			{ .mono = 1000000000,	.aux = 400000110 },
			{ .mono = 20000000000,	.aux = 8000000110 },
			{ .mono = 300000000000,	.aux = 120000000110 },
		},
	},
*/
};

static void mono_conv_test_desc(const struct mono_conv_test_case *params, char *desc)
{
	snprintf(desc, KUNIT_PARAM_DESC_SIZE,
		 "mono_base=%4lld aux_base=%4lld speed_difference=%3d%%",
		 params->mono_base, params->aux_base, params->speed_difference_percentage);
}

KUNIT_ARRAY_PARAM(mono_conv, mono_conv_test_cases, mono_conv_test_desc);

static void setup_aux_mono_conv(struct tk_aux_mono_conv *conv, s8 speed_difference_percentage,
				ktime_t mono_base, ktime_t aux_base)
{
	u32 mono_mult, aux_mult, shift;

	memset(conv, 0, sizeof(*conv));

	clocks_calc_mult_shift(&mono_mult, &shift, 1, 1, 200);
	aux_mult = div_u64((u64)mono_mult * (100 + speed_difference_percentage), 100);

	tk_aux_capture_mono_conv(conv, mono_base, mono_mult, aux_base, aux_mult);
}

#define AUX_MONO_CONV_EXPECT_CLOSE(_test, _actual, _expected)			\
({										\
	ktime_t actual, expected, lower_bound, upper_bound, error;		\
										\
	actual = (_actual);							\
	expected = (_expected);							\
	error = tk_aux_mono_conv_error(expected);				\
	lower_bound = expected - error - 1;					\
	upper_bound = expected + error + 1;					\
										\
	KUNIT_EXPECT_TRUE_MSG((_test),						\
			      actual >= lower_bound && actual <= upper_bound,	\
			      "where\n"						\
				"\tlower_bound = %lld\n"			\
				"\texpected    = %lld\n"			\
				"\tupper_bound = %lld\n"			\
				"\tactual      = %lld",			\
				lower_bound, expected, upper_bound, actual);	\
})

static void mono_conv(struct kunit *test)
{
	const struct mono_conv_test_case *params = test->param_value;
	struct tk_aux_mono_conv conv;

	setup_aux_mono_conv(&conv, params->speed_difference_percentage,
			    params->mono_base, params->aux_base);

	for (size_t i = 0; i < ARRAY_SIZE(params->timestamps); i++) {
		ktime_t mono, aux, expected_mono, expected_aux, converted_mono, converted_aux;

		mono = params->timestamps[i].mono;
		aux = params->timestamps[i].aux;
		kunit_info(test, "timestamp mono=%lld aux=%lld\n", mono, aux);

		/* Sanity check against explicit divisions. */
		expected_aux = mono - conv.mono_base;
		expected_aux *= 100 + params->speed_difference_percentage;
		expected_aux = div_s64(expected_aux, 100);
		expected_aux += conv.aux_base;

		KUNIT_ASSERT_EQ(test, aux, expected_aux);

		if (abs(mono - conv.mono_base) <= tk_aux_mono_conv_max_delta_ns) {
			converted_aux = ktime_mono_to_aux(&conv, mono);
			AUX_MONO_CONV_EXPECT_CLOSE(test, converted_aux, aux);

			/* ktime_mono_to_aux() rounds down. */
			KUNIT_EXPECT_LE(test, ktime_mono_to_aux(&conv, mono), aux);
			/* ktime_aux_to_mono() rounds up. */
			KUNIT_EXPECT_GE(test, ktime_aux_to_mono(&conv, aux), mono);

		} else {
			/* Larger values are illegal to pass. */
		}

		converted_mono = ktime_aux_to_mono(&conv, aux);
		if (abs(aux - conv.aux_base) <= tk_aux_mono_conv_max_delta_ns) {
			AUX_MONO_CONV_EXPECT_CLOSE(test, converted_mono, mono);
		} else {
			/* Large values are clamped. */
			expected_mono = tk_aux_mono_conv_max_delta_ns;
			expected_mono *= 100;
			expected_mono = div_s64(expected_mono,
						100 + params->speed_difference_percentage);
			expected_mono += conv.mono_base;

			AUX_MONO_CONV_EXPECT_CLOSE(test, converted_mono, expected_mono);
		}
	}
}

/* Conversions with a ration of 1 should always pass through unchanged. */
static void mono_conv_same_rate(struct kunit *test)
{
	struct tk_aux_mono_conv conv;

	setup_aux_mono_conv(&conv, 0, 0, 0);

	for (ktime_t t1 = -10000; t1 < 10000; t1++) {
		ktime_t t2;

		t2 = ktime_mono_to_aux(&conv, t1);
		KUNIT_ASSERT_EQ(test, t1, t2);

		t2 = ktime_aux_to_mono(&conv, t1);
		KUNIT_ASSERT_EQ(test, t1, t2);
	}
}

/* Conversions with large rations must never overflow and wrap around. */
static void mono_conv_large_ratio(struct kunit *test)
{
	static const s8 percentages[] = {
		-60,
		60,
	};

	static const ktime_t deltas[] = {
		0,
		60LL * NSEC_PER_SEC,
		120LL * NSEC_PER_SEC,
		179LL * NSEC_PER_SEC,
		180LL * NSEC_PER_SEC,
		181LL * NSEC_PER_SEC,
		24LL * 60 * 60 * NSEC_PER_SEC,
		KTIME_MAX / 2,
		KTIME_MAX,
	};

	for (size_t i = 0; i < ARRAY_SIZE(percentages); i++) {
		ktime_t last_mono = KTIME_MIN, last_aux = KTIME_MIN;
		struct tk_aux_mono_conv conv;

		setup_aux_mono_conv(&conv, percentages[i], 0, 0);

		for (size_t j = 0; j < ARRAY_SIZE(deltas); j++) {
			ktime_t delta = deltas[j];
			ktime_t mono, aux;

			mono = ktime_aux_to_mono(&conv, delta);
			KUNIT_EXPECT_GE_MSG(test, mono, conv.mono_base, "delta=%lld", delta);
			KUNIT_EXPECT_GE_MSG(test, mono, last_mono, "delta=%lld", delta);
			last_mono = mono;

			if (delta <= 20LL * NSEC_PER_SEC) {
				aux = ktime_mono_to_aux(&conv, delta);
				KUNIT_EXPECT_GE_MSG(test, aux, conv.aux_base, "delta=%lld", delta);
				KUNIT_EXPECT_GE_MSG(test, aux, last_aux, "delta=%lld", delta);
				last_aux = aux;
			}
		}

		KUNIT_EXPECT_LE(test, ktime_aux_to_mono(&conv, KTIME_MIN), conv.mono_base);
		KUNIT_EXPECT_LE(test, ktime_mono_to_aux(&conv, -20 * NSEC_PER_SEC), conv.aux_base);
	}
}

static struct kunit_case auxclock_test_cases[] = {
	KUNIT_CASE_PARAM(mono_conv, mono_conv_gen_params),
	KUNIT_CASE(mono_conv_same_rate),
	KUNIT_CASE(mono_conv_large_ratio),
	{}
};

static struct kunit_suite auxclock_test_suite = {
	.name		= "auxclock",
	.test_cases	= auxclock_test_cases,
};

kunit_test_suite(auxclock_test_suite);
MODULE_DESCRIPTION("auxiliary clocks test suite");
MODULE_LICENSE("GPL");
