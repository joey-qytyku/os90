#include <stdlib.h>

div_t div(int n, int d)
{
	div_t r;
	r.quot = n / d;
	r.rem  = n % d;
}

ldiv_t ldiv(long n, long d)
{
	ldiv_t r;
	r.quot = n / d;
	r.rem  = n % d;
}

lldiv_t lldiv(long long n, long long d)
{
	lldiv_t r;
	r.quot = n / d;
	r.rem  = n % d;
}
