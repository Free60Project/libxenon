#include <ppc/timebase.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>

#define SEC_IN_NSEC 1000000000LL
#define USEC_IN_NSEC 1000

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

// helper function to retrieve the time
static void gettimemonotonic(struct timespec *tp)
{
	uint64_t t = mftb(); // get ticks
	tp->tv_sec = t / PPC_TIMEBASE_FREQ;
	tp->tv_nsec = (t % PPC_TIMEBASE_FREQ) * SEC_IN_NSEC / PPC_TIMEBASE_FREQ;
}

int clock_gettime(clockid_t clk_id, struct timespec *tp)
{
	// currently only CLOCK_REALTIME (POSIX required) and CLOCK_MONOTONIC are implemented
	switch (clk_id)
	{
		case CLOCK_REALTIME:
		{
			struct timeval tv = {0};
			if (gettimeofday(&tv, NULL) == -1){
				return -1;
			}
			tp->tv_sec = tv.tv_sec;
			tp->tv_nsec = tv.tv_usec * USEC_IN_NSEC;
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
