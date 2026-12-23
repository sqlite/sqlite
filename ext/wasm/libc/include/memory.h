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
** A minimal <memory.h> for the non-Emscripten WASM build.  Some of the
** extensions which are part of the CLI shell use this older name for
** <string.h>.
*/
#include <string.h>
