#ifndef _STASSERT_H
#define _STASSERT_H

#define _TOKENPASTE(a, b) a ## b
#define _TOKENPASTE2(a,b) _TOKENPASTE(a, b)
#define STATIC_ASSERT(x, msg) \
enum { _TOKENPASTE2(ASSERT_line_,__LINE__) = 1 / (msg && (x)) }

#endif /*_STASSERT_H*/
