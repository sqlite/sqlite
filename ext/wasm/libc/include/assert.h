/*
** 2026-12-15
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
*************************************************************************
**
** A minimal <assert.h> for the non-Emscripten WASM build.  A failed
** assertion reports its location on stderr and then traps.
*/
#undef assert
#ifdef NDEBUG
# define assert(X) ((void)0)
#else
void wasm_assert_fail(const char*, const char*, int);
# define assert(X) ((X) ? (void)0 : wasm_assert_fail(#X, __FILE__, __LINE__))
#endif
