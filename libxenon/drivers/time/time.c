#include <ppc/timebase.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>

#define NSEC_IN_SEC 1000000000LL
#define NSEC_IN_MSEC 1000000
#define NSEC_IN_USEC 1000

// realtime clock comes from SMC which has a millisecond resolution
#define RES_REALTIME NSEC_IN_MSEC

// Resolution of one timebase tick, in ns.
// 1 tick = 1e9 / PPC_TIMEBASE_FREQ ~= 20.05 ns, rounded UP (ceiling division).
// clock_gettime truncates to whole ns, so consecutive readings can differ by
// 21 ns: reporting 20 would claim more precision than the clock delivers.
#define RES_MONOTONIC ((NSEC_IN_SEC + PPC_TIMEBASE_FREQ - 1) / PPC_TIMEBASE_FREQ)

static void tdelay(uint64_t i)
{
	uint64_t t = mftb();
	t += i;
	while (mftb() < t) asm volatile("or 31,31,31");
	asm volatile("or 2,2,2");
}

void udelay(int u)
{
	tdelay(((long long)PPC_TIMEBASE_FREQ) * u / 1000000);
}

void mdelay(int u)
{
	tdelay(((long long)PPC_TIMEBASE_FREQ) * u / 1000);
}

void delay(int u)
{
	tdelay(((long long)PPC_TIMEBASE_FREQ) * u);
}

// helper function to retrieve the monotonic time
static void gettimemonotonic(struct timespec *tp)
{
	uint64_t t = mftb(); // get ticks
	tp->tv_sec = t / PPC_TIMEBASE_FREQ;
	tp->tv_nsec = (t % PPC_TIMEBASE_FREQ) * NSEC_IN_SEC / PPC_TIMEBASE_FREQ;
}

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	// currently only CLOCK_REALTIME (POSIX required) and CLOCK_MONOTONIC are implemented
	switch (clock_id)
	{
		case CLOCK_REALTIME:
		{
			struct timeval tv = {0};
			if (gettimeofday(&tv, NULL) == -1)
			{
				return -1;
			}
			tp->tv_sec = tv.tv_sec;
			tp->tv_nsec = tv.tv_usec * NSEC_IN_USEC;
			break;
		}
		case CLOCK_MONOTONIC:
		{
			gettimemonotonic(tp);
			break;
		}
		default:
		{
			errno = EINVAL;
			return -1;
		}
	}

	return 0;
}

int clock_getres(clockid_t clock_id, struct timespec *res)
{
	long resolution;
	switch (clock_id)
	{
		case CLOCK_REALTIME:
		{
			resolution = RES_REALTIME;
			break;
		}
		case CLOCK_MONOTONIC:
		{
			resolution = RES_MONOTONIC;
			break;
		}
		default:
		{
			errno = EINVAL;
			return -1;
		}
	}

	// following POSIX do nothing but validate the clockid if res is NULL
	if (!res)
	{
		return 0;
	}

	// if valid, resolution is always sub-second
	res->tv_sec = 0;
	res->tv_nsec = resolution;
	return 0;
}
