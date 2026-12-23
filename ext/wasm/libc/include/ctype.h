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
** A minimal <ctype.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_CTYPE_H
#define WASM_LIBC_CTYPE_H
int isalnum(int);
int isalpha(int);
int isdigit(int);
int isprint(int);
int isspace(int);
int tolower(int);
#endif /* WASM_LIBC_CTYPE_H */
