#if !defined(NET_WANDERINGHORSE_LIBPITCH_C_INCLUDED)
#define NET_WANDERINGHORSE_LIBPITCH_C_INCLUDED
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
**
** This is the auto-generated "amalgamation build" of libpitch's
** libpitch.c. It was amalgamated using libpitch:
**
** {"version":"0.5.0","hash":"e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8","timestamp":"2026-12-27 04:59:50.334 UTC"}
**
** ./pitch -I/home/stephan/f/pitch -DembedHeader ./tool/libpitch.pitch.c
*/
#if !defined(_POSIX_C_SOURCE)
#  define _POSIX_C_SOURCE 200809L /* for fdopen() in stdio.h */
#endif
/* begin file: libpitch.h */
#if !defined(NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED)
#define NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED
#define PITCH_PACKAGE_NAME "libpitch"
#define PITCH_LIB_VERSION "0.5.0"
#define PITCH_LIB_VERSION_HASH "e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8"
#define PITCH_LIB_VERSION_TIMESTAMP "2026-12-27 04:59:50.334 UTC"
#define PITCH_LIB_CONFIG_TIMESTAMP "2026-12-27 04:59 GMT"
/*
** Construct PITCH_VERSION as a single string, instead of macro
** concatenation, so that libpitch's own amalgamation build can do:
** ##include -delimiter '#' "VERSION.h"
*/
#define PITCH_VERSION "0.5.0 e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8 @ 2026-12-27 04:59:50.334 UTC"
#define PITCH_PLATFORM_EXT_DLL ".so"
#define PITCH_MODULE_PATH ".:/usr/local/lib/pitch"
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
**
** This is the auto-generated "amalgamation build" of libpitch's
** libpitch.h. It was amalgamated using libpitch:
**
** {"version":"0.5.0","hash":"e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8","timestamp":"2026-12-27 04:59:50.334 UTC"}
**
** ./pitch -I/home/stephan/f/pitch ./tool/libpitch.pitch.h
*/
#define PITCH_AMALGAMATION
/* begin file: src/pitch.h */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
#if !defined(NET_WANDERINGHORSE_PITCH_H_INCLUDE)
#define NET_WANDERINGHORSE_PITCH_H_INCLUDE
/**
   pitch (Scriptable C-ish Preprocessor) is an evolution of libcmpp,
   the C-Minus Preprocessor. In short, it's a generic C-style
   preprocessor for arbitrary UTF-8 text. Aside from being "just a
   preprocessor", it's scriptable using its bespoke Tcl-inspired
   language, Itch.
*/

#if defined(PITCH_HAVE_AUTOCONFIG_H)
#include "libpitch-autoconfig.h"
#endif
#if defined(HAVE_AUTOCONFIG_H)
#include "autoconfig.h"
#endif
#if defined(HAVE_CONFIG_H)
#include "config.h"
#endif

#include <stdint.h>
#include <inttypes.h> /* PRIu32 and friends */
#include <stdbool.h>
#include "sqlite3.h" /* don't leave home without it */

#ifdef _WIN32
# if defined(BUILD_libpitch_static) || defined(PITCH_AMALGAMATION_BUILD)
#  define PITCH_EXPORT extern
# elif defined(BUILD_libpitch)
#  define PITCH_EXPORT extern __declspec(dllexport)
# else
#  define PITCH_EXPORT extern __declspec(dllimport)
# endif
#else
# define PITCH_EXPORT extern
#endif

/**
   For loadable modules to be able to portably access the pitch API,
   without requiring that their loading binary be linked with
   -rdynamic, we need a "thunk". The API exposes pitch_api_thunk for
   that purpose. The following macros set up the thunk for a given
   compilation unit. They are intended to only be used by loadable
   modules, not generic client code.

   Before including this header, define PITCH_API_THUNK with no value
   and/or define PITCH_API_THUNK_NAME to a C symbol name.  The latter
   macro implies the former and defines the name of the static symbol
   to be the local pitch_api_thunk instance, defaulting to pitchApi.

   The first line of a module's registration function should then be:

   pitch_api_init(pp);

   where pp is the name of the sole argument to the registration
   callback. After that is done, the pitch_...() APIs may be used via
   the macros defined elsewhere in this header, all of which route
   through the thunk object.
*/
#if defined(PITCH_API_THUNK) || defined(PITCH_API_THUNK_NAME)
#  if !defined(PITCH_API_THUNK)
#    define PITCH_API_THUNK
#  endif
#  if !defined(PITCH_API_THUNK_NAME)
#    define PITCH_API_THUNK_NAME pitchApi
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
   Main library context type. Opaque to client code. Each one
   represents a single preprocessor instance. Each instance, in short,
   is used to manage the filtering of an input source to an output
   sink.

   @see pitch_ctor()
   @see pitch_dtor()
*/
typedef struct pitch pitch;

typedef struct pitch_api_thunk pitch_api_thunk;

/**
   32-bit flag bitmask type. This typedef exists primarily to improve
   legibility of function signatures and member structs by conveying
   their intent for use as flags instead of result codes or lengths.
*/
typedef uint32_t pitch_flag32_t;

/**
   An X-macro which invokes its argument (a macro name) to expand to
   all possible values of pitch_rc_e entries. The macro name passed to
   it is invoked once for each entry and passed 3 arguments: the enum
   entry's full name (PITCH_RC_...), its integer value, and a terse
   informational string.

   The values, aside from PITCH_RC_OK==0, are not fixed and may change
   in any given build of this library.
*/
#define pitch_rc_e_map(E) \
  E(PITCH_RC_OK, 0,                                                     \
    "The quintessential not-an-error value.")                           \
  E(PITCH_RC_ERROR, 100,                                                \
    "Generic/unknown error.")                                           \
  E(PITCH_RC_NYI, 101,                                                  \
    "A placeholder return value for not yet implemented functions.")    \
  E(PITCH_RC_OOM, 102,                                                  \
    "Out of memory.")                                                   \
  E(PITCH_RC_MISUSE, 103,                                               \
    "API misuse (invalid args)")                                        \
  E(PITCH_RC_RANGE, 104,                                                \
    "A range was violated.")                                            \
  E(PITCH_RC_ACCESS, 105,                                               \
    "Access to or locking of a resource was denied "                    \
    "by some security mechanism or other.")                             \
  E(PITCH_RC_IO, 106,                                                   \
    "Indicates an I/O error. Whether it was reading or "                \
    "writing is context-dependent.")                                    \
  E(PITCH_RC_NOT_FOUND, 107,                                            \
    "Requested resource not found.")                                    \
  E(PITCH_RC_ALREADY_EXISTS, 108,                                       \
    "Indicates that a to-be-created resource already exists.")          \
  E(PITCH_RC_CORRUPT, 109,                                              \
    "Data consistency problem.")                                        \
  E(PITCH_RC_SYNTAX, 110,                                               \
    "Some sort of syntax error.")                                       \
  E(PITCH_RC_NOOP, 111,                                                 \
    "Special sentinel value for some APIs.")                            \
  E(PITCH_RC_UNSUPPORTED, 112,                                          \
    "An unsupported operation was request.")                            \
  E(PITCH_RC_DB, 113,                                                   \
    "Indicates db-level error (e.g. statement prep failed). In such "   \
    "cases, the error state of the related db handle (pitch_db) "       \
    "will be updated to contain more information directly from the "    \
    "db driver.")                                                       \
  E(PITCH_RC_ASSERT, 116, "An #assert failed.")                         \
  E(PITCH_RC_TYPE, 118,                                                 \
    "Indicates that some data type or logical type is incorrect.")      \
  E(PITCH_RC_CANNOT_HAPPEN, 140,                                        \
    "This is intended only for internal use, to "                       \
    "report conditions which \"cannot possibly happen\".")              \
  E(PITCH_RC_HELP, 141,                                                 \
    "--help was used in the arguments to pitch_process_argv()")         \
  E(PITCH_RC_NO_DIRECTIVE, 142,                                         \
    "A special case of PITCH_RC_NOT_FOUND needed to disambiguate.")     \
  E(PITCH_RC_MODULE_VERSION, 143,                                       \
    "API version mismatch when loading a module.")                      \
  E(PITCH_RC_ITCH_ERROR,    150,                                        \
    "Script-side error.")                                               \
  /* SCRIPT_RC_ITCH_... are special and must be groupped together! */   \
  E(PITCH_RC_ITCH_RETURN,   151,                                        \
    "For use by pitch_itch's return command.")                          \
  E(PITCH_RC_ITCH_BREAK,    152,                                        \
    "For use by pitch_itch's break command.")                           \
  E(PITCH_RC_ITCH_CONTINUE, 153,                                        \
    "For use by pitch_itch's continue command.")                        \
  E(PITCH_RC_ITCH_F_USAGE,  154,                                        \
    "Special-case result for script funcs.")                            \
  E(PITCH_RC_ITCH_NOT_FOUND, 155,                                       \
    "Script-side lookup failure, e.g. a missing JSON key or define.")   \
  E(PITCH_RC_ITCH_ASSERT,   156,                                        \
    /* ITCH_ASSERT must be last in the ITCH_ codes. */                  \
    "Non-script-catchable fatal error code for the assert command.")    \
  /* UPDATE cmmp_rc_e::PITCH_RC_ITCH_begin/end when modifying these
     entries */                                                         \
  E(PITCH_RC_end,200,                                                   \
    "Must be the final entry in the enum. Used for creating "           \
    "client-side result codes which are guaranteed to live outside "    \
    "of this one's range.")

/**
   Most functions in this library which return an int return result
   codes from the pitch_rc_e enum.  None of these entries are
   guaranteed to have a specific value across library versions except
   for PITCH_RC_OK, which is guaranteed to always be 0, and the API
   guarantees that no other code shall have a value of zero.

   The only reason numbers are hard-coded to the values is to simplify
   debugging during development. Clients may use pitch_rc_cstr() to get
   some human-readable (or programmer-readable) form for any given
   value in this enum.

   The result model, in brief:

   Each pitch instance has a single "result" slot: a result code plus
   a byte buffer. If the code is 0, the buffer holds the current
   value (e.g. the result of the most recent Itch command), else it
   holds an error message. pitch_result_get() returns the code and the
   buffer, whatever it holds. The pitch_err_...() functions are for
   the error side of it.

   Result codes come in two kinds:

   - Script codes, PITCH_RC_ITCH_ERROR through PITCH_RC_ITCH_NOT_FOUND,
     inclusive, represent conditions which script code can catch and
     handle.  They do not block further operations unless they are
     uncaught.

   - All other non-0 codes, e.g. PITCH_RC_OOM, PITCH_RC_DB,
     PITCH_RC_MISUSE, and PITCH_RC_ITCH_ASSERT, are "sticky": until
     pitch_err_reset() is called, any function which takes a non-const
     pitch and can fail returns that code immediately without doing
     anything else. This keeps such errors from being lost and also
     simplifies API by usage by reducing error checking until after a
     series of operations has been run (with the assurance that none
     after the first failure actually did anything).

   A general rule is that errors which happen during preprocessing of
   input, as distinct from errors thrown by script commands, are not
   recoverable. Even a seemingly innocuous failure like the inability
   to set a #define might trigger a db-level error, from which there
   is no generic recovery path. In practice, when preprocessing fails,
   there is no recovery and the pitch instance is left in an undefined
   state in the sense that further preprocessing with it may behave
   unpredictably. Exceptions where recovery is known to be possible
   are noted in specific APIs with [tag:recoverable].
*/
enum pitch_rc_e {
#define E(N,V,H) N = V,
  pitch_rc_e_map(E)
#undef E
  /** The start of pitch_itch-specific result codes, a.k.a.
      "script error codes". */
  PITCH_RC_ITCH_begin  = PITCH_RC_ITCH_ERROR,
  /** The one-after-the-end of pitch_itch-specific result codes.
      That is: PITCH_RC_ITCH_ASSERT is required to live outside
      of the range checked by pitch_rc_is_script() so that
      failed Itch asserts cannot be caught by script code or
      well-behaved C implementations of commands. */
  PITCH_RC_ITCH_end    = PITCH_RC_ITCH_ASSERT
};
typedef enum pitch_rc_e pitch_rc_e;

/**
   Returns the string form of the given pitch_rc_e value or NULL if
   it's not a member of that enum.
*/
PITCH_EXPORT char const * pitch_rc_cstr(int rc);

/**
   True if rc is a script-level result code: an Itch error, or one of
   the codes which break, continue, and return use. Those leave a
   pitch instance usable as-is, can be caught by the Itch catch
   command, and are not sticky. Any other non-0 code is a
   library-level error (see the result model above).
*/
PITCH_EXPORT bool pitch_rc_is_script(int rc);

/**
   PITCH_BITNESS specifies whether the library should use 32- or 64-bit
   integer types for its size/length measurements. It's difficult to
   envision use cases for a preprocessor which would require counters
   or ranges larger than 32 bits provide for, so the default is 32
   bits. Builds created with different PITCH_BITNESS values are not
   binary-compatible.
*/
#define PITCH_BITNESS 32
#if 32==PITCH_BITNESS
/**
   Unsigned integer type for string/stream lengths. 32 bits is
   sufficient for all but the weirdest of inputs and outputs.
*/
typedef uint32_t pitch_size_t;
#elif 64==PITCH_BITNESS
typedef uint64_t pitch_size_t;
#else
#error "Invalid PITCH_BITNESS value. Expecting 32 or 64."
#endif

/**
  A signed integer type indicating the maximum length of strings or
  byte ranges in a stream. It is most frequently used in API
  signatures where "if this value is negative then use
  strlen(someOtherArg) to count it".

  Maintenance reminder: this type must remain 32-bits or risks
  breaking countless printf-style formatting uses, where it frequently
  ends up being used with "%.*s" (after normalization to a positive
  value).
*/
typedef int32_t pitch_strlen_t;

/**
   pitch_FILE is a portability hack for WASM builds, where we want to
   elide the (FILE*)-using pieces to avoid having a dependency on
   Emscripten's POSIX I/O proxies. In all non-WASM builds it is
   guaranteed to be an alias for FILE. On WASM builds it is guaranteed
   to be an alias for void and the pitch APIs which use it become
   inoperative in WASM builds.

   That said: the code does not yet support completely compiling out
   (FILE*) dependencies, and may not be able to because canonical
   sqlite3 (upon which it is based) depends heavily on file
   descriptors and slightly on FILE handles.
*/
#if defined(__EMSCRIPTEN__) || defined(__wasm__) || defined(__wasi__)
  typedef void pitch_FILE;
#  define PITCH_PLATFORM_IS_WASM 1
#else
  #include <stdio.h>
  typedef FILE pitch_FILE;
#  define PITCH_PLATFORM_IS_WASM 0
#endif


/**
   Returns a string containing library version information in an
   unspecified format. The returned bytes are static.
*/
PITCH_EXPORT char const * pitch_version(void);

/**
   Returns a static string with a JSON object holding version
   info about the library:

   ```
   {
     version: "X.Y.Z",
     hash: "COMMIT_HASH_ID",
     timestamp: "YYYY-MM-DD HH:mm:ss[.sss] UTC"
   }
   ```

   If n is not NULL then it is assigned to the byte length of the
   returned string.
*/
PITCH_EXPORT char const * pitch_version_json(pitch_size_t *n);

/**
   Generic interface for streaming in data. Implementations must read
   (at most) *n bytes from their input, copy it to dest, assign *n to
   the number of bytes actually read, return 0 on success, and return
   non-0 pitch_rc_e value on error (e.g. PITCH_RC_IO).

   When called, *n is the max length to read. On return, *n must be
   set to the amount actually read. Implementations may need to
   internally distinguish a short read due to EOF from a short read
   due to an I/O error, e.g. using feof() and/or ferror(). A short
   read for EOF is not an error but a short read for input failure is.
   This library invariably treats a short read as EOF unless the
   pitch_input_f() implementation says otherwise.

   The state parameter is the implementation-specified input
   file/buffer/whatever channel.
*/
typedef int (*pitch_input_f)(void * state, void * dest, pitch_size_t * n);

/**
   Generic interface for streaming out data. Implementations must
   write n bytes from src to their destination channel and return 0 on
   success, or a value from the pitch_rc_e enum on error
   (e.g. PITCH_RC_IO). The state parameter is the
   implementation-specified output channel.

   It is implementation-defined whether an n of 0 is legal. This
   library refrains from passing 0 to these functions.

   The library makes no guarantees that output will always end at a
   character boundary. It may send any given multibyte character as
   the end resp. start of two calls to this function.  If that is of a
   concern for implementors of these functions (e.g. because they're
   appending the output to a UI widget), they may need to buffer all
   of the output before applying it (see pitch_b), or otherwise
   account for partial characters.

   That said: the core library, by an accident of design, will always
   emit data at character boundaries, assuming that its input is
   well-formed UTF-8 text (which it does not validate to be the case).
   Custom pitch_f() implementations are not strictly required to do so
   but, because of how pitch is used, almost certainly will. But
   relying on that is ill-advised.
*/
typedef int (*pitch_output_f)(void * state, void const * src,
                              pitch_size_t n);

/**
   Generic interface for flushing arbitrary output streams.  Must
   return 0 on success, a non-0 pitch_rc_e value on error. When in
   doubt, return PITCH_RC_IO on error. The interpretation of the state
   parameter is implementation-specific.
*/
typedef int (*pitch_flush_f)(void * state);

/**
   A general-purpose buffer class, used extensively in pitch. Because
   they are such a pervasive low-level type, and have such a simple
   structure, their members may be considered public and used directly
   by client code (as long as they do not mangle their state, e.g. by
   setting this->capacity smaller than this->used or not following
   the rules for "external" buffers.

   General conventions of this class:

   - ALWAYS initialize them by copying pitch_b_empty or (depending on
   the context) pitch_b_empty_m. Failing to initialize them properly
   leads to undefined behaviour.

   - ALWAYS clean up buffers using pitch_b_clear() (for buffers one
   owns) or pitch_b_return() (for buffers borrowed from
   pitch_b_borrow()).  Remember that failed routines which output to
   buffers might partially populate the buffer, so be sure to clean up
   in error cases.

   - Use pitch_b_reuse() to keep memory around and reset the `used`
   amount to 0. Library-wide routines which write to buffers will
   re-use that memory if they can, rather than re-allocating.

   - For short-lived buffers, pitch_b_borrow() and pitch_b_return() can
   spare allocations by recycling buffers.

   - The `capacity` member specifies how much memory the buffer
   currently holds in its `mem` member. If `capacity` is 0 and `mem`
   is not then the memory is expected to refer to `used` bytes of
   memory which are owned elsewhere. See pitch_b_external() and
   pitch_b_materialize() for details.

   - The `used` member specifies how much of the memory is actually
   "in use" by the buffer. The exact meaning of "used" is
   context-dependent but it's typically equivalent to the strlen() of
   the buffer's contents.

   - As a rule, the public APIs keep (`used`<`capacity`) and always
   (unless documented otherwise) tries to keep the memory buffer
   NUL-terminated (if it has any memory at all). Such automatic
   termination is counted in `this->capacity` but not `this->used`, so
   it at one-after-the-end rather than the end of the buffer's used
   space.  The notable potential exception to that is that "external"
   buffers are never modified by this class (see pitch_b_external())
   and might not be NUL-terminated.

   This example demonstrates the difference between `used` and
   `capacity` (error checking reduced to assert()ions for clarity):

   ```
   pitch_b b = pitch_b_empty;
   // ALWAYS init via copying pitch_b_empty or (depending on
   // the context) pitch_b_empty_m. The latter is used for
   // in-struct initialization of struct members.
   int rc = pitch_b_reserve(&b, 20);
   assert(0==rc);
   assert(b.capacity>=20); // it may reserve more!
   assert(0==b.used);
   rc = pitch_b_append(&b, "abc", 3);
   assert(0==rc);
   assert(3==b.used);
   assert(0==b.mem[b.used]); // API NUL-terminates
   pitch_b_reuse(&b);
   assert(0==b.used); // Resets the buffer but...
   assert(b.capacity>=20);  // ... keeps the memory.
   pitch_b_clear(&b); // ALWAYS clean up
   ```

   @see pitch_b_reserve()
   @see pitch_b_resize()
   @see pitch_b_external()
   @see pitch_b_materialize()
   @see pitch_b_append()
   @see pitch_b_appendf()
   @see pitch_b_cstr()
   @see pitch_b_size()
   @see pitch_b_capacity()
   @see pitch_b_clear()
   @see pitch_b_reuse()
   @see pitch_b_borrow()
   @see pitch_b_err()
   @see pitch_b_err_clear()
*/
struct pitch_b {
  /**
     The raw memory pointed to by this buffer. There are two ways of
     using this member:

     - If `this->capacity` is non-0 then the first `this->capacity`
     bytes of `this->mem` are owned by this buffer instance. The API
     docs call this a "managed" buffer.

     - `If this->capacity` is 0 and this->mem is not NULL then the
     memory is owned by "somewhere else" and this API will treat it as
     _immutable_ (so it may safely point to const data). Its lifetime
     must exceed this object's and any attempt made via this API to
     write to it will cause the memory to be copied (effectively
     copy-on-write). The API calls these "external" buffers and refers
     to the copy-on-write of such buffers as "materializing" them. See
     pitch_b_external() and pitch_b_materialize() for details.

     `this->used` bytes are treated as the "used" part of the buffer
     (as opposed to its capacity). When `this->capacity>0` the
     difference beween (`this->capacity - this->used`) represents
     space the buffer has available for use before it will require
     another expansion/reallocation.
  */
  unsigned char * mem;
  /**
     Number of bytes allocated for this buffer. If capacity is 0 and
     `this->mem` is not NULL then this buffer's memory is assumed to
     be owned "elsewhere", be this->used bytes long, and will be
     considered immutable by the API. Any attempt to modify it via the
     pitch_b APIs will result in a copy-on-write.
  */
  pitch_size_t capacity;

  /**
     Number of "used" bytes in the buffer. This is generally
     interpreted as the string length of this->mem, and the buffer
     APIs which add data to a buffer always ensure that
     this->capacity is large enough to account for a trailing NUL
     byte in this->mem.

     Library routines which manipulate buffers must ensure that
     (this->used<this->capacity) is always true, expanding the buffer
     if necessary. Much of the API assumes that precondition is always
     met, and any violation of it opens the code to undefined
     behaviour (which is okay, just don't ever break that
     precondition). Most APIs ensure that (used<capacity) is always
     true (as opposed to used<=capacity) because they add a trailing
     NUL byte which is not counted in the "used" length.
  */
  pitch_size_t used;

  /**
     When any buffer-related routines encounter an error, they set
     this flag so that the error can be propagated. Many APIs also
     become no-ops when this is set, the intention being to simplify
     many common uses of this class, e.g.:

     ```
     pitch_b_append(b, ... );
     pitch_b_append(b, ... );
     pitch_b_append(b, ... );
     if(pitch_b_err(b)) ...
     ```

     Only operations which would modify a buffer set a sticky result
     code. Argument validation errors are not sticky.

     The alternative (without this member) being to check for an OOM
     error after every append operation.
  */
  int rc;
};
typedef struct pitch_b pitch_b;

/** Empty-initialized pitch_b, intended for const-copy initalization. */
#define pitch_b_empty_m {.mem=0,.capacity=0,.used=0,.rc=0}
/** Empty-initialized pitch_b, intended for non-const copy initalization. */
PITCH_EXPORT const pitch_b pitch_b_empty;

/**
   A container for storing generic error state. It is used to
   propagate error state between layers of the API back to the
   client. i.e. they act as basic exception containers.

   @see pitch_error_set()
   @see pitch_error_get()
   @see pitch_error_propagate()
   @see pitch_error_clear()
*/
struct pitch_error {
  /**
     Error message text is stored in this->msg.mem. The usable text
     part is this->msg.used bytes long.
  */
  pitch_b msg;
  /**
     Error code, generally assumed to be a pitch_rc_e value. The
     "non-error" code is 0.
  */
  int code;
};
typedef struct pitch_error pitch_error;

/** Empty-initialized pitch_error instance, intended for const-copy
    initialization. */
#define pitch_error_empty_m {.msg = pitch_b_empty_m, .code = 0}

/** Empty-initialized pitch_error instance, intended for copy
    initialization. */
PITCH_EXPORT const pitch_error pitch_error_empty;

/**
   If err is not NULL, populates err with the given code and formatted
   string, replacing any existing state. If fmt==NULL then the message
   names the code using pitch_rc_cstr().

   To simplify certain uses, err may be NULL, in which case this is a
   no-op which returns its second argument.

   Returns code on success. If formatting the message fails, err->code
   is set to that failure's code (e.g. PITCH_RC_OOM) and that is
   returned instead.

   As a special case, if 0==code then fmt is ignored and the error
   state is cleared. This will not free any memory held by err but
   will re-set its string to start with a NUL byte, ready for
   re-use later on.

   As a special case, if code==PITCH_RC_OOM then fmt is ignored
   to avoid a memory allocation (which would presumably fail).

   Formatting is as per pitch_appendf().

   @see pitch_error_get()
   @see pitch_error_clear()
   @see pitch_error_propagate()
*/
PITCH_EXPORT int pitch_error_setf(pitch_error *  err, int code,
                                  char const * fmt, ...);

/**
   va_list counterpart to pitch_error_setf().
*/
PITCH_EXPORT int pitch_error_setfv(pitch_error *  err, int code,
                                   char const * fmt, va_list args);

/**
   The simple-string counterpart of pitch_error_setf(): uses the first
   n bytes of msg (strlen(msg) if n is negative) as-is for the
   message. Unlike pitch_error_setf(), it requires a non-NULL msg if
   code is not 0.
*/
PITCH_EXPORT int pitch_error_set(pitch_error * err, int code,
                                 char const * msg, pitch_strlen_t n);

/**
   Fetches the error state from err. Returns err's current error code.

   If str is not NULL then *str will be assigned to the raw
   (NUL-terminated) error string (which might be empty or even
   NULL). The memory for the string is owned by err and may be
   invalidated by any calls which take err as a non-const parameter OR
   which might modify it indirectly through a container object, so the
   client is required to copy it if it is needed for later
   reference. As a special case, if the error object has no message
   then the returned string is set to NULL, as opposed to an empty
   string.

   If len is not NULL then *len will be assigned to the length of
   the (*str) string (in bytes).

   @see pitch_error_set()
   @see pitch_error_clear()
   @see pitch_error_propagate()
*/
PITCH_EXPORT int pitch_error_get(pitch_error const * err,
                                 char const ** str, pitch_size_t *  len);

/**
   If err is not NULL, frees up any resources owned by err and sets
   its error code to 0, but does not free err. This is harmless no-op
   if err is NULL or holds no dynamically allocated no memory.

   @see pitch_error_set()
   @see pitch_error_get()
   @see pitch_error_propagate()
   @see pitch_error_reset()
*/
PITCH_EXPORT void pitch_error_clear(pitch_error *  err);

/**
   Sets err->code to 0 and resets its buffer, but keeps any err->msg
   memory around for later re-use. This is a no-op if err is NULL.

   @see pitch_error_clear()
*/
PITCH_EXPORT void pitch_error_reset(pitch_error *  err);

/**
   Copies the error state from src to dest. If dest contains state, it is
   cleared/recycled by this operation.

   Returns 0 on success, PITCH_RC_MISUSE if either argument is NULL
   or if (src==dest), and PITCH_RC_OOM if allocation of the message
   string fails.

   As a special case, if src->code==PITCH_RC_OOM, then the code is
   copied but the message bytes (if any) are not (under the
   assumption that we have no more memory).
*/
PITCH_EXPORT int pitch_error_copy(pitch_error const * src,
                                  pitch_error *  dest);

/**
   Swaps the state between two pitch_error objects and then resets the
   error state on the `from` object. Intended as an allocation
   optimization when propagating error state up the API.

   This is a no-op if from==to.

   Because this modifies one argument differently from the other, it's
   not exactly like a swap, but it has the effect of moving an error
   from the `from` object to the `to` object, while keeping `to`'s
   former memory intact for re-use (now inside the `from` object).

   Results are undefined if either parameter is NULL or either is not
   properly initialized. i.e. neither may refer to uninitialized
   memory. Copying pitch_error_empty at declaration-time is a simple way
   to ensure that instances are cleanly initialized.
*/
PITCH_EXPORT void pitch_error_propagate(pitch_error *  from, pitch_error *  to);

/**
   Formats fmt and its arguments, then passes the result to
   pfAppend(pfAppendArg, ...) in a single call (no call at all if the
   result is empty).

   The formatting is that of sqlite3_str_appendf(), which supports the
   conventional printf(3) conversions plus a few extensions, notably:

   - `%q`: like `%s` but doubles each `'` character, for embedding in
     an SQL string literal. `%Q` does the same but also adds the outer
     `'` quotes, and renders a NULL pointer as `NULL`. `%w` is like `%q`
     but doubles `"` characters, for SQL identifiers.

   - The `!` flag alters some conversions, e.g. it makes the width and
     precision of `%s` count UTF-8 characters instead of bytes.

   - `%z` works like `%s` but frees its argument with sqlite3_free().
     Do not use this: an error earlier in the format string can leak
     the argument's memory.

   See https://sqlite.org/printf.html for the full list. It inherits
   that implementation's quirks, e.g. an unknown conversion character
   produces no output rather than an error.

   To format a pitch_b, use `"%.*s", (int)b->used, (char const *)b->mem`.

   Because the output is formatted into separate memory before
   pfAppend() is called, the arguments may point into memory which
   pfAppend() modifies, e.g. a pitch_b may be formatted into itself.

   Returns 0 on success, PITCH_RC_MISUSE if fmt is NULL, PITCH_RC_OOM on
   allocation error, PITCH_RC_RANGE if the result would be larger than
   SQLite's string length limit, or the non-0 value returned by
   pfAppend(), unchanged. This function has no error object, so it
   sets no error message.
*/
PITCH_EXPORT int pitch_appendfv(pitch_output_f pfAppend, void * pfAppendArg,
                                const char *fmt, va_list ap );

/**
   Identical to pitch_appendfv() but takes an ellipses list (...)
   instead of a va_list.
*/
PITCH_EXPORT int pitch_appendf(pitch_output_f pfAppend,
                               void * pfAppendArg,
                               const char *fmt,
                               ... );

/**
   Works like pitch_appendf() except that it sends the first n bytes of
   str as-is to pfAppend(). If n is negative, strlen() is used to
   calculate its lentgh.
*/
PITCH_EXPORT int pitch_appendn(pitch_output_f pfAppend, void * pfAppendArg,
                               const char *str, pitch_strlen_t n);


/**
   A pitch_output_f() impl which requires state to be-a (pitch_b*),
   which this function passes to pitch_b_append(). Returns 0 on
   success, PITCH_RC_OOM (probably) on error.
*/
PITCH_EXPORT int pitch_output_f_b(void * state, void const * src, pitch_size_t n);


/**
   Emulates fprintf() using pitch_appendf(). Returns the result of
   passing the data through pitch_appendf() to the given file handle:
   0 on success, PITCH_RC_IO if writing fails, or a formatting error
   as documented for pitch_appendfv(). Returns PITCH_RC_MISUSE if !fp or
   !fmt.
*/
PITCH_EXPORT int pitch_fprintf(FILE * fp, char const * fmt, ...);

/**
   The va_list counterpart of pitch_fprintf().
*/
PITCH_EXPORT int pitch_fprintfv(FILE * fp, char const * fmt, va_list args);

/**
   Works like pitch_appendfv() but returns the formatted output as a
   new NUL-terminated string which the caller owns and must
   eventually pass to pitch_mfree(). An empty result is returned as an
   empty string, not NULL.

   Returns NULL if fmt is NULL or on any error pitch_appendfv() would
   report (PITCH_RC_OOM in practice). The result code is not
   available to the caller; use pitch_b_appendf() where it matters.
*/
PITCH_EXPORT char * pitch_mprintf(char const * fmt, ...);

/**
   va_list counterpart to pitch_mprintf().
*/
PITCH_EXPORT char * pitch_mprintfv(char const * fmt, va_list vargs );

/**
   An snprintf(3) counterpart which formats like pitch_appendf(). It
   writes at most n bytes to dest, including a NUL terminator which it
   always writes (unless n is 0). Truncating the output to fit is not
   an error. Returns 0 on success, 0 without side effects if n is 0,
   and PITCH_RC_MISUSE if !dest or !fmt.
*/
PITCH_EXPORT int pitch_snprintf(char * dest, pitch_size_t n,
                                char const * fmt, ... );

/**
   va_list counterpart to pitch_snprintf()
*/
PITCH_EXPORT int pitch_snprintfv(char * dest, pitch_size_t n,
                                 char const * fmt, va_list args);

/**
   Semantically behaves like malloc(3), but may introduce instrumentation,
   error checking, or similar.
*/
PITCH_EXPORT void * pitch_malloc(pitch_size_t n);
#if 0
/* Attribute temporarily disabled because it injects this
   bit into the API thunk extractor. */
#ifdef __GNUC__
  __attribute__ ((malloc))
#endif
  ;
#endif


/**
   Semantically behaves like free(3), but may introduce instrumentation,
   error checking, or similar.

   Design note: this is named pitch_mfree() instead of pitch_free() to
   avoid any confusion with pitch_dtor().
*/
PITCH_EXPORT void pitch_mfree(void * mem);

/**
   Behaves like realloc(3). Clarifications on the behaviour (because
   the standard has one case of unfortunate wording involving what
   it returns when n==0):

   - If passed (NULL, n>0) then it semantically behaves like
   pitch_malloc(f, n).

   - If 0==n then it semantically behaves like free(2) and returns
   NULL (clarifying the aforementioned wording problem).

   - If passed (non-NULL, n) then it semantically behaves like
   realloc(mem,n).

   - If n is larger than SIZE_MAX, as it can be on 32-bit targets,
   it returns NULL without calling the allocator, leaving mem
   unchanged, as for any failed allocation.
*/
PITCH_EXPORT void * pitch_mrealloc( void * mem, pitch_size_t n );

typedef struct pitch_outputer pitch_outputer;

/**
   A cleanup callback interface for use with pitch_outputer::cleanup().
   Implementations must handle self->state appropriately for its type,
   and clear self->state if appropriate, but must not free the self
   object. It is implementation-specified whether self->state and/or
   self->name are set to NULL by this function. Whether they should be
   often depends on how they're used.
*/
typedef void (*pitch_outputer_cleanup_f)(pitch_outputer *self);

/**
   An interface which encapsulates data for managing a streaming
   output destination, primarily intended for use with pitch_stream()
   but also used internally by cmpp for directing output to a buffer.
*/
struct pitch_outputer {
  /**
     An optional descriptive name for the channel. The bytes
     are owned elsewhere and are typically static or similarly
     long-lived.
  */
  char const * name;

  /**
     Output channel.
  */
  pitch_output_f out;

  /**
     flush() implementation. This may be NULL for most uses of this
     class. Cases which specifically require it must document that
     requirement so.
  */
  pitch_flush_f flush;

  /**
     Optional: if not NULL, it must behave appropriately for its state
     type, cleaning up any memory it owns.
  */
  pitch_outputer_cleanup_f cleanup;

  /**
     State to be passed to `this->out()` and `this->flush()`.

     Whether or not any given instance of this class owns the memory
     pointed to by this member must be documented for their cleanup()
     method.

     Because pitch_outputer instances frequently need to be stashed and
     unstashed via bitwise copying, it is illegal to replace this
     pointer after its initial assignment. The object it points to may
     be mutated freely, but this pointer must stay stable for the life
     of this object.
  */
  void * state;
};

/**
   Empty-initialized pitch_outputer instance, intended for
   const-copy initialization.
*/
#define pitch_outputer_empty_m                                 \
  {.name=NULL, .out = NULL,.flush = NULL, .cleanup = NULL, .state =NULL}

/**
   Empty-initialized pitch_outputer instance, intended for
   non-const-copy initialization. These copies can, for purposes of
   cmpp's output API, be used as-is to have cmpp process its inputs
   but generate no output.
*/
PITCH_EXPORT const pitch_outputer pitch_outputer_empty;

/**
   A pitch_outputer initializer which uses pitch_flush_f_FILE(),
   pitch_output_f_FILE(), and pitch_outputer_cleanup_f_FILE() for its
   implementation. After copying this, the state member must be
   pointed to an opened-for-writing (FILE*).
*/
PITCH_EXPORT const pitch_outputer pitch_outputer_FILE;

/**
   If o->out is not NULL, the result of o->out(o->state,p,n) is
   returned, else 0 is returned.
*/
PITCH_EXPORT int pitch_outputer_out(pitch_outputer *o, void const *p, pitch_size_t n);

/**
   If o->flush is not NULL, the result of o->flush(o->state) is
   returned, else 0 is returned.
*/
PITCH_EXPORT int pitch_outputer_flush(pitch_outputer *o);

/**
   If o->cleanup is not NULL, it is called, otherwise this is a no-op.
*/
PITCH_EXPORT void pitch_outputer_cleanup(pitch_outputer *o);

/**
   The pitch_outputer_cleanup_f() impl used by pitch_outputer_FILE.  If
   self->state is not NULL then it is passed to fclose() (_unless_ it
   is stdin, stdout, or stderr) and set to NULL. self->name is
   also set to NULL.
*/
PITCH_EXPORT void pitch_outputer_cleanup_f_FILE(pitch_outputer *self);


/**
   A pitch_output_f() impl which requires state to be a (FILE*), which
   this function passes the call on to fwrite(). Returns 0 on
   success, PITCH_RC_IO on error.

   If state is NULL then stdout is used.
*/
PITCH_EXPORT int pitch_output_f_FILE(void * state, void const * src, pitch_size_t n);

/**
   A pitch_output_f() impl which requires state to be a ([const] int*)
   referring to a writable file descriptor, which this function
   dereferences and passes to write(2).
*/
PITCH_EXPORT int pitch_output_f_fd(void * state, void const * src, pitch_size_t n);

/**
   A pitch_input_f() implementation which requires that state be
   a readable (FILE*) handle, which it passes to fread(3).
*/
PITCH_EXPORT int pitch_input_f_FILE(void * state, void * dest, pitch_size_t * n);

/**
   A pitch_input_f() implementation which requires that state be a
   readable file descriptor, in the form of an ([const] int*), which
   this function passes to write(2).
*/
PITCH_EXPORT int pitch_input_f_fd(void * state, void * dest, pitch_size_t * n);

/**
   A pitch_flush_f() impl which expects pFile to be-a (FILE*) opened
   for writing, which this function passes the call on to
   fflush(). If fflush() returns 0, so does this function, else it
   returns non-0.
*/
PITCH_EXPORT int pitch_flush_f_FILE(void * pFile);

/**
   A generic streaming routine which copies data from an
   pitch_input_f() to an pitch_outpuf_f().

   Reads all data from inF(inState,...) in chunks of an unspecified
   size and passes them on to outF(outState,...). It reads until inF()
   returns fewer bytes than requested or returns non-0. Returns the
   result of the last call to outF() or (if reading fails) inF().
   Results are undefined if either of inState or outState arguments
   are NULL and their callbacks require non-NULL.  (This function
   cannot know whether a NULL state argument is legal for the given
   callbacks.)

   Here is an example which basically does the same thing as the
   cat(1) command on Unix systems:

   ```
   pitch_stream(pitch_input_f_FILE, stdin, pitch_output_f_FILE, stdout);
   ```

   Or copy a FILE to a string buffer:

   ```
   pitch_b b = pitch_b_empty;
   pitch_FILE * f = fopen(...);
   rc = pitch_stream(pitch_input_f_FILE, f, pitch_output_f_b, &b);
   // On error b might be partially populated.
   // Eventually clean up the buffer:
   pitch_b_clear(&b);
   ```
*/
PITCH_EXPORT int pitch_stream(pitch_input_f inF, void * inState,
                            pitch_output_f outF, void * outState);

/**
   Reads the entire contents of the given input stream, allocating it
   in a buffer. On success, returns 0, assigns *pOut to the buffer,
   and *nOut to the number of bytes read (which will be fewer than are
   allocated). It guarantees that on success it NUL-terminates the
   buffer at one byte after the returned size, with one exception: if
   the stream has no input, both *pOut and *nOut will be set to 0.

   On error it returns whatever code xIn() returns.
*/
PITCH_EXPORT int pitch_slurp(pitch_input_f xIn, void *stateIn,
                             unsigned char **pOut, pitch_size_t * nOut);

/**
   UNTESTED! (?)

   Reads the entire contents of the file named fn, appending it to b.
   The name '-' is an alias for stdin.

   Returns 0 on success, else an error code: if the file cannot be
   opened, pitch_errno_rc() of the resulting errno, with PITCH_RC_IO as
   the default.

   If err is not NULL then:

   1) This is a no-op if err has an error set, returning that code.

   2) Any error triggered by this function is set in err, with a
      message which names fn.

   If err is NULL then errors are reported only by the result code.

   On error b may be partially populated.
*/
PITCH_EXPORT int pitch_slurp_file(char const *fn, pitch_b * b, pitch_error *err);

/**
   Convert an errno value to a pitch_rc_e approximation, defaulting to
   dflt if no known match is found. This is intended for use by
   pitch_f implementations which use errno-using APIs.
*/
PITCH_EXPORT int pitch_errno_rc(int errNo, int dflt);


/**
   If the *n bytes at z end with a newline (LF or CRLF), this reduces
   *n by 1 or 2 to drop it and returns true, else it returns false.
   Only one newline is dropped, and z is not modified, so the result
   is not NUL-terminated at the new length. z is a (void const*) so
   that both a pitch_b's mem and a (char const*) can be passed as-is.
*/
PITCH_EXPORT bool pitch_chomp(void const * z, pitch_size_t * n);

/**
   Advances *p past spaces and tabs (see pitch_isspace()), not going
   past zEnd. *p must not be after zEnd.
*/
PITCH_EXPORT void pitch_skip_space(char const ** p, char const * zEnd);

/**
   Like pitch_skip_space(), but also skips LF and CRLF newlines.
*/
PITCH_EXPORT void pitch_skip_snl(char const ** p, char const * zEnd);

/**
   Moves *p backwards, not going before zBegin, past any spaces, tabs,
   and LF or CRLF newlines, e.g. to trim the end of [zBegin,*p). *p
   must not be before zBegin.
*/
PITCH_EXPORT void pitch_skip_snl_trailing(char const * zBegin,
                                          char const ** p);

/**
   True if the first n bytes of z (strlen(z) if n is negative) are
   "truthy", as Itch's if and expr see them: anything except an empty
   value or a single '0'.
*/
PITCH_EXPORT bool pitch_truthy(char const * z, pitch_strlen_t n);

/**
   Equivalent to pitch_strndup(src,-1).
*/
PITCH_EXPORT char * pitch_strdup(char const * src);

/**
   Similar to strndup(3) but returns NULL if !src.  The returned
   memory must eventually be passed to pitch_mfree(). Returns NULL on
   allocation error. If len is less than 0 and src is not NULL then
   strlen() is used to calculate its length.

   If src is not NULL but len is 0 then it will return an empty
   (length-0) string, as opposed to NULL.
*/
PITCH_EXPORT char * pitch_strndup(char const * src, pitch_strlen_t len);

/**
   True only for ' ' and '\t'.
*/
PITCH_EXPORT bool pitch_isspace(int ch);

/**
   Returns the current error code of the given buffer. Many buffer
   APIs become noops when this function returns non-0.
*/

/**
   Resets the error code of the given buffer to 0.
*/
PITCH_EXPORT void pitch_b_err_clear(pitch_b * b);

/**
   Reserves at least n bytes of capacity in buf. Returns 0 on
   success, PITCH_RC_OOM if allocation fails. Results are undefined
   if !buf.

   If pitch_b_err() is true and n is not 0 then this function
   returns its value without other side effects. If n is 0 then the
   error state is cleared.

   If b is an external buffer then:

   - If n is 0, this disassociates b->mem from b, effectively clearing
     the buffer's state. Else...

   - The buffer is materialized, transformed into a managed buffer.
     This happens even if n is less than b->used because this routine
     is always used in preparation for writing to the buffer.

   - If n>0 then the greater of (n, b->used) bytes of memory are
     allocated, b->used bytes are copied from b->mem (its external
     memory) to the new block, and b->mem is replaced with the new
     block. Afterwards, b->capacity will be non-0.

   This does not change b->used, nor will it shrink the buffer
   (reduce buf->capacity) unless n is 0, in which case it immediately:

   - frees b->mem (if b is a managed buffer)
   - sets b->capacity and b->used to 0
   - sets b->rc to 0

   @see pitch_b_resize()
   @see pitch_b_materialize()
   @see pitch_b_clear()
*/
PITCH_EXPORT int pitch_b_reserve(pitch_b * b, pitch_size_t n);

/**
   If b is a "managed" buffer or b->rc is non-0 then this is a
   no-op and returns b->rc, else b is an "external" buffer and
   it...

   - Allocates enough memory to store b->used bytes plus a NUL
     terminator.

   - Copies b->mem to the new block.

   - NUL-terminates the new block.

   - Assigns b->mem to the new block.

   b is thereby transformed to a managed buffer, i.e. b owns b->mem.

   If pitch_b_err() is non-0 before this call, this call is a no-op
   and that value is returned.

   Returns 0 on success, PITCH_RC_OOM on allocation error.

   This materialization happens automatically on demand by pitch_b
   APIs which write to the buffer but clients should use this to
   ensure that it is managed memory before they manipulate b->mem
   directly. (Editing b->mem for an external buffer specifically
   results in Undefined Behavior.)

   @see pitch_b_external()
*/
PITCH_EXPORT int pitch_b_materialize(pitch_b * b);

/**
   Initializes b to be an "external" buffer pointing to n bytes of the
   given memory. If n is negative, the equivalent of strlen() is used
   to count its length. The buffer API treats external buffers as
   immutable. If asked to write to one, the API will first
   "materialize" the buffer, as documented for pitch_b_materialize().

   Either mem must be guaranteed to outlive b or b must be
   materialized before mem goes out of scope.

   ACHTUNG: it is NEVER legal to pass a pointer which may get
   reallocated, as doing so may change its address, invaliding the
   resulting `b->mem` pointer. Similarly, it is never legal to pass it
   scope-local memory unless b's lifetime is limited to that scope.

   If b->mem is not NULL, this function first passes the buffer to
   pitch_b_clear() to ensure that this routine does not leak any
   dynamic memory it may already own.

   Results are undefined if mem is NULL, but n may be 0.

   Results are undefined if passed a completely uninitialized buffer
   object. _Always_ initialize new buffer objects by copying
   pitch_b_empty or (when appropriate) pitch_b_empty_m.

   This function resets b->rc.

   @see pitch_b_materialize()
*/
PITCH_EXPORT void pitch_b_external(pitch_b * b, void const * mem,
                                   pitch_strlen_t n);

/**
   Convenience equivalent of pitch_b_reserve(b,0).
*/
PITCH_EXPORT void pitch_b_clear(pitch_b * b);

/**
   Returns a buffer from pp's buffer pool, allocating a new one
   if the pool is empty. A pooled buffer may still have memory from
   earlier use, which spares many allocations for short-lived buffers,
   e.g. in client-defined commands and command arguments.

   On allocation error it returns NULL and sets pp's error state to
   PITCH_RC_OOM, so the caller need only return PITCH_RC_OOM.

   The caller must eventually pass the buffer to pitch_b_return(), with
   the same pp, and must not use it after that. Destroying pp while
   any buffer is still borrowed has undefined results (an assert() in
   debug builds).

   When to prefer borrowed buffers over stack-local ones:

   - Loops or hot spots which need to generate or copy an
     iteration-local string.

   When _not_ to use borrowed buffers:

   - When ownership of the buffered memory will be transfered out of
     it. That eliminates any value of buffer reuse.

   - Large content, e.g. typical input files. This can lead to large
     buffers which go mostly unused.

   Example:

   ```
   pitch_b * const b = pitch_b_borrow(pp);
   if( !b ) return PITCH_RC_OOM;
   pitch_b_appendf(b, "hi, %s", zName);
   ...
   int const rc = b->rc;
   if( rc ){
     // An alloc failed
   }
   pitch_b_return(pp, b); // ALWAYS give it back, also on error paths
   return rc;
   ```

   @see pitch_b_return()
*/
PITCH_EXPORT pitch_b * pitch_b_borrow(pitch * pp);

/**
   If b is not NULL then it must have come from pitch_b_borrow(pp),
   and this places it back into pp's buffer pool. The pool keeps a
   limited number of buffers and memory: past those limits, b's
   memory, or b itself, is freed. b must not be used after this. If b
   is NULL this is a harmless no-op. pp must not be NULL.

   @see pitch_b_borrow()
*/
PITCH_EXPORT void pitch_b_return(pitch * pp, pitch_b * b);

/**
   If b is a managed buffer, this resets b->used and
   b->mem[0] (if b->mem is not NULL) to 0. If b is an external buffer,
   this clears all state from the buffer, behaving like
   pitch_b_clear() (making it available for reuse as a managed or
   external buffer).

   This does not (de)allocate memory, only changes the logical "used"
   size of the buffer.

   This function resets b->rc.

   Returns its argument.
*/
PITCH_EXPORT pitch_b * pitch_b_reuse(pitch_b * b);

/**
   Similar to pitch_b_reserve() except that...

   - If pitch_b_err() is true, that result is returned with no other
     side effects.

   For managed buffers:

   - It does not free all memory when n==0. Instead it essentially
     makes the memory a length-0, NUL-terminated string.

   - It will try to shrink (realloc) buf's memory if (n<buf->capacity).

   - It sets buf->capacity to (n+1) and buf->used to n. This routine
     allocates one extra byte to ensure that buf is always
     NUL-terminated.

   - On success it always NUL-terminates the buffer at
     offset buf->used.

   For both managed and external buffers, if n is greater than
   buf->used then the bytes from the old buf->used up to n are
   zeroed.

   For external buffers it behaves slightly differently:

   - If n==buf->used, this is a no-op and returns 0.

   - If n==0 then it behaves like pitch_b_external(buf,"",0)
     and returns 0.

   - Else it materializes the buffer, as per pitch_b_materialize(),
     copies the lesser of (n, buf->used) bytes from buf->mem to that
     memory, NUL-terminates the new block, replaces buf->mem with the
     new block, sets buf->used to n and buf->capacity to n+1.

   Returns 0 on success or PITCH_RC_OOM if a (re)allocation fails. On
   allocation error, the buffer's memory state is unchanged.

   @see pitch_b_reserve()
   @see pitch_b_materialize()
   @see pitch_b_clear()
*/
PITCH_EXPORT int pitch_b_resize(pitch_b * buf, pitch_size_t n);

/**
   Swaps the entire state of the left and right arguments. Results are
   undefined if either argument is NULL or points to uninitialized
   memory.
*/
PITCH_EXPORT void pitch_b_swap(pitch_b * left, pitch_b * right);

/**
   Similar pitch_b_swap() but it also optionally frees one of
   the buffer's memories after swapping them. If clearWhich is
   negative then the left buffer (1st arg) is cleared _after_
   swapping (i.e., the NEW left hand side gets cleared). If
   clearWhich is greater than 0 then the right buffer (2nd arg) is
   cleared _after_ swapping (i.e. the NEW right hand side gets
   cleared). If clearWhich is 0, this function behaves identically
   to pitch_b_swap().

   A couple examples should clear this up:

   ```
   pitch_b_swap_free( &b1, &b2, -1 );
   ```

   Swaps the contents of b1 and b2, then frees the contents
   of the left-side buffer (b1).

   ```
   pitch_b_swap_free( &b1, &b2, 1 );
   ```

   Swaps the contents of b1 and b2, then frees the contents
   of the right-side buffer (b2).
*/
PITCH_EXPORT void pitch_b_swap_free(pitch_b * left, pitch_b * right,
                                    int clearWhich);

/**
   Appends the first n bytes of src, plus a NUL byte, to b,
   expanding b as necessary and incrementing b->used by n. If n is
   less than 0 then the equivalent of pitch_strlen((char const*)src)
   is used to calculate the length.

   If pitch_b_err() is true, its result is returned without further
   side effects.

   If b is an external buffer, it is first transformed into a
   managed buffer.

   Results are undefined if b or src are NULL.

   src may point into b's own memory, e.g. to append a copy of part
   of b to itself.

   If n is 0 (or negative and !*src), this function ensures that
   b->mem is not NULL and is NUL-terminated, so it may allocate
   to have space for that NUL byte.

   When it must grow b, it reserves more than it needs, in proportion
   to b's current capacity, so that a series of appends needs only a
   few reallocations.

   Returns 0 on success, PITCH_RC_OOM if allocation of memory fails.

   If this function succeeds, it guarantees that it NUL-terminates the
   buffer (but that the NUL terminator is not counted in b->used).

   @see pitch_b_appendf()
   @see pitch_b_reserve()
*/
PITCH_EXPORT int pitch_b_append(pitch_b * b, void const * src,
                                pitch_strlen_t n);

/**
   Convenience form of pitch_b_append() which requires a literal
   C-string and appends it all to (pitch_b*) B.
*/
#define pitch_b_append_literal(B,LITERAL) \
  pitch_b_append(B, "" LITERAL, sizeof(LITERAL)-1)

/**
   Uses pitch_appendf() to append formatted output to the given buffer.
   Returns 0 on success, PITCH_RC_OOM if an allocation fails while
   expanding dest, or the non-0 code pitch_appendf() returns, such as
   PITCH_RC_RANGE for a string length it cannot format. Results are
   undefined if either of the first two arguments are NULL.

   If pitch_b_err() is true, its result is returned without further
   side effects.

   @see pitch_b_append()
   @see pitch_b_reserve()
*/
PITCH_EXPORT int pitch_b_appendf(pitch_b * dest, char const * fmt, ...);

/** va_list counterpart to pitch_b_appendf(). */
PITCH_EXPORT int pitch_b_appendfv(pitch_b * dest, char const * fmt,
                                  va_list args);

/**
   Appends the given byte to b. This is slightly more efficient than
   pitch_b_append() for the common case where b has slack memory to
   fill.

   If b->rc is non-0, this is a no-op and returns that code.

   On success this routine always NUL-terminates b. On error,
   b->rc is returned.
*/
PITCH_EXPORT int pitch_b_appendch(pitch_b * b, char c);

/**
   Add an EOL to b if it has content (i.e. b->used is not 0) but does
   not end on one, else do nothing. It does not modify empty buffers.
   b is materialized if needed.

   Returns b->rc and is a no-op if b->rc is non-0 when this
   is called.
*/
PITCH_EXPORT int pitch_b_ensure_eol(pitch_b * b);

/**
   If b ends with a `\n` character or a pair of `\r\n`, the `\n` or
   `\r\n` pair are "chomped" (to use Perl's term for it), reducing
   b->used by 1 or 2, else this function has no side-effects.

   For external buffers, the b->used is adjusted but the memory is
   otherwise not modified (as external buffers are never guaranteed to
   be NUL-terminated). For non-external buffers b is NUL-terminated at
   its new length. If you really need to chomp an external buffer,
   pass it to pitch_b_materialize() first.

   This is a no-op if b->rc is non-0. (We don't strictly need to
   do so, but we do for consistency - b's state should not change when
   errCode is non-0.)
*/
PITCH_EXPORT void pitch_b_chomp(pitch_b * b);

/**
   Expects z to be a single argument intended for future call to
   system()-like function. It is quoted/escaped appropriately and
   appended to b, adding a space between any previous contents of
   b. It will fail, returning PITCH_RC_SYNTAX, if the input contains
   what it believes to be malicious characters or if z contains any
   non-UTF-8 characters. It does not permit control characters of any
   kind, for example.

   If isFilename is true and z starts with a '-' character then the
   result gets prefixed with `./` (or `.\` on Windows) to (A)
   differentiate it from a flag argument and (B) avoid passing an
   unintended, but valid, flag to a command. isFilename has no further
   effect.

   The intent is that this function be called once per argument for a
   pending system()-style call, and b's contents eventually be used as
   the argument for that system()-style call.

   If b->rc is non-0 when this is called, this function is a no-op
   and that value is returned.

   If err is not NULL then any validation-time error state are set in
   err and err->code is returned, It may fail for a number of reasons,
   as it performs checks on the input to avoid certain types of
   malicious uses. If initial validation of b->rc and
   materialization of b (if needed) both pass, err is passed to
   pitch_error_reset() before this function starts its work.

   If err is NULL then this function still returns non-0 on error but
   the caller will not know exactl which validation failed.

   If this function returns PITCH_RC_SYNTAX and err is not NULL, err
   will contain more info about the problem. If it returns any other
   error code, it's an allocation error and err will not have been
   updated.

   On error it always updates b->rc so that subsequent calls
   will not mask the error.
*/
PITCH_EXPORT int pitch_b_esc_arg_v2(pitch_b * b,
                                     pitch_error *  err,
                                     char const *z,
                                     bool isFilename);
/**
   Equivalent to pitch_b_esc_arg_v2() with NULL as its second
   argument.
*/

PITCH_EXPORT int pitch_b_esc_arg(pitch_b * b,
                                  char const *z,
                                  bool isFilename);

/**
   Hex-encodes n bytes of src into n*2 hex-digit bytes appended to
   b. On error, b->rc will be set to non-0 and that value is
   returned. If the final argument is true, upper-case hex digits are
   used, else lower-case are used.

   If pitch_b_err() is non-0 when this is called, this function has
   no side effects and that value is returned.
*/
PITCH_EXPORT int pitch_b_append_hex(pitch_b * b, void const * src,
                                    pitch_size_t n, bool upperCas);

/**
   Equivalent to ((char const *)b->mem) except that if b->rc is
   non-0, this returns NULL. The returned string is effectively
   b->used bytes long unless the user decides to apply his own
   conventions. Note that the buffer APIs generally assure that
   buffers are NUL-terminated, meaning that strings returned from this
   function can (for the vast majority of cases) assume that the
   returned string is NUL-terminated (with a string length of b->used
   _bytes_). It is, however, possible for client code to violate that
   convention via direct manipulation of the buffer or using
   non-NUL-terminated extranal buffers.

   Results are undefined if b is NULL.

   @see pitch_b_str()
   @see pitch_b_cstr2()
*/
PITCH_EXPORT char const * pitch_b_cstr(pitch_b const * b);

/**
   If b has any memory allocated to it and b->rc is 0, that
   memory is returned. If len is not NULL then *len is set to
   b->used. If b has no memory or b->rc is non-0 then NULL is
   returned and *len (if len is not NULL) is set to 0.

   Results are undefined if b is NULL.

   @see pitch_b_str()
   @see pitch_b_cstr()
*/
PITCH_EXPORT char const * pitch_b_cstr2(pitch_b const * b, pitch_size_t *  len);

/**
   Equivalent to ((char *)b->mem) except that if b->rc is non-0
   then NULL is returned. The returned memory is effectively b->used
   bytes long unless the user decides to apply their own conventions.

   Care must be taken to only write to the returned pointer for memory
   owned or write-proxied by this buffer. More specifically, results
   are undefined if b is an external buffer proxying const bytes. When
   in doubt about whether b is external, use pitch_b_materialize()
   to transform it to a managed buffer before using this routine,
   noting that any of the public pitch_b APIs which write to a
   buffer will materialize it on demand if needed.

   @see pitch_b_take()
*/
PITCH_EXPORT char * pitch_b_str(pitch_b const * b);

/**
   "Takes" the memory refered to by the given buffer, transfering
   ownership to the caller. After calling this, b's state will be
   empty. If b is an external buffer, this will materialize it
   first and return NULL if that fails.

   @see pitch_b_materialize()
   @see pitch_b_str()
   @see pitch_b_cstr()
   @see pitch_b_cstr2()
*/
PITCH_EXPORT char * pitch_b_take(pitch_b * b);

/**
   Compares the contents of buffers lhs and rhs using memcmp(3)
   semantics. Returns negative, zero, or positive if the first buffer
   is less then, equal to, or greater than the second.  Results are
   undefined if either argument is NULL.

   When buffers of different length match on the first N bytes,
   where N is the shorter of the two buffers' lengths, it treats the
   shorter buffer as being "less than" the longer one.
*/
PITCH_EXPORT int pitch_b_compare(pitch_b const * lhs,
                                 pitch_b const * rhs);

/**
   Compares b and the first nStr bytes of the given string. If nStr is
   negative, pitch_strlen() is used to calculate it. Returns true if the
   buffer and the string match, as per the rules of
   pitch_b_compare(), else returns false.
*/
PITCH_EXPORT bool pitch_b_eq(pitch_b const * b, char const * str,
                             pitch_strlen_t nStr);

/**
   Overwrites dest's contents with a copy of those from src
   (reusing dest's memory if it has any). If dest and src are the
   same object, this is a no-op which returns dest->rc. Results are
   undefined if either pointer is NULL or invalid. Returns 0 on success,
   PITCH_RC_OOM on allocation error.
*/
PITCH_EXPORT int pitch_b_copy(pitch_b * dest, pitch_b const * src);

/**
   Uses a pitch_input_f() function to buffer input into a pitch_b.

   dest must be a non-NULL, initialized (though possibly empty)
   pitch_b object. Its contents, if any, will be overwritten by
   this function, and any memory it holds might be re-used.

   If pitch_b_err() is true then this function returns its value
   without other side effects.

   The src function is called, and passed the state parameter, to
   fetch the input. If it returns non-0, this function returns that
   error code. src() is called, possibly repeatedly, until it
   reports that there is no more data.

   Whether or not this function succeeds, dest still owns any memory
   pointed to by dest->mem, and the client must eventually free it
   by calling pitch_b_reserve(dest,0).

   dest->mem might (and possibly will) be (re)allocated by this
   function, so any pointers to it held from before this call might
   be invalidated by this call.

   On error non-0 is returned and dest may be partially populated.

   Errors include:

   - Allocation error (PITCH_RC_OOM), in which case dest->rc is
     updated.

   - src() returns an error code, in which case dest->rc is _not_
     modified.

   - The total input size overflows pitch_size_t (PITCH_RC_RANGE), in
     which case dest->rc is _not_ modified.

   Whether or not the state parameter may be NULL depends on the src
   implementation requirements.

   On success dest will contain the contents read from the input
   source. dest->used will be the length of the read-in data, and
   dest->mem will point to the memory. dest->mem is automatically
   NUL-terminated if this function succeeds, but dest->used does not
   count that terminator. On error the state of dest->mem must be
   considered incomplete, and is not guaranteed to be NUL-terminated.

   Example usage:

   ```
   pitch_b buf = pitch_b_empty;
   int rc = pitch_b_fill_from( &buf,
     pitch_input_f_FILE,
      stdin );
   if( rc ){
   fprintf(stderr,"Error %d (%s) while filling buffer.\n",
   rc, pitch_rc_cstr(rc));
   pitch_b_reserve( &buf, 0 );
     return ...;
   }
   ... use the buf->mem ...
   ... clean up the buffer ...
   pitch_b_reserve( &buf, 0 );
   ```

   To take over ownership of the buffer's memory, do:

   ```
   void * mem = buf.mem;
   buf = pitch_b_empty;
   ```

   In which case the memory must eventually be passed to pitch_mfree()
   to free it.
*/
PITCH_EXPORT int pitch_b_fill_from(pitch_b * dest, pitch_input_f src,
                                   void * state);

/**
   A pitch_b_fill_from() proxy which overwrite's dest->mem with
   the contents of the given FILE handler (which must be opened for
   read access).  Returns 0 on success, after which dest->mem
   contains dest->used bytes of content from the input source. On
   error dest may be partially filled.
*/
PITCH_EXPORT int pitch_b_fill_from_FILE(pitch_b * dest, FILE * src);

/**
   A wrapper for pitch_b_fill_from_FILE() which gets its input
   from the given file name.

   If pitch_b_err() is true then this function returns its value
   without other side effects.

   It supports the name '-' as an alias for stdin.

   Returns 0 on success and PITCH_RC_OOM on allocation error. If the
   file cannot be opened it returns pitch_errno_to_rc() of the
   resulting errno, with PITCH_RC_IO as the default, so a missing file
   gives PITCH_RC_NOT_FOUND and a permissions failure PITCH_RC_ACCESS. A
   read error, including reading a directory, gives PITCH_RC_IO. This
   function has no error object, so callers which report the failure
   must name the file themselves.
*/
PITCH_EXPORT int pitch_b_fill_from_filename(pitch_b * dest,
                                            char const * filename);

/**
   Writes the given buffer to the given filename. Returns 0 on success,
   PITCH_RC_MISUSE if !b or !fname. If opening, writing, flushing, or
   closing the file fails, it returns pitch_errno_to_rc() of the resulting errno,
   with PITCH_RC_IO as the default (so a missing directory gives
   PITCH_RC_NOT_FOUND, a permissions failure PITCH_RC_ACCESS, and a full
   disk PITCH_RC_IO). This function has no error object, so callers
   which report the failure must name the file themselves.

   If pitch_b_err() is true, that result is returned with no other
   side effects.

   It supports the name '-' as an alias for stdout.
*/
PITCH_EXPORT int pitch_b_to_filename(pitch_b const * b,
                                     char const * fname);

/**
   Returns the "used" size of b, or 0 if !b.
*/
#define pitch_b_size(b) (b)->used

/**
   Returns b's sticky error code: 0 if it has none.
*/
#define pitch_b_err(b) (b)->rc

/**
   Returns the current capacity of b, or 0 if !b.
*/
#define pitch_b_capacity(b) (b)->capacity

/**
   Flags for use with pitch_ctor_opt::flags.
*/
enum pitch_ctor_e {
  /* Sentinel. */
  pitch_ctor_F_NONE       = 0,
  /* Disables the include command and #include. */
  pitch_ctor_F_NO_INCLUDE = 0x01,
  /* Disables the pipe command and #pipe. */
  pitch_ctor_F_NO_PIPE    = 0x02,
  /* Disables the query command and #query. */
  pitch_ctor_F_NO_DB      = 0x04,
  /* Disables #module. */
  pitch_ctor_F_NO_MODULE  = 0x08,
  /**
     Disables the functionality specified by the other members of this
     enum and may disable specific features of other commands and
     directives. For example, the #base64 directive is not disabled
     with this flag but using its `-f FILENAME` flag will trigger an
     error in sandbox mode.
  */
  pitch_ctor_F_SANDBOX_MODE = 0x10
};

/**
   An initializer callback for use in plugging client-side extensions
   into an pitch object when it is constructed, or later via a
   loadable module.

   The library calls this during pitch_ctor(), after any initialization
   of its own succeeds (this callback is not called if prior
   initialization fails). Implementations are expected to plug in any
   new functionality to the object, e.g. using pitch_cmd_add(), and
   return 0 on success. On error they must return a non-0 value from
   the pitch_rc_e enum and are encouraged to write an error message
   using pitch_err_setf() or equivalent. Any message set there will be
   propagated back through pitch_ctor_opt::error if that is not NULL.

   See pitch_ctor_opt::init.
*/
typedef int (*pitch_client_init_f)(pitch*);

/**
   A configuration object for pitch_ctor(). This type may be extended
   as new construction-time customization opportunities are
   discovered.
*/
struct pitch_ctor_opt {
  /**
     Bitmask from the pitch_ctor_e enum. Any bits set from outside of
     those will trigger an initialization error. The library may
     internally use bits not in that set.
  */
  pitch_flag32_t flags;

  /**
     If not NULL then this must name either an existing SQLite3 db
     file or the name of one which can be created on demand. If NULL
     then an in-memory or temporary database is used (which one is
     unspecified). The library copies these bytes, so they need not be
     valid after a call to pitch_ctor().

     The db is opened when the instance first needs it, not by
     pitch_ctor(), so a problem with this file is reported then, via
     the instance's error state.
  */
  char const * dbFile;

  /**
     Optional initialization callback, called during construction, to
     plug in client-defined extensions. If it returns non-0, that
     pitch_ctor() fails with that result code. See the
     pitch_client_init_f() typedef's docs for the interface's
     description.
  */
  pitch_client_init_f init;

  /**
     Optional error object to record error messages to.  May be NULL,
     in which case errors are reported only by their result code.
  */
  pitch_error *error;
};
typedef struct pitch_ctor_opt pitch_ctor_opt;

/**
   Creates a new pitch instance, configured by opt, which may be NULL
   to use the defaults. On success, returns 0 and assigns *pp to the
   new instance, which the caller must eventually pass to
   pitch_dtor(). On error, returns non-0 and sets *pp to NULL.

   Acquisition of costly resources, namely the database, may be
   delayed until after this returns, until they are first needed.

   Errors:

   - PITCH_RC_MISUSE if opt->flags contains bits which are not
     pitch_ctor_e values.

   - PITCH_RC_OOM on allocation error.
*/
PITCH_EXPORT int pitch_ctor(pitch **pp, pitch_ctor_opt const * opt);

/**
   If pp is not NULL then this frees any resources it owns then frees
   pp, else this is a no-op.

   Results are undefined if pp either somehow did not come from
   pitch_ctor() or a given instance is passed twice to this function.
*/
PITCH_EXPORT void pitch_dtor(pitch *pp);

/**
   Returns a handle to pp's database, lazily initializing it if
   needed. If this returns NULL then initialization failed and pp's
   error state is updated. Once this function has returned non-NULL,
   it will continue to do so through pp's lifetime - only the first
   call may fail. Thus apps may call this to ensure that the db is
   initialized, then rely on it always being non-NULL if the initial
   call succeeds.

   This handle is exposed so that client-side extensions may plug
   features into the db, e.g.  new functions. The returned object is
   owned by pp and all database objects (tables, views, triggers,
   indexes, and functions) in it starting with "pitch" are reserved
   for its own use.

   Client code MAY:

   - Add new user-defined functions, virtual tables, and collations to
     the db.

   - Run arbitrary SQL, provided they do not interact with database
     objects named with a prefix of "pitch" except those documented in
     the public API. All such objects are internal details and subject
     to change at the developers' whims.

   - Hold cached statements. Clients may need to use `sqlite3_reset()`
     to release locks before calling into the library.

   - Replace the tracing callback. See pitch_sql_trace_set().

   - Change the busy timeout, noting that the library will fail loudly
     for any sort of locking error (it does no special handling of
     SQLITE_BUSY).

   - ATTACH and DETACH other database files.

   - Use sqlite3_interrupt(), with the caveat that the library will
     translate that to an uncatchable error.


   Client code MUST NOT EVER IN A MILLION YEARS:

   - Close the db. Duh.

   - Rename its "main" schema using sqlite3_db_config(). Its main db's
     name is "pitch".

   - Interact with any db objects with a name prefix of "pitch"
     unless such objects are very specifically described as
     public somewhere in these API docs or the user's manual.

   - Hold locks on the db when calling into the library.

   - Use transactions and savepoints willy-nilly. Pitch stores much of
     its internal state in this db. That means that sequences such as
     the following will cause Pitch to misbehave: (1) open a savepoint
     (2) change Pitch variables (3) roll back the savepoint (4)
     continue to process input (as opposed to triggering an error). At
     that point, any changes made to variables (and possibly other
     internal state) in that time are reverted. When
     transactions/savepoints are (A) used without any intervening
     library calls (so no change in pp's state) or (B) committed, then
     no such issues are expected. It is only when rolling back and
     continuing, without triggering an error, that misinteractions are
     to be expected. This is an architectural limitation, not a bug
     which will be lifted.

   - Use the db in a multi-threaded manner. In default builds it is
     not thread-safe because the library is single-threaded and this
     database is primarily for its own use. The one exception is that
     it is legal to call sqlite3_interrupt() from an arbitrary thread
     _if_ the client can ensure that doing so does not race with the
     db being closed (when the pitch instance is cleaned up).

   - Replace any built-in collations or SQL functions unless they are
     100% interface-compatible.

   - Probably other stuff too. The rule of thumb is: if something
     seems like it _might_ interfere with Pitch's use of the db then
     refrain from doing so.


   One tiny function but a full page of caveats. Pay heed.
*/
PITCH_EXPORT sqlite3* pitch_db_handle(pitch*pp);

/**
   Returns pp's current result code: 0 if it has no error. If zMsg is
   not NULL, *zMsg is set to the error message, or NULL if there is no
   error or no message. If nMsg is not NULL, *nMsg is set to the
   message's length. The message memory is owned by pp and is
   invalidated by any call which might modify pp's result.
*/
PITCH_EXPORT int pitch_err_get(pitch const * pp, char const ** zMsg,
                               pitch_size_t * nMsg);

/** Like pitch_err_get() but fetches only the error code. */
#define pitch_err_code(PP) pitch_err_get((PP), NULL, NULL)

/**
   Sets pp's result to the given code and formatted message (as per
   pitch_appendf()), or a message naming the code if fmt is NULL, and
   returns code. If code is 0, this clears the result instead. If
   formatting fails, the result becomes PITCH_RC_OOM and that is
   returned. If pp has a sticky error (see the result model above),
   this does nothing and returns that error's code.
*/
PITCH_EXPORT int pitch_err_setf(pitch * pp, int code, char const * fmt, ...);


/**
   Non-variadic form of pitch_err_setf() which uses the first nMsg
   bytes of zMsg, or strlen(zMsg) if nMsg is negative.
*/
PITCH_EXPORT int pitch_err_set(pitch * pp, int code, char const * zMsg,
                               pitch_strlen_t nMsg);

/**
   Clears pp's result, including any sticky error, keeping its memory
   for re-use.
*/
PITCH_EXPORT void pitch_err_reset(pitch * pp);

/**
   Returns pp's result code, and sets *z (if z is not NULL) to the
   result's bytes and *n (if n is not NULL) to their length. The bytes
   are the value if the code is 0, else the error message. *z is
   never set to NULL: it is "" if the result is empty. The memory is
   owned by pp and is invalidated by any call which might modify
   pp's result.
*/
PITCH_EXPORT int pitch_result_get(pitch const * pp, char const ** z,
                                  pitch_size_t * n);

/**
   Sets pp's result to the code 0 and a copy of the first n bytes of
   z (strlen(z) if n is negative). z may be NULL to set an empty
   result. Returns 0, PITCH_RC_OOM on allocation error, or pp's sticky
   error code (see the result model above).
*/
PITCH_EXPORT int pitch_result_set(pitch * pp, char const * z, pitch_strlen_t n);

/**
   Sets the variable zName, in the current Itch frame, to the first
   nVal bytes of zVal (strlen(zVal) if nVal is negative). A zVal of
   NULL is treated as "". A name which starts with "::" (and is longer
   than that) refers to a variable in the global frame. Global vars
   are the ones directives see.

   nName works like nVal. Names are not validated, as in Tcl: any
   string is a legal name, though not every name can be referenced
   using $name syntax.

   Returns 0 on success. Errors include PITCH_RC_MISUSE for a NULL
   name, PITCH_RC_OOM, and PITCH_RC_DB. Vars live in pp's db, so the
   first call to this may open it (see pitch_ctor_opt::dbFile), and a
   failure to open it is reported here.

   Design note: the nName argument is in this interface because
   internally we're frequently pointing at non-NUL-terminated tokens.
*/
PITCH_EXPORT int pitch_var_set(pitch * pp, char const * zName,
                               pitch_strlen_t nName, char const * zVal,
                               pitch_strlen_t nVal);

/**
   Appends the first nVal bytes of zVal (strlen(zVal) if nVal is
   negative) to the JSON list in list, in place, as the Itch command
   [list append] would. A zVal of NULL is treated as "". The value is
   stored as JSON if it starts with '[' or '{' and is valid JSON or
   JSON5, as an integer if it is one in canonical form (it reads back
   identically), else as a string. Build a list from scratch by
   starting with "[]": an empty buffer is not a list (as for Itch's
   list commands).

   Returns 0 on success, else an error code, also set in pp's result,
   e.g. PITCH_RC_ITCH_ERROR if list does not hold a JSON list and
   PITCH_RC_MISUSE if list is NULL. On error, list is not modified.
   This uses pp's db, so the first call to it may open that db (see
   pitch_ctor_opt::dbFile).
*/
PITCH_EXPORT int pitch_json_append(pitch * pp, pitch_b * list,
                                   char const * zVal, pitch_strlen_t nVal);

/**
   Sets *pValid to whether the first n bytes of z (strlen(z) if n is
   negative) are valid JSON or JSON5 text, as SQLite's json_valid(z,3)
   and the Itch command `json valid` do. Any JSON value counts, not
   just lists and objects.

   Returns 0 on success, whatever the answer, else an error code, also
   set in pp's result, in which case *pValid is false: PITCH_RC_MISUSE
   if z is NULL, or a db or allocation error. This uses pp's db, so the
   first call to it may open that db (see pitch_ctor_opt::dbFile).
*/
PITCH_EXPORT int pitch_json_valid(pitch * pp, char const * z,
                                  pitch_strlen_t n, bool * pValid);

/**
   Looks up the variable zName as pitch_var_set() would. If it exists,
   appends its value to out (if out is not NULL) and returns 0. If it
   does not exist, returns PITCH_RC_NOT_FOUND without modifying pp's
   result: that is not an error. Any other return value is an error
   code, also set in pp's result.

   Passing NULL for out checks for a variable's existence.
*/
PITCH_EXPORT int pitch_var_get(pitch * pp, char const * zName,
                               pitch_strlen_t nName, pitch_b * out);

/**
   Unsets the variable zName, looked up as pitch_var_set() would.
   Unsetting a variable which does not exist is not an error. Returns
   0 or an error code.
*/
PITCH_EXPORT int pitch_var_unset(pitch * pp, char const * zName,
                                 pitch_strlen_t nName);

/**
   Pushes a new Itch stack frame, a child of the current one, and
   makes it current, as calling a lambda does. Returns its id, which
   is never 0, for passing to pitch_frame_pop(). Returns 0 if the
   stack is full, in which case pp's result holds a script error.

   For example, to evaluate a script in a new frame, as `eval -down`
   does:

   ```
   uint32_t const fid = pitch_frame_push(pp);
   if( !fid ) return pitch_err_code(pp);
   rc = pitch_eval(pp, zName, zScript, -1);
   rc2 = pitch_frame_pop(pp, fid);
   if( rc2 ) rc = rc2;
   ```
*/
PITCH_EXPORT uint32_t pitch_frame_push(pitch * pp);

/**
   Pops the current frame, which must be the one pitch_frame_push()
   returned id for, deleting its variables, and makes its parent
   current. Returns 0 on success, without modifying pp's result, so
   that the result of whatever ran in the frame survives. Returns
   PITCH_RC_MISUSE if id is not the current frame's (including an
   attempt to pop the global frame), or another error code for a db
   error.
*/
PITCH_EXPORT int pitch_frame_pop(pitch * pp, uint32_t id);

/**
   Returns the current frame's depth: 0 for the global frame, 1 for
   its children, and so on.
*/
PITCH_EXPORT int pitch_frame_depth(pitch const * pp);

/**
   Makes the frame "up" levels above the current one current, as the
   Itch `-up` flags do, so that variable and eval APIs operate there:
   0 is the current frame, 1 its parent, and so on. *pToken is set to
   a value which the caller must pass to pitch_frame_restore() when
   done. As with Tcl's uplevel, frames pushed in the meantime are
   children of the new current frame, and they must be popped before
   restoring.

   Returns 0, or a script error code (PITCH_RC_ITCH_ERROR) if up is
   negative or greater than pitch_frame_depth(), in which case
   *pToken is not modified and nothing needs restoring.
*/
PITCH_EXPORT int pitch_frame_up(pitch * pp, int up, unsigned * pToken);

/** Undoes pitch_frame_up(). */
PITCH_EXPORT void pitch_frame_restore(pitch * pp, unsigned token);

/**
   Evaluates the first n bytes of zScript (strlen(zScript) if n is
   negative) as an Itch script (see doc/itch.md). Returns the result
   code of its last command, or of the first one which fails, and
   leaves that command's result (its value or error message) in pp's
   result. The result of an empty script is empty.

   zName is the script's name for error messages, which start with
   "NAME:LINE:COLUMN: " (1-based lines, 0-based columns). If it is
   NULL, "<unnamed>" is used.

   If zName is NULL and the script lies within the one currently
   being evaluated, e.g. a {...} argument's tok.zInner in a command's
   callback, error positions are relative to that script, as they
   are for Itch's own commands' bodies. Otherwise a NULL zName means
   "<unnamed>".

   The outermost call (one not made while Itch code is running) ends
   successfully at a top-level return, and reports a break or continue
   as an error. Calls made while Itch code is running, e.g. from a
   command's callback, return those codes (PITCH_RC_ITCH_RETURN,
   PITCH_RC_ITCH_BREAK, PITCH_RC_ITCH_CONTINUE) as-is, as Tcl_Eval()
   does, so that they reach the enclosing lambda or loop. Commands
   which implement loops can use pitch_loop_rc() to handle them.

   Script-level errors (see the result model above) leave pp usable
   as-is. Returns pp's sticky error code, without evaluating anything,
   if it has one.
*/
PITCH_EXPORT int pitch_eval(pitch * pp, char const * zName,
                            char const * zScript, pitch_strlen_t n);

/**
   Preprocesses the first n bytes of zIn (strlen(zIn) if n is
   negative), sending the output to pp's output channel (see
   pitch_output_set()), which is flushed at the end. zName is the
   input's name for error messages, as for pitch_eval().

   Lines which start with the directive delimiter, optionally
   preceded by spaces or tabs, are directives. Each one is a single
   Itch command, minus the delimiter, which extends to the end of the
   line, or further if the line ends inside a {...}, [...], (...), or
   quoted string, or with a backslash. The command name must be a
   literal word, which names either a built-in directive or an Itch
   command. Directives' results are discarded: use the Itch emit
   command to produce output. All other lines are output as-is.

   Processing stops at the first error. Returns 0 or an error code,
   in which case pp's result holds the error message. Returns pp's
   sticky error code, without processing anything, if it has one.
*/
PITCH_EXPORT int pitch_process(pitch * pp, char const * zName,
                               char const * zIn, pitch_strlen_t n);

/**
   Reads fp, which must be opened for reading, to its end and passes
   what it read to pitch_process(), with zName as the input's name. It
   does not close fp.

   Returns pitch_process()'s result, PITCH_RC_MISUSE if fp is NULL,
   or, if reading fails, the error code of the read failure, in which
   case pp's result says which input could not be read and nothing is
   processed. Returns pp's sticky error code, without reading
   anything, if it has one.
*/
PITCH_EXPORT int pitch_process_FILE(pitch * pp, char const * zName,
                                    pitch_FILE * fp);

/**
   Appends zDir to the list of directories in which #include looks
   for a relative file name which is not found relative to the
   including input. They are searched in the order they were added.
   Trailing slashes are ignored, and adding a directory which is
   already in the list does nothing.

   Returns 0 on success, PITCH_RC_MISUSE if zDir is NULL or empty, or
   PITCH_RC_OOM. Returns pp's sticky error code, without other side
   effects, if it has one.
*/
PITCH_EXPORT int pitch_include_dir_add(pitch * pp, char const * zDir);

/**
   Turns @token@ expansion in pp's current @token@ state on or off, as
   the Itch command `@ on` or `@ off` would. Like `#@` changes, it
   lasts until it is changed again or the input which made it ends:
   set before pitch_process(), it applies to all later inputs.

   Returns 0 on success, or pp's sticky error code, without other side
   effects, if it has one.
*/
PITCH_EXPORT int pitch_attokens_enable(pitch * pp, bool on);

/**
   Returns true if pp's @token@ expansion is currently enabled,
   else false.
*/
PITCH_EXPORT bool pitch_attokens_enabled(pitch const* pp);

/**
   Fetches pp's current @token@ state: *pOn is set to whether
   expansion is on, and *pzOpen and *pzClose to the opening and
   closing delimiters. Any of the pointers may be NULL. The strings
   are owned by pp and are invalidated by any change to the @token@
   state.
*/
PITCH_EXPORT void pitch_attokens_get(pitch const * pp, bool * pOn,
                                     char const ** pzOpen,
                                     char const ** pzClose);

/**
   Sets the delimiters of pp's current @token@ state, as the Itch
   command `@ delimiter OPEN CLOSE` does. If both are NULL, the
   default ("@" and "@") is used. This lasts as long as a change made
   by pitch_attokens_enable() does.

   Returns 0 on success, PITCH_RC_MISUSE if only one of them is NULL
   or either is not a valid delimiter (see pitch_delimiter_valid()), or
   pp's sticky error code, without other side effects, if it has one.
*/
PITCH_EXPORT int pitch_attokens_delimiter_set(pitch * pp,
                                              char const * zOpen,
                                              char const * zClose);

/**
   Pushes a copy of pp's current @token@ state onto its @token@ state
   stack, as the Itch command `@ push` does, for changing with
   pitch_attokens_enable() and pitch_attokens_delimiter_set() and
   later restoring with pitch_attokens_pop(). pitch_process() pops
   anything which its input pushes but does not pop.

   Returns 0 on success, a script error (PITCH_RC_ITCH_ERROR) if the
   stack is full, or pp's sticky error code, without other side
   effects, if it has one.
*/
PITCH_EXPORT int pitch_attokens_push(pitch * pp);

/**
   Pops pp's @token@ state stack, restoring the state which was
   current when pitch_attokens_push() was called. Returns 0 on
   success, a script error (PITCH_RC_ITCH_ERROR) if there is no pushed
   state, or pp's sticky error code, without other side effects, if
   it has one.
*/
PITCH_EXPORT int pitch_attokens_pop(pitch * pp);

/**
   Sets pp's output channel, where pitch_process() and the Itch emit
   command send output, to a bitwise copy of *out, or disables output
   if out is NULL. pp never calls out->cleanup(): the caller owns out
   and must keep out->state valid for as long as pp might generate
   output. A new pitch instance has no output channel, so its output
   is discarded until this is called.
*/
PITCH_EXPORT void pitch_output_set(pitch * pp, pitch_outputer const * out);

/**
   Swaps pp's output channel with *io: pp's output goes to a bitwise
   copy of *io, and *io is set to a bitwise copy of pp's previous
   channel. Calling it again with the same io restores the original
   channel. This is the way to temporarily redirect output, e.g. to
   capture it in a buffer using pitch_output_f_b():

   ```
   pitch_b buf = pitch_b_empty;
   pitch_outputer io = pitch_outputer_empty;
   io.out = pitch_output_f_b;
   io.state = &buf;
   pitch_output_swap(pp, &io);
   rc = pitch_process(pp, zName, zIn, -1);
   pitch_output_swap(pp, &io);
   ```

   As for pitch_output_set(), pp never calls a channel's cleanup().
*/
PITCH_EXPORT void pitch_output_swap(pitch * pp, pitch_outputer * io);

/**
   Sets pp's SQL trace channel to a bitwise copy of *out, or turns SQL
   tracing off if out is NULL. While it is on, each SQL statement pp
   runs, including the ones it uses internally, is written to out as
   one "NAME:LINE:COL: SQL" line (without the position if there is
   none). If expand is true, the SQL has its bound values expanded in
   place of the parameters. As for pitch_output_set(), pp never calls
   out->cleanup(), and the caller must keep out->state valid for as
   long as pp might trace. Errors writing to out are ignored.

   This may be called before or after pp's db is opened. Returns 0, an
   error code (which is also set in pp's error state) if installing
   the tracer in an already-open db fails, or pp's sticky error code,
   without other side effects, if it has one.
*/
PITCH_EXPORT int pitch_sql_trace_set(pitch * pp, pitch_outputer const * out,
                                     bool expand);


/**
   Expects to be passed a non-NULL pointer and its ostensible length.
   If n<0 then this returns strlen(z) else it returns n.

   This implements the library's common "if n<0 then use strlen()"
   convention.
*/
PITCH_EXPORT pitch_size_t pitch_strlen(char const *z, pitch_strlen_t n);

/************************************************************************
  Client-defined commands.

  Clients may add Itch commands, which also work as directives (see
  README.md). A command's callback gets a pitch_args describing the
  call and sets pp's result, e.g. via pitch_result_set(), or an error,
  e.g. via pitch_args_errf(), and returns its code.

  These structs are read directly. This API makes no binary
  compatibility promises: code using it must be built against the
  exact libpitch version it runs with.

  Functions named pitch_dx_...() work only on behalf of a directive in
  an input being processed by pitch_process(), e.g. to get at the
  input which follows the directive's line. "dx" is derived from this
  code's parent project, where it means "directive context".
************************************************************************/

/**
   A token of a script or directive line, pointing into its source.
   Read-only. It is mostly of interest for error positions.
*/
struct pitch_token {
  /** Start of the token. */
  unsigned char const *z;
  /** Length of the token in bytes. */
  pitch_size_t n;
  /**
     For string and group tokens, the part between the opening and
     closing characters. For others, the same as z and n.
  */
  unsigned char const *zInner;
  /** The length of this->zInner. */
  pitch_size_t nInner;
  /** The token's type. Its values are unspecified. */
  int ttype;
  /** True if Itch interpolation might change this token's value. */
  bool needsInterp;
};
typedef struct pitch_token pitch_token;

/**
   An argument to a command.
*/
struct pitch_arg {
  /**
     The argument's value: interpolated, unless the command has the
     pitch_cmd_F_NO_INTERPOLATE flag, in which case it is the token's
     content (e.g. the inside of a {...} group). Always
     NUL-terminated. It is valid only during the call.
  */
  char const * z;
  /** strlen(z), except that z may contain NUL bytes. */
  pitch_size_t n;
  /**
     The raw token. Its contents may differ from this->z in that it is
     uninterpolated and it is NOT guaranteed to be NUL-terminated.  In
     fact, it will NOT be NUL-terminated more often that it is.
  */
  pitch_token tok;
};
typedef struct pitch_arg pitch_arg;

typedef struct pitch_cmd pitch_cmd;

/**
   Argument state passed to pitch_cmd() when an Itch command is called
   or a directive is invoked.
*/
struct pitch_args {
  /** The invoking pitch instance. */
  pitch * pp;
  /** The command being called. Its state member is the client's. */
  pitch_cmd const * cmd;
  /** Number of entries in argv, including argv[0]. */
  unsigned argc;
  /**
     The arguments. argv[0] is the command's name. Lifetime of this
     list's entries ends when the being-invoked pitch_cmd_f() returns,
     so any information which implementations need to retain must be
     copied.
  */
  pitch_arg const * argv;
  /** True if the command was called as a directive. */
  bool isDirective;
};
typedef struct pitch_args pitch_args;

/**
   A command's callback. See pitch_args.

   On success, must return 0. On error, must (with one exception noted
   below) update args->pp's error state using pitch_err_set() and
   friends, and return that result.

   It may return PITCH_RC_ITCH_F_USAGE without setting the error state
   a message to get a generic usage error, made from the command's
   pitch_cmd::zUsage string.
*/
typedef int (*pitch_cmd_f)(pitch_args const * args);

/** Flags for pitch_cmd::flags. */
enum pitch_cmd_e {
  /**
     Pass the arguments (but not the command name) uninterpolated:
     each one's value is its token's content. The command name
     (argv[0]) is necessarily interpolated before it can be invoked.
  */
  pitch_cmd_F_NO_INTERPOLATE = 0x01,
  /** Refuse to run in sandbox mode (pitch_ctor_F_SANDBOX_MODE). */
  pitch_cmd_F_NOT_IN_SANDBOX = 0x02,
  /**
     The command may take a block: on a directive line which ends in a
     bare << or <<<, the following input up to #/NAME belongs to
     it. The callback gets it via pitch_dx_block(), and skipping
     (e.g. in a false #if) passes over it as a unit. Without this
     flag, or when called as a script command, a trailing << is just
     an argument.
  */
  pitch_cmd_F_BLOCK          = 0x04,
  /**
     The command always takes a block, closed by #/NAME, whether or
     not its directive line ends in << or <<<, e.g. for an #if-like
     directive. A trailing <<< still means that one newline is
     removed from the block's output (see pitch_dx_block()). Called
     from Itch code, as a command, it has no block. Implies
     pitch_cmd_F_BLOCK.
  */
  pitch_cmd_F_BLOCK_ALWAYS   = 0x08,
  /**
     Like pitch_cmd_F_BLOCK, but skipping passes over the block
     literally, to the first #/NAME line, so that its body need not
     contain balanced directives: for commands which use the body as
     something other than preprocessed input, e.g. as Itch code, via
     pitch_dx_heredoc(). A command with this flag also needs
     pitch_cmd_F_BLOCK, and cannot have pitch_cmd_F_BLOCK_ALWAYS.
  */
  pitch_cmd_F_RAW_BLOCK      = 0x10,
  /**
     Reserved: pitch_cmd_add() does not accept it. The directive line
     is not tokenized. It extends to the first newline which is not
     backslash-escaped, and the callback gets only argv[0].

     (This is a historical remnant and may go away.)
  */
  pitch_cmd_F_RAW_LINE       = 0x20
};

/**
   A command/directive definition for use with pitch_cmd_add().
*/
struct pitch_cmd {
  /** The name. Its memory must outlive the registration. */
  char const * zName;
  /**
     Set by the library to strlen(zName). Ignored by
     pitch_cmd_add(). This is used to speed up searches for
     commands.
  */
  pitch_size_t nName;
  /** The callback. */
  pitch_cmd_f f;
  /** Arbitrary state for f, available via args->cmd->state. */
  void * state;
  /**
     If not NULL, called with this->state when the command is
     replaced, its pitch instance is destroyed, or if pitch_cmd_add()
     fails.
  */
  void (*dtor)(void *state);
  /**
     The number of arguments required (not counting argv[0]), or -1
     for any number. If not negative, invoking this command with a
     different number of arguments triggers an error.

     In practice all but the most trivial of commands need arity=-1.
     We "could" add a minArgs/maxArgs combination to this class to
     allow the library to intercept a wider range of usage errors than
     it currently can on its own, but that seems like overkill because
     commands need to validate their arguments anyway.
  */
  int arity;
  /** Bitmask of pitch_cmd_e values. */
  pitch_flag32_t flags;
  /**
     Brief usage text for error messages, not including the name.
  */
  char const * zUsage;
  /** Internal use only. Ignored by pitch_cmd_add(). */
  pitch_cmd * closer;
};

/**
   Registers a copy of c, replacing any command with the same name,
   built-in ones included. Returns 0, PITCH_RC_MISUSE if c->zName is
   NULL or empty, c->f is NULL, c->flags has bits other than the
   non-reserved pitch_cmd_e values, or c->flags has an invalid
   combination of them (see pitch_cmd_F_RAW_BLOCK), PITCH_RC_OOM, or
   pp's sticky error code.

   On error, c->dtor (if set) is called. That is: if c->dtor is not
   NULL then this function takes over ownership of c->state regardless
   of whether the call succeeds or fails (only the timing of the
   c->dtor() call differs).
*/
PITCH_EXPORT int pitch_cmd_add(pitch * pp, pitch_cmd const * c);

/**
   True if args->argv[i] exists and looks like a flag: a bare word
   (not a string or group, and not changed by interpolation) of at
   least two bytes which starts with '-'.
*/
PITCH_EXPORT bool pitch_args_flaglike(pitch_args const * args, unsigned i);

/**
   True if args->argv[i] exists, looks like a flag (see
   pitch_args_flaglike()), and is spelled exactly as zFlag (e.g. "-x").
*/
PITCH_EXPORT bool pitch_args_isflag(pitch_args const * args, unsigned i,
                                    char const * zFlag);

/**
   Reports args->argv[i] as an unknown flag for the command, as the
   built-in commands do, and returns the error code. By convention,
   flags come before other arguments and an argument which looks like
   a flag (a bare word starting with '-') but is not a known one is an
   error.
*/
PITCH_EXPORT int pitch_args_badflag(pitch_args const * args, unsigned i);

/**
   Sets a catchable script error (PITCH_RC_ITCH_ERROR) whose message
   is formatted as for pitch_appendf(), positioned at args->argv[i] (0
   for the command's name). Returns PITCH_RC_ITCH_ERROR on success and
   PITCH_RC_OOM on allocation error.
*/
PITCH_EXPORT int pitch_args_errf(pitch_args const * args, unsigned i,
                                 char const * fmt, ...);

/** True if (pitch_args const *) arg's value is exactly string literal
    STR. */
#define pitch_arg_is(ARG,STR)                                           \
  (sizeof(STR "")-1==(ARG)->n && 0==memcmp((ARG)->z, STR, sizeof(STR)-1))

/**
   True if arg may be a flag: a bare word whose value starts with '-'.
   Quoted, braced, or interpolated values, e.g. {-x} or $x, are never
   flags.
*/
PITCH_EXPORT bool pitch_arg_flaglike(pitch_arg const * arg);

/** True if (pitch_args const *) arg is the flag string literal STR. */
#define pitch_arg_isflag(ARG,STR) \
  (pitch_arg_flaglike(ARG) && pitch_arg_is(ARG,STR))

/** Reports an unknown flag for args' command and returns its code. */
PITCH_EXPORT int pitch_arg_badflag(pitch_args const *args,
                                   pitch_arg const *arg);

/**
   For commands with pitch_cmd_F_BLOCK or pitch_cmd_F_BLOCK_ALWAYS.
   If the call has a block (its directive line ends in << or <<<, or
   the command has pitch_cmd_F_BLOCK_ALWAYS and was called as a
   directive), processes the block up to the command's #/NAME line,
   appends its output to out, removes one trailing newline for <<<,
   and sets *pHas to true. If out is NULL, the output goes to pp's
   output channel instead, as if the block were not a block. If the
   line ends in << or <<<, args->argv[args->argc-1] is that word,
   which the command should not treat as an argument. Otherwise sets
   *pHas to false. A trailing << or <<< anywhere else, e.g. in an
   Itch call, is an error.

   Call this before reporting any other error: if the call fails
   first, its block is processed as ordinary input. Returns 0 or an
   error code.

   This may also be used for pitch_cmd_F_RAW_BLOCK commands, e.g. to
   have a flag choose between processing the block and taking it raw
   (see pitch_dx_heredoc()), as #define -raw does. Because skipping
   such a block looks only for its first #/NAME line, its body should
   not contain a nested block of the same command.
*/
PITCH_EXPORT int pitch_dx_block(pitch_args const * args, pitch_b * out,
                                bool * pHas);

/**
   For commands with pitch_cmd_F_RAW_BLOCK. If the call's directive
   line ends in << or <<<, sets [*pz,*pz+*pn) to the block's body, up
   to the command's #/NAME line, unprocessed, removes one trailing
   newline from it for <<<, moves the input past the #/NAME line, and
   sets *pHas to true. Otherwise sets *pHas to false. As for
   pitch_dx_block(), the << or <<< is then the last argument, a
   trailing << or <<< anywhere else is an error, and this should be
   called before reporting any other error.

   The body lies within the input and is valid until the callback
   returns. Because of that, pitch_eval(args->pp, NULL, *pz, *pn)
   reports error positions relative to the input, as #eval << does.

   Returns 0 or an error code.
*/
PITCH_EXPORT int pitch_dx_heredoc(pitch_args const * args,
                                  unsigned char const ** pz,
                                  pitch_size_t * pn, bool * pHas);

/**
   For commands which implement loops: handles the result code rc of
   an evaluation of the loop's body (see pitch_eval()), as the
   built-in loops do. Returns 0 if the loop should go on: for 0, and
   for PITCH_RC_ITCH_CONTINUE, whose result it clears. For
   PITCH_RC_ITCH_BREAK, it sets *pStop to true, makes pp's result
   code 0, keeping break's value as the result, and returns 0. Any
   other code is returned as-is, for the loop to return.

   ```
   bool stop = false;
   while( 0==rc && !stop && ...condition... ){
     rc = pitch_loop_rc(pp, pitch_eval(pp, NULL, zBody, nBody), &stop);
   }
   ```
*/
PITCH_EXPORT int pitch_loop_rc(pitch * pp, int rc, bool * pStop);

/**
   Sends the first n bytes of z to pp's output channel (see
   pitch_output_set()). Returns 0, or an error code which is also set
   in pp's result, or pp's sticky error code. Commands which produce
   output should, by convention, emit it when called as a directive
   and return it as their result otherwise.
*/
PITCH_EXPORT int pitch_out(pitch * pp, void const * z, pitch_size_t n);

/**
   Sends the first n bytes of z (strlen(z) if n is negative) to pp's
   output channel, as pitch_out() does, but first expands their
   @token@s according to pp's current @token@ state (see
   pitch_attokens_get()), as pitch_process() does for text lines. If
   @token@s are off, this is equivalent to pitch_out().

   z is processed as an input of its own, named zName ("<unnamed>" if
   it is NULL), which has only text, no directives. As for an input of
   pitch_process(), error positions are relative to it, and changes it
   makes to the @token@ and delimiter state (e.g. from an @{...}@
   call) end with it. Unlike pitch_process(), this does not flush the
   output.

   Expansion happens while the output is being sent, because @[...]@
   calls may produce output of their own, so to expand into a buffer,
   redirect the output (see pitch_output_swap()).

   Returns 0 or an error code, also set in pp's result. Output up to
   the failed token has been sent. Returns pp's sticky error code,
   without other side effects, if it has one.
*/
PITCH_EXPORT int pitch_out_expand(pitch * pp, char const * zName,
                                  char const * z, pitch_strlen_t n);

/**
   Formats its arguments as for pitch_appendf() and sends the result to
   pp's output, as for pitch_out().
*/
PITCH_EXPORT int pitch_outf(pitch * pp, char const * fmt, ...);

/**
   Sets pp's result to the code 0 and its arguments formatted as for
   pitch_appendf(). Returns as for pitch_result_set().
*/
PITCH_EXPORT int pitch_result_setf(pitch * pp, char const * fmt, ...);

/**
   Returns the current directive delimiter (by default the value of
   PITCH_DEFAULT_DELIM which the library was built with). The bytes are
   owned by pp and are invalidated by any change to the delimiter.
*/
PITCH_EXPORT char const * pitch_delimiter_get(pitch const * pp);

/**
   Sets pp's current directive delimiter, as the Itch command
   `delimiter DELIM` does. A NULL or "default" zDelim means
   PITCH_DEFAULT_DELIM. pitch_process() restores the delimiter it started
   with when it finishes, so a delimiter set between calls to it
   applies to all later inputs.

   Returns 0 on success, PITCH_RC_MISUSE if zDelim is not a valid
   delimiter (see pitch_delimiter_valid()), or pp's sticky error code,
   without other side effects, if it has one.
*/
PITCH_EXPORT int pitch_delimiter_set(pitch * pp, char const * zDelim);

/**
   True if the first n bytes of z (strlen(z) if n is negative) are a
   valid directive or @token@ delimiter: 1 to 32 bytes, none of them a
   space or control character. False if z is NULL. This does not
   treat "default" specially, as pitch_delimiter_set() does.
*/
PITCH_EXPORT bool pitch_delimiter_valid(char const * z, pitch_strlen_t n);

/**
   Pushes zDelim, interpreted as for pitch_delimiter_set(), onto pp's
   directive delimiter stack, making it current, as the Itch command
   `delimiter push DELIM` does. pitch_process() pops anything which its
   input pushes but does not pop.

   Returns 0 on success, PITCH_RC_MISUSE as for pitch_delimiter_set(),
   a script error (PITCH_RC_ITCH_ERROR) if the stack is full, or pp's
   sticky error code, without other side effects, if it has one.
*/
PITCH_EXPORT int pitch_delimiter_push(pitch * pp, char const * zDelim);

/**
   Pops pp's directive delimiter stack, restoring the delimiter which
   was current when pitch_delimiter_push() was called. Returns 0 on
   success, a script error (PITCH_RC_ITCH_ERROR) if there is no pushed
   delimiter, or pp's sticky error code, without other side effects,
   if it has one.
*/
PITCH_EXPORT int pitch_delimiter_pop(pitch * pp);

/**
   Returns the library-build-time default directive delimiter, as
   defined by PITCH_DEFAULT_DELIM when the library is built (defaulting
   to "##"). The returned bytes are static.

   Despite the build's default of "##" documentation symbolically uses
   "#" for brevity and consistency except when specifically refering
   to changing the directive delimiter.
 */
PITCH_EXPORT char const * pitch_delimiter_default(void);


/**
   Callback signature for pitch module import routines.

   This is called by the library after having first encountering this
   module (typically after looking for it in a DLL, but static
   instances are supported).

   The primary intended purpose of this interface is for
   implementations to call pitch_cmd_add() (any number of times). It
   is also legal to use APIs which set or query defines. This
   interface is not intended to interact with pp's I/O in any way
   (that's the job of the directives which these functions
   register). Violating that will invoke undefined results, perhaps
   stepping on the toes of any being-processed directive.

   Errors in module initialization must be reported via pitch_errf()
   and that code must be returned.

   Implementations must typically call pitch_api_init(pp) as their
   first operation.

   See the files named d-*.c in libpitch's source tree for examples.
*/
typedef pitch_client_init_f pitch_module_init_f;

/**
   Holds information for mapping a pitch_module_init_f to a name.
   Its purpose is to get installed by the PITCH_MODULE_xxx family of
   macros and referenced later via a module-loading mechanism.

   Trivia: C does not guaranty that a (void*) and a function pointer
   have the same size, so it's technically not legal to extract a
   function name symbol from a DLL and call it. It works on every
   known platform, and many module-loading interfaces rely on that,
   but it's not guaranteed to by the C standard. Because sometimes
   being pedantic matters, this module loader instead adds a level of
   indirection (an instance of this struct), which gets cast from a
   DLL-extracted (void*) (which is pedantically legal), from which we
   inspect the thunkVersion and (if it matches) invoke the init()
   method (also legal).
*/
struct pitch_module {
  /**
     The library version the module was built against.  The library
     will only load modules built with precisely the same version, for
     reasons explained in pitch_api_thunk.
   */
  uint32_t thunkVersion;
  /**
     Symbolic name of the module.
  */
  char const * name;

  /**
     The initialization routine for the module.
  */
  pitch_module_init_f init;
};

/** Convenience typedef. */
typedef struct pitch_module pitch_module;

/** @def PITCH_MODULE_DECL

   Declares an extern (pitch_module*) symbol called
   pitch_module__#\#CNAME.

   Use PITCH_MODULE_IMPL2() or PITCH_MODULE_IMPL3() to create the
   matching implementation code.

   This macro should be used in the C or H file for a loadable module.
   It may be compined in a file with a single PITCH_MODULE_IMPL_SOLO()
   declaration with the same name, such that the module can be loaded
   both with and without the explicit symbol name.
*/
#define PITCH_MODULE_DECL(CNAME)                            \
  /*build kludge comment*/extern const pitch_module * pitch_module__##CNAME

/** @def PITCH_MODULE_IMPL

   Intended to be used to implement module declarations.  If a module
   has both C and H files, PITCH_MODULE_DECL(CNAME) should be used in the
   H file and PITCH_MODULE_IMPL2() should be used in the C file. If the
   DLL has only a C file (or no public H file), PITCH_MODULE_DECL is
   unnecessary.

   If the module's human-use name is a legal C identifier,
   PITCH_MODULE_IMPL2() is slightly easier to use than this macro.

   Implements a static pitch_module object named
   pitch_module__#\#CNAME#\#_impl and a non-static
   (pitch_module*) named pitch_module__#\#CNAME which points to
   pitch_module__#\#CNAME#\#_impl. (The latter symbol may optionally be
   declared in a header file via PITCH_MODULE_DECL.) NAME is used as
   the pitch_module::name value.

   INIT_F must be a pitch_module_init_f() function pointer. When when
   the module is loaded, and its `thunkVersion` matches that of the
   library, that function is called.

   This macro may be combined in a file with a single
   PITCH_MODULE_IMPL_SOLO() declaration using the same CNAME value,
   such that the module can be loaded both with and without the
   explicit symbol name.

   Example usage, in a module's header file, if any:

   ```
   PITCH_MODULE_DECL(mymodule);
   ```

   (The declaration is not strictly necessary - it is more of a matter
   of documentation.)

   And in the C file:

   ```
   PITCH_MODULE_IMPL3(mymodule,"mymodule",mymodule_install);
   // OR:
   PITCH_MODULE_IMPL2(mymodule,mymodule_install);
   ```

   If it will be the only module in the target DLL, one can also add
   this:

   ```
   PITCH_MODULE_IMPL2(mymodule,mymodule_install);
   // _OR_ (ever so slightly different):
   PITCH_MODULE_STANDALONE_IMPL2(mymodule,mymodule_install);
   ```

   Which simplifies client-side module loading by allowing them to
   leave out the module name when loading, but that approach only
   works if modules are compiled one per DLL (as opposed to being
   packaged together in one DLL).

   @see PITCH_MODULE_DECL
   @see PITCH_MODULE_IMPL_SOLO
*/
#define PITCH_MODULE_IMPL3(CNAME,NAME,INIT_F)        \
  static const pitch_module                          \
  pitch_module__##CNAME##_impl = {                   \
    .thunkVersion = pitch_api_thunk_version,         \
    .name = NAME, .init = INIT_F };                 \
  const pitch_module *                               \
  pitch_module__##CNAME = &pitch_module__##CNAME##_impl

/** @def PITCH_MODULE_IMPL3

    A simplier form of PITCH_MODULE_IMPL3() for cases where a module name
    is a legal C symbol name.
*/
#define PITCH_MODULE_IMPL2(CNAME,INIT_F) \
  PITCH_MODULE_IMPL3(CNAME,#CNAME,INIT_F)

/** @def PITCH_MODULE_IMPL_SOLO

   Implements a static pitch_module symbol called
   pitch_module1_impl and a non-static (pitch_module*) named
   pitch_module1 which points to pitch_module1_impl

   INIT_F must be a pitch_module_init_f.

   This macro must only be used in the C file for a loadable module
   when that module is to be the only one in the resuling DLL. Do not
   use it when packaging multiple modules into one DLL: use
   PITCH_MODULE_IMPL for those cases (PITCH_MODULE_IMPL can also be used
   together with this macro).

   @see PITCH_MODULE_IMPL
   @see PITCH_MODULE_DECL
   @see PITCH_MODULE_STANDALONE_IMPL
*/
#define PITCH_MODULE_IMPL_SOLO(NAME,INIT_F)                     \
  static const pitch_module                                     \
  pitch_module1_impl = {.thunkVersion = pitch_api_thunk_version, \
                       .name = NAME, . init = INIT_F};         \
  const pitch_module * pitch_module1 = &pitch_module1_impl
/** @def PITCH_MODULE_STANDALONE_IMPL

    PITCH_MODULE_STANDALONE_IMPL2() works like PITCH_MODULE_IMPL_SOLO()
    but is only fully expanded if the preprocessor variable
    PITCH_MODULE_STANDALONE is defined (to any value).  If
    PITCH_MODULE_STANDALONE is not defined, this macro expands to a
    dummy placeholder which does nothing (but has to expand to
    something to avoid leaving a trailing semicolon in the C code,
    which upsets the compiler (the other alternative would be to not
    require a semicolon after the macro call, but that upsets emacs'
    sense of indentation (and keeping emacs happy is more important
    than keeping compilers happy (all of these parens are _not_ a
    reference to emacs lisp, by the way)))).

    This macro may be used in the same source file as
    PITCH_MODULE_IMPL.

    The intention is that DLLs prefer this option over
    PITCH_MODULE_IMPL_SOLO, to allow that the DLLs can be built as
    standalone DLLs, multi-plugin DLLs, and compiled directly into a
    project (in which case the code linking it in needs to resolve and
    call the pitch_module entry for each built-in module).

   @see PITCH_MODULE_IMPL_SOLO
   @see PITCH_MODULE_REGISTER
*/
#if defined(PITCH_MODULE_STANDALONE)
#  define PITCH_MODULE_STANDALONE_IMPL2(NAME,INIT_F) \
  PITCH_MODULE_IMPL_SOLO(NAME,INIT_F)
//arguably too much magic in one place:
//#  if !defined(PITCH_API_THUNK)
//#    define PITCH_API_THUNK
//#  endif
#else
#  define PITCH_MODULE_STANDALONE_IMPL2(NAME,INIT_F) \
  extern void pitch_module__dummy_does_not_exist__(void)
#endif /* PITCH_MODULE_STANDALONE */

/** @def PITCH_MODULE_REGISTER3

   Performs all the necessary setup for registering a loadable module,
   including declaration and definition. NAME is the stringified name
   of the module. This is normally called immediately after defining
   the plugin's init func (which is passed as the 3rd argument to this
   macro).

   See PITCH_MODULE_IMPL3() and PITCH_MODULE_STANDALONE_IMPL2() for
   the fine details.
*/
#define PITCH_MODULE_REGISTER3(CNAME,NAME,INIT_F) \
  PITCH_MODULE_IMPL3(CNAME,NAME,INIT_F);          \
  PITCH_MODULE_STANDALONE_IMPL2(NAME,INIT_F)

/**
   Slight convenience form of PITCH_MODULE_REGISTER3() which assumes a
   registration function name of cpp_ext_${CNAME}_register().
*/
#define PITCH_MODULE_REGISTER2(CNAME,NAME) \
  PITCH_MODULE_REGISTER3(CNAME,NAME,pitch_module__ ## CNAME ## _register)

/**
   Slight convenience form of PITCH_MODULE_REGISTER2() for cases when
   CNAME and NAME are the same.
*/
#define PITCH_MODULE_REGISTER1(CNAME) \
  PITCH_MODULE_REGISTER3(CNAME,#CNAME,pitch_module__ ## CNAME ## _register)


/**
   Returns true if pp was initialized with the
   pitch_ctor_F_SANDBOX_MODE flag.
*/
PITCH_EXPORT bool pitch_is_sandboxed(pitch const *pp);

/**
   If pp has no error state and pitch_is_sandboxed() then this
   update's pp's error state with PITCH_RC_ACCESS to signal that the
   feature being used is unavailable in sandbox box. If arg is NULL
   then a generic message is used, otherwise a message is formulated
   from arg.

   Returns pp's current result code and is a no-op if that is not 0
   when this is called.

   This is intended primarily for use in pitch_cmd_f() implementations
   to selectively disable specific flags or capabilities.
   e.g. commands which use a "-f FILE" flag, or similar, are expected
   to check for sandbox mode (but the library has no way to enforce
   that).
*/
PITCH_EXPORT int pitch_arg_err_if_sandboxed(pitch *pp, pitch_arg const * arg);

/**
   The current pitch_api_thunk::apiVersion value.  See
   pitch_api_thunk_map. Format: YYYYMMDDxx+PITCH_BITNESS where xx is
   initially 0, but sometimes LLM assistance gets us multiple version
   bumps in a single day.
*/
#define pitch_api_thunk_version (2026122700 + PITCH_BITNESS) /* YYYYMMDDxx (see docs above) */

/**
   This stub object is provided for pitch interface compatibility with
   loadable-module-capable builds, but that feature is stripped from
   this build.
*/
struct pitch_api_thunk {
  uint32_t const thunkVersion;
};

#if !defined(pitch_api_init)
/**
   pitch_api_init() is a no-op when not including a file-local API
   thunk.
*/
#  define pitch_api_init(PP) (void)(PP)
#endif /* PITCH_API_THUNK */

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* NET_WANDERINGHORSE_PITCH_H_INCLUDE */
/* end file: src/pitch.h */
#endif /* NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED */
/* end file: libpitch.h */
#if !defined(NET_WANDERINGHORSE_PITCH_INTERNAL_H_INCLUDE)
#define NET_WANDERINGHORSE_PITCH_INTERNAL_H_INCLUDE
/**
   Internal APIs for libpitch.
*/
#include <string.h>

#if !defined(PITCH_VERSION)
#error "expecting PITCH_VERSION to have been set up by this point"
#endif

#if SQLITE_VERSION_NUMBER < 3054000
#  error "Requires SQLite 3.54+ for %J formatting"
#endif

#ifndef PITCH_DEFAULT_DELIM
#  define PITCH_DEFAULT_DELIM "##"
#endif

#ifndef PITCH_DEFAULT_AT_OPEN
#  define PITCH_DEFAULT_AT_OPEN "@"
#endif
#ifndef PITCH_DEFAULT_AT_CLOSE
#  define PITCH_DEFAULT_AT_CLOSE "@"
#endif

#ifndef PITCH_MODULE_PATH
#  define PITCH_MODULE_PATH "."
#endif

#if defined(NDEBUG)
#  define pitch__staticAssert(NAME,COND) (void)1
#else
#  define pitch__staticAssert(NAME,COND) \
  static const char staticAssert_ ## NAME[ (COND) ? 1 : -1 ] = {0}; \
  (void)staticAssert_ ## NAME
#endif

#if defined(_WIN32)
/* pipe needs fork(), execvp(), and poll(). */
#undef  PITCH_OMIT_D_PIPE
#define PITCH_OMIT_D_PIPE
/* module needs libdl() or libltdl() */
#undef  PITCH_OMIT_D_MODULE
#define PITCH_OMIT_D_MODULE
#endif

#if defined(PITCH_OMIT_ALL_SANDBOX)
#undef  PITCH_OMIT_D_PIPE
#define PITCH_OMIT_D_PIPE
#undef  PITCH_OMIT_D_DB
#define PITCH_OMIT_D_DB
#undef  PITCH_OMIT_D_INCLUDE
#define PITCH_OMIT_D_INCLUDE
#undef  PITCH_OMIT_D_MODULE
#define PITCH_OMIT_D_MODULE
#endif

#define PITCH__DB_MAIN_NAME "pitch"

#if defined(PITCH_AMALGAMATION)
#define PITCH_PRIVATE static
#else
#define PITCH_PRIVATE
#endif

#if PITCH_PLATFORM_IS_WASM
#  define PITCH_PLATFORM_IS_WINDOWS 0
#  define PITCH_PLATFORM_IS_UNIX 0
#  define PITCH_PLATFORM_PLATFORM "wasm"
#  define PITCH_PATH_SEPARATOR ':'
#  define PITCH__EXPORT_NAMED(X) \
  __attribute__((export_name(#X),used,visibility("default")))
// See also:
//__attribute__((export_name("theExportedName"), used, visibility("default")))
#  define PITCH_OMIT_FILE_IO /* potential todo but with a large footprint */
#  if !defined(PITCH_PLATFORM_EXT_DLL)
#    define PITCH_PLATFORM_EXT_DLL ""
#  endif
#else
//#  define PITCH_WASM_EXPORT
#  define PITCH__EXPORT_NAMED(X)
#  if defined(_WIN32) || defined(WIN32)
#    define PITCH_PLATFORM_IS_WINDOWS 1
#    define PITCH_PLATFORM_IS_UNIX 0
#    define PITCH_PLATFORM_PLATFORM "windows"
#    define PITCH_PATH_SEPARATOR ';'
//#  include <io.h>
#  elif defined(__MINGW32__) || defined(__MINGW64__)
#    define PITCH_PLATFORM_IS_WINDOWS 1
#    define PITCH_PLATFORM_IS_UNIX 0
#    define PITCH_PLATFORM_PLATFORM "windows"
#    define PITCH_PATH_SEPARATOR ':' /*?*/
#  elif defined(__CYGWIN__)
#    define PITCH_PLATFORM_IS_WINDOWS 0
#    define PITCH_PLATFORM_IS_UNIX 1
#    define PITCH_PLATFORM_PLATFORM "unix"
#    define PITCH_PATH_SEPARATOR ':'
#  else
#    define PITCH_PLATFORM_IS_WINDOWS 0
#    define PITCH_PLATFORM_IS_UNIX 1
#    define PITCH_PLATFORM_PLATFORM "unix"
#    define PITCH_PATH_SEPARATOR ':'
#  endif
#endif

/**
   Impls of all public-API C functions "should" be written with this
   macro so that no extra flags or configuration are needed to export
   them for WASM builds.

   The exceptions are variadics, which cannot be exported to WASM.
*/
#define PITCH__EXPORT(RETTYPE,NAME) PITCH__EXPORT_NAMED(NAME) RETTYPE NAME

#if !defined(PITCH_PLATFORM_EXT_DLL)
#  error "Expecting PITCH_PLATFORM_EXT_DLL to have been set by the auto-configured bits"
#  define PITCH_PLATFORM_EXT_DLL "???"
#endif

#if 1
#  define PITCH_NORETURN __attribute__((noreturn))
#else
#  define PITCH_NORETURN
#endif

#if !defined(PITCH_SWITCH_FALL_THROUGH)
#  if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 7)
/*
  #define PITCH_USING_GCC

  gcc v7+ treats implicit 'switch' fallthrough as a warning
  (i.e. error because we always build with -Wall -Werror -Wextra
  -pedantic).

  Similarly curious, clang #defines __GNUC__.

  _Sigh_.
*/
#    define PITCH_SWITCH_FALL_THROUGH __attribute__ ((fallthrough))
#  else
#    define PITCH_SWITCH_FALL_THROUGH
#  endif
#endif
/* /PITCH_SWITCH_FALL_THROUGH */

/** @def PITCH_HAVE_DLOPEN

    If set to true, use dlopen() and friends. Requires
    linking to -ldl on some platforms.

    Only one of PITCH_HAVE_DLOPEN and PITCH_HAVE_LTDLOPEN may be
    true.
*/
/** @def PITCH_HAVE_LTDLOPEN

    If set to true, use lt_dlopen() and friends. Requires
    linking to -lltdl on most platforms.

    Only one of PITCH_HAVE_DLOPEN and PITCH_HAVE_LTDLOPEN may be
    true.
*/
#if !defined(PITCH_HAVE_DLOPEN)
#  if defined(HAVE_DLOPEN)
#    define PITCH_HAVE_DLOPEN HAVE_DLOPEN
#  else
#    define PITCH_HAVE_DLOPEN 0
#  endif
#endif

#if !defined(PITCH_HAVE_LTDLOPEN)
#  if defined(HAVE_LTDLOPEN)
#    define PITCH_HAVE_LTDLOPEN HAVE_LTDLOPEN
#  else
#    define PITCH_HAVE_LTDLOPEN 0
#  endif
#endif

#if !defined(PITCH_ENABLE_DLLS)
#  define PITCH_ENABLE_DLLS (PITCH_HAVE_LTDLOPEN || PITCH_HAVE_DLOPEN)
#endif
#if PITCH_ENABLE_DLLS && !defined(PITCH_OMIT_D_MODULE)
#  define PITCH_D_MODULE 1
#else
#  define PITCH_D_MODULE 0
#endif

/**
  Many years of practice have taught that it is literally impossible
  to safely close DLLs because simply opening one may trigger
  arbitrary code (at least for C++ DLLs) which "might" be used by the
  application. e.g. some classloaders use DLL initialization to inject
  new classes into the application without the app having to do
  anything more than open the DLL. (That's precisely what the pitch
  port of this code is doing except that we don't call it classloading
  here.)

  So pitch does not close DLLs. Except (...sigh...) to please valgrind.

  When PITCH_CLOSE_DLLS is true then this API will keep track of DLL
  handles so that they can be closed, and offers the ability for
  higher-level clients to close them (all at once, not individually).
*/
#if !defined(PITCH_CLOSE_DLLS)
#define PITCH_CLOSE_DLLS 1
#endif

/* Maximum Itch call-stack depth, not counting the global frame. */
#define PITCH__MAX_FRAMES 200

/* Maximum length of a directive delimiter, in bytes. */
#define PITCH__DELIM_MAX 32
/* Capacity of the directive delimiter stack, including its bottom
   entry. */
#define PITCH__DELIM_STACK 16

/** A directive delimiter: n bytes of z, which is NUL-terminated. */
typedef struct {
  unsigned char n;
  char z[PITCH__DELIM_MAX+1];
} pitch__delim;

/* Capacity of the @token@ state stack, including its bottom entry. */
#define PITCH__AT_STACK 16

/**
   @token@ state: whether text lines' @token@s are expanded, and the
   opening and closing delimiters. See the @ command.
*/
typedef struct {
  bool on;
  pitch__delim open;
  pitch__delim close;
} pitch__at;

/**
   An Itch stack frame (scope). Each one's vars are stored in the db,
   keyed by this->id.
*/
struct pitch__frame {
  /* The var.f db key. The global frame's is 0. */
  uint32_t id;
  /* Nesting depth. The global frame's is 0. */
  uint16_t depth;
  /* Slot (in pitch::frame::a) of the parent frame. Unused in slot 0. */
  uint16_t up;
};
typedef struct pitch__frame pitch__frame;

/**
   X-macro of cached SQL statements: E(NAME, SQL). Each is prepared
   on first use by pitch__stmt() and finalized by pitch_dtor().
*/
/**
   SQL for how a value P (an SQL expression) is stored in a JSON list
   or object: as JSON if it starts with '[' or '{' and is valid JSON
   or JSON5, or as an integer if it is one in canonical form (it reads
   back identically), else as a string. That way everything except
   containers and integers round-trips exactly.
*/
#define PITCH__JSON_VALUE(P)                                     \
  "CASE WHEN " P " IS NULL THEN ''"                             \
  " WHEN substr(" P ",1,1) IN ('[','{')"                        \
  " AND json_valid(" P ",2) THEN json(" P ")"                   \
  " WHEN CAST(CAST(" P " AS INTEGER) AS TEXT)=" P               \
  " THEN CAST(" P " AS INTEGER)"                                \
  " ELSE " P " END"

#define pitch__stmt_map(E)                                         \
  E(jsonValid, "SELECT json_valid(?1,3)")                         \
  E(jsonCanon, "SELECT json(?1)")                                 \
  E(jsonPretty, "SELECT json_pretty(?1,?2)")                      \
  E(jsonGet,                                                      \
    /* json_type() is NULL only for a missing entry */            \
    "SELECT json_type(?1,?2), ?1->>?2")                           \
  E(jsonIndexOf,                                                  \
    /* Compares each entry's text form, as the getter would       \
       return it (null => ''). */                                 \
    "SELECT key FROM json_each(?1) "                              \
    "WHERE coalesce(CAST(value AS TEXT),'')=?2 "                  \
    "ORDER BY key LIMIT 1")                                       \
  E(jsonJoin,                                                     \
    /* Entries' text forms, as for jsonIndexOf. */                \
    "SELECT group_concat(coalesce(CAST(value AS TEXT),''),?2"     \
    " ORDER BY key) FROM json_each(?1)")                          \
  E(jsonLength, "SELECT json_array_length(?1)")                   \
  E(jsonCount, "SELECT count(*) FROM json_each(?1)")              \
  E(jsonEach, "SELECT key, value FROM json_each(?1)")             \
  E(jsonKeys,                                                     \
    /* Same order as pitch__json_each() for objects. */            \
    "SELECT json_group_array(key) FROM json_each(?1)")            \
  E(jsonRemove, "SELECT json_remove(?1,?2)")                      \
  E(jsonSet,                                                      \
    /* Column 1 lets the caller detect an out-of-range index,     \
       which json_set() silently ignores. */                      \
    "SELECT json_set(?1,?2," PITCH__JSON_VALUE("?3") "),"          \
    " json_array_length(?1)")                                     \
  E(jsonAppend,                                                   \
    "SELECT json_insert(?1,'$[#]'," PITCH__JSON_VALUE("?2") ")")   \
  E(jsonSlice,                                                    \
    /* ?1->fullkey, unlike value, keeps true/false/null as such. */ \
    "SELECT json_group_array(?1->fullkey)"                        \
    " FROM json_each(?1) WHERE"                                   \
    " CAST(key AS INTEGER) >= ?2 AND CAST(key AS INTEGER) < ?3")  \
  E(varSet,                                                       \
    "INSERT INTO " PITCH__DB_MAIN_NAME ".var(f,k,v) VALUES(?1,?2,?3)" \
    " ON CONFLICT(f,k) DO UPDATE SET v=excluded.v")               \
  E(varUnset,                                                     \
    "DELETE FROM " PITCH__DB_MAIN_NAME ".var WHERE f=?1 AND k=?2") \
  E(varGet,                                                       \
    "SELECT v FROM " PITCH__DB_MAIN_NAME ".var WHERE f=?1 AND k=?2") \
  E(varClearFrame,                                                \
    "DELETE FROM " PITCH__DB_MAIN_NAME ".var WHERE f=?1")

enum pitch__stmt_e {
#define E(N,S) pitch__stmt_ ## N,
  pitch__stmt_map(E)
#undef E
  pitch__stmt__count
};

/**
   The arguments of one command line. Their values are stored,
   NUL-separated, in a single buffer which is reused for each line.
*/
typedef struct {
  struct pitch_arg * a;
  /* Offsets of each a[i]'s value in vals. a[i].z is only set once
     all values are in place, because vals may move as it grows. */
  pitch_size_t * aOff;
  unsigned n;
  unsigned na;
  pitch_b vals;
} pitch__arglist;
#define pitch__arglist_empty_m {.a=0,.aOff=0,.n=0,.na=0,.vals=pitch_b_empty_m}

/* Max number of arglists kept in pitch::eval::recycle. */
#define PITCH__ARGLIST_RECYCLE 8
/* An arglist with more than this many entries, or more than this many
   bytes of values, is freed instead of being recycled. */
#define PITCH__ARGLIST_KEEP_N 64
#define PITCH__ARGLIST_KEEP_BYTES (1024 * 16)

/* Max number of buffers kept in pitch::bpool. */
#define PITCH__BPOOL_N 16
/* A returned buffer with a capacity over this, or one which would put
   pitch::bpool over PITCH__BPOOL_MAX_BYTES, is kept without its
   memory. */
#define PITCH__BPOOL_KEEP_BYTES (1024 * 64)
#define PITCH__BPOOL_MAX_BYTES (1024 * 512)

struct pitch {
  /* The API thunk MUST BE THE FIRST MEMBER. This is the ONLY binary
     compatibility guaranty the library makes across versions and
     builds.

     Background: in cmpp, pitch's counterpart public struct has two
     members: the thunk and a pimpl. When laying out the pitch struct
     skeleton before passing on most of the porting work to an LLM, i
     made pitch entirely opaque. By the time i'd noticed that that
     would be an issue when porting the module layer over,
     restructuring this to match its cmpp counterpart would have been
     highly invasive, affecting every member access of a pitch
     instance. The workaround is to make this member first and
     document that a (pitch*) may be legally cast to (pitch_api_thunk
     const * const *). Which is kinda weird and circular, but it's
     what we have and it works.
  */
  pitch_api_thunk const * const api;
  struct {
    /* The db handle. Opened on demand by pitch_db(). */
    sqlite3 * h;
    /* pitch_ctor_opt::dbFile, owned by this object, or NULL. */
    char * zFile;
    /* Cached statements, indexed by pitch__stmt_e. */
    sqlite3_stmt * aStmt[pitch__stmt__count];
    /* SQL trace channel (see pitch_sql_trace_set()). Owned by the
       client. Tracing is off if trace.out is NULL. */
    pitch_outputer trace;
    /* True to trace SQL with bound values expanded. */
    bool traceExpand;
  } db;
  /* Bitmask of pitch_ctor_e flags. */
  pitch_flag32_t flags;
  /**
     The result: if code is 0, b holds the current value, else b
     holds the error message. Codes for which pitch__rc_is_script() is
     false are "sticky": see pitch__sticky().
  */
  struct {
    int code;
    pitch_b b;
  } result;
  /* Itch evaluation state. */
  struct {
    /* The innermost active script's tokenizer, or NULL. */
    struct pitch__tizer * tz;
    /* Current pitch__eval() nesting depth. */
    uint16_t depth;
    /* Error object for tokenizers. Errors are moved from here into
       the result as soon as they happen. */
    pitch_error tzErr;
    /**
       The stack trace for the current error, in the text form of
       pitch__itch_stacktrace(). It is captured where the error leaves
       the eval level which raised it, while that level is still on
       the stack, and appended to the message by the outermost
       pitch_eval(). Setting or resetting the error clears it.
    */
    pitch_b trace;
    /* True if trace has been captured for the current error. */
    bool traced;
    /**
       Where the latest break or continue command was invoked. Only
       compared against live script ranges, never dereferenced
       otherwise: see pitch__itch_err_brc().
    */
    unsigned char const * zBrc;
    /**
       Arglists kept for reuse by pitch__eval() and
       pitch__eval_directive(), which would otherwise allocate and free
       a set for each script, e.g. each [...] call, loop body, and
       lambda call. Managed by pitch__arglist_get() and
       pitch__arglist_put().
    */
    struct {
      pitch__arglist a[PITCH__ARGLIST_RECYCLE];
      unsigned n;
    } recycle;
  } eval;
  /* Buffers for pitch_b_borrow() and pitch_b_return(). */
  struct {
    /* Pooled buffers, each empty. Used as a stack. */
    pitch_b * a[PITCH__BPOOL_N];
    unsigned n;
    /* Sum of a[0..n)->capacity. */
    pitch_size_t capacity;
    /* Number of buffers currently borrowed, for leak checks. */
    unsigned nOut;
  } bpool;
  /* Registered Itch commands, sorted by name. */
  struct {
    struct pitch__cmd_reg ** a;
    unsigned n;
    unsigned na;
    /* True once the built-in commands have been installed. */
    bool builtins;
  } cmd;
  /* Pass/fail counts for the test command. */
  struct {
    unsigned nPass;
    unsigned nFail;
    /* If true, a failed test is an error instead of being reported
       and counted. Set in the pitch instances which run test -error
       bodies, so that a failure there fails the body. */
    bool failIsError;
  } test;
  /**
     Where pitch__out() sends output: see pitch_output_set(). pp never
     calls its cleanup member.
  */
  pitch_outputer out;
  /**
     #include's search directories (see pitch_include_dir_add()), each
     one NUL-terminated, in the order they were added.
  */
  pitch_b inclDirs;
  /** Module-loader state (see module.c). */
  struct {
    /**
       pitch_module_load()'s search directories (see
       pitch_module_dir_add()), each one NUL-terminated, in the order
       they were added.
    */
    pitch_b dirs;
    /**
       Handles of the DLLs whose init() has been called. They are
       closed by pitch_dtor() (if PITCH_CLOSE_DLLS), after the commands
       they registered are gone.
    */
    void ** aSoh;
    unsigned nSoh;
    unsigned naSoh;
  } mod;
  /* The innermost input pitch_process() is processing, or NULL. */
  struct pitch__dx * dx;
  /* The innermost source: an input or an include -eval file. */
  struct pitch__src const * src;
  /**
     The directive delimiter stack: a[n-1] is the current delimiter.
     a[0] starts out as PITCH_DEFAULT_DELIM and is never popped.
  */
  struct {
    pitch__delim a[PITCH__DELIM_STACK];
    unsigned n;
  } delim;
  /**
     The @token@ state stack: a[n-1] is current. a[0] starts out as
     off, with delimiters "@" and "@", and is never popped.
  */
  struct {
    pitch__at a[PITCH__AT_STACK];
    unsigned n;
  } at;
  /* The Itch frame stack. */
  struct {
    /* Frames in push order. a[0] is the global frame. */
    pitch__frame a[PITCH__MAX_FRAMES+1];
    /* Number of live entries in a. Always at least 1. */
    uint16_t n;
    /* Slot of the current frame. */
    uint16_t cur;
    /* Source of pitch__frame::id values. */
    uint32_t nextId;
  } frame;
};

/**
   True if rc is a script-level result code: one which script code
   may catch and which therefore does not block further operations.
*/
/** The current directive delimiter. */
static inline pitch__delim const * pitch__delim_cur(pitch const *pp){
  return &pp->delim.a[pp->delim.n - 1];
}

/** The current @token@ state. */
static inline pitch__at const * pitch__at_cur(pitch const *pp){
  return &pp->at.a[pp->at.n - 1];
}

static inline bool pitch__rc_is_script(int rc){
  return rc>=PITCH_RC_ITCH_begin && rc<PITCH_RC_ITCH_end;
}

/**
   Returns pp's result code if it is a "sticky" (non-script) error,
   else 0. Operations which can fail start with:

   if( pitch__sticky(pp) ) return pitch__sticky(pp);

   so that a library-level error, e.g. OOM or a db error, is not
   overwritten before the client sees it. pitch_err_reset() clears it.
*/
static inline int pitch__sticky(pitch const * pp){
  return (pp->result.code && !pitch__rc_is_script(pp->result.code))
    ? pp->result.code : 0;
}

/**
   Sets pp's result to code and a formatted message (or, if fmt is
   NULL, a message naming the code). If code is 0, this clears the
   result instead. For PITCH_RC_OOM no message is formatted. Returns
   code, or PITCH_RC_OOM if formatting fails.

   Unlike pitch_err_setf(), this ignores sticky errors, so it is the
   way to report one in the first place.
*/
PITCH_PRIVATE int pitch__err_setfv(pitch *pp, int code, char const *fmt,
                                 va_list args);
PITCH_PRIVATE int pitch__err_setf(pitch *pp, int code, char const *fmt, ...);

/**
   Returns pp's db handle, opening the db and installing its schema
   if needed. On error, sets pp's result to a (sticky) PITCH_RC_DB
   error and returns NULL.
*/
/**
   _Almost_ equivalent to fopen(3) but:

   - expects name to be UTF8-encoded.

   - If name=="-", it returns one of stdin or stdout, depending on the
   mode string: stdout is returned if 'w' or '+' appear, otherwise
   stdin.

   If it returns NULL, the global errno "should" contain a description
   of the problem unless the problem was argument validation. Pass it
   to pitch_errno_rc() to convert that into an API-conventional error
   code.

   If at all possible, use pitch__fclose() (as opposed to fclose()) to
   close these handles, as it has logic to skip closing the three
   standard streams.
*/
PITCH_PRIVATE pitch_FILE * pitch__fopen(char const * name, char const *mode);

/**
   Returns true if the file or directory zName exists and is readable,
   else false, with errno set. It does not open zName, so it cannot
   block on a FIFO. Unlike for pitch__fopen(), "-" is not special.
*/
PITCH_PRIVATE bool pitch__file_is_readable(char const * zName);

/**
   Passes f to fclose(3) unless f is NULL or one of the C-standard
   handles (stdin, stdout, stderr), in which cases it does nothing at
   all.
*/
PITCH_PRIVATE void pitch__fclose(pitch_FILE * f);

/**
   Returns the cached statement for which, preparing it (and opening
   the db) if needed. On error, sets pp's result and returns NULL. A
   statement fetched this way must be passed to sqlite3_reset() (e.g.
   via pitch__stmt_step()) before it is fetched again.
*/
PITCH_PRIVATE sqlite3_stmt * pitch__stmt(pitch *pp, enum pitch__stmt_e which);

/**
   Steps q. If that fails, sets pp's result to a PITCH_RC_DB error.
   If bReset is true, q is reset afterwards. Returns SQLITE_ROW,
   SQLITE_DONE, or another SQLITE_... code on error.
*/
PITCH_PRIVATE int pitch__stmt_step(pitch *pp, sqlite3_stmt *q, bool bReset);

/**
   If rc is not 0 then sets pp's result to a PITCH_RC_DB error using
   the db's error message and zContext (which may be NULL), and
   returns PITCH_RC_DB, else returns 0.
*/
PITCH_PRIVATE int pitch__db_rc(pitch *pp, int rc, char const *zContext);

/** Finalizes pp's cached statements and closes its db. */
PITCH_PRIVATE void pitch__db_close(pitch *pp);

/** How pitch__var_set() and friends interpret their frame argument. */
enum pitch__frame_e {
  /* Relative to the current frame: 0 is the current frame, 1 its
     parent, and so on. */
  pitch__frame_REL = 1,
  /* An absolute depth: 0 is the global frame. */
  pitch__frame_ABS
};

/**
   Sets var zName in the frame described by fi and frame, or unsets
   it if zVal is NULL. A name starting with "::" (and longer than
   that) always refers to the global frame, ignoring fi and frame.
   An out-of-range frame is a script error. Returns 0 or the error
   code.
*/
PITCH_PRIVATE int pitch__var_set(pitch *pp, enum pitch__frame_e fi, int frame,
                               char const *zName, pitch_strlen_t nName,
                               char const *zVal, pitch_strlen_t nVal);

/**
   Looks up var zName as pitch__var_set() would. If found, appends its
   value to out (if not NULL) and returns 0. If not found, returns
   PITCH_RC_NOT_FOUND without setting pp's result. Else returns the
   error code.
*/
PITCH_PRIVATE int pitch__var_get(pitch *pp, enum pitch__frame_e fi, int frame,
                               char const *zName, pitch_strlen_t nName,
                               pitch_b *out);


/* Every pitch_ctor_e flag OR'd together. */
#define pitch__ctor_F_ALL (pitch_ctor_F_NO_INCLUDE | pitch_ctor_F_NO_PIPE \
                          | pitch_ctor_F_NO_DB | pitch_ctor_F_NO_MODULE \
                          | pitch_ctor_F_SANDBOX_MODE)


static inline pitch_size_t pitch__strlen(char const *z, pitch_strlen_t n){
  return n<0 ? (pitch_size_t)strlen(z) : (pitch_size_t)n;
}
static inline pitch_size_t pitch__strlenu(unsigned char const *z, pitch_strlen_t n){
  return n<0 ? (pitch_size_t)strlen((char const *)z) : (pitch_size_t)n;
}

/* Porting crutch */
#define pitch_errf pitch_error_setf

/************************************************************************
  String-scanning helpers (string.c). Unless noted otherwise, ranges
  are half-open: [z,zEnd).
************************************************************************/

/**
   If z<zEnd and z starts a newline, returns its length: 1 for LF, 2
   for CRLF. Else returns 0.
*/
static inline int pitch__isnl(unsigned char const * z,
                             unsigned char const * zEnd){
  if( z>=zEnd ) return 0;
  switch( *z ){
    case '\n': return 1;
    case '\r': return (z+1<zEnd && '\n'==z[1]) ? 2 : 0;
    default: return 0;
  }
}

/**
   If opener is one of the characters (, [, {, ", ', or ` then the
   corresponding closing character is returned, else 0.
*/
static inline unsigned char pitch__closer(unsigned char opener){
  switch( opener ){
    case '(': return ')';
    case '[': return ']';
    case '{': return '}';
    case '"': case '\'': case '`': return opener;
    default: return 0;
  }
}

/** Advances *p past spaces and tabs, stopping at zEnd. */
PITCH_PRIVATE void pitch__skip_space(unsigned char const **p,
                                   unsigned char const *zEnd);

/** Like pitch__skip_space() but also skips LF and CRLF newlines. */
PITCH_PRIVATE void pitch__skip_snl(unsigned char const **p,
                                 unsigned char const *zEnd);

/**
   Moves *p backwards, but not before zBegin, past any spaces, tabs,
   and LF or CRLF newlines.
*/
PITCH_PRIVATE void pitch__skip_snl_trailing(unsigned char const *zBegin,
                                          unsigned char const **p);

/**
   Returns the number of LF characters in [zBegin,zPos). If pCol is
   not NULL, *pCol is set to the 0-based byte column of zPos within
   its line.
*/
PITCH_PRIVATE pitch_size_t pitch__count_nl(unsigned char const *zBegin,
                                        unsigned char const *zPos,
                                        pitch_size_t *pCol);

/**
   Parses an integer, optionally signed, in decimal, 0x hex, or 0b
   binary form, from the first n bytes of z.

   If pEnd is NULL then all n bytes must be part of the number, else
   the number may be followed by other bytes and *pEnd is set to the
   first byte after it (or to z if there is no number).

   Returns 1 on success, setting *pOut (if not NULL) to the value and
   *pBase (if not NULL) to 10, 16, or 2. Returns -1 if the digits are
   valid but the value does not fit in int64_t, in which case *pEnd
   is still updated. Returns 0 if there is no number.
*/
PITCH_PRIVATE int pitch__parse_int(unsigned char const *z, pitch_size_t n,
                                 int64_t *pOut, unsigned char const **pEnd,
                                 int *pBase);

/**
   Expects **zPos to be a character for which pitch__closer() returns
   non-0. Looks for the matching closer before zEnd, accounting for
   nesting of the same opener and skipping backslash-escaped bytes.
   It does not otherwise recognize nested constructs, so "{ '}' }"
   ends at the first '}'.

   On success returns 0 and sets *zPos to the closing character. If
   no closer is found, returns PITCH_RC_SYNTAX and does not modify
   *zPos.
*/
PITCH_PRIVATE int pitch__find_closing(unsigned char const **zPos,
                                    unsigned char const *zEnd);

/**
   Writes the UTF-8 encoding of code point c to out, which must have
   space for at least n bytes. Returns the number of bytes written
   (1-4), or -1 if c is not a valid code point, is 0 (NUL is not
   permitted in text), or out is too small.
   If out is NULL, returns the number of bytes c would need.
*/
PITCH_PRIVATE int pitch__utf8_encode(unsigned int c, unsigned char *out,
                                   pitch_size_t n);

/**
   Returns the byte offset of the nChar'th (0-based) UTF-8 character
   in z[0,n), or n if there are not that many. A character is a byte
   followed by any continuation (10xxxxxx) bytes, so malformed input
   cannot lead to reads past z+n.
*/
PITCH_PRIVATE pitch_size_t pitch__utf8_offset(unsigned char const *z,
                                            pitch_size_t n,
                                            pitch_size_t nChar);

/**
   Returns the number of UTF-8 characters in z[0,n), as counted by
   pitch__utf8_offset().
*/
PITCH_PRIVATE pitch_size_t pitch__utf8_count(unsigned char const *z,
                                           pitch_size_t n);

/**
   Reads exactly n (which must be even) hex digits from z into *pOut.
   Returns n on success, -1 if any of them is not a hex digit. The
   caller must ensure that z has at least n readable bytes.
*/
PITCH_PRIVATE int pitch__read_hex(unsigned char const *z, unsigned n,
                                unsigned int *pOut);

/**
   Unescapes b's contents in place: \\, \b, \n, \r, \t, \", \', \`,
   \uXXXX, and \UXXXXXXXX. Any other backslash sequence, including
   an invalid \u, is kept as-is. Only the bytes from offset iFrom
   onwards are affected. Does nothing if b is external or if iFrom is
   not less than b->used.
*/
PITCH_PRIVATE void pitch__b_unescape(pitch_b *b, pitch_size_t iFrom);

/**
   Appends the base64 encoding of the n bytes at p to b, with a
   newline after every 72 encoded bytes, but not after the last ones.
   Returns 0 or b's error code.
*/
PITCH_PRIVATE int pitch__b_base64(pitch_b *b, void const *p, pitch_size_t n);

/************************************************************************
  The tokenizer (tok.c) for directive arguments and Itch scripts.
************************************************************************/

/**
   Masks for the metadata embedded in pitch__tt_e values.
*/
enum pitch__tt_mask_e {
  /** The "id" bits of a token type. */
  pitch__tt_mask_id      = 0x00fff,
  /** The "shape" bits, grouping related types for dispatching. */
  pitch__tt_mask_shape   = 0x0f000,
  /** Anything with no more specific shape is a word. */
  pitch__tt_shape_word   = 0x01000,
  /** Integers, optionally signed. */
  pitch__tt_shape_number = 0x02000,
  /** "", '', and `` strings. */
  pitch__tt_shape_string = 0x04000,
  /** [], (), and {} groups. */
  pitch__tt_shape_group  = 0x08000
};

/**
   X-macro of token types: E(NAME, ID, SHAPE). The pitch__tt_e value
   is ID | SHAPE.
*/
#define pitch__tt_map(E)                            \
  E(None,          0,   0)                         \
  E(Error,         1,   0)                         \
  E(Word,          2,   pitch__tt_shape_word)       \
  E(StringSQ,      3,   pitch__tt_shape_string)     \
  E(StringDQ,      4,   pitch__tt_shape_string)     \
  E(StringBT,      5,   pitch__tt_shape_string)     \
  /** Decimal, 0x hex, or 0b binary. Range is not checked. */ \
  E(Int,           6,   pitch__tt_shape_number)     \
  /** A run of one or more '!'. */                 \
  E(OpNot,         102, 0)                         \
  E(GroupBrace,    200, pitch__tt_shape_group)      \
  E(GroupParen,    201, pitch__tt_shape_group)      \
  E(GroupSquiggly, 202, pitch__tt_shape_group)      \
  /** End of line. */                              \
  E(EOL,           253, 0)                         \
  /** End of command: a ';'. */                    \
  E(EOC,           254, 0)                         \
  /** Logical end of input. */                     \
  E(EOF,           255, 0)                         \
  /** The {*} of {*}$x (see pitch__tizer_next_EXPAND). */ \
  E(Expand,        308, 0)

/** Token type IDs. Only pitch__tt_None has a fixed value: 0. */
enum pitch__tt_e {
#define E(NAME,ID,SHAPE) pitch__tt_ ## NAME = ID | SHAPE,
  pitch__tt_map(E)
#undef E
  pitch__tt__end
};

/**
   Returns the name of a pitch__tt_e value (e.g. "Word"), or NULL if e
   is not one. For debugging and error messages.
*/
PITCH_PRIVATE char const * pitch__tt_cstr(int e);

/**
   A range of a tokenizer's input, almost never NUL-terminated. Its
   ttype member is a pitch__tt_e value.
*/
typedef struct pitch_token pitch__token;
#define pitch__token_empty_m \
  {.z=0,.n=0,.zInner=0,.nInner=0,.ttype=0,.needsInterp=false}

#define pitch__token_is_group(T) \
  (pitch__tt_shape_group==((T)->ttype & pitch__tt_mask_shape))
#define pitch__token_is_string(T) \
  (pitch__tt_shape_string==((T)->ttype & pitch__tt_mask_shape))
/** True if (pitch__token const *)T's bytes are exactly string literal STR. */
#define pitch__token_equals_c(T,STR) \
  (sizeof("" STR)-1==(T)->n && 0==memcmp(STR,(T)->z,sizeof(STR)-1))

typedef struct pitch__tizer pitch__tizer;
/**
   A tokenizer for directive arguments and Itch scripts. It owns no
   resources: its input must outlive it, and it needs no cleanup.
*/
struct pitch__tizer {
  /** For sub-tokenizers, the tokenizer whose token they tokenize. */
  pitch__tizer const *parent;
  /**
     For Itch, the enclosing eval level's tokenizer, if any, set by
     pitch__eval(). Unlike parent, this need not contain this one's
     input. Used for stack traces.
  */
  pitch__tizer const *up;
  /** Optional, owned by the caller: where errors are reported. */
  pitch_error * err;
  /** The input range: [zBegin,zEnd). */
  unsigned char const * zBegin;
  unsigned char const * zEnd;
  /** Where the next token starts (approximately). Never > zEnd. */
  unsigned char const * zPos;
  /**
     Name for error messages, e.g. a file name, owned elsewhere. If
     NULL, it is inherited from the parent (see pitch__tizer_name()).
  */
  char const * name;
  /** The current token, set by pitch__tizer_next(). */
  pitch__token token;
  /**
     The position to report for the next error, if it is within the
     input (see pitch__tizer_errpos_set()). NULL means to use the
     current token's position.
  */
  unsigned char const * zErrPos;
  /**
     True while looking for the first token of an Itch command, i.e.
     at the start of input or after an EOL or EOC. Managed by
     pitch__tizer_next().
  */
  bool atBOX;
};
#define pitch__tizer_empty_m {                   \
  .parent=0, .up=0, .err=0,                     \
  .zBegin=0, .zEnd=0, .zPos=0, .name=0,         \
  .token=pitch__token_empty_m, .zErrPos=0,       \
  .atBOX=true                                   \
}

/**
   Sets up tz, which need not be initialized, to tokenize the n bytes
   at z, or strlen(z) bytes if n is negative. err may be NULL. tz is
   fully overwritten, so tz->name and tz->parent are cleared.
*/
PITCH_PRIVATE void pitch__tizer_init(pitch__tizer *tz, pitch_error *err,
                                   unsigned char const *z,
                                   pitch_strlen_t n);

/**
   Sets up tzSub to tokenize the inner range of tok (tzParent->token
   if tok is NULL), which must be a token from tzParent. tzSub shares
   tzParent's error object and name, and error positions within it
   are reported relative to tzParent's input.
*/
PITCH_PRIVATE void pitch__tizer_init_sub(pitch__tizer const *tzParent,
                                       pitch__token const *tok,
                                       pitch__tizer *tzSub);

/**
   True if z lies within, or at the end of, the input of tz or of the
   ancestors whose input contains tz's.
*/
PITCH_PRIVATE bool pitch__tizer_contains(pitch__tizer const *tz,
                                       unsigned char const *z);

/**
   If z (or, if z is NULL, pitch__tizer_errpos(tz)) is within tz's
   input, as per pitch__tizer_contains(), sets *pzName to the name to
   use for it ("<unnamed>" if tz has none), *pLine to its 1-based
   line, and *pCol to its 0-based column, then returns true. Else
   returns false without side effects.
*/
PITCH_PRIVATE bool pitch__tizer_where(pitch__tizer const *tz,
                                    unsigned char const *z,
                                    char const **pzName,
                                    pitch_size_t *pLine, pitch_size_t *pCol);

/** Returns tz's name, or that of its nearest named ancestor, or NULL. */
PITCH_PRIVATE char const * pitch__tizer_name(pitch__tizer const *tz);

/** Rewinds tz to the start of its input. */
PITCH_PRIVATE void pitch__tizer_rewind(pitch__tizer *tz);

#if !defined(PITCH_AMALGAMATION)
/**
   Used only by the native test tools in the canonical build.

   True if tz is at the end of its input. Beware: that is also the case
   right after pitch__tizer_next() has fetched the final token, which
   has not yet been processed. To loop over tokens, check for a
   pitch__tt_EOF token instead (as pitch__tizer_foreach() does).
*/
PITCH_PRIVATE bool pitch__tizer_eof(pitch__tizer const *tz);
#endif

/** Flags for pitch__tizer_next(). */
enum pitch__tizer_next_e {
  pitch__tizer_next_NONE = 0,
  /**
     Treat newlines as whitespace. By default each one is reported as
     a pitch__tt_EOL token.
  */
  pitch__tizer_next_SKIP_NL = 0x01,
  /** Skip C-style comments, which may span lines. */
  pitch__tizer_next_SKIP_C_COMMENTS = 0x02,
  /**
     Report a {*} which is directly followed by more input, e.g.
     {*}$x, as a pitch__tt_Expand token covering only the {*}. Without
     this flag that is a syntax error.
  */
  pitch__tizer_next_EXPAND = 0x04,
  /**
     Tokenize an expression: an operator (see pitch__xp_classify()) is
     a token of its own even where it borders other text, so $a-$b is
     the three tokens $a, -, and $b. Operator characters end a word,
     and may follow a group or int token directly. A string containing
     them must be quoted.
  */
  pitch__tizer_next_EXPR = 0x08
};

/**
   Fetches the next token into tz->token. Returns 0 on success. At
   the end of input, returns 0 with tz->token.ttype==pitch__tt_EOF and
   tz->token.z==tz->zEnd.

   On error, returns non-0 (PITCH_RC_SYNTAX for malformed input) and
   sets tz->token.ttype to pitch__tt_Error. If tz->err is not NULL, it
   gets an error message prefixed with "NAME:LINE:COLUMN: ".
*/
PITCH_PRIVATE int pitch__tizer_next(pitch__tizer *tz, pitch_flag32_t flags);

/**
   Loops over the tokens of TZP, a (pitch__tizer*), using FLAGS for
   pitch__tizer_next(). RC must be an int variable: it is set to 0
   first, and the loop ends when it becomes non-0 (on error, or if
   the body sets it) or at EOF. Afterwards, RC==0 means EOF or break.
*/
#define pitch__tizer_foreach(TZP,RC,FLAGS)               \
  RC = 0;                                               \
  for( ; (TZP)->zPos<(TZP)->zEnd                        \
         && 0==RC                                       \
         && 0==(RC=pitch__tizer_next(TZP,FLAGS))         \
         && pitch__tt_EOF!=(TZP)->token.ttype; )

/**
   Sets the position to report for the next error: z if it lies
   within tz's input (or its ancestors' input), else this is a no-op.
   NULL clears it, falling back to the current token.
*/
PITCH_PRIVATE void pitch__tizer_errpos_set(pitch__tizer *tz,
                                         unsigned char const *z);

/**
   Returns the position which an error reported now would name: the
   one set by pitch__tizer_errpos_set(), else that of the current
   token, else tz->zPos. Returns NULL if that is not within tz's
   input.
*/
PITCH_PRIVATE unsigned char const * pitch__tizer_errpos(pitch__tizer const *tz);

/**
   If tz->err is not NULL, sets it to code and a message from fmt,
   prefixed with "NAME:LINE:COLUMN: " for pitch__tizer_errpos(tz). The
   name is "<unnamed>" if tz has none. Returns code, or PITCH_RC_OOM if
   the message cannot be allocated.
*/
PITCH_PRIVATE int pitch__tizer_err_setf(pitch__tizer *tz, int code,
                                      char const *fmt, ...);

/**
   Sets *pLine to the 1-based line and *pCol to the 0-based byte
   column of tok (tz->token if tok is NULL), relative to the input of
   tz's outermost ancestor which contains tz's input.
*/
PITCH_PRIVATE void pitch__token_lc(pitch__tizer const *tz,
                                 pitch__token const *tok,
                                 pitch_size_t *pLine, pitch_size_t *pCol);

/** Flags for pitch__token_content(). */
enum pitch__token_content_e {
  pitch__token_content_NONE        = 0,
  /** Use the whole token, verbatim, whatever its type. */
  pitch__token_content_WHOLE       = 0x01,
  /** Append to the buffer instead of replacing its contents. */
  pitch__token_content_APPEND      = 0x02,
  /** Trim leading and trailing whitespace from strings and groups. */
  pitch__token_content_TRIM        = 0x04,
  /** Do not unescape strings (see pitch__b_unescape()). */
  pitch__token_content_NO_UNESCAPE = 0x08
};

/**
   Writes tok's content to b: replacing b's contents unless flags has
   pitch__token_content_APPEND. By default:

   - Strings and groups contribute their inner part. Strings (but not
     groups) are unescaped. With pitch__token_content_APPEND, only the
     appended part is unescaped.
   - Ints and words are copied verbatim (an Int keeps any leading
     '+', as in Tcl).
   - None, Error, and EOF tokens contribute nothing.

   Returns 0 on success or b's error code.
*/
PITCH_PRIVATE int pitch__token_content(pitch__token const *tok, pitch_b *b,
                                     pitch_flag32_t flags);

#if !defined(PITCH_AMALGAMATION)
/**
   Compares tok's bytes with the first n bytes of z (strlen(z) if n
   is negative) as memcmp() would, with a shorter string sorting
   before a longer one which it prefixes.
*/
PITCH_PRIVATE int pitch__token_strcmp(pitch__token const *tok, char const *z,
                                    pitch_strlen_t n);
#endif

/** Results of pitch__itch_is_complete(). */
enum pitch__complete_e {
  /** It cannot be tokenized and more input would not fix that. */
  pitch__complete_NO    = 0,
  /** It tokenizes cleanly. */
  pitch__complete_YES   = 1,
  /** It ends in an unclosed group or string, or with a trailing
      backslash, so more input is needed. */
  pitch__complete_OPEN  = 2,
  /** It is empty or only whitespace. */
  pitch__complete_EMPTY = 3
};

/**
   Checks whether the n bytes at z (strlen(z) if n is negative) look
   like a complete Itch script, as a REPL would want to know before
   evaluating input. Only the top level is tokenized: the bodies of
   groups are not looked at. Returns a pitch__complete_e value.
*/
PITCH_PRIVATE int pitch__itch_is_complete(char const *z, pitch_strlen_t n);

/************************************************************************
  The Itch evaluator (itch.c) and built-in commands (cmd.c).
************************************************************************/

/** An argument to an Itch command. */
typedef struct pitch_arg pitch__arg;

typedef struct pitch_cmd pitch__cmd;

/**
   A registered command (an entry of pitch::cmd). Each one is allocated
   separately so that its address stays valid while it is registered
   and while any call of it is running, even if the registry changes
   meanwhile (e.g. a module's init() adds commands, or a command
   replaces itself).
*/
typedef struct pitch__cmd_reg pitch__cmd_reg;
struct pitch__cmd_reg {
  /* The command. Must be the first member. */
  pitch__cmd c;
  /* The number of calls of c which are running. */
  unsigned nRef;
  /* True if c was replaced while nRef>0: it is no longer in the
     registry and is destroyed when nRef drops to 0. */
  bool zombie;
};

/** Arguments passed to an Itch command's implementation. */
typedef struct pitch_args pitch__cmd_args;

/**
   An Itch command's implementation. It sets pp's result, e.g. via
   pitch_result_set() or pitch__itch_errf(), and returns its code.
   It may return PITCH_RC_ITCH_F_USAGE without setting a message to
   get a generic usage error.
*/
typedef int (*pitch__cmd_f)(pitch__cmd_args const * args);

/* An Itch command is a pitch_cmd (pitch.h). Its closer member is set by
   pitch__cmd_add() for commands with pitch_cmd_F_BLOCK: the
   directive for their ##/NAME closer line, which pitch__dx_search()
   finds. Owned by the command. */

/**
   Registers a copy of c, replacing any command with the same name
   (calling that one's dtor). Returns 0, PITCH_RC_MISUSE if c->zName is
   NULL or empty, or PITCH_RC_OOM. On error, c->dtor (if set) is called.
*/
PITCH_PRIVATE int pitch__cmd_add(pitch *pp, pitch__cmd const *c);

/** Returns the command named [z,z+n), or NULL. */
PITCH_PRIVATE pitch__cmd const * pitch__cmd_search(pitch const *pp,
                                                char const *z,
                                                pitch_size_t n);

/**
   The implementation of closer directives, e.g. /test, whose opener
   consumes them itself. It is only reached when the closer does not
   belong where it is, so it reports an error.
*/
PITCH_PRIVATE int pitch__dx_dangling(pitch__cmd_args const *args);

/** Removes all commands, calling their dtors. */
PITCH_PRIVATE void pitch__cmd_clear(pitch *pp);
/** Frees pp's recycled arglists. For use by pitch_dtor(). */
PITCH_PRIVATE void pitch__arglist_recycle_clear(pitch *pp);
/** Frees pp's pooled buffers. For use by pitch_dtor(). */
PITCH_PRIVATE void pitch__bpool_clear(pitch *pp);

/** Installs the built-in commands (cmd.c). */
PITCH_PRIVATE int pitch__cmd_install_builtins(pitch *pp);

/************************************************************************
  JSON lists and objects (json.c). Container arguments may be JSON or
  JSON5. Results are minified canonical JSON. Bad input is reported
  as a (catchable) script error via pp's result.
************************************************************************/

/** Container types for pitch__json_...() functions. */
enum pitch__json_e {
  pitch__json_LIST = 1,
  pitch__json_OBJECT
};

/** True if [z,z+n) is a JSON (or JSON5) container of the given type. */
PITCH_PRIVATE bool pitch__json_is(pitch *pp, int type, char const *z,
                                pitch_size_t n);

/**
   Returns 0 if [z,z+n) is a container of the given type, else reports
   that it is not and returns the error code.
*/
PITCH_PRIVATE int pitch__json_check(pitch *pp, int type, char const *z,
                                  pitch_size_t n);

/**
   Sets *pOut to the number of entries of container [z,z+n), of the
   given pitch__json_e type.
*/
PITCH_PRIVATE int pitch__json_length(pitch *pp, int type, char const *z,
                                   pitch_size_t n, int64_t *pOut);

/**
   Replaces out's contents, which may be [z,z+n), with a JSON list of
   the keys of object [z,z+n), in pitch__json_each() order.
*/
PITCH_PRIVATE int pitch__json_keys(pitch *pp, char const *z, pitch_size_t n,
                                 pitch_b *out);

/**
   Removes key (or JSON path) [zKey,zKey+nKey), interpreted as for
   pitch__json_set(), from container c, in place. A missing key is not
   an error.
*/
PITCH_PRIVATE int pitch__json_unset(pitch *pp, int type, pitch_b *c,
                                  char const *zKey, pitch_size_t nKey);

/**
   Replaces out's contents with the value at key [zKey,zKey+nKey) of
   container [z,z+n), which out may own. A JSON null is empty. A
   missing key is a PITCH_RC_ITCH_NOT_FOUND error. Keys may be JSON
   paths, e.g. "$[1].a".
*/
PITCH_PRIVATE int pitch__json_get(pitch *pp, int type, char const *z,
                                pitch_size_t n, char const *zKey,
                                pitch_size_t nKey, pitch_b *out);

/** Sets *pOut to whether container [z,z+n) has the given key. */
PITCH_PRIVATE int pitch__json_has(pitch *pp, int type, char const *z,
                                pitch_size_t n, char const *zKey,
                                pitch_size_t nKey, bool *pOut);

/**
   Sets *pOut to the index of the first entry of list [z,z+n) whose
   text form (as pitch__json_get() would return it) is [zVal,zVal+nVal),
   else -1.
*/
PITCH_PRIVATE int pitch__json_indexof(pitch *pp, char const *z, pitch_size_t n,
                                    char const *zVal, pitch_size_t nVal,
                                    int64_t *pOut);

/**
   Sets key [zKey,zKey+nKey) of container c, in place, to the given
   value, stored as per PITCH__JSON_VALUE(). For lists, a plain integer
   index greater than the length is an error (index == length
   appends). JSON path keys are passed on to SQLite as-is.
*/
PITCH_PRIVATE int pitch__json_set(pitch *pp, int type, pitch_b *c,
                                char const *zKey, pitch_size_t nKey,
                                char const *zVal, pitch_size_t nVal);

/** Appends a value to list, in place, as for pitch__json_set(). */
PITCH_PRIVATE int pitch__json_append(pitch *pp, pitch_b *list,
                                   char const *zVal, pitch_size_t nVal);

/**
   Replaces out's contents, which may be [z,z+n), with the canonical
   JSON form of [z,z+n), which must be valid JSON or JSON5.
*/
PITCH_PRIVATE int pitch__json_canon(pitch *pp, char const *z, pitch_size_t n,
                                  pitch_b *out);

/**
   Replaces out's contents, which may not be [z,z+n), with the
   pretty-printed form of [z,z+n), which must be valid JSON or JSON5,
   indented with [zIndent,zIndent+nIndent) per level.
*/
PITCH_PRIVATE int pitch__json_pretty(pitch *pp, char const *z, pitch_size_t n,
                                   char const *zIndent, pitch_size_t nIndent,
                                   pitch_b *out);

/**
   Replaces out's contents with the text forms of the entries of list
   [z,z+n) (as for pitch__json_indexof()), separated by
   [zSep,zSep+nSep). out may own z.
*/
PITCH_PRIVATE int pitch__json_join(pitch *pp, char const *z, pitch_size_t n,
                                 char const *zSep, pitch_size_t nSep,
                                 pitch_b *out);

/**
   Replaces out's contents with entries [iFrom,iTo) of list [z,z+n),
   which out may own. iFrom must be non-negative. A negative iTo means
   the end of the list.
*/
PITCH_PRIVATE int pitch__json_slice(pitch *pp, char const *z, pitch_size_t n,
                                  int64_t iFrom, int64_t iTo, pitch_b *out);

/**
   Callback for pitch__json_each(). For lists the key is the index. A
   JSON null value is passed as "". Returning non-0 ends the loop.
*/
typedef int (*pitch__json_each_f)(void *state, char const *zKey,
                                 pitch_size_t nKey, char const *zVal,
                                 pitch_size_t nVal);

/**
   Calls callback for each entry of container [z,z+n). Lists are
   ordered by index. Objects are in SQLite's order, which is
   unspecified (currently document order).
   Returns 0 or the first non-0 result of the callback.
*/
PITCH_PRIVATE int pitch__json_each(pitch *pp, int type, char const *z,
                                 pitch_size_t n, pitch__json_each_f callback,
                                 void *state);

/**
   True if [z,z+n) is a valid local var name: one which can be
   expanded as $name, without a "::" prefix.
*/
PITCH_PRIVATE bool pitch__varname_local_ok(unsigned char const *z,
                                         pitch_size_t n);

/**
   True if [z,z+n) has the shape of a lambda, ?name? {params} {body}
   (see doc/itch.md), without validating its parameters.
*/
PITCH_PRIVATE bool pitch__lambda_shape(char const *z, pitch_size_t n);

/**
   True if [z,z+n) is a valid lambda: as for pitch__lambda_shape(),
   plus everything about its name and parameters which can be checked
   without calling it.
*/
PITCH_PRIVATE bool pitch__lambda_valid(char const *z, pitch_size_t n);

/**
   Sets pp's result to the name of the lambda [z,z+n), or to an empty
   string if it has none. It is an error if it is not a valid lambda.
   Returns pp's result code.
*/
PITCH_PRIVATE int pitch__lambda_name(pitch *pp, char const *z, pitch_size_t n);

/**
   Sets pp's result to the lambda "?NAME? {PARAMS} {BODY}" made of the
   given parts (aName may be NULL). It is an error if those do not
   form a valid lambda with exactly those parts. Returns pp's result
   code.
*/
PITCH_PRIVATE int pitch__lambda_new(pitch *pp, pitch__arg const *aName,
                                  pitch__arg const *aParams,
                                  pitch__arg const *aBody);

/**
   Calls the lambda argv[0] with the argc-1 (interpolated) arguments
   which follow it, in a new frame. Reports an invalid lambda, or the
   wrong number of arguments, as a script error. Returns 0 or an error
   code, with the result in pp's result slot.
*/
PITCH_PRIVATE int pitch__lambda_call(pitch *pp, unsigned argc,
                                   pitch__arg const *argv);

/** Modes for pitch__lambda_cmd_add(). */
enum pitch__lambda_cmd_e {
  /** A command without a block. */
  pitch__lambda_cmd_COMMAND = 1,
  /** A command which may take a processed block (pitch_cmd_F_BLOCK),
      passed to the lambda as $block. */
  pitch__lambda_cmd_BLOCK = 2,
  /** A command which may take a raw block (pitch_cmd_F_RAW_BLOCK),
      passed to the lambda as $heredoc. */
  pitch__lambda_cmd_HEREDOC = 3
};

/**
   Registers the lambda [z,z+n), which must have a name, as a command
   of that name, in the given pitch__lambda_cmd_e mode, and sets pp's
   result to the lambda. It may replace only another command made
   this way. [z,z+n) must not be pp's result. Returns pp's result
   code.
*/
PITCH_PRIVATE int pitch__lambda_cmd_add(pitch *pp, int mode, char const *z,
                                      pitch_size_t n);

/**
   Renders the Itch call stack, innermost first, starting at the
   current position of each active eval level: as a JSON list of
   "NAME:LINE:COLUMN" strings if asJson, else as one "\n  at
   NAME:LINE:COLUMN" line per entry. Of consecutive entries on the
   same NAME:LINE, only the innermost is kept. Replaces out's contents
   in JSON mode and appends to it in text mode. If pN is not NULL, *pN
   is set to the number of entries. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__itch_stacktrace(pitch *pp, pitch_b *out, bool asJson,
                                       unsigned *pN);

/**
   Reports a break or continue (rc) which escaped the script [z,z+n),
   evaluated as pitch__eval(pp,zName,z,n) would. zFmt gets the command
   name as its only %s argument. If the latest break or continue was
   invoked from within [z,z+n), the error names that position (and
   gets a stack trace from there), else the current error position.
   Returns the new result code.
*/
PITCH_PRIVATE int pitch__itch_err_brc(pitch *pp, int rc, char const *zName,
                                    char const *z, pitch_size_t n,
                                    char const *zFmt);

/**
   Evaluates the n bytes of z (strlen(z) if n is negative) as an Itch
   script and returns its result code, leaving its result in pp's
   result. The result of an empty script is empty.

   zName is the script's name for error messages. If z lies within
   the currently-running script, it may be NULL, in which case the
   name, and error locations, are taken from that script.
*/
PITCH_PRIVATE int pitch__eval(pitch *pp, char const *zName,
                            char const *z, pitch_strlen_t n);

/**
   Sets the position which the next Itch error message will name: tok
   if it lies within the current script, else this is a no-op.
*/
PITCH_PRIVATE void pitch__itch_errpos(pitch *pp, pitch__token const *tok);

/**
   Sets pp's result to a PITCH_RC_ITCH_ERROR with a formatted message,
   prefixed with "NAME:LINE:COLUMN: " for the current error position
   (see pitch__itch_errpos()), if there is one. Returns that code (or
   PITCH_RC_OOM).
*/
PITCH_PRIVATE int pitch__itch_errf(pitch *pp, char const *fmt, ...);

/** Like pitch__itch_errf() but with a caller-specified result code. */
PITCH_PRIVATE int pitch__itch_err_code(pitch *pp, int code,
                                     char const *fmt, ...);

/**
   For the implementations of unsafe commands: returns an
   PITCH_RC_ACCESS script error if pp is in sandbox mode or has any of
   the pitch_ctor_F_NO_... flags in fNo, else 0. This repeats the
   checks made when commands are registered and dispatched, in case C
   code registers such a command without them.
*/
PITCH_PRIVATE int pitch__cmd_unsafe_check(pitch__cmd_args const *args,
                                        pitch_flag32_t fNo);

/**
   Moves the error in pp->eval.tzErr, which must be set, into pp's
   result. A PITCH_RC_SYNTAX error becomes a (catchable)
   PITCH_RC_ITCH_ERROR. Returns the resulting code.
*/
PITCH_PRIVATE int pitch__itch_uplift_tzerr(pitch *pp);

/**
   If [z,z+n) contains a NUL byte, sets pp's error, positioned
   "NAME:LINE:COLUMN" at the first one, and returns its code, else
   returns 0. NUL has no place in text, so inputs (documents and
   script files) are checked with this. Values from other sources
   (e.g. pipe or query) are not.
*/
PITCH_PRIVATE int pitch__nul_check(pitch *pp, char const *zName,
                                 void const *z, pitch_size_t n);


typedef struct pitch__dx_block pitch__dx_block;
/**
   A block directive, e.g. ##test, which is open: its opener is
   processing the input inside it. Lives on the opener's stack.
*/
struct pitch__dx_block {
  /** The enclosing open block of the same input, or NULL. */
  pitch__dx_block * up;
  /** The opening directive. */
  pitch__cmd const * opener;
  /** The opening directive's name in the input, for messages. */
  unsigned char const * zOpen;
  /** NULL-terminated names of the directives which may end the
      block, or the current part of it. */
  char const * const * azClosers;
  /** Set by pitch__dx_close(): the directive which ended it. */
  pitch__cmd const * closer;
  /** Opener-specific state, which closers may use. */
  void * state;
};

/**
   An entry in the stack of sources (pitch::src): each input which
   pitch__process() processes and each file which include -eval
   evaluates. Relative names in include and module resolve against
   the innermost one, and include uses the stack to reject recursion.
*/
typedef struct pitch__src pitch__src;
struct pitch__src {
  pitch__src const * up;
  /* Its name, owned elsewhere, e.g. by the input's tokenizer. */
  char const * zName;
};

typedef struct pitch__dx pitch__dx;
/**
   An input which pitch_process() is processing.
*/
struct pitch__dx {
  /** The input which was being processed when this one started. */
  pitch__dx * up;
  /** A tokenizer for the whole input: its name and range, for error
      positions. Never used to tokenize. */
  pitch__tizer tz;
  /**
     Where the next line to process starts. Processing a directive
     line sets this to just past the line. A block directive moves
     it further.
  */
  unsigned char const * zPos;
  /** The innermost open block, or NULL. */
  pitch__dx_block * block;
  /** Set by pitch__dx_close() to end the innermost pitch__dx_run(). */
  bool stop;
};

/**
   Processes dx's input from dx->zPos until the end of the input, an
   error, or a directive which ends the innermost open block (see
   pitch__dx_close()). Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__dx_run(pitch *pp, pitch__dx *dx);

/**
   For use by closing directives: if the innermost open block of the
   current input accepts args' directive as a closer, records that,
   arranges for the innermost pitch__dx_run() to return, sets *pBlock
   to the block, and returns 0. Else returns an error.
*/
PITCH_PRIVATE int pitch__dx_close(pitch__cmd_args const *args,
                                pitch__dx_block **pBlock);

/**
   Evaluates the directive line which tz, a tokenizer over the rest
   of the input starting just after the directive delimiter, starts
   with, as a single Itch command. The command name must be a literal
   word, and is looked up as a directive (see pitch__dx_search()), then
   as an Itch command. tz's parent should be a tokenizer for the whole
   input, so that error positions are relative to that. On success,
   pp's result is emptied: directives elide their results. On return,
   tz->zPos is just past the directive line. Before the directive is
   called, pp->dx->zPos (if pp->dx is set) is set to that position.
   Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__eval_directive(pitch *pp, pitch__tizer *tz);

/**
   If rc is an error code, pp is not running any Itch code, and a
   stack trace has been captured for the error, appends the trace to
   pp's error message. For use by the outermost public evaluation
   APIs.
*/
PITCH_PRIVATE void pitch__itch_trace_append(pitch *pp, int rc);

/**
   Returns the built-in directive named [z,z+n), or NULL if there is
   none, including for a directive which pp's ctor flags disable.
   (Itch commands can also be used as directives, but this does not
   look for those.)
*/
PITCH_PRIVATE pitch__cmd const * pitch__dx_search(pitch const *pp,
                                               char const *z,
                                               pitch_size_t n);

/**
   The @ Itch command, which manages the @token@ state stack (see
   pitch__at). It lives in dx.c, with the expansion it controls.
*/
PITCH_PRIVATE int pitch__cmd_at(pitch__cmd_args const *args);

/** The delimiter command (dx.c). */
PITCH_PRIVATE int pitch__cmd_delimiter(pitch__cmd_args const *args);

/**
   For commands which may take a block (pitch_cmd_F_BLOCK) or
   heredoc: sets *pMark to 2 or 3 if args's last argument is a bare <<
   or <<<, respectively, else 0. It is an error if that word is not
   also the last word of a directive line (where skipping looks for
   it), and vice versa, so a trailing << outside of a directive line
   is an error. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__dx_block_mark(pitch__cmd_args const *args,
                                     unsigned *pMark);

/**
   For directives with a heredoc (see pitch__dx_block_mark()): sets
   [*pz,*pz+*pn) to the heredoc's body, unprocessed, in place in the
   input, and moves pp->dx->zPos past its ##/NAME line. Because the
   body lies within the input, pitch__eval(pp,NULL,*pz,*pn) reports
   error positions relative to the input. Returns 0 or an error
   code.
*/
PITCH_PRIVATE int pitch__dx_heredoc_raw(pitch__cmd_args const *args,
                                      unsigned char const **pz,
                                      pitch_size_t *pn);

/**
   Runs the block which args's directive opened, up to one of
   blk->azClosers (whose other members the caller sets up), sending
   its output to out instead of pp's output. It is an error if no
   closer is found. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__dx_capture(pitch__cmd_args const *args,
                                  pitch__dx_block *blk, pitch_b *out);

/**
   For directives which set a var from a heredoc (#define and #set).
   nMark is from pitch__dx_block_mark(). If it is 0, there is no
   heredoc: it is an error if aFlag (the first -chomp or -raw flag
   seen, else NULL) is not NULL, else this is a no-op. Else this
   appends the heredoc's body to out: taken literally if raw, else
   processed, up to one of azClosers (NULL means args->cmd's closer),
   then removes up to nChomp trailing newlines, plus one for a <<<
   mark. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__dx_heredoc_value(pitch__cmd_args const *args,
                                        char const * const *azClosers,
                                        unsigned nMark,
                                        pitch__arg const *aFlag,
                                        unsigned nChomp, bool raw,
                                        pitch_b *out);

/**
   Runs the block which args's directive opened in place, its output
   going to pp's output, or, if bSkip, skips it, up to the block's
   ##/NAME line (args->cmd needs a closer). It is an error if no
   closer is found. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__dx_block_here(pitch__cmd_args const *args,
                                     bool bSkip);


/** The base64 command. */
PITCH_PRIVATE int pitch__cmd_base64(pitch__cmd_args const *args);

/**
   Evaluates arg as a script. A {...} argument is evaluated from its
   source bytes, so that errors in it report their positions in the
   enclosing script. Any other argument's value is evaluated as a
   script named zName, which should name the calling command, e.g.
   "<if>", so that error messages say where the body came from.
*/
PITCH_PRIVATE int pitch__cmd_eval_arg(pitch *pp, char const *zName,
                                    pitch__arg const *arg);

/** The query command (query.c). */
PITCH_PRIVATE int pitch__cmd_query(pitch__cmd_args const *args);


/**
   Sets *pz to the name of the innermost source (see pitch__src), or,
   outside of one, of the Itch script being evaluated (NULL if
   neither), and
   returns the length of its directory part, including the trailing
   '/' (0 if it has none). Relative names in include and module
   resolve against that directory.
*/
PITCH_PRIVATE pitch_size_t pitch__input_dir(pitch const *pp, char const **pz);

/** The include command (dx.c). */
PITCH_PRIVATE int pitch__cmd_include(pitch__cmd_args const *args);

#if PITCH_D_MODULE
/** The module command (module.c). */
PITCH_PRIVATE int pitch__cmd_module(pitch__cmd_args const *args);
#endif


/**
   Sends n bytes of z to pp's output channel (see pitch_output_set()).
   Returns 0 or an error code, which is also set in pp's result.
*/
PITCH_PRIVATE int pitch__out(pitch *pp, void const *z, pitch_size_t n);

/** Flags for pitch__interp(). */
enum pitch__interp_e {
  /** Process backslash escapes. */
  pitch__interp_F_ESCAPE = 0x01,
  /** Expand $var and ${var} references. */
  pitch__interp_F_VAR    = 0x02,
  /** Evaluate [script] calls. */
  pitch__interp_F_CALL   = 0x04,
  /** All of the above: normal interpolation. */
  pitch__interp_F_ALL    = 0x07
};

/**
   Appends the interpolated form of [z,zEnd) to out, performing only
   the kinds of substitution named by flags (pitch__interp_e values).
   The byte which introduces a disabled kind ('\\', '$', or '[') is
   copied as-is and scanning continues after it. Returns 0 or an
   error code.
*/
PITCH_PRIVATE int pitch__interp(pitch *pp, unsigned char const *z,
                              unsigned char const *zEnd, pitch_b *out,
                              pitch_flag32_t flags);

/**
   Appends the value of the command argument or expression operand tok
   to out: interpolated if doInterp is true and the token needs it,
   else its plain content. Returns 0 or an error code.
*/
PITCH_PRIVATE int pitch__interp_token(pitch *pp, pitch__token const *tok,
                                    bool doInterp, pitch_b *out);

/**
   Evaluates the n bytes at z as an expression (see doc/itch.md) and
   appends its value to out. An expression which is empty, or only
   whitespace, has an empty value. If z lies within the current
   script, errors report positions relative to that script. Returns 0
   or an error code.
*/
PITCH_PRIVATE int pitch__expr(pitch *pp, unsigned char const *z,
                            pitch_size_t n, pitch_b *out);

/**
   Like pitch__expr() but only checks the expression's syntax: nothing
   in it is evaluated, e.g. no variable is read and no [...] runs.
*/
PITCH_PRIVATE int pitch__expr_check(pitch *pp, unsigned char const *z,
                                  pitch_size_t n);

/**
   True if the n bytes at z are "truthy": anything except an empty
   value or a single '0'.
*/
PITCH_PRIVATE bool pitch__truthy(char const *z, pitch_size_t n);

#endif /* NET_WANDERINGHORSE_PITCH_INTERNAL_H_INCLUDE */
/* begin file: appendf.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the printf-like APIs. They all delegate their
** formatting to sqlite3_str_appendf() and friends.
*/
#include <string.h> /* strlen() */
#include <limits.h> /* INT_MAX */

/**
   Returns s's sqlite3_str_errcode() converted to a pitch_rc_e value.
*/
static int pitch__str_rc(sqlite3_str * const s){
  switch( sqlite3_str_errcode(s) ){
    case SQLITE_OK:     return 0;
    case SQLITE_NOMEM:  return PITCH_RC_OOM;
    case SQLITE_TOOBIG: return PITCH_RC_RANGE;
    default:            return PITCH_RC_ERROR;
  }
}

int pitch_appendfv(pitch_output_f pfAppend, void * pfAppendArg,
                   const char *fmt, va_list args){
  if( !fmt ) return PITCH_RC_MISUSE;
  sqlite3_str * const s = sqlite3_str_new(NULL);
  sqlite3_str_vappendf(s, fmt, args);
  int rc = pitch__str_rc(s);
  if( 0==rc && sqlite3_str_length(s)>0 ){
    rc = pfAppend(pfAppendArg, sqlite3_str_value(s),
                  (pitch_size_t)sqlite3_str_length(s));
  }
  sqlite3_str_free(s);
  return rc;
}

int pitch_appendf(pitch_output_f pfAppend, void * pfAppendArg,
                  const char *fmt, ... ){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch_appendfv(pfAppend, pfAppendArg, fmt, args);
  va_end(args);
  return rc;
}

PITCH__EXPORT(int,pitch_appendn)(pitch_output_f pfAppend, void * pfAppendArg,
                                 const char *str, pitch_strlen_t n){
  return pfAppend(pfAppendArg, (void const *)str,
                  n<0 ? (pitch_size_t)strlen(str) : (pitch_size_t)n);
}

int pitch_fprintfv( FILE * fp, char const * fmt, va_list args ){
  return (fp && fmt)
    ? pitch_appendfv( pitch_output_f_FILE, fp, fmt, args )
    : PITCH_RC_MISUSE;
}

int pitch_fprintf( FILE * fp, char const * fmt, ... ){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch_fprintfv(fp, fmt, args);
  va_end(args);
  return rc;
}

char * pitch_mprintfv( char const * fmt, va_list args ){
  if( !fmt ) return NULL;
  sqlite3_str * const s = sqlite3_str_new(NULL);
  sqlite3_str_vappendf(s, fmt, args);
  if( pitch__str_rc(s) ){
    sqlite3_str_free(s);
    return NULL;
  }else{
    /* sqlite3_str_finish() returns NULL for an empty string. */
    char * const z = sqlite3_str_finish(s);
    return z ? z : pitch_strdup("");
  }
}

char * pitch_mprintf( char const * fmt, ... ){
  char * z;
  va_list args;
  va_start(args, fmt);
  z = pitch_mprintfv(fmt, args);
  va_end(args);
  return z;
}

int pitch_snprintfv( char * dest, pitch_size_t n,
                    char const * fmt, va_list args){
  if( !dest || !fmt ) return PITCH_RC_MISUSE;
  if( n ){
    sqlite3_vsnprintf(n > INT_MAX ? INT_MAX : (int)n, dest, fmt, args);
  }
  return 0;
}

int pitch_snprintf( char * dest, pitch_size_t n, char const * fmt, ... ){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch_snprintfv(dest, n, fmt, args);
  va_end(args);
  return rc;
}
/* end file: appendf.c */
/* begin file: b.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
/* Pedantic license note: some of this code originated in libfossil
   and was ported here, relicensed, by the same person who put it in
   libfossil. */
#include <assert.h>
#include <limits.h> /* LONG_MAX on darwin */
#include <stddef.h> /* NULL on linux */
#include <errno.h>
#include <string.h>

const pitch_b pitch_b_empty = pitch_b_empty_m;

#define buf__is_external(b) (b->mem && 0==b->capacity)

#define buff__errcheck(B) if((B)->rc) return (B)->rc
/**
   Materializes external buffer b by allocating b->used+extra+1
   bytes, copying b->used bytes from b->mem to the new block,
   NUL-terminating the block, and replacing b->mem with the new
   block. Returns 0 on success, else PITCH_RC_OOM.

   Asserts that b is an external buffer.
*/
static int pitch__b_materialize(pitch_b * const b, pitch_size_t extra){
  assert(buf__is_external(b));
  buff__errcheck(b);
  pitch_size_t const n = b->used + extra + 1;
  unsigned char * x = (unsigned char *)pitch_malloc(n);
  if(!x) return b->rc = PITCH_RC_OOM;
  memcpy(x, b->mem, b->used);
  b->capacity = n;
  x[b->used] = 0;
  b->mem = x;
  return 0;
}

PITCH__EXPORT(void,pitch_b_err_clear)(pitch_b * const b){
  b->rc = 0;
}

#define buf__materialize(B,N) \
  (buf__is_external(B) ? pitch__b_materialize((B),(N)) : 0)

PITCH__EXPORT(int,pitch_b_materialize)(pitch_b * const b){
  buff__errcheck(b);
  if( !buf__is_external(b) ) return 0;
  return pitch__b_materialize(b, 0);
}

PITCH__EXPORT(void,pitch_b_external)(pitch_b * const b, void const * mem,
                                     pitch_strlen_t n){
  if(b->mem) pitch_b_clear(b);
  b->used = pitch__strlen(mem, n);
  b->rc = 0;
  b->mem = (unsigned char *)mem;
  b->capacity = 0;
}

PITCH__EXPORT(pitch_b *, pitch_b_reuse)(pitch_b * const b){
  if(buf__is_external(b)){
    *b = pitch_b_empty;
  }else{
    if(b->capacity){
      assert(b->mem);
      b->mem[0] = 0;
      b->used = 0;
    }
    b->rc = 0;
  }
  return b;
}

PITCH__EXPORT(void,pitch_b_clear)( pitch_b * const buf ){
  if(buf->capacity) pitch_mfree(buf->mem);
  *buf = pitch_b_empty;
}

PITCH__EXPORT(int,pitch_b_reserve)( pitch_b * const buf, pitch_size_t n ){
  if( 0 == n ){
    if(!buf__is_external(buf)){
      pitch_mfree(buf->mem);
    }/* else if it has memory, it's owned elsewhere */
    *buf = pitch_b_empty;
    return 0;
  }
  else buff__errcheck(buf);
  else if( !buf__is_external(buf) && buf->capacity >= n ){
    assert(buf->mem);
    return 0;
  }else{
    unsigned char * x;
    bool const isExt = buf__is_external(buf);
    if(isExt && n<=buf->used){
      /*For external buffers, always keep at least the
        initially-pointed-to size. */
      n = buf->used + 1;
    }
    assert((buf->used < n) && "Buffer in-use greater than capacity!");
    x = (unsigned char *)pitch_mrealloc( isExt ? NULL : buf->mem, n );
    if( !x ) return buf->rc = PITCH_RC_OOM;
    else if(isExt){
      memcpy( x, buf->mem, buf->used );
      x[buf->used] = 0;
    }else{
      memset( x + buf->used, 0, n - buf->used );
    }
    buf->mem = x;
    buf->capacity = n;
    return 0;
  }
}

PITCH__EXPORT(int,pitch_b_resize)( pitch_b * const b, pitch_size_t n ){
  buff__errcheck(b);
  else if(n==(pitch_size_t)-1) return b->rc = PITCH_RC_RANGE;
  pitch_size_t const oldUsed = b->used;
  if(buf__is_external(b)){
    if(n==b->used) return 0;
    else if(n==0){
      pitch_b_external(b, "", 0);
      return 0;
    }
    unsigned char * x = (unsigned char *)pitch_malloc( n+1/*NUL*/ );
    if( !x ) return b->rc = PITCH_RC_OOM;
    memcpy(x, b->mem, n < b->used ? n : b->used);
    b->mem = x;
    b->capacity = n+1;
  }else if(!n || b->capacity != n+1){
    unsigned char * x = pitch_mrealloc( b->mem, n+1/*NUL*/ );
    if( !x ) return b->rc = PITCH_RC_OOM;
    b->mem = x;
    b->capacity = n+1;
  }
  if(n > oldUsed) memset(b->mem + oldUsed, 0, n - oldUsed);
  b->used = n;
  b->mem[n] = 0;
  return 0;
}

PITCH__EXPORT(int,pitch_b_compare)(pitch_b const * const lhs,
                                   pitch_b const * const rhs){
  pitch_size_t const szL = lhs->used;
  pitch_size_t const szR = rhs->used;
  pitch_size_t const sz = (szL<szR) ? szL : szR;
  int rc = sz ? memcmp(lhs->mem, rhs->mem, sz) : 0;
  if( 0==rc ){
    rc = (szL==szR)
      ? 0
      : ((szL<szR) ? -1 : 1);
  }
  return rc;
}

PITCH__EXPORT(bool,pitch_b_eq)(pitch_b const * const b, char const * str,
                               pitch_strlen_t nStr){
  pitch_b const rhs = {
    .mem = (unsigned char *)str,
    .capacity = 0,
    .used = pitch_strlen(str, nStr),
    .rc = 0
  };
  return 0==pitch_b_compare(b, &rhs);
}

/**
   Returns the capacity to grow b to so that it holds at least n bytes:
   n, b->capacity * 3/2, or 32, whichever is largest. Growing in
   proportion to the size keeps the number of reallocations
   logarithmic, rather than linear, in the number of appends.
*/
static pitch_size_t buf__grow_size(pitch_b const * const b, pitch_size_t n){
  pitch_size_t const g = b->capacity + b->capacity / 2;
  if( n < g ) n = g;
  return n < 32 ? 32 : n;
}

PITCH__EXPORT(int,pitch_b_append)( pitch_b * const b,
                                   void const * const data,
                                   pitch_strlen_t len ){
  if(0==b->rc){
    pitch_size_t sz = b->used;
    len = (pitch_strlen_t)pitch__strlen(data, len);
    if(buf__materialize(b, (pitch_size_t)len + 1)) return b->rc;
    assert(b->capacity ? !!b->mem : !b->mem);
    assert(b->used <= b->capacity);
    sz += len + 1/*NUL*/;
    unsigned char const * src = data;
    if(b->capacity<sz){
      /* If src points into b->mem, reserve() may move it, so
         re-point it at the same offset afterwards. */
      uintptr_t const p = (uintptr_t)src, m = (uintptr_t)b->mem;
      bool const isSelf = b->capacity && p>=m && p<m+b->capacity;
      pitch_size_t const off = isSelf ? (pitch_size_t)(p - m) : 0;
      pitch_b_reserve( b, buf__grow_size(b, sz) );
      if(isSelf && !b->rc) src = b->mem + off;
    }
    if(!b->rc){
      assert(b->capacity >= sz);
      if(len>0) memmove(b->mem + b->used, src, (size_t)len);
      b->used += len;
      b->mem[b->used] = 0;
    }
  }
  return b->rc;
}

int pitch_b_appendfv(pitch_b * const b, char const * fmt, va_list args){
  buff__errcheck(b);
  else{
    int const rc = pitch_appendfv( pitch_output_f_b, b, fmt, args );
    return rc ? rc : b->rc;
  }
}


int pitch_b_appendf(pitch_b * const b, char const * fmt, ...){
  int rc;
  va_list args;
  va_start(args,fmt);
  rc = pitch_b_appendfv( b, fmt, args );
  va_end(args);
  return rc;
}

PITCH__EXPORT(char const *,pitch_b_cstr)(pitch_b const * const b){
  return b->rc ? NULL : (char const *)b->mem;
}

PITCH__EXPORT(char const *,pitch_b_cstr2)(pitch_b const * const b,
                                          pitch_size_t * const len){
  char const * rc = NULL;
  pitch_size_t n = 0;
  if(0==b->rc){
    rc = (char const *)b->mem;
    n = b->used;
  }
  if(len) *len = n;
  return rc;
}

PITCH__EXPORT(char *,pitch_b_str)(pitch_b const * const b){
  return b->rc ? NULL : (char *)b->mem;
}

PITCH__EXPORT(int,pitch_b_fill_from)( pitch_b * const dest, pitch_input_f src,
                                      void * const state ){
  buff__errcheck(dest);
  int rc;
  enum { BufSize = 512 * 8 };
  char rbuf[BufSize];
  pitch_size_t total = 0;
  pitch_size_t rlen = 0;
  pitch_b_reuse(dest);
  while(1){
    rlen = BufSize;
    rc = src( state, rbuf, &rlen );
    if( rc ) break;
    total += rlen;
    if(total<rlen){
      /* Overflow! */
      rc = PITCH_RC_RANGE;
      break;
    }
    if( dest->capacity < (total+1) ){
      rc = pitch_b_reserve(
        dest, buf__grow_size(dest, total + ((rlen<BufSize) ? 1 : BufSize))
      );
      if( 0 != rc ) break;
    }
    memcpy( dest->mem + dest->used, rbuf, rlen );
    dest->used += rlen;
    if( rlen < BufSize ) break;
  }
  if( !rc && dest->used ){
    assert( dest->used < dest->capacity );
    dest->mem[dest->used] = 0;
  }
  return rc;
}

PITCH__EXPORT(int,pitch_b_fill_from_FILE)( pitch_b * const dest,
                                           FILE * const src ){
  return pitch_b_fill_from( dest, pitch_input_f_FILE, src );
}

PITCH__EXPORT(int,pitch_b_fill_from_filename)( pitch_b * const dest,
                                               char const * filename ){
  buff__errcheck(dest);
  int rc;
  FILE * src;
  src = pitch__fopen(filename,"rb");
  if(!src) rc = pitch_errno_rc(errno, PITCH_RC_IO);
  else {
    rc = pitch_b_fill_from( dest, pitch_input_f_FILE, src );
    pitch__fclose(src);
  }
  return rc;
}

PITCH__EXPORT(void,pitch_b_swap)( pitch_b * const left, pitch_b * const right ){
  pitch_b const tmp = *left;
  *left = *right;
  *right = tmp;
}

PITCH__EXPORT(void,pitch_b_swap_free)( pitch_b * const left, pitch_b * const right,
                                       int clearWhich ){
  pitch_b_swap(left, right);
  if(0 != clearWhich) pitch_b_reserve((clearWhich<0) ? left : right, 0);
}

PITCH__EXPORT(int,pitch_b_copy)( pitch_b * const dest,
                                 pitch_b const * const src ){
  if( dest==src ) return dest->rc;
  pitch_b_reuse(dest);
  return src->used
    ? pitch_b_append( dest, src->mem, src->used )
    : 0;
}

PITCH__EXPORT(int,pitch_b_to_filename)( pitch_b const * const b, char const * fname ){
  FILE * f;
  int rc = 0;
  if(!b || !fname) return PITCH_RC_MISUSE;
  buff__errcheck(b);
  f = pitch__fopen(fname, "wb");
  if(!f) rc = pitch_errno_rc(errno, PITCH_RC_IO);
  else{
    if(b->used) {
      size_t const frc = fwrite(b->mem, b->used, 1, f);
      if(1!=frc) rc = pitch_errno_rc(errno, PITCH_RC_IO);
    }
    /* fwrite() may buffer the whole write, so a failure such as
       ENOSPC can first appear here. */
    if(0==rc && fflush(f)) rc = pitch_errno_rc(errno, PITCH_RC_IO);
    /* pitch__fopen() returns stdout for "-", which stays open, else a
       fopen()ed handle. Some file systems (e.g. NFS) report a write
       failure only at close, and pitch__fclose() discards that. */
    if(stdout!=f && fclose(f) && 0==rc){
      rc = pitch_errno_rc(errno, PITCH_RC_IO);
    }
  }
  return rc;
}

PITCH__EXPORT(int,pitch_output_f_b)( void * state, void const * src,
                                     pitch_size_t n ){
  return pitch_b_append((pitch_b*)state, src, n);
}

PITCH__EXPORT(char *,pitch_b_take)(pitch_b * const b){
  char * z = NULL;
  if(0==buf__materialize(b,0)){
    z = (char *)b->mem;
    *b = pitch_b_empty;
  }
  return z;
}

PITCH__EXPORT(int,pitch_b_append_hex)(pitch_b * const b, void const * m,
                                       pitch_size_t n, bool upperCase){
  const char * zdigits = upperCase ? "0123456789ABCDEF" : "0123456789abcdef";
  unsigned char const * z = m;
  pitch_b_reserve(b, b->used + n*2+1);
  for(pitch_size_t i = 0; i < n && !b->rc; ++i, ++z){
    pitch_b_appendch(b, zdigits[*z >> 4]);
    pitch_b_appendch(b, zdigits[*z & 0x0f]);
  }
  return b->rc;
}

PITCH__EXPORT(int,pitch_b_appendch)(pitch_b * const b, char c){
  buff__errcheck(b);
  else if( buf__materialize(b, 2) ){
    return b->rc;
  }else if( b->used+1 < b->capacity ){
    assert( !b->rc );
    b->mem[b->used++] = c;
    b->mem[b->used] = 0;
    return 0;
  }else{
    return pitch_b_append(b, &c, 1);
  }
}

PITCH__EXPORT(int,pitch_b_ensure_eol)(pitch_b * const b){
  if(!b->rc && b->used
     && b->mem[b->used-1] != '\n'){
    pitch_b_reserve(b, b->used+2)/*may materialize b*/;
    pitch_b_appendch(b, '\n');
  }
  return b->rc;
}

PITCH__EXPORT(void,pitch_b_chomp)(pitch_b * const b){
  if(!b->rc && b->used && b->mem[b->used-1]=='\n'){
    --b->used;
    if( b->used && b->mem[b->used-1]=='\r' ){
      --b->used;
    }
    if( !buf__is_external(b) ){
      b->mem[b->used] = 0;
    }
  }
}

/*
  The following escaping code to support pitch_b_esc_arg_v2() was
  taken verbatim from fossil(1) blob.c on 2025-06-11.  Code reused
  here, relicensed, with permission from fossil's copyright holder.
*/
/*
** ASCII (for reference):
**    x0  x1  x2  x3  x4  x5  x6  x7  x8  x9  xa  xb  xc  xd  xe  xf
** 0x ^`  ^a  ^b  ^c  ^d  ^e  ^f  ^g  \b  \t  \n  ()  \f  \r  ^n  ^o
** 1x ^p  ^q  ^r  ^s  ^t  ^u  ^v  ^w  ^x  ^y  ^z  ^{  ^|  ^}  ^~  ^
** 2x ()  !   "   #   $   %   &   '   (   )   *   +   ,   -   .   /
** 3x 0   1   2   3   4   5   6   7   8   9   :   ;   <   =   >   ?
** 4x @   A   B   C   D   E   F   G   H   I   J   K   L   M   N   O
** 5x P   Q   R   S   T   U   V   W   X   Y   Z   [   \   ]   ^   _
** 6x `   a   b   c   d   e   f   g   h   i   j   k   l   m   n   o
** 7x p   q   r   s   t   u   v   w   x   y   z   {   |   }   ~   ^_
*/

/*
** Meanings for bytes in a filename:
**
**    0      Ordinary character.  No encoding required
**    1      Needs to be escaped
**    2      Illegal character.  Do not allow in a filename
**    3      First byte of a 2-byte UTF-8
**    4      First byte of a 3-byte UTF-8
**    5      First byte of a 4-byte UTF-8
*/
static const char aSafeChar[256] = {
#ifdef _WIN32
/* Windows
** Prohibit:  all control characters, including tab, \r and \n.
** Escape:    (space) " # $ % & ' ( ) * ; < > ? [ ] ^ ` { | }
*/
/*  x0  x1  x2  x3  x4  x5  x6  x7  x8  x9  xa  xb  xc  xd  xe  xf  */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 0x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 1x */
     1,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  0,  0,  0,  0,  0, /* 2x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  0,  1,  1, /* 3x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 4x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  0,  1,  1,  0, /* 5x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 6x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  0,  1, /* 7x */
#else
/* Unix
** Prohibit:  all control characters, including tab, \r and \n
** Escape:    (space) ! " # $ % & ' ( ) * ; < > ? [ \ ] ^ ` { | }
*/
/*  x0  x1  x2  x3  x4  x5  x6  x7  x8  x9  xa  xb  xc  xd  xe  xf  */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 0x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 1x */
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  0,  0,  0,  0,  0, /* 2x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  0,  1,  1, /* 3x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 4x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  0, /* 5x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 6x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  0,  1, /* 7x */
#endif
    /* all bytes 0x80 through 0xbf are unescaped, being secondary
    ** bytes to UTF8 characters.  Bytes 0xc0 through 0xff are the
    ** first byte of a UTF8 character and do get escaped */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 8x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 9x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* ax */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* bx */
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3, /* cx */
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3, /* dx */
     4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4, /* ex */
     5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5  /* fx */
};

PITCH__EXPORT(int,pitch_b_esc_arg)(pitch_b * const b, char const *zIn,
                                   bool isFilename){
  return pitch_b_esc_arg_v2(b, NULL, zIn, isFilename);
}

PITCH__EXPORT(int,pitch_b_esc_arg_v2)(pitch_b * const b, pitch_error * const err,
                                      char const *zIn, bool isFilename){
  /* What follows was ported directly from fossil(1)'s
     blob.c:blob_append_escaped_arg(), modified only stylistically,
     not functionally. Permission was granted by drh to reuse this
     code elsewhere, despite the original's license difference. */
  int i;
  unsigned char c;
  bool needEsc = false;
  pitch_size_t nB;
  char const * zB;

  buff__errcheck(b);
  else if( buf__materialize(b, strlen(zIn) + 3 ) ){
    return b->rc;
  }
  if( err ) pitch_error_reset(err);
  zB = pitch_b_cstr2(b, &nB);

  /* Look for illegal byte-sequences and byte-sequences that require
  ** escaping.  No control-characters are allowed.  All spaces and
  ** non-ASCII unicode characters and some punctuation characters require
  ** escaping. */
  for(i=0; (c = (unsigned char)zIn[i])!=0; i++){
    unsigned char const x = aSafeChar[c];
    if( x ){
      needEsc = true;
      if( 2==x ){
        if( err ){
          pitch_error_setf(err, PITCH_RC_SYNTAX,
                          "Input contains a character (ASCII 0x%02x) "
                          "that is not permitted by %s()",
                          c, __func__);
        }
        return b->rc = PITCH_RC_SYNTAX;
      }else if( x>2 ){
        if( (zIn[i+1] & 0xc0)!=0x80
            || (x>=4 && (zIn[i+2] & 0xc0)!=0x80)
            || (x>=5 && (zIn[i+3] & 0xc0)!=0x80) ){
          if( err ){
            pitch_error_setf(err, PITCH_RC_SYNTAX,
                            "The input contains an illegal UTF-8 "
                            "character");
          }
          return b->rc = PITCH_RC_SYNTAX;
        }
        i += x-2;
      }
      /* else it's handled below */
    }
  }

  /* Separate it from the previous argument with a space */
  if( nB>0 && !pitch_isspace(zB[nB-1]) ){
    pitch_b_appendch(b, ' ');
  }

  /* Check for characters that need quoting */
  if( !needEsc ){
    if( isFilename && zIn[0]=='-' ){
      pitch_b_appendch(b, '.');
#if defined(_WIN32)
      pitch_b_appendch(b, '\\');
#else
      pitch_b_appendch(b, '/');
#endif
    }
    pitch_b_append(b, zIn, -1);
  }else{
#if defined(_WIN32)
    /* Quoting strategy for windows:
    ** Put the entire name inside of "...".  Any " characters within
    ** the name get doubled. If input looks like a command flag,
    ** prefix it with ".\" so that it does not get mistaken for
    ** one. */
    pitch_b_appendch(b, '"');
    if( isFilename && zIn[0]=='-' ){
      pitch_b_appendch(b, '.');
      pitch_b_appendch(b, '\\');
    }else if( zIn[0]=='/' ){
      pitch_b_appendch(b, '.');
    }
    for(i=0; 0==b->rc
          && (c = (unsigned char)zIn[i])!=0; i++){
      pitch_b_appendch(b, (char)c);
      if( c=='"' ) pitch_b_appendch(b, '"');
      if( c=='\\' ) pitch_b_appendch(b, '\\');
      if( c=='%' && isFilename ) pitch_b_append(b, "%cd:~,%", 7);
    }
    pitch_b_appendch(b, '"');
#else
    /* Quoting strategy for unix:
    ** If the name does not contain ', then surround the whole thing
    ** with '...'.  If there is one or more ' characters within the
    ** name, then put \ before each special character. If input looks
    ** like a command flag, prefix it with "./" so that it does not
    ** get mistaken for one.
    */
    if( strchr(zIn,'\'') ){
      if( isFilename && zIn[0]=='-' ){
        pitch_b_appendch(b, '.');
        pitch_b_appendch(b, '/');
      }
      for(i=0; 0==b->rc
            && (c = (unsigned char)zIn[i])!=0; i++){
        if( aSafeChar[c] && aSafeChar[c]!=2 ) pitch_b_appendch(b, '\\');
        pitch_b_appendch(b, (char)c);
      }
    }else{
      pitch_b_appendch(b, '\'');
      if( isFilename && zIn[0]=='-' ){
        pitch_b_appendch(b, '.');
        pitch_b_appendch(b, '/');
      }
      pitch_b_append(b, zIn, -1);
      pitch_b_appendch(b, '\'');
    }
#endif
  }
  if( err && !b->rc ) b->rc = err->code;
  return b->rc;
}

void pitch__b_unescape(pitch_b * const b, pitch_size_t iFrom){
  if( iFrom>=b->used || buf__is_external(b) ) return;
  unsigned char const * z = b->mem + iFrom;
  unsigned char * oz = b->mem + iFrom;
  unsigned char const * const zEnd = b->mem + b->used;
  while( z < zEnd ){
    if( '\\'!=*z || z+1==zEnd ){
      *oz++ = *z++;
      continue;
    }
    /* z is a backslash with at least one byte after it. */
    unsigned char const c = z[1];
    switch( c ){
      case '\\': *oz++ = '\\'; z += 2; break;
      case 'b':  *oz++ = '\b'; z += 2; break;
      case 'n':  *oz++ = '\n'; z += 2; break;
      case 'r':  *oz++ = '\r'; z += 2; break;
      case 't':  *oz++ = '\t'; z += 2; break;
      case '"': case '\'': case '`': *oz++ = c; z += 2; break;
      case 'u': case 'U':{
        /* \uXXXX and \UXXXXXXXX. The UTF-8 encoding (at most 4
           bytes) is never longer than the escape sequence (at least
           6 bytes), so writing it in place is safe. */
        unsigned const nHex = 'u'==c ? 4u : 8u;
        unsigned int cp = 0;
        int nOut;
        if( z+2+nHex <= zEnd
            && (int)nHex==pitch__read_hex(z+2, nHex, &cp)
            && (nOut = pitch__utf8_encode(cp, oz, 4))>0 ){
          oz += nOut;
          z += 2 + nHex;
        }else{
          *oz++ = *z++ /* keep the invalid sequence as-is */;
        }
        break;
      }
      default:
        /* Not an escape we know: keep the backslash. */
        *oz++ = *z++;
        break;
    }
  }
  b->used = (pitch_size_t)(oz - b->mem);
  b->mem[b->used] = 0;
}

int pitch__b_base64(pitch_b * b, void const * p, pitch_size_t n){
  static char const az[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  unsigned char const * z = p;
  unsigned char const * const zEnd = z + n;
  char line[73];
  unsigned nLine = 0;
  if( b->rc ) return b->rc;
  while( z<zEnd ){
    unsigned const nIn = zEnd - z < 3 ? (unsigned)(zEnd - z) : 3;
    unsigned long const v = ((unsigned long)z[0] << 16)
      | (nIn>1 ? (unsigned long)z[1] << 8 : 0)
      | (nIn>2 ? (unsigned long)z[2] : 0);
    if( 72==nLine ){
      line[nLine++] = '\n';
      pitch_b_append(b, line, nLine);
      nLine = 0;
    }
    line[nLine++] = az[(v >> 18) & 0x3f];
    line[nLine++] = az[(v >> 12) & 0x3f];
    line[nLine++] = nIn>1 ? az[(v >> 6) & 0x3f] : '=';
    line[nLine++] = nIn>2 ? az[v & 0x3f] : '=';
    z += nIn;
  }
  if( nLine ) pitch_b_append(b, line, nLine);
  return b->rc;
}

PITCH__EXPORT(pitch_b *,pitch_b_borrow)(pitch * pp){
  pitch_b * b;
  if( pp->bpool.n ){
    b = pp->bpool.a[--pp->bpool.n];
    assert( !b->used && "Someone used a buffer after returning it." );
    pp->bpool.capacity -= b->capacity;
  }else{
    b = pitch_malloc(sizeof(*b));
    if( !b ){
      pitch__err_setf(pp, PITCH_RC_OOM, NULL);
      return NULL;
    }
    *b = pitch_b_empty;
  }
  ++pp->bpool.nOut;
  return b;
}

PITCH__EXPORT(void,pitch_b_return)(pitch * pp, pitch_b * b){
  if( !b ) return;
  assert( pp->bpool.nOut && "Returning a buffer which was not borrowed." );
  --pp->bpool.nOut;
  if( PITCH__BPOOL_N==pp->bpool.n ){
    pitch_b_clear(b);
    pitch_mfree(b);
    return;
  }
  if( b->capacity > PITCH__BPOOL_KEEP_BYTES
      || pp->bpool.capacity + b->capacity > PITCH__BPOOL_MAX_BYTES ){
    pitch_b_clear(b);
  }else{
    pitch_b_reuse(b);
  }
  pp->bpool.capacity += b->capacity;
  pp->bpool.a[pp->bpool.n++] = b;
}

void pitch__bpool_clear(pitch * pp){
  assert( !pp->bpool.nOut && "Borrowed buffers were not returned." );
  while( pp->bpool.n ){
    pitch_b * const b = pp->bpool.a[--pp->bpool.n];
    pitch_b_clear(b);
    pitch_mfree(b);
  }
  pp->bpool.capacity = 0;
}

#undef buf__is_external
#undef buff__errcheck
#undef buf__materialize
/* end file: b.c */
/* begin file: cmd.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses Itch's built-in commands. This API's preference is
** "wider rather than taller". e.g. where Tcl has different commands
** for list operations (list, lappend, lassign, etc.) this API prefers
** to use fewer top-level commands, moving related capabilities into
** subcommands (list new, list append, list assign, etc.). The primary
** reason for this is that command lookup is O(N), but it's also for
** the sake of leaving the global namespace as clean as is practical
** for client-side use.
*/
#include <assert.h>
#include <errno.h>
#include <limits.h> /* INT_MIN, INT_MAX */
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

PITCH__EXPORT(int,pitch_arg_badflag)(pitch__cmd_args const * args,
                                     pitch__arg const * arg){
  pitch__itch_errpos(args->pp, &arg->tok);
  return pitch__itch_errf(args->pp, "Unknown flag for %s%s: %s",
                         args->isDirective
                         ? pitch__delim_cur(args->pp)->z : "",
                         args->cmd->zName, arg->z);
}

/**
   Parses leading "-up" flags of args, starting at argv[1]. Sets
   *pUp to their count and returns the index of the first non-flag
   argument. Any other argument starting with '-' in a flag position
   is an error, reported via pp's result, in which case 0 is
   returned.
*/
static unsigned pitch__cmd_up_flags(pitch__cmd_args const * args, int * pUp){
  unsigned i = 1;
  *pUp = 0;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-up") ){
      ++*pUp;
    }else if( pitch_arg_flaglike(a) ){
      pitch_arg_badflag(args, a);
      return 0;
    }else{
      break;
    }
  }
  return i;
}

int pitch__cmd_eval_arg(pitch * pp, char const * zName,
                       pitch__arg const * arg){
  if( pitch__tt_GroupSquiggly==arg->tok.ttype ){
    return pitch__eval(pp, NULL, (char const *)arg->tok.zInner,
                      (pitch_strlen_t)arg->tok.nInner);
  }
  return pitch__eval(pp, zName, arg->z, (pitch_strlen_t)arg->n);
}

/**
   Evaluates arg as an expression, appending its value to out. A
   {...} argument is evaluated from its source bytes, as for
   pitch__cmd_eval_arg().
*/
static int pitch__cmd_expr_arg(pitch * pp, pitch__arg const * arg,
                              pitch_b * out){
  if( pitch__tt_GroupSquiggly==arg->tok.ttype ){
    return pitch__expr(pp, arg->tok.zInner, arg->tok.nInner, out);
  }
  return pitch__expr(pp, (unsigned char const *)arg->z, arg->n, out);
}

/**
   Evaluates arg as an expression and sets *pTruth to whether its
   value is true. Returns 0 or the expression's result code (which
   may be a break or continue from a [...] call in it).
*/
static int pitch__cmd_cond(pitch * pp, pitch__arg const * arg,
                          bool * pTruth){
  pitch_b * const b = pitch_b_borrow(pp);
  if( !b ) return PITCH_RC_OOM;
  int const rc = pitch__cmd_expr_arg(pp, arg, b);
  *pTruth = 0==rc && pitch__truthy((char const *)b->mem, b->used);
  pitch_b_return(pp, b);
  return rc;
}

/**
   Parses the ?-up...|-down? flags of eval and catch, starting at
   argv[1]. Returns the index of the first non-flag argument, or 0 on
   error (reported via pp's result).
*/
static unsigned pitch__cmd_eval_flags(pitch__cmd_args const * args,
                                     int * pUp, bool * pDown){
  unsigned i = 1;
  *pUp = 0;
  *pDown = false;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-up") ){
      ++*pUp;
    }else if( pitch_arg_isflag(a, "-down") ){
      *pDown = true;
    }else if( pitch_arg_flaglike(a) ){
      pitch_arg_badflag(args, a);
      return 0;
    }else{
      break;
    }
  }
  if( *pUp && *pDown ){
    pitch__itch_errf(args->pp, "%s cannot use -up and -down together.",
                    args->cmd->zName);
    return 0;
  }
  return i;
}

/**
   Evaluates body as for eval: in the frame "up" levels up, or in a
   new frame if down is true. zName is as for pitch__cmd_eval_arg().
*/
static int pitch__cmd_eval_in_z(pitch * pp, char const * zName,
                               char const * z, pitch_strlen_t n,
                               int up, bool down){
  int rc;
  if( up ){
    unsigned token = 0;
    if( (rc = pitch_frame_up(pp, up, &token)) ) return rc;
    rc = pitch__eval(pp, zName, z, n);
    pitch_frame_restore(pp, token);
  }else if( down ){
    uint32_t const fid = pitch_frame_push(pp);
    if( !fid ) return pp->result.code;
    rc = pitch__eval(pp, zName, z, n);
    /* Popping keeps the body's result unless it fails. */
    int const rc2 = pitch_frame_pop(pp, fid);
    if( rc2 ) rc = rc2;
  }else{
    rc = pitch__eval(pp, zName, z, n);
  }
  return rc;
}

/** pitch__cmd_eval_in_z() for an argument, as for pitch__cmd_eval_arg(). */
static int pitch__cmd_eval_in(pitch * pp, char const * zName,
                             pitch__arg const * body, int up, bool down){
  if( pitch__tt_GroupSquiggly==body->tok.ttype ){
    return pitch__cmd_eval_in_z(pp, NULL, (char const *)body->tok.zInner,
                               (pitch_strlen_t)body->tok.nInner, up, down);
  }
  return pitch__cmd_eval_in_z(pp, zName, body->z, (pitch_strlen_t)body->n,
                             up, down);
}

/**
   set ?-up...? name ?value?

   #set ?-up...? ?-chomp...? ?-raw? name <<|<<<
   ...
   #/set
*/
static int pitch__cmd_set(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__arg const * aFlag = NULL;
  unsigned nMark = 0;
  unsigned nChomp = 0;
  bool raw = false;
  int up = 0;
  unsigned i = 1;
  int rc;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-up") ) ++up;
    else if( pitch_arg_isflag(a, "-chomp") ){
      ++nChomp;
      if( !aFlag ) aFlag = a;
    }else if( pitch_arg_isflag(a, "-raw") ){
      raw = true;
      if( !aFlag ) aFlag = a;
    }
    else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    else break;
  }
  if( i>=args->argc || args->argc-i > 2 ) return PITCH_RC_ITCH_F_USAGE;
  if( (rc = pitch__dx_block_mark(args, &nMark)) ) return rc;
  if( nMark && args->argc-i != 2 ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const aName = &args->argv[i];
  pitch__arg const * const aVal = i+1<args->argc ? &args->argv[i+1] : NULL;
  if( nMark || aFlag ){
    pitch_b body = pitch_b_empty;
    rc = pitch__dx_heredoc_value(args, NULL, nMark, aFlag, nChomp, raw,
                                 &body);
    if( 0==rc ){
      pitch__itch_errpos(pp, &aName->tok);
      rc = pitch__var_set(pp, pitch__frame_REL, up, aName->z,
                          (pitch_strlen_t)aName->n,
                          body.mem ? (char const *)body.mem : "",
                          (pitch_strlen_t)body.used);
    }
    if( 0==rc ){
      rc = pitch_result_set(pp, (char const *)body.mem,
                            (pitch_strlen_t)body.used);
    }
    pitch_b_clear(&body);
    return rc;
  }
  pitch__itch_errpos(pp, &aName->tok);
  if( !aVal ){
    rc = pitch__var_get(pp, pitch__frame_REL, up, aName->z,
                       (pitch_strlen_t)aName->n, &pp->result.b);
    if( PITCH_RC_NOT_FOUND==rc ){
      rc = pitch__itch_errf(pp, "Var not found: %s", aName->z);
    }
    return rc;
  }
  rc = pitch__var_set(pp, pitch__frame_REL, up, aName->z,
                     (pitch_strlen_t)aName->n, aVal->z,
                     (pitch_strlen_t)aVal->n);
  return rc ? rc : pitch_result_set(pp, aVal->z, (pitch_strlen_t)aVal->n);
}

/** unset ?-up...? name... */
static int pitch__cmd_unset(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  int up = 0;
  unsigned i = pitch__cmd_up_flags(args, &up);
  if( !i ) return pp->result.code;
  if( i>=args->argc ) return PITCH_RC_ITCH_F_USAGE;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    int rc;
    pitch__itch_errpos(pp, &a->tok);
    rc = pitch__var_get(pp, pitch__frame_REL, up, a->z,
                       (pitch_strlen_t)a->n, NULL);
    if( PITCH_RC_NOT_FOUND==rc ){
      /* As in Tcl. */
      return pitch__itch_errf(pp, "Var not found: %s", a->z);
    }
    if( rc ) return rc;
    rc = pitch__var_set(pp, pitch__frame_REL, up, a->z,
                       (pitch_strlen_t)a->n, NULL, 0);
    if( rc ) return rc;
  }
  return 0;
}

/** expr expression */
static int pitch__cmd_expr(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch_b * const b = pitch_b_borrow(pp);
  if( !b ) return PITCH_RC_OOM;
  int rc = pitch__cmd_expr_arg(pp, &args->argv[1], b);
  if( 0==rc ) rc = pitch_result_set(pp, (char const *)b->mem,
                                   (pitch_strlen_t)b->used);
  pitch_b_return(pp, b);
  return rc;
}

/**
   affirm expression ?message?
   assert expression ?message?

   Their state is the result code for failure: PITCH_RC_ITCH_ERROR for
   affirm and PITCH_RC_ITCH_ASSERT (which script code cannot catch)
   for assert.
*/
static int pitch__cmd_affirm(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  int const failCode = *(int const *)args->cmd->state;
  pitch_b * b;
  int rc;
  if( args->argc<2 || args->argc>3 ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const a = &args->argv[1];
  pitch__arg const * const aMsg = 3==args->argc ? &args->argv[2] : NULL;
  if( !(b = pitch_b_borrow(pp)) ) return PITCH_RC_OOM;
  rc = pitch__cmd_expr_arg(pp, a, b);
  if( 0==rc ){
    if( pitch__truthy((char const *)b->mem, b->used) ){
      rc = pitch_result_set(pp, "1", 1);
    }else{
      /* Report the message, else the uninterpolated expression. */
      pitch__itch_errpos(pp, &a->tok);
      rc = pitch__itch_err_code(pp, failCode, "%s failed: %.*s",
                               PITCH_RC_ITCH_ASSERT==failCode
                               ? "Assertion" : "Affirmation",
                               aMsg ? (int)aMsg->n : (int)a->tok.n,
                               aMsg ? aMsg->z : (char const *)a->tok.z);
    }
  }
  pitch_b_return(pp, b);
  return rc;
}

/** eval ?-up...|-down? body | #eval ?-up...|-down? << */
static int pitch__cmd_eval(pitch__cmd_args const * args){
  int up = 0;
  bool down = false;
  unsigned nMark = 0;
  unsigned const i = pitch__cmd_eval_flags(args, &up, &down);
  int rc;
  if( !i ) return args->pp->result.code;
  if( i+1 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
  if( (rc = pitch__dx_block_mark(args, &nMark)) ) return rc;
  if( nMark ){
    /* The body is evaluated in place, unprocessed, so that its error
       positions are those in the input. */
    unsigned char const * z = 0;
    pitch_size_t n = 0;
    if( (rc = pitch__dx_heredoc_raw(args, &z, &n)) ) return rc;
    return pitch__cmd_eval_in_z(args->pp, NULL, (char const *)z,
                               (pitch_strlen_t)n, up, down);
  }
  return pitch__cmd_eval_in(args->pp, "<eval>", &args->argv[i], up, down);
}

/**
   once body | #once

   Runs body, or the directive's block, only the first time this once
   is reached. It is identified by a global var whose name holds the
   position of its name (script or input name, line, column) and, for
   the command form, body's text. Identical code at the same position
   of same-named scripts, e.g. two copies of a lambda, therefore
   shares a key, but different lambdas do not.
*/
static int pitch__cmd_once(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  bool const isBlock = args->isDirective && pp->dx;
  pitch__arg const * const aBody = isBlock ? NULL : &args->argv[1];
  char const * zName = "<unnamed>";
  pitch_size_t line = 0, col = 0;
  pitch_b * key;
  unsigned nMark = 0;
  int rc = pitch__dx_block_mark(args, &nMark);
  if( rc ) return rc;
  if( isBlock && 1!=args->argc ){
    char const * const zD = pitch__delim_cur(pp)->z;
    pitch__itch_errpos(pp, &args->argv[0].tok);
    return pitch__itch_err_code(pp, PITCH_RC_ITCH_F_USAGE,
                               "Usage: %sonce (no arguments; the block "
                               "ends at %s/once)", zD, zD);
  }
  if( !isBlock && 2!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
  if( !(key = pitch_b_borrow(pp)) ) return PITCH_RC_OOM;
  pitch__tizer_where(pp->eval.tz, args->argv[0].tok.z, &zName, &line, &col);
  pitch_b_appendf(key, "<once>:%s:%llu:%llu", zName,
                  (unsigned long long)line, (unsigned long long)col);
  if( aBody ){
    if( pitch__tt_GroupSquiggly==aBody->tok.ttype ){
      pitch_b_appendf(key, ":%.*s", (int)aBody->tok.nInner,
                      (char const *)aBody->tok.zInner);
    }else{
      pitch_b_appendf(key, ":%.*s", (int)aBody->n, aBody->z);
    }
  }
  if( key->rc ){
    rc = pitch__err_setf(pp, key->rc, NULL);
  }else{
    rc = pitch__var_get(pp, pitch__frame_ABS, 0, (char const *)key->mem,
                       (pitch_strlen_t)key->used, NULL);
  }
  if( PITCH_RC_NOT_FOUND==rc ){
    /* Set first, so that the body counts as run even if it fails or
       reaches this once again. */
    rc = pitch__var_set(pp, pitch__frame_ABS, 0, (char const *)key->mem,
                       (pitch_strlen_t)key->used, "1", 1);
    pitch_b_return(pp, key);
    if( rc ) return rc;
    return isBlock
      ? pitch__dx_block_here(args, false)
      : pitch__cmd_eval_arg(pp, "<once>", aBody);
  }
  pitch_b_return(pp, key);
  if( rc ) return rc;
  pitch_err_reset(pp) /* an empty result */;
  return isBlock ? pitch__dx_block_here(args, true) : 0;
}

/** catch ?-up...|-down? body ?resultVar? ?codeVar? */
static int pitch__cmd_catch(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  int up = 0;
  bool down = false;
  unsigned const i = pitch__cmd_eval_flags(args, &up, &down);
  pitch_b val = pitch_b_empty;
  int rc, rc2 = 0;
  if( !i ) return pp->result.code;
  if( i>=args->argc || args->argc-i > 3 ) return PITCH_RC_ITCH_F_USAGE;
  rc = pitch__cmd_eval_in(pp, "<catch>", &args->argv[i], up, down);
  if( rc && !pitch__rc_is_script(rc) ){
    /* Library-level errors cannot be caught. */
    return rc;
  }
  pitch_b_swap(&val, &pp->result.b);
  pitch_err_reset(pp);
  if( i+1 < args->argc ){
    pitch__arg const * const a = &args->argv[i+1];
    rc2 = pitch__var_set(pp, pitch__frame_REL, 0, a->z, (pitch_strlen_t)a->n,
                        val.used ? (char const *)val.mem : "",
                        (pitch_strlen_t)val.used);
  }
  if( 0==rc2 && i+2 < args->argc ){
    pitch__arg const * const a = &args->argv[i+2];
    char const * zRc = pitch_rc_cstr(rc);
    char buf[24];
    if( zRc ){
      zRc += sizeof("PITCH_RC_")-1;
    }else{
      pitch_snprintf(buf, sizeof(buf), "#%d", rc);
      zRc = buf;
    }
    rc2 = pitch__var_set(pp, pitch__frame_REL, 0, a->z, (pitch_strlen_t)a->n,
                        zRc, -1);
  }
  pitch_b_clear(&val);
  return rc2 ? rc2 : pitch_result_set(pp, rc ? "1" : "0", 1);
}

/**
   break ?value?, continue, return ?value?

   Their state is their result code.
*/
static int pitch__cmd_brc(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  int const code = *(int const *)args->cmd->state;
  int rc;
  if( args->argc > 2 ) return PITCH_RC_ITCH_F_USAGE;
  rc = 2==args->argc
    ? pitch_result_set(pp, args->argv[1].z, (pitch_strlen_t)args->argv[1].n)
    : pitch_result_set(pp, NULL, 0);
  if( 0==rc ) pp->result.code = code;
  if( PITCH_RC_ITCH_RETURN!=code ) pp->eval.zBrc = args->argv[0].tok.z;
  return pp->result.code;
}

/** error message */
static int pitch__cmd_error(pitch__cmd_args const * args){
  return pitch__itch_errf(args->pp, "%s", args->argv[1].z);
}

/**
   if cond body ?elseif cond body ...? ?else if cond body ...?
      ?else body?

   The whole structure is validated before anything is evaluated.
*/
static int pitch__cmd_if(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  for( int pass = 0; pass < 2; ++pass ){
    bool const doEval = 1==pass;
    unsigned i = 1;
    for(;;){
      /* At a condition. */
      if( i>=args->argc ){
        pitch__itch_errpos(pp, &args->argv[i-1].tok);
        return pitch__itch_errf(pp, "Expecting a condition after '%s'.",
                               args->argv[i-1].z);
      }
      if( i+1>=args->argc ){
        pitch__itch_errpos(pp, &args->argv[i].tok);
        return pitch__itch_errf(pp, "Expecting a body after the "
                               "condition.");
      }
      if( doEval ){
        bool truth = false;
        int const rc = pitch__cmd_cond(pp, &args->argv[i], &truth);
        if( rc ) return rc;
        if( truth ) return pitch__cmd_eval_arg(pp, "<if>", &args->argv[i+1]);
      }
      i += 2;
      if( i==args->argc ) break;
      pitch__arg const * const w = &args->argv[i];
      if( pitch_arg_is(w, "elseif") ){
        ++i;
        continue;
      }else if( !pitch_arg_is(w, "else") ){
        pitch__itch_errpos(pp, &w->tok);
        return pitch__itch_errf(pp, "Expecting 'elseif' or 'else' but "
                               "got: %s", w->z);
      }
      if( i+1<args->argc && pitch_arg_is(&args->argv[i+1], "if") ){
        i += 2;
        continue;
      }
      if( i+1>=args->argc ){
        pitch__itch_errpos(pp, &w->tok);
        return pitch__itch_errf(pp, "Expecting a body after 'else'.");
      }
      if( i+2<args->argc ){
        pitch__itch_errpos(pp, &args->argv[i+2].tok);
        return pitch__itch_errf(pp, "Unexpected argument after the "
                               "'else' body: %s", args->argv[i+2].z);
      }
      if( doEval ) return pitch__cmd_eval_arg(pp, "<if>", &args->argv[i+1]);
      break;
    }
  }
  /* No branch was taken. */
  pitch_err_reset(pp);
  return 0;
}

int pitch_loop_rc(pitch * pp, int rc, bool * pStop){
  switch( rc ){
    case 0:
      return 0;
    case PITCH_RC_ITCH_CONTINUE:
      pitch_err_reset(pp);
      return 0;
    case PITCH_RC_ITCH_BREAK:
      pp->result.code = 0 /* keep its value */;
      *pStop = true;
      return 0;
    default:
      return rc;
  }
}

/**
   Parses an optional "-limit N" flag at argv[*pI] for while and for,
   advancing *pI past it. *pLimit is set to N, or 0 if there is no
   such flag. Returns 0 or an error code.
*/
static int pitch__loop_limit(pitch__cmd_args const * args, unsigned * pI,
                            int64_t * pLimit){
  pitch * const pp = args->pp;
  unsigned i = *pI;
  *pLimit = 0;
  if( i<args->argc && pitch_arg_isflag(&args->argv[i], "-limit") ){
    pitch__arg const * const v = i+1<args->argc ? &args->argv[i+1] : NULL;
    if( !v || 1!=pitch__parse_int((unsigned char const *)v->z, v->n,
                                 pLimit, 0, 0) || *pLimit<0 ){
      pitch__itch_errpos(pp, &args->argv[i].tok);
      return pitch__itch_errf(pp, "-limit requires an integer value of 0 "
                             "or higher.");
    }
    i += 2;
  }
  if( i<args->argc && pitch_arg_flaglike(&args->argv[i]) ){
    return pitch_arg_badflag(args, &args->argv[i]);
  }
  *pI = i;
  return 0;
}

/**
   Counts a run of a loop's body against limit (0 = none), failing if
   it would exceed the limit.
*/
static int pitch__loop_count(pitch * pp, int64_t limit, int64_t * pN){
  if( limit && ++*pN > limit ){
    return pitch__itch_errf(pp, "Loop limit of %lld reached.",
                           (long long)limit);
  }
  return 0;
}

/** while ?-limit N? cond body */
static int pitch__cmd_while(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  unsigned i = 1;
  int64_t limit = 0, n = 0;
  bool stop = false;
  int rc = pitch__loop_limit(args, &i, &limit);
  if( rc ) return rc;
  if( i+2 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const aCond = &args->argv[i];
  pitch__arg const * const aBody = &args->argv[i+1];
  while( !stop ){
    bool truth = false;
    rc = pitch__cmd_cond(pp, aCond, &truth);
    if( (rc = pitch_loop_rc(pp, rc, &stop)) ) return rc;
    if( stop ) return 0;
    if( !truth ) break;
    if( (rc = pitch__loop_count(pp, limit, &n)) ) return rc;
    rc = pitch__cmd_eval_arg(pp, "<while>", aBody);
    if( (rc = pitch_loop_rc(pp, rc, &stop)) ) return rc;
  }
  if( !stop ) pitch_err_reset(pp);
  return 0;
}

/** for ?-limit N? init cond post body */
static int pitch__cmd_for(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  unsigned i = 1;
  int64_t limit = 0, n = 0;
  bool stop = false;
  int rc = pitch__loop_limit(args, &i, &limit);
  if( rc ) return rc;
  if( i+4 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const aInit = &args->argv[i];
  pitch__arg const * const aCond = &args->argv[i+1];
  pitch__arg const * const aPost = &args->argv[i+2];
  pitch__arg const * const aBody = &args->argv[i+3];
  if( (rc = pitch__cmd_eval_arg(pp, "<for>", aInit)) ) return rc;
  while( !stop ){
    bool truth = false;
    rc = pitch__cmd_cond(pp, aCond, &truth);
    if( (rc = pitch_loop_rc(pp, rc, &stop)) ) return rc;
    if( stop ) return 0;
    if( !truth ) break;
    if( (rc = pitch__loop_count(pp, limit, &n)) ) return rc;
    rc = pitch__cmd_eval_arg(pp, "<for>", aBody);
    if( (rc = pitch_loop_rc(pp, rc, &stop)) ) return rc;
    if( stop ) return 0;
    rc = pitch__cmd_eval_arg(pp, "<for>", aPost);
    if( (rc = pitch_loop_rc(pp, rc, &stop)) ) return rc;
  }
  if( !stop ) pitch_err_reset(pp);
  return 0;
}

/** incr varName ?step? */
static int pitch__cmd_incr(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__arg const * const aName = &args->argv[1];
  int64_t step = 1, val = 0;
  pitch_b * b;
  char buf[24];
  int rc;
  if( args->argc<2 || args->argc>3 ) return PITCH_RC_ITCH_F_USAGE;
  if( 3==args->argc
      && 1!=pitch__parse_int((unsigned char const *)args->argv[2].z,
                            args->argv[2].n, &step, 0, 0) ){
    pitch__itch_errpos(pp, &args->argv[2].tok);
    return pitch__itch_errf(pp, "Invalid step value: %s", args->argv[2].z);
  }
  if( !(b = pitch_b_borrow(pp)) ) return PITCH_RC_OOM;
  rc = pitch__var_get(pp, pitch__frame_REL, 0, aName->z,
                     (pitch_strlen_t)aName->n, b);
  if( 0==rc ){
    if( 1!=pitch__parse_int(b->mem ? b->mem : (unsigned char const *)"",
                           b->used, &val, 0, 0) ){
      pitch__itch_errpos(pp, &aName->tok);
      rc = pitch__itch_errf(pp, "Expecting an integer in var %s but got: "
                           "%.*s", aName->z, (int)b->used,
                           b->mem ? (char const *)b->mem : "");
    }
  }else if( PITCH_RC_NOT_FOUND==rc ){
    rc = 0 /* A missing var counts as 0, as in Tcl. */;
  }
  pitch_b_return(pp, b);
  if( rc ) return rc;
  val = (int64_t)((uint64_t)val + (uint64_t)step);
  pitch_snprintf(buf, sizeof(buf), "%lld", (long long)val);
  rc = pitch__var_set(pp, pitch__frame_REL, 0, aName->z,
                     (pitch_strlen_t)aName->n, buf, -1);
  return rc ? rc : pitch_result_set(pp, buf, -1);
}


/**
   Looks up args->argv[1] in azSub, a NULL-terminated list of
   subcommand names, which must match exactly. On success, sets *pNdx
   to its index and returns 0. If there is no subcommand argument it
   returns PITCH_RC_ITCH_F_USAGE, and if it is not in azSub it reports
   that via pp's result and returns that error code.
*/
static int pitch__cmd_subcmd(pitch__cmd_args const * args,
                            char const * const * azSub, int * pNdx){
  pitch * const pp = args->pp;
  pitch__arg const * a;
  pitch_b b = pitch_b_empty;
  int rc;
  if( args->argc<2 ) return PITCH_RC_ITCH_F_USAGE;
  a = &args->argv[1];
  for( int i = 0; azSub[i]; ++i ){
    if( strlen(azSub[i])==a->n && 0==memcmp(azSub[i], a->z, a->n) ){
      *pNdx = i;
      return 0;
    }
  }
  for( int i = 0; azSub[i]; ++i ){
    pitch_b_appendf(&b, "%s%s", i ? ", " : "", azSub[i]);
  }
  pitch__itch_errpos(pp, &a->tok);
  rc = b.rc
    ? pitch__err_setf(pp, b.rc, NULL)
    : pitch__itch_errf(pp, "Unknown subcommand for %s: %s. Expecting "
                      "one of: %.*s", args->cmd->zName, a->z,
                      (int)b.used, (char const *)b.mem);
  pitch_b_clear(&b);
  return rc;
}

/** compare LHS RHS */
static int pitch__cmd_compare(pitch__cmd_args const * args){
  pitch__arg const * const aL = &args->argv[1];
  pitch__arg const * const aR = &args->argv[2];
  int64_t iL = 0, iR = 0;
  int c;
  if( 1==pitch__parse_int((unsigned char const *)aL->z, aL->n, &iL, 0, 0)
      && 1==pitch__parse_int((unsigned char const *)aR->z, aR->n,
                            &iR, 0, 0) ){
    c = iL<iR ? -1 : (iL>iR);
  }else{
    pitch_size_t const nMin = aL->n < aR->n ? aL->n : aR->n;
    c = memcmp(aL->z, aR->z, nMin);
    if( !c ) c = aL->n<aR->n ? -1 : (aL->n>aR->n);
  }
  return pitch_result_set(args->pp, c<0 ? "-1" : (c ? "1" : "0"), -1);
}

/** lambda subcommand ...args */
static int pitch__cmd_lambda(pitch__cmd_args const * args){
  static char const * const azSub[] = {"apply", "is", "name", "new",
                                       NULL};
  enum { eApply, eIs, eName, eNew };
  int e = 0;
  int const rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  switch( e ){
    case eApply:
      /* lambda apply LAMBDA ?arg...? */
      if( args->argc<3 ) return PITCH_RC_ITCH_F_USAGE;
      return pitch__lambda_call(args->pp, args->argc-2, args->argv+2);
    case eIs:
      /* lambda is VALUE */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      return pitch_result_set(
        args->pp, pitch__lambda_valid(args->argv[2].z, args->argv[2].n)
        ? "1" : "0", 1);
    case eName:
      /* lambda name LAMBDA */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      return pitch__lambda_name(args->pp, args->argv[2].z,
                               args->argv[2].n);
    case eNew: {
      /* lambda new ?NAME? PARAMS BODY
         lambda new -command|-block|-heredoc LAMBDA|NAME PARAMS BODY */
      pitch * const pp = args->pp;
      pitch__arg const * a = &args->argv[2];
      int mode = 0;
      unsigned n;
      if( args->argc<3 ) return PITCH_RC_ITCH_F_USAGE;
      if( pitch_arg_isflag(a, "-command") ) mode = pitch__lambda_cmd_COMMAND;
      else if( pitch_arg_isflag(a, "-block") ) mode = pitch__lambda_cmd_BLOCK;
      else if( pitch_arg_isflag(a, "-heredoc") ){
        mode = pitch__lambda_cmd_HEREDOC;
      }else if( pitch_arg_flaglike(a) ){
        return pitch_arg_badflag(args, a);
      }
      if( mode ) ++a;
      n = args->argc - (unsigned)(a - args->argv);
      if( !mode ){
        if( 2==n ) return pitch__lambda_new(pp, NULL, &a[0], &a[1]);
        if( 3==n ) return pitch__lambda_new(pp, &a[0], &a[1], &a[2]);
      }else if( 1==n ){
        return pitch__lambda_cmd_add(pp, mode, a->z, a->n);
      }else if( 3==n ){
        /* Build the lambda, then register a copy of it, since it is in
           pp's result. */
        pitch_b b = pitch_b_empty;
        int rc = pitch__lambda_new(pp, &a[0], &a[1], &a[2]);
        if( 0==rc ){
          char const * z = 0;
          pitch_size_t nz = 0;
          pitch_result_get(pp, &z, &nz);
          pitch_b_append(&b, z, nz);
          rc = b.rc
            ? pitch__err_setf(pp, b.rc, NULL)
            : pitch__lambda_cmd_add(pp, mode, (char const *)b.mem, b.used);
        }
        pitch_b_clear(&b);
        return rc;
      }
      return PITCH_RC_ITCH_F_USAGE;
    }
  }
  assert(!"unreachable");
  return PITCH_RC_ITCH_F_USAGE;
}

/**
   Appends "NAME:LINE:COL" for args's command name to out, or nothing
   if its position is unknown. Returns 0 or PITCH_RC_OOM.

   If lineCol is false then only a copy of the script name, if known,
   is appended to out, with no line/column info.
*/
static int pitch__cmd_srcpos(pitch__cmd_args const * args, pitch_b * out,
                             bool lineCol){
  pitch * const pp = args->pp;
  char const * zName = 0;
  pitch_size_t line = 0, col = 0;
  if( !pp->eval.tz
      || !pitch__tizer_where(pp->eval.tz,
                            (unsigned char const *)args->argv[0].tok.z,
                            &zName, &line, &col) ){
    return 0;
  }
  if( lineCol ){
    return pitch_b_appendf(out, "%s:%llu:%llu", zName,
                           (unsigned long long)line,
                           (unsigned long long)col);
  }
  return pitch_b_append(out, zName, -1);
}

/** info subcommand ...args */
static int pitch__cmd_info(pitch__cmd_args const * args){
  static char const * const azSub[] = {
    "command", "complete", "directive", "exists", "rc-string",
    "script", "srcpos", "stacktrace", NULL
  };
  enum { eCommand, eComplete, eDirective, eExists, eRcString,
         eScript, eSrcpos, eStacktrace };
  pitch * const pp = args->pp;
  int e = 0;
  int rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  switch( e ){
    case eCommand:{
      /* info command NAME */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const a = &args->argv[2];
      return pitch_result_set(pp, pitch__cmd_search(pp, a->z, a->n)
                              ? "1" : "0", 1);
    }
    case eDirective:{
      /* info directive NAME */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const a = &args->argv[2];
      return pitch_result_set(pp, (pitch__dx_search(pp, a->z, a->n)
                                   || pitch__cmd_search(pp, a->z, a->n))
                              ? "1" : "0", 1);
    }
    case eComplete:{
      /* info complete STRING */
      char buf[4];
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch_snprintf(buf, sizeof(buf), "%d",
                    pitch__itch_is_complete(args->argv[2].z,
                                           (pitch_strlen_t)args->argv[2].n));
      return pitch_result_set(pp, buf, -1);
    }
    case eExists:{
      /* info exists varName */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const a = &args->argv[2];
      rc = pitch__var_get(pp, pitch__frame_REL, 0, a->z,
                         (pitch_strlen_t)a->n, NULL);
      if( 0==rc || PITCH_RC_NOT_FOUND==rc ){
        return pitch_result_set(pp, 0==rc ? "1" : "0", 1);
      }
      return rc;
    }
    case eRcString:{
      /* info rc-string ?-long? INT */
      bool isLong = false;
      unsigned i = 2;
      int64_t v = 0;
      char const * z;
      if( i<args->argc && pitch_arg_isflag(&args->argv[i], "-long") ){
        isLong = true;
        ++i;
      }
      if( i<args->argc && pitch_arg_flaglike(&args->argv[i]) ){
        return pitch_arg_badflag(args, &args->argv[i]);
      }
      if( i+1!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const a = &args->argv[i];
      if( 1!=pitch__parse_int((unsigned char const *)a->z, a->n, &v, 0, 0) ){
        pitch__itch_errpos(pp, &a->tok);
        return pitch__itch_errf(pp, "Expecting an integer but got: %s",
                               a->z);
      }
      z = (v>=INT_MIN && v<=INT_MAX) ? pitch_rc_cstr((int)v) : NULL;
      if( !z ) z = "";
      else if( !isLong ) z += sizeof("PITCH_RC_")-1;
      return pitch_result_set(pp, z, -1);
    }
    case eScript:
      /* info script */
      if( 2!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch_b_reuse(&pp->result.b);
      rc = pitch__cmd_srcpos(args, &pp->result.b, false);
      return rc ? pitch__err_setf(pp, rc, NULL) : 0;
    case eSrcpos:
      /* info srcpos */
      if( 2!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch_b_reuse(&pp->result.b);
      rc = pitch__cmd_srcpos(args, &pp->result.b, true);
      return rc ? pitch__err_setf(pp, rc, NULL) : 0;
    case eStacktrace:{
      /* info stacktrace */
      if( 2!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch_b * const b = pitch_b_borrow(pp);
      if( b ){
        rc = pitch__itch_stacktrace(pp, b, true, NULL);
        if( 0==rc ){
          pitch_b_swap(b, &pp->result.b);
        }else if( !pp->result.code ){
          pitch__err_setf(pp, rc, NULL);
        }
        pitch_b_return(pp, b);
      }
      return pp->result.code;
    }
  }
  assert(!"unreachable");
  return PITCH_RC_ITCH_F_USAGE;
}

/**
   State shared by the list and object commands, most of whose
   subcommands take a CONTAINER value as their first argument.
*/
typedef struct {
  /** pitch__json_LIST or pitch__json_OBJECT. */
  int type;
  /** The subcommand name. */
  char const * zSub;
  /** CONTAINER. */
  pitch__arg const * aC;
  /** The container. */
  pitch_b b;
  /** Index of the first argument after the container. */
  unsigned i;
  /** Number of arguments from i. */
  unsigned nRest;
} PitchJsonCmd;

/** "a list" or "an object". */
#define pitch__json_aname(TYPE) \
  (pitch__json_LIST==(TYPE) ? "a list" : "an object")

/**
   If needC, takes the CONTAINER argument from args->argv[2], copying
   it into j->b. Sets j->i and j->nRest.
*/
static int pitch__cmd_json_args(pitch__cmd_args const * args,
                               PitchJsonCmd * j, bool needC){
  pitch * const pp = args->pp;
  unsigned i = 2;
  if( needC ){
    if( i>=args->argc ) return PITCH_RC_ITCH_F_USAGE;
    j->aC = &args->argv[i++];
    pitch_b_append(&j->b, j->aC->z, (pitch_strlen_t)j->aC->n);
    if( j->b.rc ) return pitch__err_setf(pp, j->b.rc, NULL);
  }
  j->i = i;
  j->nRest = args->argc - i;
  return 0;
}

/** Sets j->b to an empty container. */
static int pitch__cmd_json_empty(pitch * pp, PitchJsonCmd * j){
  pitch_b_reuse(&j->b);
  pitch_b_append(&j->b, pitch__json_LIST==j->type ? "[]" : "{}", 2);
  return j->b.rc ? pitch__err_setf(pp, j->b.rc, NULL) : 0;
}

/**
   Checks that j->b is a container of type j->type: if pIs is NULL
   it's an error if it's not, else *pIs is set to whether it is.
*/
static int pitch__cmd_json_check(pitch__cmd_args const * args,
                                PitchJsonCmd * j, bool * pIs){
  pitch * const pp = args->pp;
  int rc = 0;
  bool const is = pitch__json_is(pp, j->type, (char const *)j->b.mem,
                                j->b.used);
  if( (rc = pp->result.code) ) return rc;
  if( pIs ){
    *pIs = is;
  }else if( !is ){
    pitch__itch_errpos(pp, &j->aC->tok);
    rc = pitch__itch_errf(pp, "Value is not %s: %.*s",
                         pitch__json_aname(j->type), (int)j->b.used,
                         j->b.used ? (char const *)j->b.mem : "");
  }
  return rc;
}

/** Reports extra arguments to a list or object subcommand. */
static int pitch__cmd_json_extra(pitch__cmd_args const * args, unsigned i){
  pitch__itch_errpos(args->pp, &args->argv[i].tok);
  return pitch__itch_errf(args->pp, "Too many arguments to %s %s.",
                         args->cmd->zName, args->argv[1].z);
}

/**
   Finishes a list or object subcommand which produced a container in
   j->b: sets it as the result, unless rc is non-0. Frees j->b and
   returns rc or the first error.
*/
static int pitch__cmd_json_end(pitch__cmd_args const * args,
                              PitchJsonCmd * j, int rc){
  if( 0==rc ){
    rc = pitch_result_set(args->pp, j->b.used ? (char const *)j->b.mem : "",
                         (pitch_strlen_t)j->b.used);
  }
  pitch_b_clear(&j->b);
  return rc;
}

/**
   list|object set: the getter (one argument from j->i) or setter
   (key/value pairs) form, operating on j->b in place.
*/
static int pitch__cmd_json_set(pitch__cmd_args const * args,
                              PitchJsonCmd * j){
  pitch * const pp = args->pp;
  unsigned i = j->i;
  int rc = 0;
  if( !j->nRest ) return PITCH_RC_ITCH_F_USAGE;
  if( 1==j->nRest ){
    return pitch__json_get(pp, j->type, (char const *)j->b.mem, j->b.used,
                          args->argv[i].z, args->argv[i].n, &j->b);
  }else if( j->nRest % 2 ){
    return pitch__itch_errf(pp, "%s %s requires 1 argument or an even "
                           "number of arguments.", args->cmd->zName,
                           j->zSub);
  }
  for( ; 0==rc && i < args->argc; i += 2 ){
    pitch__itch_errpos(pp, &args->argv[i].tok);
    rc = pitch__json_set(pp, j->type, &j->b,
                        args->argv[i].z, args->argv[i].n,
                        args->argv[i+1].z, args->argv[i+1].n);
  }
  return rc;
}

/** State for pitch__cmd_json_each_f(). */
typedef struct {
  pitch * pp;
  /** The key (index) var, the value var, and the body. Either of the
      vars may be NULL. */
  pitch__arg const * aKey;
  pitch__arg const * aVal;
  pitch__arg const * aBody;
  /** Set when a break ends the loop. */
  bool stop;
  /** The body's script name: see pitch__cmd_eval_arg(). */
  char const * zName;
} PitchJsonEach;

/** pitch__json_each_f() impl for list|object each. */
static int pitch__cmd_json_each_f(void * state, char const * zKey,
                                  pitch_size_t nKey, char const * zVal,
                                  pitch_size_t nVal){
  PitchJsonEach * const e = state;
  pitch * const pp = e->pp;
  int rc;
  if( e->aKey ){
    pitch__itch_errpos(pp, &e->aKey->tok);
    rc = pitch__var_set(pp, pitch__frame_REL, 0, e->aKey->z,
                       (pitch_strlen_t)e->aKey->n, zKey,
                       (pitch_strlen_t)nKey);
    if( rc ) return rc;
  }
  if( e->aVal ){
    pitch__itch_errpos(pp, &e->aVal->tok);
    rc = pitch__var_set(pp, pitch__frame_REL, 0, e->aVal->z,
                       (pitch_strlen_t)e->aVal->n, zVal,
                       (pitch_strlen_t)nVal);
    if( rc ) return rc;
  }
  rc = pitch_loop_rc(pp, pitch__cmd_eval_arg(pp, e->zName, e->aBody),
                    &e->stop);
  return rc ? rc : (e->stop ? PITCH_RC_ITCH_BREAK : 0);
}

/**
   list each ... ?indexVar? valueVar body
   object each ... keyVar ?valueVar? body

   Frees j->b. The result is that of the last body eval or break.
*/
static int pitch__cmd_json_each(pitch__cmd_args const * args,
                                PitchJsonCmd * j){
  pitch * const pp = args->pp;
  PitchJsonEach e = {.pp = pp};
  unsigned i = j->i;
  int rc;
  if( j->nRest<2 ){
    rc = PITCH_RC_ITCH_F_USAGE;
    goto end;
  }else if( j->nRest>3 ){
    rc = pitch__cmd_json_extra(args, i+3);
    goto end;
  }
  if( 3==j->nRest ){
    e.aKey = &args->argv[i++];
    e.aVal = &args->argv[i++];
  }else if( pitch__json_LIST==j->type ){
    e.aVal = &args->argv[i++];
  }else{
    e.aKey = &args->argv[i++];
  }
  e.aBody = &args->argv[i];
  e.zName = pitch__json_LIST==j->type ? "<list each>" : "<object each>";
  pitch_err_reset(pp);
  rc = pitch__json_each(pp, j->type, (char const *)j->b.mem, j->b.used,
                       pitch__cmd_json_each_f, &e);
  if( PITCH_RC_ITCH_BREAK==rc && e.stop ){
    rc = 0 /* keep the break's value */;
  }else if( 0==rc ){
    pitch_err_reset(pp);
  }
end:
  pitch_b_clear(&j->b);
  return rc;
}

/** Sets an int result, frees j->b, and returns rc. */
static int pitch__cmd_json_int(pitch__cmd_args const * args,
                               PitchJsonCmd * j, int rc, int64_t v){
  if( 0==rc ){
    char buf[24];
    pitch_snprintf(buf, sizeof(buf), "%lld", (long long)v);
    rc = pitch_result_set(args->pp, buf, -1);
  }
  pitch_b_clear(&j->b);
  return rc;
}

/**
   list subcommand ...args

   See PitchJsonCmd and doc/itch.md.
*/
/**
   json canon VALUE
   json pretty VALUE ?INDENT?
   json valid VALUE
*/
static int pitch__cmd_json(pitch__cmd_args const * args){
  static char const * const azSub[] = {"canon", "pretty", "valid", NULL};
  enum { eCanon, ePretty, eValid };
  pitch * const pp = args->pp;
  pitch__arg const * a;
  pitch_b * b;
  int e = 0;
  int rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  if( args->argc<3 || args->argc>(ePretty==e ? 4u : 3u) ){
    return PITCH_RC_ITCH_F_USAGE;
  }
  a = &args->argv[2];
  pitch__itch_errpos(pp, &a->tok);
  if( eValid==e ){
    bool ok = false;
    rc = pitch_json_valid(pp, a->z, (pitch_strlen_t)a->n, &ok);
    return rc ? rc : pitch_result_set(pp, ok ? "1" : "0", 1);
  }
  if( !(b = pitch_b_borrow(pp)) ) return PITCH_RC_OOM;
  if( eCanon==e ){
    rc = pitch__json_canon(pp, a->z, a->n, b);
  }else{
    pitch__arg const * const aI = 4==args->argc ? &args->argv[3] : NULL;
    rc = pitch__json_pretty(pp, a->z, a->n, aI ? aI->z : "    ",
                           aI ? aI->n : 4, b);
  }
  if( 0==rc ){
    rc = pitch_result_set(pp, (char const *)b->mem, (pitch_strlen_t)b->used);
  }
  pitch_b_return(pp, b);
  return rc;
}

/**
   Parses a as a non-negative integer index into *p and returns true.
   If bEnd, "end" is also accepted, as -1. Returns false if a is
   anything else.
*/
static bool pitch__cmd_ndxarg(pitch__arg const * a, bool bEnd, int64_t * p){
  if( bEnd && pitch_arg_is(a, "end") ){
    *p = -1;
    return true;
  }
  return 1==pitch__parse_int((unsigned char const *)a->z, a->n, p, 0, 0)
    && *p>=0;
}

/** Reports an invalid "CMD slice" index a. */
static int pitch__cmd_slice_err(pitch__cmd_args const * args,
                                pitch__arg const * a){
  pitch__itch_errpos(args->pp, &a->tok);
  return pitch__itch_errf(args->pp, "%s slice requires non-negative "
                          "integer arguments.", args->cmd->zName);
}

/** State for pitch__cmd_list_assign_f(). */
typedef struct {
  pitch * pp;
  /** The varName arguments. */
  pitch__arg const * aVar;
  /** Number of entries in aVar. */
  unsigned nVar;
  /** Index of the next var to set. */
  unsigned iVar;
} PitchListAssign;

/**
   pitch__json_each_f() impl for list assign: sets the next var to
   [zVal,zVal+nVal). Returns PITCH_RC_ITCH_BREAK once all vars are
   set.
*/
static int pitch__cmd_list_assign_f(void * state, char const * zKey,
                                    pitch_size_t nKey, char const * zVal,
                                    pitch_size_t nVal){
  PitchListAssign * const a = state;
  pitch__arg const * const v = &a->aVar[a->iVar++];
  int rc;
  (void)zKey; (void)nKey;
  pitch__itch_errpos(a->pp, &v->tok);
  rc = pitch__var_set(a->pp, pitch__frame_REL, 0, v->z,
                     (pitch_strlen_t)v->n, zVal, (pitch_strlen_t)nVal);
  return rc ? rc : (a->iVar==a->nVar ? PITCH_RC_ITCH_BREAK : 0);
}

/**
   Implements "list words STRING": sets j->b to a list of the words of
   STRING (arg), split as for command arguments, but without
   interpolation, with newlines and ';' acting as spaces, and with
   '#' comments as in scripts. Values are typed as for "list new".
*/
static int pitch__cmd_list_words(pitch * pp, PitchJsonCmd * j,
                                pitch__arg const * arg){
  /* Tokenize a {...} argument in place, so that error positions can
     be reported relative to the enclosing script. */
  bool const inPlace = pitch__tt_GroupSquiggly==arg->tok.ttype;
  unsigned char const * const z = inPlace
    ? arg->tok.zInner : (unsigned char const *)arg->z;
  pitch_size_t const n = inPlace ? arg->tok.nInner : arg->n;
  pitch__tizer tz;
  pitch_b * const w = pitch_b_borrow(pp);
  int rc;
  if( !w ) return pp->result.code;
  rc = pitch__cmd_json_empty(pp, j);
  pitch_error_reset(&pp->eval.tzErr);
  pitch__tizer_init(&tz, &pp->eval.tzErr, z, (pitch_strlen_t)n);
  if( pp->eval.tz && pitch__tizer_contains(pp->eval.tz, tz.zBegin)
      && pitch__tizer_contains(pp->eval.tz, tz.zEnd) ){
    tz.parent = pp->eval.tz;
  }else{
    tz.name = "list words";
  }
  while( 0==rc ){
    pitch__token const * const tok = &tz.token;
    if( (rc = pitch__tizer_next(&tz, 0)) ){
      if( pp->eval.tzErr.code ) rc = pitch__itch_uplift_tzerr(pp);
      break;
    }else if( pitch__tt_EOF==tok->ttype ){
      break;
    }else if( pitch__tt_EOL==tok->ttype || pitch__tt_EOC==tok->ttype ){
      continue;
    }
    /* Strings are unescaped and {groups} taken verbatim, both without
       their delimiters. [...] and (...) are kept whole, as is any
       $var: nothing is interpolated. */
    rc = pitch__token_content(tok, w,
                              (pitch__tt_GroupBrace==tok->ttype
                               || pitch__tt_GroupParen==tok->ttype)
                              ? pitch__token_content_WHOLE : 0);
    if( 0==rc ){
      rc = pitch__json_append(pp, &j->b, (char const *)w->mem, w->used);
    }else{
      rc = pitch__err_setf(pp, rc, NULL);
    }
  }
  pitch_b_return(pp, w);
  return rc;
}

/**
   list subcommand ...args

   See PitchJsonCmd and doc/itch.md.
*/
static int pitch__cmd_list(pitch__cmd_args const * args){
  static char const * const azSub[] = {
    "append", "assign", "each", "has", "indexof", "is", "join", "length",
    "new", "set", "slice", "words", NULL
  };
  enum { eAppend, eAssign, eEach, eHas, eIndexOf, eIs, eJoin, eLength,
         eNew, eSet, eSlice, eWords };
  pitch * const pp = args->pp;
  PitchJsonCmd j = {.type = pitch__json_LIST, .b = pitch_b_empty};
  unsigned i;
  int e = 0;
  int rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  j.zSub = azSub[e];
  if( (rc = pitch__cmd_json_args(args, &j, eNew!=e && eWords!=e)) ){
    goto end;
  }
  i = j.i;
  if( eWords==e ){
    /* words STRING */
    if( 1!=j.nRest ){
      rc = j.nRest ? pitch__cmd_json_extra(args, i+1)
        : PITCH_RC_ITCH_F_USAGE;
    }else{
      rc = pitch__cmd_list_words(pp, &j, &args->argv[i]);
    }
    goto end;
  }else if( eNew==e ){
    if( 0==(rc = pitch__cmd_json_empty(pp, &j)) ) goto do_append;
    goto end;
  }
  {
    bool is = false;
    rc = pitch__cmd_json_check(args, &j, eIs==e ? &is : NULL);
    if( rc ) goto end;
    if( eIs==e ){
      rc = j.nRest ? pitch__cmd_json_extra(args, i) : 0;
      return pitch__cmd_json_int(args, &j, rc, is);
    }
  }

  switch( e ){
    case eAppend:
      /* append LIST value... */
      if( !j.nRest ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }
    do_append:
      for( ; 0==rc && i < args->argc; ++i ){
        rc = pitch__json_append(pp, &j.b, args->argv[i].z,
                               args->argv[i].n);
      }
      break;

    case eAssign:{
      /* assign LIST varName... */
      PitchListAssign a = {.pp = pp, .aVar = &args->argv[i],
                           .nVar = j.nRest};
      if( !j.nRest ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }
      rc = pitch__json_each(pp, j.type, (char const *)j.b.mem, j.b.used,
                           pitch__cmd_list_assign_f, &a);
      /* Vars past the end of the list get empty values. */
      while( 0==rc && a.iVar < a.nVar ){
        rc = pitch__cmd_list_assign_f(&a, NULL, 0, "", 0);
      }
      if( PITCH_RC_ITCH_BREAK==rc && a.iVar==a.nVar ) rc = 0;
      if( 0==rc ){
        rc = pitch__json_slice(pp, (char const *)j.b.mem, j.b.used,
                              (int64_t)a.nVar, -1, &j.b);
      }
      break;
    }

    case eEach:
      /* each LIST ?indexVar? valueVar body */
      return pitch__cmd_json_each(args, &j);

    case eHas:
    case eIndexOf:{
      /* has|indexof LIST value */
      int64_t ndx = -1;
      if( !j.nRest ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }else if( j.nRest>1 ){
        rc = pitch__cmd_json_extra(args, i+1);
        break;
      }
      rc = pitch__json_indexof(pp, (char const *)j.b.mem, j.b.used,
                              args->argv[i].z, args->argv[i].n, &ndx);
      return pitch__cmd_json_int(args, &j, rc, eHas==e ? ndx>=0 : ndx);
    }

    case eJoin:
      /* join LIST ?SEP? */
      if( j.nRest>1 ){
        rc = pitch__cmd_json_extra(args, i+1);
        break;
      }
      rc = pitch__json_join(pp, (char const *)j.b.mem, j.b.used,
                           j.nRest ? args->argv[i].z : " ",
                           j.nRest ? args->argv[i].n : 1, &j.b);
      break;

    case eLength:{
      /* length LIST */
      int64_t n = 0;
      if( j.nRest ){
        rc = pitch__cmd_json_extra(args, i);
        break;
      }
      rc = pitch__json_length(pp, j.type, (char const *)j.b.mem, j.b.used,
                             &n);
      return pitch__cmd_json_int(args, &j, rc, n);
    }

    case eSet:
      /* set LIST index            (getter)
         set LIST index value...   (setter) */
      rc = pitch__cmd_json_set(args, &j);
      break;

    case eSlice:{
      /* slice LIST from ?to|end? */
      int64_t iFrom = 0, iTo = -1;
      pitch__arg const * a;
      if( !j.nRest || j.nRest>2 ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }
      a = &args->argv[i];
      if( !pitch__cmd_ndxarg(a, false, &iFrom)
          || (2==j.nRest && !pitch__cmd_ndxarg(a = &args->argv[i+1],
                                              true, &iTo)) ){
        rc = pitch__cmd_slice_err(args, a);
        break;
      }
      rc = pitch__json_slice(pp, (char const *)j.b.mem, j.b.used,
                            iFrom, iTo, &j.b);
      break;
    }
  }

end:
  return pitch__cmd_json_end(args, &j, rc);
}

/**
   object subcommand ...args

   See PitchJsonCmd and doc/itch.md.
*/
static int pitch__cmd_object(pitch__cmd_args const * args){
  static char const * const azSub[] = {
    "each", "has", "is", "keys", "length", "new", "set", "unset", NULL
  };
  enum { eEach, eHas, eIs, eKeys, eLength, eNew, eSet, eUnset };
  pitch * const pp = args->pp;
  PitchJsonCmd j = {.type = pitch__json_OBJECT, .b = pitch_b_empty};
  unsigned i;
  int e = 0;
  int rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  j.zSub = azSub[e];
  if( (rc = pitch__cmd_json_args(args, &j, eNew!=e)) ) goto end;
  i = j.i;
  if( eNew==e ){
    /* new ?{OBJECT_LITERAL}|key1 val1...keyN valN? */
    if( 1==j.nRest ){
      j.aC = &args->argv[i];
      if( !pitch__json_is(pp, j.type, j.aC->z, j.aC->n) ){
        if( 0==(rc = pp->result.code) ){
          pitch__itch_errpos(pp, &j.aC->tok);
          rc = pitch__itch_errf(pp, "Value is not an object: %s",
                               j.aC->z);
        }
      }else{
        rc = pitch__json_canon(pp, j.aC->z, j.aC->n, &j.b);
      }
    }else if( j.nRest % 2 ){
      rc = PITCH_RC_ITCH_F_USAGE;
    }else if( 0==(rc = pitch__cmd_json_empty(pp, &j)) && j.nRest ){
      j.zSub = "set" /* for pitch__cmd_json_set() error messages */;
      rc = pitch__cmd_json_set(args, &j);
    }
    goto end;
  }
  {
    bool is = false;
    rc = pitch__cmd_json_check(args, &j, eIs==e ? &is : NULL);
    if( rc ) goto end;
    if( eIs==e ){
      rc = j.nRest ? pitch__cmd_json_extra(args, i) : 0;
      return pitch__cmd_json_int(args, &j, rc, is);
    }
  }

  switch( e ){
    case eEach:
      /* each OBJECT keyVar ?valueVar? body */
      return pitch__cmd_json_each(args, &j);

    case eHas:{
      /* has OBJECT key */
      bool has = false;
      if( !j.nRest ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }else if( j.nRest>1 ){
        rc = pitch__cmd_json_extra(args, i+1);
        break;
      }
      rc = pitch__json_has(pp, j.type, (char const *)j.b.mem, j.b.used,
                          args->argv[i].z, args->argv[i].n, &has);
      return pitch__cmd_json_int(args, &j, rc, has);
    }

    case eKeys:
      /* keys OBJECT */
      if( j.nRest ){
        rc = pitch__cmd_json_extra(args, i);
        break;
      }
      rc = pitch__json_keys(pp, (char const *)j.b.mem, j.b.used, &j.b);
      break;

    case eLength:{
      /* length OBJECT */
      int64_t n = 0;
      if( j.nRest ){
        rc = pitch__cmd_json_extra(args, i);
        break;
      }
      rc = pitch__json_length(pp, j.type, (char const *)j.b.mem, j.b.used,
                             &n);
      return pitch__cmd_json_int(args, &j, rc, n);
    }

    case eSet:
      /* set OBJECT key            (getter)
         set OBJECT key value...   (setter) */
      rc = pitch__cmd_json_set(args, &j);
      break;

    case eUnset:
      /* unset OBJECT key... */
      if( !j.nRest ){
        rc = PITCH_RC_ITCH_F_USAGE;
        break;
      }
      for( ; 0==rc && i < args->argc; ++i ){
        pitch__itch_errpos(pp, &args->argv[i].tok);
        rc = pitch__json_unset(pp, j.type, &j.b, args->argv[i].z,
                              args->argv[i].n);
      }
      break;
  }

end:
  return pitch__cmd_json_end(args, &j, rc);
}

/**
   string subcommand ...args

   Indexes and lengths count UTF-8 characters, as counted by
   pitch__utf8_offset(), except for "length -bytes".
*/
static int pitch__cmd_string(pitch__cmd_args const * args){
  static char const * const azSub[] = {
    "indexof", "length", "lower", "replace", "slice", "split", "trim",
    "upper", NULL
  };
  enum { eIndexOf, eLength, eLower, eReplace, eSlice, eSplit, eTrim,
         eUpper };
  pitch * const pp = args->pp;
  int e = 0;
  int const rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  switch( e ){
    case eIndexOf:{
      /* indexof STRING NEEDLE ?startOffset? */
      if( args->argc<4 || args->argc>5 ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const aH = &args->argv[2];
      pitch__arg const * const aN = &args->argv[3];
      unsigned char const * const zH = (unsigned char const *)aH->z;
      int64_t iStart = 0, ndx = -1;
      pitch_size_t i;
      if( 5==args->argc
          && !pitch__cmd_ndxarg(&args->argv[4], false, &iStart) ){
        pitch__itch_errpos(pp, &args->argv[4].tok);
        return pitch__itch_errf(pp, "string indexof requires a "
                                "non-negative integer offset.");
      }
      i = pitch__utf8_offset(zH, aH->n, (pitch_size_t)iStart);
      if( i<aH->n
          || (int64_t)pitch__utf8_count(zH, aH->n)>=iStart ){
        for( int64_t c = iStart; ; ++c ){
          if( aN->n <= aH->n - i && 0==memcmp(zH + i, aN->z, aN->n) ){
            ndx = c;
            break;
          }
          if( i>=aH->n ) break;
          i += pitch__utf8_offset(zH + i, aH->n - i, 1);
        }
      }
      return pitch_result_setf(pp, "%lld", (long long)ndx);
    }

    case eLength:{
      /* length ?-bytes|-chars? STRING */
      int bBytes = -1;
      unsigned i = 2;
      pitch__arg const * a;
      for( ; i < args->argc; ++i ){
        bool b;
        a = &args->argv[i];
        if( pitch_arg_isflag(a, "-bytes") ) b = true;
        else if( pitch_arg_isflag(a, "-chars") ) b = false;
        else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
        else break;
        if( bBytes>=0 ) return PITCH_RC_ITCH_F_USAGE;
        bBytes = b;
      }
      if( i+1 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
      a = &args->argv[i];
      return pitch_result_setf(
        pp, "%lld", (long long)(1==bBytes
                                ? a->n
                                : pitch__utf8_count(
                                  (unsigned char const *)a->z, a->n)));
    }

    case eLower:
    case eUpper:{
      /* lower|upper STRING: ASCII only, as SQLite's lower()/upper(). */
      if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const a = &args->argv[2];
      unsigned char const lo = eLower==e ? 'A' : 'a';
      pitch_b b = pitch_b_empty;
      int rc2 = pitch_b_append(&b, a->z, (pitch_strlen_t)a->n);
      if( 0==rc2 ){
        for( pitch_size_t i = 0; i < b.used; ++i ){
          if( b.mem[i]>=lo && b.mem[i]<=lo+25 ) b.mem[i] ^= 0x20;
        }
        rc2 = pitch_result_set(pp, b.used ? (char const *)b.mem : "",
                               (pitch_strlen_t)b.used);
      }
      pitch_b_clear(&b);
      return rc2;
    }

    case eReplace:{
      /* replace STRING FIND WITH */
      if( 5!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const aS = &args->argv[2];
      pitch__arg const * const aF = &args->argv[3];
      pitch__arg const * const aW = &args->argv[4];
      pitch_b b = pitch_b_empty;
      pitch_size_t i = 0, iRun = 0;
      int rc2 = 0;
      if( 0==aF->n ){
        return pitch_result_set(pp, aS->z, (pitch_strlen_t)aS->n);
      }
      /* A byte-wise search is safe for UTF-8: a well-formed FIND
         cannot match starting inside a character. */
      while( 0==rc2 && aF->n <= aS->n - i ){
        if( 0==memcmp(aS->z + i, aF->z, aF->n) ){
          rc2 = pitch_b_append(&b, aS->z + iRun, (pitch_strlen_t)(i - iRun));
          if( 0==rc2 ) rc2 = pitch_b_append(&b, aW->z, (pitch_strlen_t)aW->n);
          i += aF->n;
          iRun = i;
        }else{
          ++i;
        }
      }
      if( 0==rc2 ){
        rc2 = pitch_b_append(&b, aS->z + iRun,
                             (pitch_strlen_t)(aS->n - iRun));
      }
      if( 0==rc2 ){
        rc2 = pitch_result_set(pp, b.used ? (char const *)b.mem : "",
                               (pitch_strlen_t)b.used);
      }
      pitch_b_clear(&b);
      return rc2;
    }

    case eSlice:{
      /* slice STRING from ?to|end? */
      if( args->argc<4 || args->argc>5 ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const aS = &args->argv[2];
      unsigned char const * const z = (unsigned char const *)aS->z;
      pitch_size_t iFrom, iTo;
      int64_t from = 0, to = -1;
      if( !pitch__cmd_ndxarg(&args->argv[3], false, &from) ){
        return pitch__cmd_slice_err(args, &args->argv[3]);
      }
      if( 5==args->argc && !pitch__cmd_ndxarg(&args->argv[4], true, &to) ){
        return pitch__cmd_slice_err(args, &args->argv[4]);
      }
      iFrom = pitch__utf8_offset(z, aS->n, (pitch_size_t)from);
      iTo = to<0 ? aS->n : pitch__utf8_offset(z, aS->n, (pitch_size_t)to);
      return pitch_result_set(pp, (char const *)z + iFrom,
                              iTo>iFrom ? (pitch_strlen_t)(iTo - iFrom) : 0);
    }

    case eSplit:{
      /* split STRING SEP. Entries are always JSON strings, so that
         joining them with SEP gives back STRING. */
      if( 4!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      pitch__arg const * const aS = &args->argv[2];
      pitch__arg const * const aSep = &args->argv[3];
      unsigned char const * const z = (unsigned char const *)aS->z;
      pitch_b b = pitch_b_empty;
      pitch_size_t i = 0, iRun = 0;
      int rc2;
      pitch_b_append(&b, "[", 1);
      if( !aS->n ){
        /* No entries. */
      }else if( !aSep->n ){
        /* One entry per character. */
        while( i < aS->n ){
          pitch_size_t const nC = pitch__utf8_offset(z + i, aS->n - i, 1);
          if( i ) pitch_b_append(&b, ",", 1);
          pitch_b_appendf(&b, "%.*J", (int)nC, aS->z + i);
          i += nC;
        }
      }else{
        /* Byte-wise, as for replace. */
        while( aSep->n <= aS->n - i ){
          if( 0==memcmp(aS->z + i, aSep->z, aSep->n) ){
            pitch_b_appendf(&b, "%.*J", (int)(i - iRun), aS->z + iRun);
            pitch_b_append(&b, ",", 1);
            i += aSep->n;
            iRun = i;
          }else{
            ++i;
          }
        }
        pitch_b_appendf(&b, "%.*J", (int)(aS->n - iRun), aS->z + iRun);
      }
      pitch_b_append(&b, "]", 1);
      rc2 = b.rc
        ? pitch__err_setf(pp, b.rc, NULL)
        : pitch_result_set(pp, (char const *)b.mem, (pitch_strlen_t)b.used);
      pitch_b_clear(&b);
      return rc2;
    }

    case eTrim:{
      /* trim ?-left? ?-right? STRING */
      bool left = false, right = false;
      unsigned i = 2;
      for( ; i < args->argc; ++i ){
        pitch__arg const * const a = &args->argv[i];
        if( pitch_arg_isflag(a, "-left") ) left = true;
        else if( pitch_arg_isflag(a, "-right") ) right = true;
        else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
        else break;
      }
      if( i+1 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
      if( !left && !right ) left = right = true;
      pitch__arg const * const a = &args->argv[i];
      unsigned char const * z = (unsigned char const *)a->z;
      unsigned char const * zEnd = z + a->n;
      if( left ) pitch__skip_snl(&z, zEnd);
      if( right ) pitch__skip_snl_trailing(z, &zEnd);
      return pitch_result_set(pp, (char const *)z,
                              (pitch_strlen_t)(zEnd - z));
    }
  }
  assert(!"unreachable");
  return PITCH_RC_ITCH_F_USAGE;
}

/**
   Implements (file size): sets pp's result to the size, in bytes, of
   the file zName. It is an error if zName is not a regular file or
   is not readable.
*/
static int pitch__file_size(pitch * pp, char const * zName){
  struct stat st;
  /* stat() does not need read access to the file, but (file exists)
     does, so require it here, too. */
  if( stat(zName, &st) || !pitch__file_is_readable(zName) ){
    /* Not pitch_errno_rc(): (catch) does not catch library-level
       codes. */
    return pitch__itch_errf(pp, "Cannot get size of file %s: %s",
                            zName, strerror(errno));
  }
  if( !S_ISREG(st.st_mode) ){
    return pitch__itch_errf(pp, "Not a regular file: %s", zName);
  }
  return pitch_result_setf(pp, "%lld", (long long)st.st_size);
}

/**
   file exists NAME

   Results in 1 if NAME exists and is readable, else 0. It does not
   distinguish directories from files.

   file size NAME

   Results in the size of NAME, in bytes. See pitch__file_size().
*/
static int pitch__cmd_file(pitch__cmd_args const * args){
  static char const * const azSub[] = {"exists", "size", NULL};
  enum { eExists, eSize };
  int e = 0;
  int const rc = pitch__cmd_subcmd(args, azSub, &e);
  if( rc ) return rc;
  int const rcU = pitch__cmd_unsafe_check(args, 0);
  if( rcU ) return rcU;
  if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
  switch( e ){
    case eExists:
      return pitch_result_set(args->pp,
                              pitch__file_is_readable(args->argv[2].z)
                              ? "1" : "0", 1);
    case eSize:
      return pitch__file_size(args->pp, args->argv[2].z);
  }
  assert(!"unreachable");
  return PITCH_RC_ITCH_F_USAGE;
}

/**
   stderr ?arg...?

   Flushes the output, then writes "NAME:LINE:COL: " (if the position
   is known), the args separated by single spaces, and a newline to
   stderr. A debugging aid: stderr is not configurable.
*/
static int pitch__cmd_stderr(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch_b b = pitch_b_empty;
  int rc = pitch__cmd_srcpos(args, &b, true);
  if( 0==rc && b.used && args->argc>1 ) rc = pitch_b_append(&b, ": ", 2);
  for( unsigned i = 1; 0==rc && i < args->argc; ++i ){
    if( i>1 ) rc = pitch_b_append(&b, " ", 1);
    if( 0==rc ) rc = pitch_b_append(&b, args->argv[i].z, args->argv[i].n);
  }
  if( 0==rc ) rc = pitch_b_append(&b, "\n", 1);
  if( 0==rc ){
    rc = pitch_outputer_flush(&pp->out);
    if( rc ) rc = pitch__err_setf(pp, rc, "Flushing output failed.");
  }else{
    rc = pitch__err_setf(pp, rc, NULL);
  }
  if( 0==rc ){
    fwrite(b.mem, 1, b.used, stderr);
    fflush(stderr);
  }
  pitch_b_clear(&b);
  return rc;
}

/** subst ?-noescape? ?-novar? ?-nocall? arg */
static int pitch__cmd_subst(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch_flag32_t flags = pitch__interp_F_ALL;
  unsigned i = 1;
  pitch_b b = pitch_b_empty;
  int rc;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-noescape") ) flags &= ~pitch__interp_F_ESCAPE;
    else if( pitch_arg_isflag(a, "-novar") ) flags &= ~pitch__interp_F_VAR;
    else if( pitch_arg_isflag(a, "-nocall") ) flags &= ~pitch__interp_F_CALL;
    else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    else break;
  }
  if( i+1 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const a = &args->argv[i];
  if( pitch__tt_GroupSquiggly==a->tok.ttype ){
    /* Interpolate the source bytes so that error positions are
       relative to the enclosing script. */
    rc = pitch__interp(pp, a->tok.zInner, a->tok.zInner + a->tok.nInner,
                      &b, flags);
  }else{
    rc = pitch__interp(pp, (unsigned char const *)a->z,
                      (unsigned char const *)a->z + a->n, &b, flags);
  }
  if( 0==rc ){
    rc = pitch_result_set(pp, b.used ? (char const *)b.mem : "",
                         (pitch_strlen_t)b.used);
  }
  pitch_b_clear(&b);
  return rc;
}

/** True if tok is the bare (uninterpolated) word string literal STR. */
#define pitch__tok_isword(TOK,STR)                                 \
  (pitch__tt_Word==(TOK)->ttype && !(TOK)->needsInterp             \
   && sizeof(STR)-1==(TOK)->n && 0==memcmp((TOK)->z, STR, sizeof(STR)-1))

/** Match modes for switch. */
enum { SwitchExact, SwitchGlob, SwitchLike };

/**
   Fetches the next token of switch body tz, skipping newlines. Returns
   0 or an error code, with tokenization errors moved into pp's
   result.
*/
static int pitch__switch_next(pitch * pp, pitch__tizer * tz){
  int const rc = pitch__tizer_next(tz, pitch__tizer_next_SKIP_NL);
  if( rc ) return pp->eval.tzErr.code ? pitch__itch_uplift_tzerr(pp) : rc;
  if( pitch__tt_EOL==tz->token.ttype || pitch__tt_EOC==tz->token.ttype ){
    pitch__itch_errpos(pp, &tz->token);
    return pitch__itch_errf(pp, "Unexpected command separator in "
                           "switch body.");
  }
  return 0;
}

/**
   Checks the shape of switch body tz: pattern/body pairs, the last
   body not "-", and a bare "default" pattern only at the end. Rewinds
   tz afterwards.
*/
static int pitch__switch_check(pitch * pp, pitch__tizer * tz){
  int rc;
  bool fallThrough = false;
  pitch__token tBody = pitch__token_empty_m;
  while( 0==(rc = pitch__switch_next(pp, tz)) && pitch__tt_EOF!=tz->token.ttype ){
    pitch__token const tPat = tz->token;
    if( (rc = pitch__switch_next(pp, tz)) ) return rc;
    if( pitch__tt_EOF==tz->token.ttype ){
      pitch__itch_errpos(pp, &tPat);
      return pitch__itch_errf(pp, "Missing body for switch pattern.");
    }
    tBody = tz->token;
    fallThrough = pitch__tok_isword(&tBody, "-");
    if( pitch__tok_isword(&tPat, "default") ){
      pitch__tizer tzPeek = *tz;
      if( (rc = pitch__switch_next(pp, &tzPeek)) ) return rc;
      if( pitch__tt_EOF!=tzPeek.token.ttype ){
        pitch__itch_errpos(pp, &tPat);
        return pitch__itch_errf(pp, "A switch's default must be its "
                               "last pattern.");
      }
    }
  }
  if( 0==rc && fallThrough ){
    pitch__itch_errpos(pp, &tBody);
    return pitch__itch_errf(pp, "The last switch body may not be '-'.");
  }
  pitch__tizer_rewind(tz);
  return rc;
}

/** switch ?-exact|-glob|-like? ?--? value {pattern body ...} */
static int pitch__cmd_switch(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  int mode = -1;
  unsigned i = 1;
  pitch__tizer tz;
  pitch_b bPat = pitch_b_empty;
  int rc;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    int m;
    if( pitch_arg_isflag(a, "--") ){ ++i; break; }
    else if( pitch_arg_isflag(a, "-exact") ) m = SwitchExact;
    else if( pitch_arg_isflag(a, "-glob") ) m = SwitchGlob;
    else if( pitch_arg_isflag(a, "-like") ) m = SwitchLike;
    else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    else break;
    if( mode>=0 ) return PITCH_RC_ITCH_F_USAGE;
    mode = m;
  }
  if( i+2 != args->argc ) return PITCH_RC_ITCH_F_USAGE;
  if( mode<0 ) mode = SwitchExact;
  pitch__arg const * const aVal = &args->argv[i];
  pitch__arg const * const aBody = &args->argv[i+1];
  if( pitch__tt_GroupSquiggly!=aBody->tok.ttype ){
    pitch__itch_errpos(pp, &aBody->tok);
    return pitch__itch_errf(pp, "The switch body must be a {...} group.");
  }
  assert( pp->eval.tz );
  pitch__tizer_init_sub(pp->eval.tz, &aBody->tok, &tz);
  if( (rc = pitch__switch_check(pp, &tz)) ) return rc;
  while( 0==(rc = pitch__switch_next(pp, &tz)) && pitch__tt_EOF!=tz.token.ttype ){
    pitch__token const tPat = tz.token;
    bool match;
    if( (rc = pitch__switch_next(pp, &tz)) ) break;
    if( pitch__tok_isword(&tPat, "default") ){
      match = true;
    }else{
      char const * zPat;
      pitch_b_reuse(&bPat);
      if( (rc = pitch__interp_token(pp, &tPat, true, &bPat)) ) break;
      zPat = bPat.used ? (char const *)bPat.mem : "";
      switch( mode ){
        case SwitchGlob: match = 0==sqlite3_strglob(zPat, aVal->z); break;
        case SwitchLike: match = 0==sqlite3_strlike(zPat, aVal->z, 0); break;
        default:
          match = bPat.used==aVal->n && 0==memcmp(zPat, aVal->z, aVal->n);
          break;
      }
    }
    if( !match ) continue;
    while( pitch__tok_isword(&tz.token, "-") ){
      /* Fall through to the next body which is not "-". */
      if( (rc = pitch__switch_next(pp, &tz))
          || (rc = pitch__switch_next(pp, &tz)) ) break;
    }
    if( 0==rc ){
      if( pitch__tt_GroupSquiggly==tz.token.ttype ){
        /* Evaluate the source bytes, for accurate error positions. */
        rc = pitch__eval(pp, NULL, (char const *)tz.token.zInner,
                        (pitch_strlen_t)tz.token.nInner);
      }else{
        /* Any other word is interpolated and its value evaluated. */
        pitch_b_reuse(&bPat);
        rc = pitch__interp_token(pp, &tz.token, true, &bPat);
        if( 0==rc ){
          rc = pitch__eval(pp, "<switch>",
                          bPat.used ? (char const *)bPat.mem : "",
                          (pitch_strlen_t)bPat.used);
        }
      }
    }
    pitch_b_clear(&bPat);
    return rc;
  }
  pitch_b_clear(&bPat);
  /* No match. Pattern interpolation may have left a result. */
  return rc ? rc : pitch_result_set(pp, "", 0);
}

/**
   emit ?-nl? ?-space? ?--? ?arg...?

   See doc/itch.md.
*/
static int pitch__cmd_emit(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  bool nl = false, space = false;
  unsigned i = 1;
  int rc = 0;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-nl") ) nl = true;
    else if( pitch_arg_isflag(a, "-space") ) space = true;
    else if( pitch_arg_isflag(a, "--") ){ ++i; break; }
    else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    else break;
  }
  for( unsigned k = i; 0==rc && k < args->argc; ++k ){
    if( space && k>i ) rc = pitch__out(pp, " ", 1);
    if( 0==rc ) rc = pitch__out(pp, args->argv[k].z, args->argv[k].n);
  }
  if( 0==rc && nl ) rc = pitch__out(pp, "\n", 1);
  return rc;
}

int pitch__cmd_install_builtins(pitch * pp){
  static int const affirmCode = PITCH_RC_ITCH_ERROR;
  static int const assertCode = PITCH_RC_ITCH_ASSERT;
  static int const breakCode = PITCH_RC_ITCH_BREAK;
  static int const continueCode = PITCH_RC_ITCH_CONTINUE;
  static int const returnCode = PITCH_RC_ITCH_RETURN;
  static const pitch__cmd aCmd[] = {
    {.zName = "@", .f = pitch__cmd_at, .arity = -1,
     .zUsage = "enabled | delimiter | ?push? ?on|off? "
     "?delimiter OPEN CLOSE|default? | pop"},
    {.zName = "affirm", .f = pitch__cmd_affirm, .arity = -1,
     .state = (void*)&affirmCode, .zUsage = "expression ?message?"},
    {.zName = "assert", .f = pitch__cmd_affirm, .arity = -1,
     .state = (void*)&assertCode, .zUsage = "expression ?message?"},
    {.zName = "base64", .f = pitch__cmd_base64, .arity = -1,
     .flags = pitch_cmd_F_BLOCK, .zUsage = "-f FILE | <<|<<<"},
    {.zName = "break", .f = pitch__cmd_brc, .arity = -1,
     .state = (void*)&breakCode, .zUsage = "?value?"},
    {.zName = "catch", .f = pitch__cmd_catch, .arity = -1,
     .zUsage = "?-up...|-down? body ?resultVar? ?codeVar?"},
    {.zName = "compare", .f = pitch__cmd_compare, .arity = 2,
     .zUsage = "LHS RHS"},
    {.zName = "continue", .f = pitch__cmd_brc, .arity = 0,
     .state = (void*)&continueCode, .zUsage = ""},
    {.zName = "delimiter", .f = pitch__cmd_delimiter, .arity = -1,
     .zUsage = "?DELIM|default | push DELIM|default | pop?"},
    {.zName = "emit",  .f = pitch__cmd_emit,  .arity = -1,
     .zUsage = "?-nl? ?-space? ?--? ?arg...?"},
    {.zName = "error", .f = pitch__cmd_error, .arity = 1,
     .zUsage = "message"},
    {.zName = "eval",  .f = pitch__cmd_eval,  .arity = -1,
     .flags = pitch_cmd_F_BLOCK | pitch_cmd_F_RAW_BLOCK,
     .zUsage = "?-up...|-down? body|<<|<<<"},
    {.zName = "expr",  .f = pitch__cmd_expr,  .arity = 1,
     .zUsage = "expression"},
    {.zName = "file", .f = pitch__cmd_file, .arity = -1,
     .flags = pitch_cmd_F_NOT_IN_SANDBOX, .zUsage = "exists NAME | size NAME"},
    {.zName = "for",   .f = pitch__cmd_for,   .arity = -1,
     .zUsage = "?-limit N? init condition post body"},
    {.zName = "if",    .f = pitch__cmd_if,    .arity = -1,
     .zUsage = "condition body ?elseif condition body ...? "
     "?else body?"},
    {.zName = "incr",  .f = pitch__cmd_incr,  .arity = -1,
     .zUsage = "varName ?step?"},
    {.zName = "info", .f = pitch__cmd_info, .arity = -1,
     .zUsage = "command NAME | complete STRING | directive NAME | "
     "exists varName | "
     "rc-string ?-long? INT | srcpos | stacktrace"},
    {.zName = "json", .f = pitch__cmd_json, .arity = -1,
     .zUsage = "canon VALUE | pretty VALUE ?INDENT? | valid VALUE"},
    {.zName = "lambda", .f = pitch__cmd_lambda, .arity = -1,
     .zUsage = "apply LAMBDA ?arg...? | is VALUE | name LAMBDA | "
     "new ?-command|-block|-heredoc? ?NAME? PARAMS BODY | "
     "new -command|-block|-heredoc LAMBDA"},
    {.zName = "list", .f = pitch__cmd_list, .arity = -1,
     .zUsage = "append|assign|each|has|indexof|is|join|length|new|set|slice ..."},
    {.zName = "object", .f = pitch__cmd_object, .arity = -1,
     .zUsage = "each|has|is|keys|length|new|set|unset ..."},
    {.zName = "once", .f = pitch__cmd_once, .arity = -1,
     .flags = pitch_cmd_F_BLOCK | pitch_cmd_F_BLOCK_ALWAYS,
     .zUsage = "body"},
    {.zName = "return", .f = pitch__cmd_brc, .arity = -1,
     .state = (void*)&returnCode, .zUsage = "?value?"},
    {.zName = "set",   .f = pitch__cmd_set,   .arity = -1,
     .flags = pitch_cmd_F_BLOCK | pitch_cmd_F_RAW_BLOCK,
     .zUsage = "?-up...? ?-chomp...? ?-raw? name ?value|<<|<<<?"},
    {.zName = "stderr", .f = pitch__cmd_stderr, .arity = -1,
     .zUsage = "?arg...?"},
    {.zName = "string", .f = pitch__cmd_string, .arity = -1,
     .zUsage = "indexof|length|lower|replace|slice|split|trim|upper ..."},
    {.zName = "subst", .f = pitch__cmd_subst, .arity = -1,
     .zUsage = "?-noescape? ?-novar? ?-nocall? arg"},
    {.zName = "switch", .f = pitch__cmd_switch, .arity = -1,
     .zUsage = "?-exact|-glob|-like? ?--? value {pattern body ...}"},
    {.zName = "unset", .f = pitch__cmd_unset, .arity = -1,
     .zUsage = "?-up...? name..."},
    {.zName = "while", .f = pitch__cmd_while, .arity = -1,
     .zUsage = "?-limit N? condition body"},
  };
  for( unsigned i = 0; i < sizeof(aCmd)/sizeof(aCmd[0]); ++i ){
    int const rc = pitch__cmd_add(pp, &aCmd[i]);
    if( rc ) return rc;
  }
#if !defined(PITCH_OMIT_D_INCLUDE)
  if( !(pp->flags & pitch_ctor_F_NO_INCLUDE) ){
    static const pitch__cmd cmdInclude = {
      .zName = "include", .f = pitch__cmd_include, .arity = -1,
      .flags = pitch_cmd_F_NOT_IN_SANDBOX,
      .zUsage = "?-raw|-eval|-resolve|-delimiter DELIM|default? FILE..."
    };
    int const rc = pitch__cmd_add(pp, &cmdInclude);
    if( rc ) return rc;
  }
#endif
#if !defined(PITCH_OMIT_D_QUERY)
  if( !(pp->flags & pitch_ctor_F_NO_DB) ){
    static const pitch__cmd cmdQuery = {
      .zName = "query", .f = pitch__cmd_query, .arity = -1,
      .flags = pitch_cmd_F_NOT_IN_SANDBOX,
      .zUsage = "?-batch? SQL ?bind JSON? ?BODY ?else NOROWS??"
    };
    int const rc = pitch__cmd_add(pp, &cmdQuery);
    if( rc ) return rc;
  }
#endif
  return 0;
}
/* end file: cmd.c */
/* begin file: db.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
/* Pedantic license note: some of this code originated in libfossil
   and was ported here, relicensed, by the same person who put it in
   libfossil. */
#include <assert.h>
#include <limits.h> /* LONG_MAX on darwin */
#include <string.h> /* strlen() */
#include <stddef.h> /* NULL on linux */
#include <errno.h>


int pitch__db_rc(pitch * pp, int rc, char const * zContext){
  if( 0==rc ) return 0;
  char const * const zMsg = pp->db.h ? sqlite3_errmsg(pp->db.h)
    : sqlite3_errstr(rc);
  return pitch__err_setf(pp, PITCH_RC_DB, "%s%s%s", zContext ? zContext : "",
                        zContext ? ": " : "", zMsg);
}

/**
   The db schema. Tables are dropped first in case a db file from an
   earlier run is being reused.
*/
static char const * const zSchema =
  "BEGIN EXCLUSIVE;"
  "DROP TABLE IF EXISTS " PITCH__DB_MAIN_NAME ".var;"
  "CREATE TABLE " PITCH__DB_MAIN_NAME ".var("
  /* Itch vars, including globals (frame 0), a.k.a. defines. */
  "  f INTEGER NOT NULL," /* pitch__frame::id */
  "  k TEXT NOT NULL,"    /* name */
  "  v,"                  /* value. NULL means empty. */
  "  PRIMARY KEY(f,k)"
  ") WITHOUT ROWID;"
  "COMMIT;";

/**
   sqlite3_trace_v2() callback for pitch_sql_trace_set(): writes
   "NAME:LINE:COL: SQL\n" (without the position if it is unknown) to
   the trace channel. Errors are ignored: tracing is a debugging aid.
*/
static int pitch__db_trace(unsigned what, void * pSc, void * pStmt,
                          void * pSql){
  pitch * const pp = pSc;
  char * zExp = 0;
  char const * zName = 0;
  pitch_size_t line = 0, col = 0;
  sqlite3_str * s;
  if( SQLITE_TRACE_STMT!=what || !pp->db.trace.out ) return 0;
  s = sqlite3_str_new(pp->db.h);
  if( pp->eval.tz
      && pitch__tizer_where(pp->eval.tz, NULL, &zName, &line, &col) ){
    sqlite3_str_appendf(s, "%s:%llu:%llu: ", zName,
                        (unsigned long long)line,
                        (unsigned long long)col);
  }
  if( pp->db.traceExpand ) zExp = sqlite3_expanded_sql(pStmt);
  sqlite3_str_appendall(s, zExp ? zExp : (char const *)pSql);
  sqlite3_str_appendchar(s, 1, '\n');
  if( SQLITE_OK==sqlite3_str_errcode(s) ){
    pitch_outputer_out(&pp->db.trace, sqlite3_str_value(s),
                      (pitch_size_t)sqlite3_str_length(s));
  }
  sqlite3_free(sqlite3_str_finish(s));
  sqlite3_free(zExp);
  return 0;
}

/**
   Installs or removes pitch__db_trace() as pp->db.h's tracer, as
   pp->db.trace says. pp->db.h must be open.
*/
static int pitch__db_trace_install(pitch * pp){
  int const rc = pp->db.trace.out
    ? sqlite3_trace_v2(pp->db.h, SQLITE_TRACE_STMT, pitch__db_trace, pp)
    : sqlite3_trace_v2(pp->db.h, 0, NULL, NULL);
  return rc ? pitch__db_rc(pp, rc, "Installing the SQL tracer failed") : 0;
}

PITCH__EXPORT(int,pitch_sql_trace_set)(pitch * pp, pitch_outputer const * out,
                                       bool expand){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  pp->db.trace = out ? *out : pitch_outputer_empty;
  pp->db.traceExpand = expand;
  return pp->db.h ? pitch__db_trace_install(pp) : 0;
}

PITCH__EXPORT(sqlite3 *,pitch_db_handle)(pitch * pp){
  if( pp->db.h ) return pp->db.h;
  if( pitch__sticky(pp) ) return NULL;
  char const * const zFile = pp->db.zFile ? pp->db.zFile : ":memory:";
  sqlite3 * db = NULL;
  int rc = sqlite3_open_v2(zFile, &db,
                           SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                           NULL);
  if( rc ){
    pitch__err_setf(pp, PITCH_RC_DB, "Cannot open db [%s]: %s", zFile,
                   db ? sqlite3_errmsg(db) : sqlite3_errstr(rc));
    sqlite3_close(db);
    return NULL;
  }
  sqlite3_busy_timeout(db, 5000);
  rc = sqlite3_db_config(db, SQLITE_DBCONFIG_MAINDBNAME,
                         PITCH__DB_MAIN_NAME);
  if( 0==rc ) rc = sqlite3_exec(db, zSchema, NULL, NULL, NULL);
  if( rc ){
    pitch__err_setf(pp, PITCH_RC_DB, "Cannot initialize db [%s]: %s",
                   zFile, sqlite3_errmsg(db));
    sqlite3_close(db);
    return NULL;
  }
  pp->db.h = db;
  if( pp->db.trace.out && pitch__db_trace_install(pp) ){
    pp->db.h = NULL;
    sqlite3_close(db);
    return NULL;
  }
  return db;
}


sqlite3_stmt * pitch__stmt(pitch * pp, enum pitch__stmt_e which){
  static char const * const aSql[] = {
#define E(N,S) S,
    pitch__stmt_map(E)
#undef E
  };
  sqlite3_stmt ** const pq = &pp->db.aStmt[which];
  assert( which>=0 && which<pitch__stmt__count );
  if( !*pq ){
    if( pitch__sticky(pp) || !pitch_db_handle(pp) ) return NULL;
    int const rc = sqlite3_prepare_v3(pp->db.h, aSql[which], -1,
                                      SQLITE_PREPARE_PERSISTENT, pq, NULL);
    if( rc ){
      pitch__db_rc(pp, rc, aSql[which]);
      *pq = NULL;
    }
  }
  return *pq;
}

int pitch__stmt_step(pitch * pp, sqlite3_stmt * q, bool bReset){
  int const rc = sqlite3_step(q);
  switch( rc ){
    case SQLITE_ROW:
    case SQLITE_DONE:
      break;
    default:
      pitch__db_rc(pp, rc, sqlite3_sql(q));
      break;
  }
  if( bReset ){
    sqlite3_clear_bindings(q);
    sqlite3_reset(q);
  }
  return rc;
}

void pitch__db_close(pitch * pp){
  for( int i = 0; i < pitch__stmt__count; ++i ){
    sqlite3_finalize(pp->db.aStmt[i]);
    pp->db.aStmt[i] = NULL;
  }
  if( pp->db.h ){
    sqlite3_close(pp->db.h);
    pp->db.h = NULL;
  }
}
/* end file: db.c */
/* begin file: dx.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the preprocessor: the directive loop, the built-in
** directives, and output.
*/
#include <assert.h>
#include <errno.h>
#include <string.h>

/************************************************************************
  Routines related to preprocessor output.
************************************************************************/

PITCH__EXPORT(void,pitch_output_set)(pitch * pp, pitch_outputer const * out){
  pp->out = out ? *out : pitch_outputer_empty;
}

PITCH__EXPORT(void,pitch_output_swap)(pitch * pp, pitch_outputer * io){
  pitch_outputer const tmp = pp->out;
  pp->out = *io;
  *io = tmp;
}

int pitch__out(pitch * pp, void const * z, pitch_size_t n){
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !n || !pp->out.out ) return 0;
  rc = pp->out.out(pp->out.state, z, n);
  if( rc ){
    rc = pitch__err_setf(pp, rc, "Error writing to output channel%s%s.",
                        pp->out.name ? " " : "",
                        pp->out.name ? pp->out.name : "");
  }
  return rc;
}

/************************************************************************
  Line scanning.
************************************************************************/

/**
   Returns the position just past the end of the line which starts at
   z: after its first newline which is not preceded by a backslash
   (optionally followed by a CR), or zEnd if there is none.
*/
static unsigned char const * pitch__dx_eol_raw(unsigned char const * z,
                                              unsigned char const * zEnd){
  unsigned char const * const zStart = z;
  while( z<zEnd ){
    unsigned char const * const zNl = memchr(z, '\n', (size_t)(zEnd - z));
    unsigned char const * zB;
    if( !zNl ) break;
    zB = zNl;
    if( zB>zStart && '\r'==zB[-1] ) --zB;
    z = zNl + 1;
    if( zB==zStart || '\\'!=zB[-1] ) return z;
  }
  return zEnd;
}

/**
   If the line starting at z is a directive line, i.e. starts with pp's
   current delimiter, sets *pzD to just after the delimiter and returns true. Either way, sets *pzEol to
   just past the line's newline, or to zEnd.
*/
static bool pitch__dx_is_directive(pitch const * pp,
                                  unsigned char const * z,
                                  unsigned char const * zEnd,
                                  unsigned char const ** pzD,
                                  unsigned char const ** pzEol){
  pitch__delim const * const dl = pitch__delim_cur(pp);
  pitch_size_t const nDelim = dl->n;
  unsigned char const * zEol = memchr(z, '\n', (size_t)(zEnd - z));
  *pzEol = zEol = zEol ? zEol + 1 : zEnd;
  pitch__skip_space(&z, zEol);
  if( (pitch_size_t)(zEol - z) >= nDelim && 0==memcmp(z, dl->z, nDelim) ){
    *pzD = z + nDelim;
    return true;
  }
  return false;
}

/**
   Sets *pzName and *pnName to the directive name which starts at z,
   which is just after a delimiter, skipping leading spaces. The name
   ends at a space, tab, newline, CR, or zEnd, and may be empty.
*/
static void pitch__dx_name(unsigned char const * z,
                          unsigned char const * zEnd,
                          unsigned char const ** pzName,
                          pitch_size_t * pnName){
  unsigned char const * zN;
  pitch__skip_space(&z, zEnd);
  for( zN = z;
       zN<zEnd && !pitch_isspace(*zN) && '\n'!=*zN && '\r'!=*zN;
       ++zN ){}
  *pzName = z;
  *pnName = (pitch_size_t)(zN - z);
}

/** True if [z,z+n) is exactly the string zName. */
static bool pitch__dx_name_is(unsigned char const * z, pitch_size_t n,
                             char const * zName){
  return n==strlen(zName) && 0==memcmp(z, zName, n);
}

/** Returns the 1-based line number of z in dx's input. */
static unsigned long long pitch__dx_lineno(pitch__dx const * dx,
                                          unsigned char const * z){
  char const * zName = 0;
  pitch_size_t line = 0, col = 0;
  pitch__tizer_where(&dx->tz, z, &zName, &line, &col);
  return (unsigned long long)line;
}

/************************************************************************
  Blocks.
************************************************************************/

/**
   Appends the names in the NULL-terminated azClosers to b, each with
   pp's current delimiter, separated by " or ".
*/
static void pitch__dx_closers_list(pitch const * pp,
                                  char const * const * azClosers,
                                  pitch_b * b){
  char const * const zD = pitch__delim_cur(pp)->z;
  for( unsigned i = 0; azClosers[i]; ++i ){
    pitch_b_appendf(b, "%s%s%s", i ? " or " : "", zD, azClosers[i]);
  }
}

/**
   Reports a closing directive named zName which does not belong to
   the block which zOpener opened at zOpen (whose name in the input is
   there), which expects one of azClosers. Returns the error code.
*/
static int pitch__dx_unexpected(pitch * pp, pitch__dx const * dx,
                               char const * zName, char const * zOpener,
                               unsigned char const * zOpen,
                               char const * const * azClosers){
  char const * const zD = pitch__delim_cur(pp)->z;
  pitch_b b = pitch_b_empty;
  int rc;
  pitch__dx_closers_list(pp, azClosers, &b);
  rc = b.rc
    ? pitch__err_setf(pp, b.rc, NULL)
    : pitch__itch_errf(pp, "Unexpected %s%s inside %s%s opened on "
                      "line %llu. Expecting %.*s.", zD, zName, zD, zOpener,
                      pitch__dx_lineno(dx, zOpen),
                      (int)b.used, (char const *)b.mem);
  pitch_b_clear(&b);
  return rc;
}

int pitch__dx_close(pitch__cmd_args const * args, pitch__dx_block ** pBlock){
  pitch * const pp = args->pp;
  pitch__dx * const dx = pp->dx;
  pitch__dx_block * const blk = dx ? dx->block : NULL;
  char const * const zName = args->cmd->zName;
  if( blk ){
    for( unsigned i = 0; blk->azClosers[i]; ++i ){
      if( 0==strcmp(zName, blk->azClosers[i]) ){
        blk->closer = args->cmd;
        dx->stop = true;
        *pBlock = blk;
        return 0;
      }
    }
  }
  pitch__itch_errpos(pp, &args->argv[0].tok);
  if( !blk ){
    char const * const zD = pitch__delim_cur(pp)->z;
    return pitch__itch_errf(pp, "%s %s without a matching %s %s.",
                            zD, zName, zD,
                            args->cmd->state
                            ? (char const *)args->cmd->state : "opener");
  }
  return pitch__dx_unexpected(pp, dx, zName, blk->opener->zName,
                             blk->zOpen, blk->azClosers);
}

int pitch__dx_dangling(pitch__cmd_args const * args){
  pitch__dx_block * blk = 0;
  return pitch__dx_close(args, &blk);
}

/**
   If the last word of the directive line whose name starts at z
   (including lines continued with a backslash) is << or <<<, sets
   *pzW to it and returns its length, else returns 0.
*/
static pitch_size_t pitch__dx_heredoc_mark(unsigned char const * z,
                                         unsigned char const * zEnd,
                                         unsigned char const ** pzW){
  unsigned char const * zE = pitch__dx_eol_raw(z, zEnd);
  unsigned char const * zW;
  pitch_size_t n;
  while( zE>z && (pitch_isspace(zE[-1]) || '\n'==zE[-1] || '\r'==zE[-1]) ){
    --zE;
  }
  for( zW = zE;
       zW>z && !pitch_isspace(zW[-1]) && '\n'!=zW[-1] && '\r'!=zW[-1];
       --zW ){}
  n = (pitch_size_t)(zE - zW);
  if( (2==n || 3==n) && 0==memcmp(zW, "<<<", n) ){
    *pzW = zW;
    return n;
  }
  return 0;
}

/**
   Finds the first line, starting at z, with the directive /zOpener,
   which closes the heredoc which zOpener opened at zOpen. zOpener is
   nOpener bytes long. Sets *pzLine to the start of that line and
   *pzNext to just past it. Nothing is processed. Returns 0 or an
   error code.
*/
static int pitch__dx_heredoc_end(pitch * pp, pitch__dx const * dx,
                                char const * zOpener,
                                pitch_size_t nOpener,
                                unsigned char const * zOpen,
                                unsigned char const * z,
                                unsigned char const ** pzLine,
                                unsigned char const ** pzNext){
  unsigned char const * const zEnd = dx->tz.zEnd;
  char const * const zD = pitch__delim_cur(pp)->z;
  while( z<zEnd ){
    unsigned char const * zD1 = 0, * zEol = 0, * zName = 0;
    pitch_size_t nName = 0;
    if( pitch__dx_is_directive(pp, z, zEnd, &zD1, &zEol) ){
      pitch__dx_name(zD1, zEnd, &zName, &nName);
      if( nName==nOpener+1 && '/'==zName[0]
          && 0==memcmp(zName+1, zOpener, nOpener) ){
        *pzLine = z;
        *pzNext = pitch__dx_eol_raw(zName + nName, zEnd);
        return 0;
      }
    }
    z = zEol;
  }
  pitch__tizer_errpos_set(pp->eval.tz, zOpen);
  return pitch__itch_errf(pp, "No %s/%.*s found for %s%.*s opened on "
                         "line %llu.", zD, (int)nOpener, zOpener, zD,
                         (int)nOpener, zOpener,
                         pitch__dx_lineno(dx, zOpen));
}

int pitch__dx_heredoc_raw(pitch__cmd_args const * args,
                         unsigned char const ** pz, pitch_size_t * pn){
  pitch * const pp = args->pp;
  pitch__dx * const dx = pp->dx;
  unsigned char const * zLine = 0, * zNext = 0;
  int rc;
  assert( dx );
  rc = pitch__dx_heredoc_end(pp, dx, args->cmd->zName,
                            args->cmd->nName,
                            args->argv[0].tok.z, dx->zPos,
                            &zLine, &zNext);
  if( 0==rc ){
    *pz = dx->zPos;
    *pn = (pitch_size_t)(zLine - dx->zPos);
    dx->zPos = zNext;
  }
  return rc;
}

int pitch__dx_block_mark(pitch__cmd_args const * args, unsigned * pMark){
  pitch * const pp = args->pp;
  pitch__arg const * const aLast = &args->argv[args->argc - 1];
  bool const isMark = args->argc>1
    && pitch__tt_Word==aLast->tok.ttype && !aLast->tok.needsInterp
    && (pitch_arg_is(aLast, "<<") || pitch_arg_is(aLast, "<<<"));
  unsigned char const * zMark = 0;
  pitch_size_t const nMark = (args->isDirective && pp->dx)
    ? pitch__dx_heredoc_mark(args->argv[0].tok.z, pp->dx->tz.zEnd, &zMark)
    : 0;
  *pMark = 0;
  if( isMark ? zMark!=aLast->tok.z : nMark>0 ){
    /* Skipping (pitch__dx_skip()) looks only at the line's end. */
    pitch__itch_errpos(pp, &aLast->tok);
    return pitch__itch_errf(pp, args->isDirective
                           ? "<< or <<< must be the last argument and "
                           "end its line."
                           : "<< and <<< are only for directive lines.");
  }
  if( isMark ) *pMark = (unsigned)aLast->n;
  return 0;
}

/**
   Reports that the block which args's directive opened, blk, has no
   closer. Returns the error code.
*/
static int pitch__dx_unclosed(pitch__cmd_args const * args,
                             pitch__dx_block const * blk){
  pitch * const pp = args->pp;
  char const * const zD = pitch__delim_cur(pp)->z;
  pitch__itch_errpos(pp, &args->argv[0].tok);
  return pitch__itch_errf(pp, "No %s%s found for %s%s opened on line "
                         "%llu.", zD, blk->azClosers[0], zD,
                         args->cmd->zName,
                         pitch__dx_lineno(pp->dx, blk->zOpen));
}

int pitch__dx_capture(pitch__cmd_args const * args, pitch__dx_block * blk,
                     pitch_b * out){
  pitch * const pp = args->pp;
  pitch__dx * const dx = pp->dx;
  pitch_outputer bo = pitch_outputer_empty;
  char const * azC[2] = {NULL, NULL};
  int rc;
  assert( dx );
  if( !blk->azClosers ){
    assert( args->cmd->closer );
    azC[0] = args->cmd->closer->zName;
    blk->azClosers = azC;
  }
  bo.out = pitch_output_f_b;
  bo.state = out;
  blk->up = dx->block;
  blk->opener = args->cmd;
  blk->zOpen = args->argv[0].tok.z;
  blk->closer = NULL;
  pitch_output_swap(pp, &bo);
  dx->block = blk;
  rc = pitch__dx_run(pp, dx);
  dx->block = blk->up;
  pitch_output_swap(pp, &bo);
  if( 0==rc && !blk->closer ) rc = pitch__dx_unclosed(args, blk);
  if( 0==rc && out->rc ) rc = pitch__err_setf(pp, out->rc, NULL);
  if( azC==blk->azClosers ) blk->azClosers = NULL;
  return rc;
}

/**
   Implements pitch__dx_skip(). zOpener is the name of the directive
   whose block (or part of a block) is being skipped, zOpen is where
   that name is in the input, and azClosers are the directives which
   end the skipping. depth is the nesting level, for a sanity limit.
*/
static int pitch__dx_skip_to(pitch * pp, pitch__dx * dx, char const * zOpener,
                            unsigned char const * zOpen,
                            char const * const * azClosers,
                            unsigned depth){
  unsigned char const * const zEnd = dx->tz.zEnd;
  unsigned char const * z = dx->zPos;
  int rc;
  if( depth > PITCH__MAX_FRAMES ){
    pitch__tizer_errpos_set(pp->eval.tz, zOpen);
    return pitch__itch_errf(pp, "Blocks are nested too deeply.");
  }
  while( z<zEnd ){
    unsigned char const * zD = 0, * zEol = 0, * zName = 0;
    pitch_size_t nName = 0;
    pitch__cmd const * d, * c;
    unsigned char const * zW = 0;
    bool isCloser = false;
    if( !pitch__dx_is_directive(pp, z, zEnd, &zD, &zEol) ){
      z = zEol;
      continue;
    }
    pitch__dx_name(zD, zEnd, &zName, &nName);
    if( !nName ){
      pitch__tizer_errpos_set(pp->eval.tz, zD);
      return pitch__itch_errf(pp, "Missing directive name after the "
                             "delimiter.");
    }
    d = pitch__dx_search(pp, (char const *)zName, nName);
    c = d ? d : pitch__cmd_search(pp, (char const *)zName, nName);
    if( !c ){
      /* An unknown directive, e.g. a module's command which is
         not loaded. It is skipped, as is its block if it has a
         << or <<<. Not knowing whether that block is raw, it is
         taken to be, so it ends at the first /NAME line: a nested
         block of the same name ends it early. (It could be balanced
         as ##test balances its own nested blocks, if that ever
         proves necessary.) An unknown /NAME here closes no such
         block, so is most likely a typo for a closer and is an
         error. */
      if( '/'==zName[0] ){
        pitch__tizer_errpos_set(pp->eval.tz, zName);
        return pitch__itch_errf(pp, "Unknown directive: %.*s",
                               (int)nName, (char const *)zName);
      }
      if( pitch__dx_heredoc_mark(zName, zEnd, &zW) ){
        unsigned char const * zLine = 0;
        rc = pitch__dx_heredoc_end(pp, dx, (char const *)zName, nName,
                                  zName, pitch__dx_eol_raw(zName, zEnd),
                                  &zLine, &z);
        if( rc ) return rc;
      }else{
        z = zEol;
      }
      continue;
    }
    for( unsigned i = 0; d && azClosers[i]; ++i ){
      if( pitch__dx_name_is(zName, nName, azClosers[i]) ){
        isCloser = true;
        break;
      }
    }
    if( isCloser ){
      dx->zPos = z;
      return 0;
    }
    if( d && d->state ){
      if( depth && 0==strcmp((char const *)d->state, zOpener) ){
        /* Separating part of a nested block, e.g. its #else. */
        z = zEol;
        continue;
      }
      /* A closer which does not belong here. */
      pitch__tizer_errpos_set(pp->eval.tz, zName);
      return pitch__dx_unexpected(pp, dx, d->zName, zOpener, zOpen,
                                 azClosers);
    }
    if( c->flags & pitch_cmd_F_RAW_BLOCK ){
      unsigned char const * zLine = 0;
      if( pitch__dx_heredoc_mark(zName, zEnd, &zW) ){
        rc = pitch__dx_heredoc_end(pp, dx, c->zName, c->nName, zName,
                                  pitch__dx_eol_raw(zName, zEnd),
                                  &zLine, &z);
        if( rc ) return rc;
        continue;
      }
    }
    if( (c->flags & pitch_cmd_F_BLOCK_ALWAYS)
        || ((c->flags & pitch_cmd_F_BLOCK)
            && pitch__dx_heredoc_mark(zName, zEnd, &zW)) ){
      char zClose[32];
      char const * azC[2] = {zClose, NULL};
      if( c->closer ){
        azC[0] = c->closer->zName;
      }else{
        assert( c->nName + 2 <= sizeof(zClose) );
        zClose[0] = '/';
        memcpy(zClose + 1, c->zName, c->nName + 1);
      }
      dx->zPos = zEol;
      rc = pitch__dx_skip_to(pp, dx, c->zName, zName, azC, depth + 1);
      if( rc ) return rc;
      /* dx->zPos is at the nested block's (RAW) closing line. */
      pitch__dx_is_directive(pp, dx->zPos, zEnd, &zD, &zEol);
      pitch__dx_name(zD, zEnd, &zName, &nName);
      z = pitch__dx_eol_raw(zName + nName, zEnd);
      continue;
    }
    z = zEol;
  }
  {
    pitch_b b = pitch_b_empty;
    pitch__dx_closers_list(pp, azClosers, &b);
    pitch__tizer_errpos_set(pp->eval.tz, zOpen);
    rc = b.rc
      ? pitch__err_setf(pp, b.rc, NULL)
      : pitch__itch_errf(pp, "No %.*s found for %s%s opened on line "
                        "%llu.", (int)b.used, (char const *)b.mem,
                        pitch__delim_cur(pp)->z, zOpener, pitch__dx_lineno(dx, zOpen));
    pitch_b_clear(&b);
  }
  return rc;
}

/**
   Passes over the input from dx->zPos, running and emitting nothing,
   up to the next line, outside of nested blocks, with a directive
   named in blk->azClosers, and sets dx->zPos to the start of that
   line. Only directive names are looked at: unknown ones are skipped
   (see pitch__dx_skip_to()), except for an unknown /NAME, which is
   an error, nested blocks are balanced (see pitch_cmd_F_BLOCK_ALWAYS), and closers
   which belong to other blocks are errors. Returns 0 or an error code.
*/
static int pitch__dx_skip(pitch * pp, pitch__dx * dx,
                         pitch__dx_block const * blk){
  return pitch__dx_skip_to(pp, dx, blk->opener->zName, blk->zOpen,
                          blk->azClosers, 0);
}

int pitch__dx_block_here(pitch__cmd_args const * args, bool bSkip){
  pitch * const pp = args->pp;
  pitch__dx * const dx = pp->dx;
  char const * azC[2] = {NULL, NULL};
  pitch__dx_block blk = {
    .up = NULL, .opener = args->cmd, .zOpen = args->argv[0].tok.z,
    .azClosers = azC, .closer = NULL, .state = NULL
  };
  int rc = 0;
  assert( dx );
  assert( args->cmd->closer );
  azC[0] = args->cmd->closer->zName;
  blk.up = dx->block;
  dx->block = &blk;
  if( bSkip ) rc = pitch__dx_skip(pp, dx, &blk);
  /* Skipping stops at the closer's line, which this processes. */
  if( 0==rc ) rc = pitch__dx_run(pp, dx);
  dx->block = blk.up;
  if( 0==rc && !blk.closer ) rc = pitch__dx_unclosed(args, &blk);
  return rc;
}

/************************************************************************
  #test
************************************************************************/

/************************************************************************
  #if
************************************************************************/

/** #if's block state. */
typedef struct {
  /* The value of the current part's condition (true for #else). */
  bool truth;
  /* True once a part has been processed. */
  bool taken;
} PitchDxIf;

/* If true, alias #elif and #elseif */
#define PITCH__ELIF_ELSEIF 1

static char const * const azIfClosers[] = {
  "elif",
#if PITCH__ELIF_ELSEIF
  "elseif",
#endif
  "else", "/if", NULL
};
static char const * const azIfEndClosers[] = {"/if", NULL};

/**
   Evaluates the condition in args->argv[1...] of #if or #elif,
   setting *pTruth to its truth, or, if checkOnly, only checks its
   syntax. A single argument is evaluated like expr's argument. Several
   arguments are evaluated as one expression: their source text, as
   written. Returns 0 or an error code.
*/
static int pitch__dx_if_cond(pitch__cmd_args const * args, bool checkOnly,
                            bool * pTruth){
  pitch * const pp = args->pp;
  pitch__arg const * const a1 = &args->argv[1];
  pitch__arg const * const aN = &args->argv[args->argc - 1];
  unsigned char const * z;
  pitch_size_t n;
  pitch_b b = pitch_b_empty;
  int rc;
  if( args->argc<2 ){
    pitch__itch_errpos(pp, &args->argv[0].tok);
    return pitch__itch_errf(pp, "%s%s requires an expression.",
                           pitch__delim_cur(pp)->z, args->cmd->zName);
  }
  if( 2==args->argc && pitch__tt_GroupSquiggly==a1->tok.ttype ){
    z = a1->tok.zInner;
    n = a1->tok.nInner;
  }else{
    z = a1->tok.z;
    n = (pitch_size_t)(aN->tok.z + aN->tok.n - z);
  }
  if( checkOnly ) return pitch__expr_check(pp, z, n);
  rc = pitch__expr(pp, z, n, &b);
  if( 0==rc ) *pTruth = pitch__truthy((char const *)b.mem, b.used);
  pitch_b_clear(&b);
  return rc;
}

/** #elif|#elseif expression... */
static int pitch__dx_elif(pitch__cmd_args const * args){
  pitch__dx_block * blk = 0;
  PitchDxIf * st;
  int rc = pitch__dx_close(args, &blk);
  if( rc ) return rc;
  st = blk->state;
  /* Once a part has been taken, later conditions are only
     checked. */
  return pitch__dx_if_cond(args, st->taken, &st->truth);
}

/** #else */
static int pitch__dx_else(pitch__cmd_args const * args){
  pitch__dx_block * blk = 0;
  PitchDxIf * st;
  int rc = pitch__dx_close(args, &blk);
  if( rc ) return rc;
  st = blk->state;
  st->truth = true;
  blk->azClosers = azIfEndClosers;
  return 0;
}

/**
   #if expression...
   ...
   ?#elif|#elseif expression...?
   ...
   ?#else?
   ...
   #/if

   The first part whose condition is true is processed. The others
   are skipped (see pitch__dx_skip()).
*/
static int pitch__dx_if(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__dx * const dx = pp->dx;
  PitchDxIf st = {0};
  pitch__dx_block blk = {
    .up = dx->block, .opener = args->cmd, .zOpen = args->argv[0].tok.z,
    .azClosers = azIfClosers, .closer = NULL, .state = &st
  };
  int rc = pitch__dx_if_cond(args, false, &st.truth);
  while( 0==rc ){
    blk.closer = NULL;
    dx->block = &blk;
    if( st.truth && !st.taken ){
      st.taken = true;
      rc = pitch__dx_run(pp, dx);
    }else{
      rc = pitch__dx_skip(pp, dx, &blk);
      /* Process only the closer's line. */
      if( 0==rc ) rc = pitch__dx_run(pp, dx);
    }
    dx->block = blk.up;
    if( rc ) break;
    if( !blk.closer ){
      pitch__itch_errpos(pp, &args->argv[0].tok);
      rc = pitch__itch_errf(pp, "No %s/if found for %sif opened on "
                           "line %llu.", pitch__delim_cur(pp)->z,
                           pitch__delim_cur(pp)->z,
                           pitch__dx_lineno(dx, blk.zOpen));
    }else if( '/'==blk.closer->zName[0] ){
      break;
    }
  }
  return rc;
}

/************************************************************************
  #define and #undef
************************************************************************/

static char const * const azDefineClosers[] = {"/define", NULL};

int pitch__dx_heredoc_value(pitch__cmd_args const * args,
                            char const * const * azClosers,
                            unsigned nMark, pitch__arg const * aFlag,
                            unsigned nChomp, bool raw, pitch_b * out){
  pitch * const pp = args->pp;
  int rc;
  if( !nMark ){
    if( aFlag ){
      pitch__itch_errpos(pp, &aFlag->tok);
      return pitch__itch_errf(pp, "-chomp and -raw are only for "
                              "heredocs.");
    }
    return 0;
  }
  if( 3==nMark ) ++nChomp;
  if( raw ){
    unsigned char const * zRaw = 0;
    pitch_size_t nRaw = 0;
    rc = pitch__dx_heredoc_raw(args, &zRaw, &nRaw);
    if( 0==rc ) pitch_b_append(out, zRaw, (pitch_strlen_t)nRaw);
  }else{
    pitch__dx_block blk = {.azClosers = azClosers};
    rc = pitch__dx_capture(args, &blk, out);
  }
  if( 0==rc && out->rc ) rc = pitch__err_setf(pp, out->rc, NULL);
  if( 0==rc ){
    pitch_size_t n = out->used;
    while( nChomp-- && n && '\n'==out->mem[n-1] ){
      pitch_chomp(out->mem, &n);
    }
    out->used = n;
  }
  return rc;
}

/**
   #define and #undef names are always global, so a "::" prefix is
   redundant. It's rejected so that scripts don't mix "x" and "::x",
   which would invite doubt about whether those are the same. Returns
   0 if a is okay, else an error code.
*/
static int pitch__dx_global_name_check(pitch__cmd_args const * args,
                                       pitch__arg const * a){
  if( a->n>=2 && ':'==a->z[0] && ':'==a->z[1] ){
    pitch__itch_errpos(args->pp, &a->tok);
    return pitch__itch_errf(args->pp, "%s%s names are always global, "
                            "so may not start with '::'.",
                            args->isDirective
                            ? pitch__delim_cur(args->pp)->z : "",
                            args->cmd->zName);
  }
  return 0;
}

/**
   #define ?-?? ?-chomp...? ?-raw? NAME <<|<<<
   ...
   #/define

   #define ?-?? NAME ?VALUE?

   Sets global var NAME to VALUE (default 1), or to the output of the
   heredoc's body. See README.md. With the "?" option it only sets the
   var if it's not already set.
*/
static int pitch__dx_define(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__arg const * const aLast = &args->argv[args->argc - 1];
  pitch__arg const * aFlag = NULL;
  unsigned nMark = 0;
  unsigned nChomp = 0;
  bool raw = false;
  bool ifNotDefined = false;
  unsigned i = 1;
  pitch_b * body = 0;
  unsigned char const * zVal = 0;
  pitch_size_t nVal = 0;
  int rc = 0;
  assert( pp->dx );
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-?") ) ifNotDefined = true;
    else if( pitch_arg_isflag(a, "-chomp") ){
      ++nChomp;
      if( !aFlag ) aFlag = a;
    }else if( pitch_arg_isflag(a, "-raw") ){
      raw = true;
      if( !aFlag ) aFlag = a;
    }
    else if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    else break;
  }
  if( i>=args->argc || args->argc-i > 2 ) return PITCH_RC_ITCH_F_USAGE;
  pitch__arg const * const aName = &args->argv[i];
  if( (rc = pitch__dx_global_name_check(args, aName)) ) return rc;
  if( (rc = pitch__dx_block_mark(args, &nMark)) ) return rc;
  if( nMark ){
    if( args->argc-i != 2 ) return PITCH_RC_ITCH_F_USAGE;
    body = pitch_b_borrow(args->pp);
    if( !body ) return pitch_err_code(args->pp);
  }
  /* Ideally we could return early if ifNotDefined==true and
     (PITCH_RC_NOT_FOUND==pitch_var_get(args->pp, aName->z,
     (pitch_strlen_t)aName->n, NULL)), but we need to consume any
     pending input for the preprocessor to work properly.
  */
  assert( nMark ? !!body : !body  );
  rc = pitch__dx_heredoc_value(args, azDefineClosers, nMark,
                               aFlag, nChomp, raw, body);
  if( 0==rc ){
    if( nMark ){
      zVal = body->mem;
      nVal = body->used;
    }else if( args->argc-i == 2 ){
      zVal = (unsigned char const *)aLast->z;
      nVal = aLast->n;
    }else{
      zVal = (unsigned char const *)"1";
      nVal = 1;
    }
    pitch__itch_errpos(pp, &aName->tok);
    if( !ifNotDefined
        || PITCH_RC_NOT_FOUND==pitch__var_get(pp, pitch__frame_ABS, 0,
                                              aName->z,
                                              (pitch_strlen_t)aName->n,
                                              NULL) ){
      rc = pitch__var_set(pp, pitch__frame_ABS, 0, aName->z,
                          (pitch_strlen_t)aName->n,
                          zVal ? (char const *)zVal : "",
                          (pitch_strlen_t)nVal);
    }
  }
  pitch_b_return(args->pp, body);
  return rc;
}

/** #undef NAME...: unsets global vars, ignoring missing ones. */
static int pitch__dx_undef(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  if( args->argc<2 ) return PITCH_RC_ITCH_F_USAGE;
  for( unsigned i = 1; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    int rc;
    if( pitch_arg_flaglike(a) ) return pitch_arg_badflag(args, a);
    if( (rc = pitch__dx_global_name_check(args, a)) ) return rc;
    pitch__itch_errpos(pp, &a->tok);
    rc = pitch__var_set(pp, pitch__frame_ABS, 0, a->z,
                       (pitch_strlen_t)a->n, NULL, 0);
    if( rc ) return rc;
  }
  return 0;
}

/************************************************************************
  #delimiter
************************************************************************/

PITCH__EXPORT(bool,pitch_delimiter_valid)(char const * zIn, pitch_strlen_t nIn){
  pitch_size_t const n = zIn ? pitch__strlen(zIn, nIn) : 0;
  unsigned char const * const z = (unsigned char const *)zIn;
  bool ok = n>0 && n<=PITCH__DELIM_MAX;
  for( pitch_size_t i = 0; ok && i < n; ++i ){
    ok = z[i]>32 && z[i]!=127;
  }
  return ok;
}

/**
   Sets *dl to a's value, which must pass pitch_delimiter_valid().
   Returns 0
   or an error code.
*/
static int pitch__delim_from(pitch * pp, pitch__arg const * a,
                            pitch__delim * dl){
  if( !pitch_delimiter_valid(a->z, (pitch_strlen_t)a->n) ){
    pitch__itch_errpos(pp, &a->tok);
    return pitch__itch_errf(pp, "Invalid delimiter: it must be 1 to %d "
                           "bytes, with no spaces or control "
                           "characters.", PITCH__DELIM_MAX);
  }
  memcpy(dl->z, a->z, a->n);
  dl->z[a->n] = 0;
  dl->n = (unsigned char)a->n;
  return 0;
}

/**
   Sets *dl to a's value, which is "default" (PITCH_DEFAULT_DELIM) or
   a delimiter for pitch__delim_from(). Returns 0 or an error code.
*/
static int pitch__dx_delim_from(pitch * pp, pitch__arg const * a,
                               pitch__delim * dl){
  if( 0==strcmp(a->z, "default") ){
    pitch_size_t const n = sizeof(PITCH_DEFAULT_DELIM) - 1;
    memcpy(dl->z, PITCH_DEFAULT_DELIM, n + 1);
    dl->n = (unsigned char)n;
    return 0;
  }
  return pitch__delim_from(pp, a, dl);
}

/**
   Sets pp's result to a sticky PITCH_RC_MISUSE naming zFunc and
   saying why z is not a valid delimiter. Returns that code.
*/
static int pitch__delim_misuse(pitch * pp, char const * zFunc,
                              char const * z){
  return z
    ? pitch__err_setf(pp, PITCH_RC_MISUSE, "%s(): invalid delimiter "
                     "[%s]: it must be 1 to %d bytes, with no spaces "
                     "or control characters.", zFunc, z,
                     PITCH__DELIM_MAX)
    : pitch__err_setf(pp, PITCH_RC_MISUSE, "%s(): NULL delimiter.",
                     zFunc);
}

/**
   Sets *dl to zDelim, as pitch_delimiter_set() interprets it. Returns
   0 or a sticky PITCH_RC_MISUSE naming zFunc.
*/
static int pitch__delim_from_cstr(pitch * pp, char const * zFunc,
                                 char const * zDelim, pitch__delim * dl){
  pitch_size_t n;
  if( !zDelim || 0==strcmp(zDelim, "default") ) zDelim = PITCH_DEFAULT_DELIM;
  n = strlen(zDelim);
  if( !pitch_delimiter_valid(zDelim, (pitch_strlen_t)n) ){
    return pitch__delim_misuse(pp, zFunc, zDelim);
  }
  memcpy(dl->z, zDelim, n + 1);
  dl->n = (unsigned char)n;
  return 0;
}

/**
   Pushes a copy of the current delimiter, or reports that the stack
   is full. Returns 0 or an error code.
*/
static int pitch__delim_push(pitch * pp){
  if( pp->delim.n>=PITCH__DELIM_STACK ){
    return pitch__itch_errf(pp, "Too many pushed delimiters (limit: %d).",
                           PITCH__DELIM_STACK - 1);
  }
  pp->delim.a[pp->delim.n] = pp->delim.a[pp->delim.n - 1];
  ++pp->delim.n;
  return 0;
}

/** Pops the delimiter stack. Returns 0 or an error code. */
static int pitch__delim_pop(pitch * pp){
  if( pp->delim.n<2 ){
    return pitch__itch_errf(pp, "%sdelimiter pop without a matching "
                           "push.", pitch__delim_cur(pp)->z);
  }
  --pp->delim.n;
  return 0;
}

PITCH__EXPORT(int,pitch_delimiter_set)(pitch * pp, char const * zDelim){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  return pitch__delim_from_cstr(pp, "pitch_delimiter_set", zDelim,
                               &pp->delim.a[pp->delim.n - 1]);
}

PITCH__EXPORT(int,pitch_delimiter_push)(pitch * pp, char const * zDelim){
  pitch__delim dl;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( (rc = pitch__delim_from_cstr(pp, "pitch_delimiter_push", zDelim,
                                     &dl)) ){
    return rc;
  }
  if( (rc = pitch__delim_push(pp)) ) return rc;
  pp->delim.a[pp->delim.n - 1] = dl;
  return 0;
}

PITCH__EXPORT(int,pitch_delimiter_pop)(pitch * pp){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  return pitch__delim_pop(pp);
}

/**
   delimiter
   delimiter DELIM|default
   delimiter push DELIM|default
   delimiter pop

   The first form returns the current directive delimiter. The others
   change it, and have an empty result.
*/
int pitch__cmd_delimiter(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  char const * const zOp = args->argc>1 ? args->argv[1].z : "";
  if( 1==args->argc ){
    pitch__delim const * const dl = pitch__delim_cur(pp);
    return pitch_result_set(pp, dl->z, dl->n);
  }
  if( 2==args->argc && 0==strcmp(zOp, "pop") ){
    pitch__itch_errpos(pp, &args->argv[1].tok);
    return pitch__delim_pop(pp);
  }
  if( 3==args->argc && 0==strcmp(zOp, "push") ){
    pitch__delim dl;
    int rc = pitch__dx_delim_from(pp, &args->argv[2], &dl);
    if( 0==rc ){
      pitch__itch_errpos(pp, &args->argv[1].tok);
      rc = pitch__delim_push(pp);
    }
    if( 0==rc ) pp->delim.a[pp->delim.n - 1] = dl;
    return rc;
  }
  if( 2==args->argc && 0!=strcmp(zOp, "push") ){
    return pitch__dx_delim_from(pp, &args->argv[1],
                               &pp->delim.a[pp->delim.n - 1]);
  }
  return PITCH_RC_ITCH_F_USAGE;
}

/************************************************************************
  @token@s: the @ command and text expansion.
************************************************************************/

PITCH__EXPORT(int,pitch_attokens_enable)(pitch * pp, bool on){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  pp->at.a[pp->at.n - 1].on = on;
  return 0;
}

PITCH__EXPORT(bool,pitch_attokens_enabled)(pitch const * pp){
  assert( pp->at.n );
  return pp->at.n ? pp->at.a[pp->at.n - 1].on : false;
}

PITCH__EXPORT(void,pitch_attokens_get)(pitch const * pp, bool * pOn,
                                       char const ** pzOpen,
                                       char const ** pzClose){
  pitch__at const * const at = pitch__at_cur(pp);
  if( pOn ) *pOn = at->on;
  if( pzOpen ) *pzOpen = at->open.z;
  if( pzClose ) *pzClose = at->close.z;
}

PITCH__EXPORT(int,pitch_attokens_delimiter_set)(pitch * pp,
                                                char const * zOpen,
                                                char const * zClose){
  pitch__delim dlO, dlC;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !zOpen && !zClose ){
    zOpen = PITCH_DEFAULT_AT_OPEN;
    zClose = PITCH_DEFAULT_AT_CLOSE;
  }else if( !zOpen || !zClose ){
    return pitch__delim_misuse(pp, "pitch_attokens_delimiter_set", NULL);
  }
  if( !pitch_delimiter_valid(zOpen, -1) ){
    return pitch__delim_misuse(pp, "pitch_attokens_delimiter_set", zOpen);
  }
  if( !pitch_delimiter_valid(zClose, -1) ){
    return pitch__delim_misuse(pp, "pitch_attokens_delimiter_set", zClose);
  }
  dlO.n = (unsigned char)strlen(zOpen);
  memcpy(dlO.z, zOpen, dlO.n + 1);
  dlC.n = (unsigned char)strlen(zClose);
  memcpy(dlC.z, zClose, dlC.n + 1);
  pp->at.a[pp->at.n - 1].open = dlO;
  pp->at.a[pp->at.n - 1].close = dlC;
  return 0;
}

/**
   Pushes at onto the @token@ state stack, or reports that the stack
   is full. Returns 0 or an error code.
*/
static int pitch__at_push(pitch * pp, pitch__at const * at){
  if( pp->at.n>=PITCH__AT_STACK ){
    return pitch__itch_errf(pp, "Too many pushed @token@ states "
                           "(limit: %d).", PITCH__AT_STACK - 1);
  }
  pp->at.a[pp->at.n++] = *at;
  return 0;
}

/** Pops the @token@ state stack. Returns 0 or an error code. */
static int pitch__at_pop(pitch * pp){
  if( pp->at.n<2 ){
    return pitch__itch_errf(pp, "@ pop without a matching push.");
  }
  --pp->at.n;
  return 0;
}

PITCH__EXPORT(int,pitch_attokens_push)(pitch * pp){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  return pitch__at_push(pp, pitch__at_cur(pp));
}

PITCH__EXPORT(int,pitch_attokens_pop)(pitch * pp){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  return pitch__at_pop(pp);
}

/**
   @ enabled
   @ delimiter
   @ ?push? ?on|off? ?delimiter OPEN CLOSE|default?
   @ pop

   The first two forms return "on" or "off", or "OPEN CLOSE". The
   third changes the current state, or pushes a changed copy of it.
*/
int pitch__cmd_at(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__at at = *pitch__at_cur(pp);
  bool push = false, gotOn = false, gotDelim = false;
  unsigned i = 1;
  int rc;
  if( 2==args->argc ){
    pitch__arg const * const a = &args->argv[1];
    if( pitch_arg_is(a, "pop") ){
      pitch__itch_errpos(pp, &a->tok);
      return pitch__at_pop(pp);
    }
    if( pitch_arg_is(a, "enabled") ){
      return pitch_result_set(pp, at.on ? "on" : "off", -1);
    }
    if( pitch_arg_is(a, "delimiter") ){
      pitch_b * const b = pitch_b_reuse(&pp->result.b);
      pitch_b_appendf(b, "%s %s", at.open.z, at.close.z);
      return b->rc ? pitch__err_setf(pp, b->rc, NULL) : 0;
    }
  }
  if( i<args->argc && pitch_arg_is(&args->argv[i], "push") ){
    push = true;
    ++i;
  }
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( !gotOn && (pitch_arg_is(a, "on") || pitch_arg_is(a, "off")) ){
      at.on = pitch_arg_is(a, "on");
      gotOn = true;
    }else if( !gotDelim && pitch_arg_is(a, "delimiter")
              && i+1<args->argc
              && pitch_arg_is(&args->argv[i+1], "default") ){
      static const pitch__delim dlAt[] = {
        { .n = sizeof(PITCH_DEFAULT_AT_OPEN)-1,
          .z = PITCH_DEFAULT_AT_OPEN },
        { .n = sizeof(PITCH_DEFAULT_AT_CLOSE)-1,
          .z = PITCH_DEFAULT_AT_CLOSE}
      };
      ++i;
      at.open = dlAt[0];
      at.close = dlAt[1];
      gotDelim = true;
    }else if( !gotDelim && pitch_arg_is(a, "delimiter")
              && i+2<args->argc ){
      rc = pitch__delim_from(pp, &args->argv[++i], &at.open);
      if( 0==rc ) rc = pitch__delim_from(pp, &args->argv[++i], &at.close);
      if( rc ) return rc;
      gotDelim = true;
    }else{
      return PITCH_RC_ITCH_F_USAGE;
    }
  }
  if( !gotOn && !gotDelim ) return PITCH_RC_ITCH_F_USAGE;
  if( push ){
    pitch__itch_errpos(pp, &args->argv[1].tok);
    return pitch__at_push(pp, &at);
  }
  pp->at.a[pp->at.n - 1] = at;
  return 0;
}

/**
   Returns the first position in [z,zEnd) at which dl occurs, or NULL.
*/
static unsigned char const * pitch__delim_find(unsigned char const * z,
                                              unsigned char const * zEnd,
                                              pitch__delim const * dl){
  for( ; (pitch_size_t)(zEnd - z) >= dl->n; ++z ){
    z = memchr(z, (unsigned char)dl->z[0], (size_t)(zEnd - z));
    if( !z || (pitch_size_t)(zEnd - z) < dl->n ) break;
    if( 0==memcmp(z, dl->z, dl->n) ) return z;
  }
  return NULL;
}

/**
   Makes zAt, in dx's input, the position for the next Itch error
   message. Returns the tokenizer to pass to pitch__dx_errpos_end()
   afterwards.
*/
static pitch__tizer * pitch__dx_errpos(pitch * pp, pitch__dx * dx,
                                     unsigned char const * zAt){
  pitch__tizer * const up = pp->eval.tz;
  pp->eval.tz = &dx->tz;
  pitch__tizer_errpos_set(&dx->tz, zAt);
  return up;
}

/** Undoes pitch__dx_errpos(). */
static void pitch__dx_errpos_end(pitch * pp, pitch__dx * dx,
                                pitch__tizer * up){
  pitch__tizer_errpos_set(&dx->tz, NULL);
  pp->eval.tz = up;
}

/**
   Evaluates [z,z+n) of dx's input, the script of the @[...]@ or
   @{...}@ call whose opener is at zO, as Itch. If bEmit, it outputs
   the result, else it discards it.
*/
static int pitch__dx_call(pitch * pp, pitch__dx * dx,
                         unsigned char const * zO,
                         unsigned char const * z, pitch_size_t n,
                         bool bEmit){
  pitch__tizer * const up = pp->eval.tz;
  int rc;
  /* With dx's input as the enclosing script, error positions are
     positions in that input, and a stack trace names the call. */
  pp->eval.tz = &dx->tz;
  pitch__tizer_errpos_set(&dx->tz, zO);
  rc = pitch__eval(pp, NULL, (char const *)z, (pitch_strlen_t)n);
  switch( rc ){
    case PITCH_RC_ITCH_BREAK:
    case PITCH_RC_ITCH_CONTINUE:
      rc = pitch__itch_err_brc(pp, rc, NULL, (char const *)z, n,
                              "%s used outside of a loop.");
      break;
    case PITCH_RC_ITCH_RETURN:
      rc = pitch__itch_errf(pp, "return used outside of a lambda.");
      break;
    default:
      break;
  }
  pitch__tizer_errpos_set(&dx->tz, NULL);
  pp->eval.tz = up;
  if( 0==rc ){
    if( bEmit ) rc = pitch__out(pp, pp->result.b.mem, pp->result.b.used);
    if( 0==rc ) pitch_b_reuse(&pp->result.b);
  }
  return rc;
}

/**
   Outputs the text [z,z+n) of dx's input, expanding its @token@s
   according to the current @token@ state. A token, delimiters
   included, must be on one line. An opener with no closer on its line
   is output as-is. A call, @[script]@ or @{script}@, may span lines.
*/
static int pitch__dx_text(pitch * pp, pitch__dx * dx,
                         unsigned char const * z, pitch_size_t n){
  unsigned char const * const zEnd = z + n;
  unsigned char const * zFlush = z;
  pitch_b val = pitch_b_empty;
  int rc = 0;
  while( 0==rc && z<zEnd ){
    /* Looked up anew each time, since a call may change it. */
    pitch__at const * const at = pitch__at_cur(pp);
    unsigned char const * zEol, * zO, * zK, * zC;
    if( !at->on ) break;
    zEol = memchr(z, '\n', (size_t)(zEnd - z));
    zEol = zEol ? zEol : zEnd;
    zO = pitch__delim_find(z, zEol, &at->open);
    if( !zO ){
      z = zEol + (zEol<zEnd);
      continue;
    }
    zK = zO + at->open.n;
    if( zK<zEol && ('['==*zK || '{'==*zK) ){
      /* @[script]@ outputs the script's result, @{script}@ does not. */
      unsigned char const * zB = zK;
      bool const bEmit = '['==*zK;
      char const * const zPair = bEmit ? "[]" : "{}";
      pitch__tizer * up;
      /* Output the text before it, even if it fails. */
      rc = pitch__out(pp, zFlush, (pitch_size_t)(zO - zFlush));
      if( rc ) break;
      zFlush = zO;
      if( 0==pitch__find_closing(&zB, zEnd) ){
        z = zB + 1;
        if( (pitch_size_t)(zEnd - z) >= at->close.n
            && 0==memcmp(z, at->close.z, at->close.n) ){
          z += at->close.n;
          rc = pitch__dx_call(pp, dx, zO, zK + 1,
                             (pitch_size_t)(zB - zK - 1), bEmit);
          zFlush = z;
          continue;
        }
        up = pitch__dx_errpos(pp, dx, zB);
        rc = pitch__itch_errf(pp, "Expecting %s after the %c of a "
                             "%s%c...%c%s call.", at->close.z, zPair[1],
                             at->open.z, zPair[0], zPair[1],
                             at->close.z);
      }else{
        up = pitch__dx_errpos(pp, dx, zO);
        rc = pitch__itch_errf(pp, "No closing %c found for this "
                             "%s%c...%c%s call.", zPair[1], at->open.z,
                             zPair[0], zPair[1], at->close.z);
      }
      pitch__dx_errpos_end(pp, dx, up);
      break;
    }
    zC = pitch__delim_find(zK, zEol, &at->close);
    if( !zC ){
      z = zEol + (zEol<zEnd);
      continue;
    }
    z = zC + at->close.n;
    rc = zC==zK
      ? PITCH_RC_NOT_FOUND
      : pitch__var_get(pp, pitch__frame_ABS, 0, (char const *)zK,
                      (pitch_strlen_t)(zC - zK), pitch_b_reuse(&val));
    if( 0==rc ){
      rc = pitch__out(pp, zFlush, (pitch_size_t)(zO - zFlush));
      if( 0==rc ) rc = pitch__out(pp, val.mem, val.used);
      zFlush = z;
    }else if( PITCH_RC_NOT_FOUND!=rc ){
      break;
    }else{
      /* Output the text before the token, as for a failed directive,
         then report the error at the token. */
      pitch__tizer * up;
      rc = pitch__out(pp, zFlush, (pitch_size_t)(zO - zFlush));
      if( rc ) break;
      up = pitch__dx_errpos(pp, dx, zO);
      rc = zC==zK
        ? pitch__itch_errf(pp, "Empty token: %s%s",
                          at->open.z, at->close.z)
        : pitch__itch_errf(pp, "Undefined token: %.*s",
                          (int)(z - zO), (char const *)zO);
      pitch__dx_errpos_end(pp, dx, up);
    }
  }
  if( 0==rc ) rc = pitch__out(pp, zFlush, (pitch_size_t)(zEnd - zFlush));
  pitch_b_clear(&val);
  return rc;
}

/************************************************************************
  #include
************************************************************************/

/** The maximum number of nested inputs, the outermost one included. */
#define PITCH__INCLUDE_MAX 32

static int pitch__process(pitch * pp, char const * zName,
                         unsigned char const * zIn, pitch_strlen_t nIn,
                         pitch__delim const * dl, bool bText);

/**
   Reads the file named by path into buf. If buf is NULL, it only
   checks that the file can be read, reading at most one byte. Returns
   0 or an error code, without setting pp's result.
*/
static int pitch__dx_include_try(pitch_b const * path, pitch_b * buf){
  FILE * fp;
  int rc;
  if( path->rc ) return path->rc;
  /* Not pitch__fopen(): it would take "-" to mean stdin. */
  fp = fopen((char const *)path->mem, "rb");
  if( !fp ) return pitch_errno_rc(errno, PITCH_RC_IO);
  if( buf ){
    rc = pitch_b_fill_from_FILE(pitch_b_reuse(buf), fp);
  }else{
    /* fopen() succeeds for directories on some platforms, but reading
       from one fails. */
    rc = (EOF==getc(fp) && ferror(fp))
      ? pitch_errno_rc(errno, PITCH_RC_IO) : 0;
  }
  fclose(fp);
  return rc;
}

pitch_size_t pitch__input_dir(pitch const * pp, char const ** pz){
  char const * const zFrom = pp->src
    ? pp->src->zName
    : (pp->eval.tz ? pitch__tizer_name(pp->eval.tz) : NULL);
  char const * const zSlash = zFrom ? strrchr(zFrom, '/') : NULL;
  *pz = zFrom;
  return zSlash ? (pitch_size_t)(zSlash - zFrom + 1) : 0;
}

/**
   Resolves include's file name argument a into path and reads that
   file into buf (or, if buf is NULL, only checks that it is readable,
   for include -resolve). An absolute name is used as-is. A relative one is
   looked for relative to the directory of the innermost source (see
   pitch__src), or outside of one, of the Itch script being
   evaluated. If that name has no directory part (e.g. "-e"), that is
   the current directory. After that, it is looked for in each of
   pp->inclDirs. Returns 0 or an error code.
*/
static int pitch__dx_include_read(pitch * pp, pitch__arg const * a,
                                 pitch_b * path, pitch_b * buf){
  bool const isAbs = '/'==a->z[0];
  char const * zFrom = NULL;
  pitch_size_t const nDir = isAbs ? 0 : pitch__input_dir(pp, &zFrom);
  int rc;
  pitch__itch_errpos(pp, &a->tok);
  if( !a->n ) return pitch__itch_errf(pp, "Empty file name.");
  pitch_b_reuse(path);
  if( nDir ) pitch_b_append(path, zFrom, (pitch_strlen_t)nDir);
  pitch_b_append(path, a->z, (pitch_strlen_t)a->n);
  rc = pitch__dx_include_try(path, buf);
  if( PITCH_RC_NOT_FOUND==rc && !isAbs && pp->inclDirs.used ){
    /* path keeps the first candidate's name for the error message. */
    char const * z = (char const *)pp->inclDirs.mem;
    char const * const zEnd = z + pp->inclDirs.used;
    pitch_b alt = pitch_b_empty;
    for( ; PITCH_RC_NOT_FOUND==rc && z<zEnd; z += strlen(z) + 1 ){
      pitch_b_appendf(pitch_b_reuse(&alt), "%s/%.*s", z, (int)a->n, a->z);
      rc = pitch__dx_include_try(&alt, buf);
    }
    if( 0==rc ) pitch_b_swap(path, &alt);
    pitch_b_clear(&alt);
  }
  if( rc ){
    return PITCH_RC_OOM==rc
      ? pitch__err_setf(pp, rc, NULL)
      : pitch__itch_errf(pp, "Cannot read %s: %s", (char const *)path->mem,
                        pitch_rc_cstr(rc));
  }
  return 0;
}

PITCH__EXPORT(int,pitch_include_dir_add)(pitch * pp, char const * zDir){
  pitch_size_t n = zDir ? strlen(zDir) : 0;
  char const * z;
  char const * zEnd;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  while( n>1 && '/'==zDir[n-1] ) --n;
  if( !n ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_include_dir_add(): "
                          "%s directory name.", zDir ? "empty" : "NULL");
  }
  z = (char const *)pp->inclDirs.mem;
  zEnd = z + pp->inclDirs.used;
  for( ; z && z<zEnd; z += strlen(z) + 1 ){
    if( n==strlen(z) && 0==memcmp(z, zDir, n) ) return 0;
  }
  pitch_b_append(&pp->inclDirs, zDir, (pitch_strlen_t)n);
  pitch_b_appendch(&pp->inclDirs, 0);
  return pp->inclDirs.rc ? pitch__err_setf(pp, pp->inclDirs.rc, NULL) : 0;
}

/**
   include ?-raw|-eval|-resolve|-delimiter DELIM|default? FILE...

   Processes each FILE as if its contents were in place of the
   directive, starting with the given delimiter, if any, else the
   current one. With -raw, uses them as-is instead. As a directive it
   emits the output, else it returns it. With -resolve, it instead
   returns the resolved name of its one FILE. See doc/itch.md.
*/
/**
   Evaluates script buf, the contents of the file named zPath, in the
   current frame for include -eval, with zPath as the innermost
   source. A return in it ends it successfully, its value becoming
   the result. A break or continue which escapes it is an error.
   Returns 0 or an error code.
*/
static int pitch__include_eval(pitch * pp, char const * zPath,
                              pitch_b const * buf){
  char const * const z = buf->used ? (char const *)buf->mem : "";
  pitch__src src = {.up = pp->src, .zName = zPath};
  int rc;
  pp->src = &src;
  rc = pitch__eval(pp, zPath, z, (pitch_strlen_t)buf->used);
  pp->src = src.up;
  switch( rc ){
    case PITCH_RC_ITCH_RETURN:
      pp->result.code = 0;
      rc = 0;
      break;
    case PITCH_RC_ITCH_BREAK:
    case PITCH_RC_ITCH_CONTINUE:
      rc = pitch__itch_err_brc(pp, rc, zPath, z, buf->used,
                              "%s used outside of a loop.");
      break;
    default:
      break;
  }
  return rc;
}

int pitch__cmd_include(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__delim dl;
  bool raw = false, bDelim = false, bEval = false, bResolve = false;
  unsigned i = 1;
  pitch_b path = pitch_b_empty, buf = pitch_b_empty, got = pitch_b_empty;
  pitch_outputer const oldOut = pp->out;
  int rc = pitch__cmd_unsafe_check(args, pitch_ctor_F_NO_INCLUDE);
  if( rc ) return rc;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-raw") ){
      raw = true;
    }else if( pitch_arg_isflag(a, "-eval") ){
      bEval = true;
    }else if( pitch_arg_isflag(a, "-resolve") ){
      bResolve = true;
    }else if( pitch_arg_isflag(a, "-delimiter") ){
      if( ++i>=args->argc ) return PITCH_RC_ITCH_F_USAGE;
      rc = pitch__dx_delim_from(pp, &args->argv[i], &dl);
      if( rc ) return rc;
      bDelim = true;
    }else if( pitch_arg_flaglike(a) ){
      return pitch_arg_badflag(args, a);
    }else{
      break;
    }
  }
  if( i>=args->argc ) return PITCH_RC_ITCH_F_USAGE;
  if( (raw + bDelim + bEval + bResolve) > 1 ){
    pitch__itch_errpos(pp, &args->argv[1].tok);
    return pitch__itch_errf(pp, "Only one of -raw, -eval, -resolve, "
                           "and -delimiter may be used.");
  }
  if( bResolve ){
    if( i+1 < args->argc ){
      pitch__itch_errpos(pp, &args->argv[i+1].tok);
      return pitch__itch_errf(pp, "-resolve takes only one FILE.");
    }
    rc = pitch__dx_include_read(pp, &args->argv[i], &path, NULL);
    if( 0==rc ){
      rc = pitch_result_set(pp, (char const *)path.mem,
                           (pitch_strlen_t)path.used);
    }
    pitch_b_clear(&path);
    return rc;
  }
  if( !args->isDirective && !bEval ){
    /* Collect the output to return it. */
    pitch_outputer bo = pitch_outputer_empty;
    bo.out = pitch_output_f_b;
    bo.state = &got;
    pp->out = bo;
  }
  for( ; 0==rc && i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    rc = pitch__dx_include_read(pp, a, &path, &buf);
    if( rc ) break;
    if( raw || bEval ){
      /* Others are checked by pitch__process(). */
      rc = pitch__nul_check(pp, (char const *)path.mem, buf.mem, buf.used);
      if( rc ) break;
    }
    if( raw ){
      rc = pitch__out(pp, buf.mem, buf.used);
      continue;
    }
    unsigned n = 0;
    for( pitch__src const * src = pp->src; src; src = src->up ){
      if( 0==strcmp(src->zName, (char const *)path.mem) ){
        rc = pitch__itch_errf(pp, "Recursive include of file: %s",
                             (char const *)path.mem);
        break;
      }
      ++n;
    }
    if( 0==rc && n>=PITCH__INCLUDE_MAX ){
      rc = pitch__itch_errf(pp, "Too many nested includes (limit: %d).",
                           PITCH__INCLUDE_MAX - 1);
    }
    if( rc ) break;
    if( bEval ){
      rc = pitch__include_eval(pp, (char const *)path.mem, &buf);
    }else{
      rc = pitch__process(pp, (char const *)path.mem,
                         buf.used ? buf.mem : (unsigned char const *)"",
                         (pitch_strlen_t)buf.used, bDelim ? &dl : NULL,
                         false);
    }
  }
  if( !args->isDirective && !bEval ){
    pp->out = oldOut;
    if( 0==rc && got.rc ) rc = pitch__err_setf(pp, got.rc, NULL);
    if( 0==rc ){
      rc = pitch_result_set(pp, (char const *)got.mem,
                           (pitch_strlen_t)got.used);
    }
  }
  pitch_b_clear(&path);
  pitch_b_clear(&buf);
  pitch_b_clear(&got);
  return rc;
}

/************************************************************************
  Built-in directives. Itch commands may also be used as directives:
  see pitch__eval_directive().
************************************************************************/

/**
   The // directive, a comment, and the pragma directive, a
   placeholder for pragmas added as needed. Both ignore their
   arguments.
*/
static int pitch__dx_comment(pitch__cmd_args const * args){
  (void)args;
  return 0;
}

/************************************************************************
  base64
************************************************************************/


/**
   base64 -f FILE
   #base64 <<|<<<
   ...
   #/base64

   Encodes FILE's contents, or the block's output, as base64. As a
   directive it emits the result. See
   doc/itch.md.
*/
int pitch__cmd_base64(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch_b in = pitch_b_empty;
  pitch_b enc = pitch_b_empty;
  unsigned nMark = 0;
  int rc = pitch__dx_block_mark(args, &nMark);
  if( rc ) return rc;
  if( nMark ){
    pitch__dx_block blk = {.azClosers = NULL};
    if( 2!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
    rc = pitch__dx_capture(args, &blk, &in);
    if( 0==rc && 3==nMark ) pitch_chomp(in.mem, &in.used);
  }else if( args->argc>1 && pitch_arg_isflag(&args->argv[1], "-f") ){
    pitch__arg const * const a = &args->argv[2];
    FILE * fp;
    if( 3!=args->argc ) return PITCH_RC_ITCH_F_USAGE;
    rc = pitch_arg_err_if_sandboxed(pp, &args->argv[1]);
    if( rc ) return rc;
    pitch__itch_errpos(pp, &a->tok);
    if( !a->n ) return pitch__itch_errf(pp, "Empty file name.");
    /* Not pitch__fopen(): it would take "-" to mean stdin. */
    fp = fopen(a->z, "rb");
    rc = fp ? pitch_b_fill_from_FILE(&in, fp) : pitch_errno_rc(errno, PITCH_RC_IO);
    if( fp ) fclose(fp);
    if( rc ){
      rc = PITCH_RC_OOM==rc
        ? pitch__err_setf(pp, rc, NULL)
        : pitch__itch_errf(pp, "Cannot read %s: %s", a->z,
                          pitch_rc_cstr(rc));
    }
  }else if( args->argc>1 && pitch_arg_flaglike(&args->argv[1]) ){
    return pitch_arg_badflag(args, &args->argv[1]);
  }else{
    return PITCH_RC_ITCH_F_USAGE;
  }
  if( 0==rc ){
    pitch_b * const out = args->isDirective
      ? &enc : pitch_b_reuse(&pp->result.b);
    rc = pitch__b_base64(out, in.mem, in.used);
    if( rc ) rc = pitch__err_setf(pp, rc, NULL);
    else if( args->isDirective && enc.used ){
      rc = pitch__out(pp, enc.mem, enc.used);
    }
  }
  pitch_b_clear(&in);
  pitch_b_clear(&enc);
  return rc;
}

pitch__cmd const * pitch__dx_search(pitch const * pp, char const * z,
                                  pitch_size_t n){
  /**
     The built-in directives. A closing or separating directive of a
     block has, as its state, the name of the block's opener, and no
     other directive has a state. pitch__dx_close() and pitch__dx_skip()
     rely on that.

     These entries do not go through pitch__cmd_add(), so they get no
     automatic closer: a block directive here needs a hand-written
     /NAME entry (and any separators, e.g. else or test:expect), each
     with pitch__dx_dangling() or a separator callback, and the opener
     names its closers itself (e.g. azDefineClosers). Only commands
     registered via pitch__cmd_add() with pitch_cmd_F_BLOCK (e.g. eval,
     set, and client commands) get a generated /NAME closer
     (pitch__cmd_closer_new()), which the end of this function finds.

     The flags here are also not validated as pitch_cmd_add()
     validates them: e.g. define has pitch_cmd_F_RAW_BLOCK without
     pitch_cmd_F_BLOCK, which is harmless because skipping checks
     pitch_cmd_F_RAW_BLOCK first.
  */
  static const pitch__cmd aDirectives[] = {
    {.zName = "//", .nName = 2, .f = pitch__dx_comment, .arity = -1,
     .flags = pitch_cmd_F_RAW_LINE, .zUsage = "?anything?"},
    {.zName = "/define", .nName = 7, .f = pitch__dx_dangling, .arity = -1,
     .flags = pitch_cmd_F_RAW_LINE, .state = (void*)"define",
     .zUsage = "?anything?"},
    {.zName = "/if", .nName = 3, .f = pitch__dx_dangling, .arity = -1,
     .flags = pitch_cmd_F_RAW_LINE, .state = (void*)"if",
     .zUsage = "?anything?"},
    {.zName = "/test", .nName = 5, .f = pitch__dx_dangling, .arity = -1,
     .flags = pitch_cmd_F_RAW_LINE, .state = (void*)"test",
     .zUsage = "?anything?"},
    {.zName = "define", .nName = 6, .f = pitch__dx_define, .arity = -1,
     .flags = pitch_cmd_F_RAW_BLOCK,
     .zUsage = "?-?? ?-chomp...? ?-raw? NAME ?VALUE|<<|<<<?"},
    {.zName = "elif", .nName = 4, .f = pitch__dx_elif, .arity = -1,
     .flags = pitch_cmd_F_NO_INTERPOLATE, .state = (void*)"if",
     .zUsage = "expression..."},
#if PITCH__ELIF_ELSEIF
    /* Integrating this is proving rather more difficult than it needs
       to be, largely because of annoyingly precise, hard-coded error
       string checks in machine-generated tests. */
    {.zName = "elseif", .nName = 6, .f = pitch__dx_elif, .arity = -1,
     .flags = pitch_cmd_F_NO_INTERPOLATE, .state = (void*)"if",
     .zUsage = "alias for elif"},
#endif
    {.zName = "else", .nName = 4, .f = pitch__dx_else, .arity = 0,
     .state = (void*)"if", .zUsage = ""},
    {.zName = "if", .nName = 2, .f = pitch__dx_if, .arity = -1,
     .flags = pitch_cmd_F_NO_INTERPOLATE | pitch_cmd_F_BLOCK_ALWAYS,
     .zUsage = "expression..."},
    {.zName = "pragma", .nName = 6, .f = pitch__dx_comment, .arity = -1,
     .flags = pitch_cmd_F_NO_INTERPOLATE, .zUsage = "?arg...?"},
    {.zName = "undef", .nName = 5, .f = pitch__dx_undef, .arity = -1,
     .zUsage = "NAME..."}
  };
  unsigned const nD = sizeof(aDirectives)/sizeof(aDirectives[0]);
  for( unsigned i = 0; i < nD; ++i ){
    pitch__cmd const * const d = &aDirectives[i];
    if( n==d->nName && 0==memcmp(z, d->zName, n) ) return d;
  }
  if( n>1 && '/'==z[0] ){
    /* The closer of a command which takes a << block. */
    pitch__cmd const * const c = pitch__cmd_search(pp, z + 1, n - 1);
    if( c && c->closer ) return c->closer;
  }
  return NULL;
}

/************************************************************************
  The directive loop.
************************************************************************/

/**
   Processes the directive which starts at z (just after the
   delimiter) in dx's input, setting dx->zPos to just past its line
   (or further, for a block directive).
*/
static int pitch__dx_line(pitch * pp, pitch__dx * dx, unsigned char const * z){
  unsigned char const * const zEnd = dx->tz.zEnd;
  unsigned char const * zName = 0;
  pitch_size_t nName = 0;
  pitch__cmd const * d;
  pitch__tizer tz;
  int rc;
  pitch__dx_name(z, zEnd, &zName, &nName);
  d = pitch__dx_search(pp, (char const *)zName, nName);
  if( d && (d->flags & pitch_cmd_F_RAW_LINE) ){
    pitch__tizer * const up = pp->eval.tz;
    unsigned char const * const zEol = pitch__dx_eol_raw(zName + nName, zEnd);
    pitch__arg const arg = {
      .z = d->zName, .n = d->nName,
      .tok = {.z = zName, .n = d->nName, .zInner = 0, .nInner = 0,
              .ttype = pitch__tt_Word, .needsInterp = false}
    };
    pitch__cmd_args const args = {
      .pp = pp, .cmd = d, .argc = 1, .argv = &arg, .isDirective = true
    };
    /* A tokenizer for the line, only for error positions. */
    pitch__tizer_init(&tz, dx->tz.err, z, (pitch_strlen_t)(zEol - z));
    tz.parent = &dx->tz;
    tz.up = up;
    dx->zPos = zEol;
    pp->eval.tz = &tz;
    pitch_err_reset(pp);
    rc = d->f(&args);
    pp->eval.tz = up;
    if( 0==rc ) pitch_b_reuse(&pp->result.b);
    return rc;
  }
  /* A tokenizer skips leading newlines, so it would take a name from
     a later line. For a line with no name, hand it only that line's
     spaces, for the error report. */
  pitch__tizer_init(&tz, dx->tz.err, z,
                   (pitch_strlen_t)((nName ? zEnd : zName) - z));
  tz.parent = &dx->tz;
  rc = pitch__eval_directive(pp, &tz);
  if( dx->zPos < tz.zPos ) dx->zPos = tz.zPos;
  return rc;
}

int pitch__dx_run(pitch * pp, pitch__dx * dx){
  unsigned char const * const zEnd = dx->tz.zEnd;
  unsigned char const * z = dx->zPos;
  unsigned char const * zFlush = z;
  int rc = 0;
  dx->stop = false;
  while( 0==rc && z<zEnd ){
    unsigned char const * zD = 0, * zEol = 0;
    if( pitch__dx_is_directive(pp, z, zEnd, &zD, &zEol) ){
      /* Spaces before the delimiter are not output. */
      rc = pitch__dx_text(pp, dx, zFlush, (pitch_size_t)(z - zFlush));
      dx->zPos = z;
      if( 0==rc ) rc = pitch__dx_line(pp, dx, zD);
      z = zFlush = dx->zPos;
      if( dx->stop ) break;
    }else{
      z = zEol;
    }
  }
  if( 0==rc && !dx->stop ){
    rc = pitch__dx_text(pp, dx, zFlush, (pitch_size_t)(zEnd - zFlush));
    dx->zPos = zEnd;
  }
  dx->stop = false;
  return rc;
}

/**
   Processes [zIn,zIn+nIn) (to its NUL if nIn is negative) as a new
   input named zName, which must outlive it, starting with delimiter
   *dl if dl is not NULL. If bText, the whole input is text: it has no
   directives, only @token@s. Restores the delimiter and @token@ state
   stacks afterwards.
*/
static int pitch__process(pitch * pp, char const * zName,
                         unsigned char const * zIn, pitch_strlen_t nIn,
                         pitch__delim const * dl, bool bText){
  pitch__dx dx;
  pitch__src src;
  /* Delimiter changes last only until the end of the input. */
  unsigned const nDelim = pp->delim.n;
  pitch__delim const dlTop = pp->delim.a[nDelim - 1];
  /* So do @token@ state changes. */
  unsigned const nAt = pp->at.n;
  pitch__at const atTop = pp->at.a[nAt - 1];
  int rc;
  if( nIn>0 && (rc = pitch__nul_check(pp, zName, zIn,
                                      (pitch_size_t)nIn)) ){
    return rc;
  }
  if( dl ) pp->delim.a[nDelim - 1] = *dl;
  memset(&dx, 0, sizeof(dx));
  pitch__tizer_init(&dx.tz, &pp->eval.tzErr, zIn, nIn);
  dx.tz.name = zName;
  dx.zPos = dx.tz.zBegin;
  dx.up = pp->dx;
  pp->dx = &dx;
  src.up = pp->src;
  src.zName = zName;
  pp->src = &src;
  rc = bText
    ? pitch__dx_text(pp, &dx, dx.tz.zBegin,
                    (pitch_size_t)(dx.tz.zEnd - dx.tz.zBegin))
    : pitch__dx_run(pp, &dx);
  pp->src = src.up;
  pp->dx = dx.up;
  pp->delim.n = nDelim;
  pp->delim.a[nDelim - 1] = dlTop;
  pp->at.n = nAt;
  pp->at.a[nAt - 1] = atTop;
  return rc;
}

PITCH__EXPORT(int,pitch_process)(pitch * pp, char const * zName,
                                 char const * zIn,
                                 pitch_strlen_t nIn){
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !zIn ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_process(): "
                          "NULL input.");
  }
  rc = pitch__process(pp, zName ? zName : "<unnamed>",
                     (unsigned char const *)zIn, nIn, NULL, false);
  /* Flush even after an error, so that the output up to the error is
     not held back. */
  if( pitch_outputer_flush(&pp->out) && 0==rc ){
    rc = pitch__err_setf(pp, PITCH_RC_IO, "Error flushing output "
                        "channel%s%s.", pp->out.name ? " " : "",
                        pp->out.name ? pp->out.name : "");
  }
  pitch__itch_trace_append(pp, rc);
  return rc;
}

PITCH__EXPORT(int,pitch_process_FILE)(pitch * pp, char const * zName,
                                      pitch_FILE * fp){
  pitch_b in = pitch_b_empty;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !fp ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_process_FILE(): "
                          "NULL FILE.");
  }
  if( !zName ) zName = "<unnamed>";
  rc = pitch_b_fill_from_FILE(&in, fp);
  if( rc ){
    rc = PITCH_RC_OOM==rc
      ? pitch__err_setf(pp, rc, NULL)
      : pitch__err_setf(pp, rc, "Error reading %s: %s", zName,
                       pitch_rc_cstr(rc));
  }else{
    rc = pitch_process(pp, zName, in.mem ? (char const *)in.mem : "",
                       (pitch_strlen_t)in.used);
  }
  pitch_b_clear(&in);
  return rc;
}


/************************************************************************
  The public API for client-defined commands (see pitch.h).
************************************************************************/

PITCH__EXPORT(int,pitch_dx_block)(pitch_args const * args, pitch_b * out,
                                  bool * pHas){
  pitch * const pp = args->pp;
  unsigned nMark = 0;
  int rc;
  *pHas = false;
  if( !(args->cmd->flags & pitch_cmd_F_BLOCK) ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_dx_block(): "
                          "requires pitch_cmd_F_BLOCK.");
  }
  rc = pitch__dx_block_mark(args, &nMark);
  if( rc ) return rc;
  if( !nMark && !((args->cmd->flags & pitch_cmd_F_BLOCK_ALWAYS)
                  && args->isDirective && pp->dx) ){
    return 0;
  }
  {
    pitch_b got = pitch_b_empty;
    pitch__dx_block blk = {.azClosers = NULL};
    rc = pitch__dx_capture(args, &blk, &got);
    if( 0==rc && 3==nMark ) pitch_chomp(got.mem, &got.used);
    if( 0==rc && got.used ){
      if( !out ){
        rc = pitch__out(pp, got.mem, got.used);
      }else if( pitch_b_append(out, got.mem, got.used) ){
        rc = pitch__err_setf(pp, out->rc, NULL);
      }
    }
    pitch_b_clear(&got);
  }
  if( 0==rc ) *pHas = true;
  return rc;
}

PITCH__EXPORT(int,pitch_dx_heredoc)(pitch_args const * args,
                                    unsigned char const ** pz,
                                    pitch_size_t * pn, bool * pHas){
  unsigned nMark = 0;
  int rc;
  *pHas = false;
  if( !(args->cmd->flags & pitch_cmd_F_RAW_BLOCK) ){
    return pitch__err_setf(args->pp, PITCH_RC_MISUSE, "pitch_dx_heredoc(): "
                          "requires pitch_cmd_F_RAW_BLOCK.");
  }
  rc = pitch__dx_block_mark(args, &nMark);
  if( rc || !nMark ) return rc;
  rc = pitch__dx_heredoc_raw(args, pz, pn);
  if( 0==rc ){
    if( 3==nMark ) pitch_chomp(*pz, pn);
    *pHas = true;
  }
  return rc;
}

PITCH__EXPORT(int,pitch_out)(pitch * pp, void const * z, pitch_size_t n){
  return pitch__out(pp, z, n);
}

PITCH__EXPORT(int,pitch_out_expand)(pitch * pp, char const * zName, char const * z,
                                    pitch_strlen_t n){
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !z ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_out_expand(): "
                          "NULL input.");
  }
  rc = pitch__process(pp, zName ? zName : "<unnamed>",
                     (unsigned char const *)z, n, NULL, true);
  pitch__itch_trace_append(pp, rc);
  return rc;
}

int pitch_outf(pitch * pp, char const * fmt, ...){
  pitch_b b = pitch_b_empty;
  va_list va;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  va_start(va, fmt);
  pitch_b_appendfv(&b, fmt, va);
  va_end(va);
  rc = b.rc ? pitch__err_setf(pp, b.rc, NULL) : pitch__out(pp, b.mem, b.used);
  pitch_b_clear(&b);
  return rc;
}

PITCH__EXPORT(char const *,pitch_delimiter_get)(pitch const * pp){
  return pitch__delim_cur(pp)->z;
}

#undef PITCH__ELIF_ELSEIF
/* end file: dx.c */
/* begin file: error.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
/* Pedantic license note: much of this code originated in libfossil
   and was ported here, relicensed, by the same person who put it in
   libfossil. */
#include <assert.h>
#include <limits.h> /* LONG_MAX on darwin */
#include <string.h> /* strlen() */
#include <stddef.h> /* NULL on linux */
#include <errno.h>

const pitch_error pitch_error_empty = pitch_error_empty_m;

PITCH__EXPORT(void,pitch_error_clear)( pitch_error * const err ){
  if( err ){
    pitch_b_clear(&err->msg);
    *err = pitch_error_empty;
  }
}

PITCH__EXPORT(void,pitch_error_reset)( pitch_error * const err ){
  if( err ){
    err->code = 0;
    pitch_b_reuse(&err->msg);
  }
}

PITCH__EXPORT(int,pitch_error_copy)( pitch_error const * const src,
                                     pitch_error * const dest ){
  if(!src || !dest || src==dest) return PITCH_RC_MISUSE;
  else {
    int rc = 0;
    pitch_b_reuse(&dest->msg);
    dest->code = src->code;
    if(PITCH_RC_OOM!=src->code){
      rc = pitch_b_append( &dest->msg, src->msg.mem, src->msg.used );
    }
    return rc;
  }
}

PITCH__EXPORT(void,pitch_error_propagate)( pitch_error * const lower,
                                           pitch_error * const higher ){
  if( lower != higher ){
    pitch_error const err = *lower;
    *lower = *higher;
    pitch_error_reset(lower);
    *higher = err;
  }
}

int pitch_error_setfv( pitch_error * const err, int code, char const * fmt,
                       va_list args ){
  int rc = code;
  if( err ){
    pitch_b_reuse(&err->msg);
    if((err->code = code) && PITCH_RC_OOM!=code){
      int rc2;
      if(fmt) rc2 = pitch_b_appendfv(&err->msg, fmt, args);
      else rc2 = pitch_b_appendf(&err->msg, "pitch_rc_e #%d: %s",
                               code, pitch_rc_cstr(code));
      if(rc2) rc = err->code = rc2;
    }
  }
  return rc;
}

int pitch_error_setf( pitch_error * const err, int code, char const * fmt,
                      ... ){
  int rc = code;
  if( err ){
    va_list args;
    va_start(args,fmt);
    rc = pitch_error_setfv(err, code, fmt, args);
    va_end(args);
  }
  return rc;
}

PITCH__EXPORT(int,pitch_error_set)(pitch_error * const err, int code, char const * msg,
                                   pitch_strlen_t n){
  int rc = code;
  if( err ){
    pitch_b_reuse(&err->msg);
    if( rc && pitch_b_append(&err->msg, msg, n) ){
      rc = err->msg.rc;
    }
    err->code = rc;
  }
  return rc;
}



PITCH__EXPORT(int,pitch_error_get)(pitch_error const * const err, char const ** str,
                                    pitch_size_t * const len){
  if(str) *str = err->msg.used
            ? (char const *)err->msg.mem
            : NULL;
  if(len) *len = err->msg.used;
  return err->code;
}
/* end file: error.c */
/* begin file: expr.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the expression evaluator: a small
** precedence-climbing (Pratt-style) parser which evaluates as it
** parses, without building an AST.
**
** Values are 64-bit integers or strings. There is no floating point.
** Integer arithmetic wraps (two's complement) rather than invoking
** undefined behavior.
*/
#include <assert.h>
#include <string.h>

bool pitch__truthy(char const * z, pitch_size_t n){
  switch( n ){
    case 0: return false;
    case 1: return '0'!=*z;
    default: return true;
  }
}

/** Operator IDs. */
enum pitch__xop {
  XOp_none = 0,
  XOp_or, XOp_and, XOp_not, XOp_bang, XOp_defined,
  XOp_eq, XOp_ne, XOp_glob, XOp_notGlob, XOp_in, XOp_notIn,
  XOp_lt, XOp_le, XOp_gt, XOp_ge,
  XOp_bor, XOp_bxor, XOp_band, XOp_shl, XOp_shr,
  XOp_plus, XOp_minus, XOp_mul, XOp_div, XOp_mod,
  /* Prefix bitwise negation. */
  XOp_bnot,
  /* Recognized but intentionally unsupported operators. */
  XOp_unsupported
};

/**
   Binding powers, loosest to tightest. Binary operators parse their
   RHS at their own power (left-associative). Prefix "not" parses its
   operand at BP_NOT, so it covers comparisons (SQL-style: "not a = 3"
   is "not (a = 3)"). Prefix "!", "-", "~", and "defined" parse their
   operand at BP_PREFIX, so they bind only to the next operand
   (C-style).

   The bitwise operators bind more tightly than comparisons (as in
   Python, unlike C), so "x & 1 == 0" is "(x & 1) == 0".
*/
enum {
  BP_NONE = 0,
  BP_OR,
  BP_AND,
  BP_NOT,
  BP_EQ,
  BP_REL,
  BP_BOR,
  BP_BXOR,
  BP_BAND,
  BP_SHIFT,
  BP_ADD,
  BP_MUL,
  BP_PREFIX
};

/** A value: an integer or a string. */
typedef struct {
  bool isInt;
  int64_t i;
  /* The string value, if !isInt. From pitch_b_borrow(), on demand: an
     xval which has never held a string has none. */
  pitch_b * b;
} pitch__xval;
#define pitch__xval_empty_m {.isInt=false, .i=0, .b=NULL}

/** Parser state. */
typedef struct {
  pitch * pp;
  pitch__tizer * tz;
  /* The current (look-ahead) token, copied from tz->token. */
  pitch__token tok;
  /* XOp_... classification of this->tok, or 0. */
  int op;
  /* If >0, parse without evaluating (for short-circuiting). */
  int skip;
} pitch__xp;

#define xpCode (p->pp->result.code)

/**
   Reports a script error at zAt (which may be NULL to use the current
   error position) and returns its code. If an error is already
   pending, that one is kept.
*/
static int pitch__xp_err(pitch__xp * p, unsigned char const * zAt,
                        char const * fmt, ...){
  int rc;
  va_list args;
  if( xpCode ) return xpCode;
  if( zAt ) pitch__tizer_errpos_set(p->tz, zAt);
  va_start(args, fmt);
  {
    char * const z = sqlite3_vmprintf(fmt, args);
    rc = z ? pitch__itch_errf(p->pp, "%s", z)
           : pitch__err_setf(p->pp, PITCH_RC_OOM, NULL);
    sqlite3_free(z);
  }
  va_end(args);
  return rc;
}

/**
   Returns the XOp_... for t, or 0 if it is not an operator. Only bare
   words (and runs of '!') can be operators: "and" is the string
   "and", not the operator.

   Spellings which this grammar intentionally does not provide (eq,
   ne, mod) are not operators here. Symbolic operators which might be
   expected but are not supported resolve to XOp_unsupported so that
   they get a useful error.
*/
static int pitch__xp_classify(pitch__token const * t){
  unsigned char const * const z = t->z;
  switch( t->ttype ){
    case pitch__tt_Word:
    case pitch__tt_OpNot:
      break;
    default:
      return XOp_none;
  }
  switch( t->n ){
    case 1:
      switch( *z ){
        case '=': return XOp_eq;
        case '<': return XOp_lt;
        case '>': return XOp_gt;
        case '!': return XOp_bang;
        case '+': return XOp_plus;
        case '-': return XOp_minus;
        case '*': return XOp_mul;
        case '/': return XOp_div;
        case '%': return XOp_mod;
        case '&': return XOp_band;
        case '|': return XOp_bor;
        case '^': return XOp_bxor;
        case '~': return XOp_bnot;
      }
      return XOp_none;
    case 2:
#define M(A,B) (A==z[0] && B==z[1])
      if( M('=','=') ) return XOp_eq;
      if( M('!','=') ) return XOp_ne;
      if( M('<','=') ) return XOp_le;
      if( M('>','=') ) return XOp_ge;
      if( M('&','&') ) return XOp_and;
      if( M('|','|') ) return XOp_or;
      if( M('o','r') ) return XOp_or;
      if( M('i','n') ) return XOp_in;
      if( M('<','<') ) return XOp_shl;
      if( M('>','>') ) return XOp_shr;
      if( M('<','>') ) return XOp_unsupported;
#undef M
      break;
    case 3:
      if( 0==memcmp(z, "and", 3) ) return XOp_and;
      if( 0==memcmp(z, "not", 3) ) return XOp_not;
      if( 0==memcmp(z, "<<<", 3) ) return XOp_unsupported;
      break;
    case 4:
      if( 0==memcmp(z, "glob", 4) ) return XOp_glob;
      break;
    case 7:
      if( 0==memcmp(z, "defined", 7) ) return XOp_defined;
      break;
  }
  if( '!'==*z ){
    /* A run of !!! is a run of negations. */
    unsigned char const * zz = z;
    unsigned char const * const ze = z + t->n;
    while( zz<ze && '!'==*zz ) ++zz;
    if( zz==ze ) return XOp_bang;
  }
  return XOp_none;
}

/** Returns the left binding power of binary operator op, or 0 if op
    is not a binary operator. */
static int pitch__xp_lbp(int op){
  switch( op ){
    case XOp_or: return BP_OR;
    case XOp_and: return BP_AND;
    case XOp_eq: case XOp_ne:
    case XOp_glob: case XOp_notGlob:
    case XOp_in: case XOp_notIn:
      return BP_EQ;
    case XOp_lt: case XOp_le: case XOp_gt: case XOp_ge:
      return BP_REL;
    case XOp_bor: return BP_BOR;
    case XOp_bxor: return BP_BXOR;
    case XOp_band: return BP_BAND;
    case XOp_shl: case XOp_shr: return BP_SHIFT;
    case XOp_plus: case XOp_minus: return BP_ADD;
    case XOp_mul: case XOp_div: case XOp_mod: return BP_MUL;
    default: return 0;
  }
}

/** Advances to the next token. Returns 0 or an error code. */
static int pitch__xp_next(pitch__xp * p){
  if( pitch__tizer_next(p->tz, pitch__tizer_next_SKIP_NL
                       | pitch__tizer_next_SKIP_C_COMMENTS
                       | pitch__tizer_next_EXPR) ){
    return pitch__itch_uplift_tzerr(p->pp);
  }
  p->tok = p->tz->token;
  p->op = pitch__xp_classify(&p->tok);
  return 0;
}

static void pitch__xval_clear(pitch * pp, pitch__xval * v){
  pitch_b_return(pp, v->b);
  v->b = NULL;
  v->isInt = false;
  v->i = 0;
}

static void pitch__xval_set_int(pitch__xval * v, int64_t i){
  if( v->b ) pitch_b_reuse(v->b);
  v->isInt = true;
  v->i = i;
}

/**
   Makes v an empty string value, borrowing its buffer if needed.
   Returns 0 or PITCH_RC_OOM (which is then also pp's result code).
*/
static int pitch__xval_set_str(pitch * pp, pitch__xval * v){
  v->isInt = false;
  v->i = 0;
  if( v->b ) pitch_b_reuse(v->b);
  else if( !(v->b = pitch_b_borrow(pp)) ) return PITCH_RC_OOM;
  return 0;
}

/* v's string bytes, or NULL if it has none. */
#define xvalMem(V) ((V)->b ? (V)->b->mem : NULL)
/* The length of v's string. */
#define xvalUsed(V) ((V)->b ? (V)->b->used : 0)

/**
   If v is an integer, or a string which is entirely an integer, sets
   *pOut to its value and returns true, else returns false.
*/
static bool pitch__xval_intish(pitch__xval const * v, int64_t * pOut){
  if( v->isInt ){
    *pOut = v->i;
    return true;
  }
  unsigned char const * const z = xvalMem(v);
  return 1==pitch__parse_int(z ? z : (unsigned char const *)"",
                            xvalUsed(v), pOut, 0, 0);
}

/**
   Sets *pz and *pn to v's string form, which is NUL-terminated. buf
   must be at least 24 bytes and is used for integers.
*/
static void pitch__xval_bytes(pitch__xval const * v, char * buf,
                             char const ** pz, pitch_size_t * pn){
  if( v->isInt ){
    pitch_snprintf(buf, 24, "%lld", (long long)v->i);
    *pz = buf;
    *pn = strlen(buf);
  }else if( xvalUsed(v) ){
    *pz = (char const *)v->b->mem;
    *pn = v->b->used;
  }else{
    *pz = "";
    *pn = 0;
  }
}

static bool pitch__xval_truth(pitch__xval const * v){
  if( v->isInt ) return 0!=v->i;
  return pitch__truthy((char const *)xvalMem(v), xvalUsed(v));
}

static int pitch__xp_expr(pitch__xp * p, int minBp, pitch__xval * rv);

/** Evaluates the sub-expression in (...) group token g. */
static int pitch__xp_group(pitch__xp * p, pitch__token const * g,
                          pitch__xval * rv){
  pitch__tizer sub;
  pitch__tizer * const oldTz = p->tz;
  pitch__tizer_init_sub(oldTz, g, &sub);
  p->tz = &sub;
  p->pp->eval.tz = &sub;
  if( 0==pitch__xp_next(p) ){
    if( pitch__tt_EOF==p->tok.ttype ){
      pitch__xp_err(p, g->z, "Empty (...) in expression.");
    }else if( 0==pitch__xp_expr(p, BP_NONE, rv)
              && pitch__tt_EOF!=p->tok.ttype ){
      pitch__xp_err(p, p->tok.z, "Expecting an operator but got: %.*s",
                   (int)p->tok.n, p->tok.z);
    }
  }
  p->tz = oldTz;
  p->pp->eval.tz = oldTz;
  return xpCode;
}

/**
   Parses a single operand, including any prefix operators, and
   advances past it.
*/
static int pitch__xp_prefix(pitch__xp * p, pitch__xval * rv){
  pitch__token const t = p->tok;
  int const op = p->op;
  switch( op ){
    case XOp_none: break;
    case XOp_not:
    case XOp_bang:{
      /* A run of ! counts for its parity. */
      pitch_size_t const nNeg = XOp_bang==op ? t.n : 1;
      if( pitch__xp_next(p)
          || pitch__xp_expr(p, XOp_not==op ? BP_NOT : BP_PREFIX, rv) ){
        return xpCode;
      }
      if( !p->skip ){
        bool b = pitch__xval_truth(rv);
        if( nNeg & 1 ) b = !b;
        pitch__xval_set_int(rv, b);
      }
      return 0;
    }
    case XOp_plus:
    case XOp_minus:
    case XOp_bnot:{
      if( pitch__xp_next(p) ) return xpCode;
      if( XOp_bnot!=op && pitch__tt_Int==p->tok.ttype
          && p->tok.z==t.z+1 ){
        /* -N or +N, with no space: an int literal, so that
           -9223372036854775808 is in range. */
        int64_t i = 0;
        if( 1!=pitch__parse_int(t.z, p->tok.n + 1, &i, 0, 0) ){
          return pitch__xp_err(p, t.z, "Integer is out of range: %.*s",
                              (int)p->tok.n + 1, t.z);
        }
        if( !p->skip ) pitch__xval_set_int(rv, i);
        return pitch__xp_next(p);
      }
      if( XOp_plus==op ){
        return pitch__xp_err(p, t.z, "Expecting an operand but got "
                            "operator: +");
      }
      if( pitch__xp_expr(p, BP_PREFIX, rv) ) return xpCode;
      if( !p->skip ){
        int64_t i = 0;
        if( !pitch__xval_intish(rv, &i) ){
          return pitch__xp_err(p, t.z, "Non-integer operand for unary "
                              "'%c'.", *t.z);
        }
        pitch__xval_set_int(rv, XOp_bnot==op
                           ? ~i : (int64_t)(0 - (uint64_t)i));
      }
      return 0;
    }
    case XOp_defined:{
      if( pitch__xp_next(p) ) return xpCode;
      if( p->op || (pitch__tt_Word!=p->tok.ttype
                    && pitch__tt_StringDQ!=p->tok.ttype
                    && pitch__tt_StringSQ!=p->tok.ttype
                    && pitch__tt_StringBT!=p->tok.ttype
                    && pitch__tt_GroupSquiggly!=p->tok.ttype) ){
        return pitch__xp_err(p, p->tok.z ? p->tok.z : t.z,
                            "'defined' requires a name operand.");
      }
      if( !p->skip ){
#if 0
        if( p->tok.n>1 && '#'==p->tok.z[0] ){
          /* TODO?/FIXME? (2026-11-26): eval to 1 if directive named
             by p->tok.z+1 is an existing directive, else 0.  The
             problem is that we no longer tightly distinguish between
             directives and commands. Huh.
          */
          return pitch__xp_err(p, p->tok.z ? p->tok.z : t.z,
                               "FIXME: port over "
                               "(defined #directiveName)");
        }
#endif
        pitch_b * const name = pitch_b_borrow(p->pp);
        if( !name ) return PITCH_RC_OOM;
        int rc = pitch__interp_token(p->pp, &p->tok, true, name);
        char const * const zName =
          name->mem ? (char const *)name->mem : "";
        if( 0==rc && name->used>=2 && ':'==zName[0] && ':'==zName[1] ){
          /* defined always checks a global, so "::" is redundant,
             and permitting it would invite doubt that "x" and "::x"
             are the same. */
          rc = pitch__xp_err(p, p->tok.z, "'defined' names are always "
                             "global, so may not start with '::'.");
        }
        if( 0==rc ){
          rc = pitch__var_get(p->pp, pitch__frame_ABS, 0, zName,
                              (pitch_strlen_t)name->used, NULL);
          if( 0==rc || PITCH_RC_NOT_FOUND==rc ){
            pitch__xval_set_int(rv, 0==rc);
            rc = 0;
          }
        }
        pitch_b_return(p->pp, name);
        if( rc ) return rc;
      }
      return pitch__xp_next(p);
    }
    case XOp_unsupported:
      return pitch__xp_err(p, t.z, "Unsupported operator: %.*s",
                          (int)t.n, t.z);
    default:
      return pitch__xp_err(p, t.z, "Expecting an operand but got "
                          "operator: %.*s", (int)t.n, t.z);
  }
  /* A plain operand. */
  switch( t.ttype ){
    case pitch__tt_EOF:
      return pitch__xp_err(p, t.z, "Expecting an operand but reached "
                          "the end of the expression.");
    case pitch__tt_GroupParen:
      if( pitch__xp_group(p, &t, rv) ) return xpCode;
      break;
    case pitch__tt_Int:{
      int64_t i = 0;
      if( 1!=pitch__parse_int(t.z, t.n, &i, 0, 0) ){
        return pitch__xp_err(p, t.z, "Integer is out of range: %.*s",
                            (int)t.n, t.z);
      }
      if( !p->skip ) pitch__xval_set_int(rv, i);
      break;
    }
    case pitch__tt_Word:
      if( !t.needsInterp ){
        /* Probably a mistyped $x. This is a syntax error, so it is
           reported even if p->skip. */
        return pitch__xp_err(p, t.z, "Unquoted string in expression: "
                            "%.*s. Expecting $var, 'string', or "
                            "(defined name).", (int)t.n, t.z);
      }
      /* fall through */
    case pitch__tt_StringSQ:
    case pitch__tt_StringDQ:
    case pitch__tt_StringBT:
    case pitch__tt_GroupBrace:
    case pitch__tt_GroupSquiggly:
      if( !p->skip ){
        if( pitch__xval_set_str(p->pp, rv)
            || pitch__interp_token(p->pp, &t, true, rv->b) ){
          return xpCode;
        }
      }
      break;
    default:
      return pitch__xp_err(p, t.z, "Unexpected %s token in expression: "
                          "%.*s", pitch__tt_cstr(t.ttype),
                          (int)t.n, t.z);
  }
  return pitch__xp_next(p);
}

/** Applies comparison operator op to lhs and rhs, leaving the result
    in lhs. */
static void pitch__xp_compare(int op, pitch__xval * lhs,
                             pitch__xval const * rhs){
  int64_t a = 0, b = 0;
  int c;
  bool r;
  if( pitch__xval_intish(lhs, &a) && pitch__xval_intish(rhs, &b) ){
    c = a<b ? -1 : (a>b);
  }else{
    char bufL[24], bufR[24];
    char const *zL, *zR;
    pitch_size_t nL, nR;
    pitch__xval_bytes(lhs, bufL, &zL, &nL);
    pitch__xval_bytes(rhs, bufR, &zR, &nR);
    c = memcmp(zL, zR, nL<nR ? nL : nR);
    if( 0==c ) c = nL<nR ? -1 : (nL>nR);
  }
  switch( op ){
    case XOp_eq: r = 0==c; break;
    case XOp_ne: r = 0!=c; break;
    case XOp_lt: r = c<0; break;
    case XOp_le: r = c<=0; break;
    case XOp_gt: r = c>0; break;
    case XOp_ge: r = c>=0; break;
    default: assert(!"not a comparison op"); r = false;
  }
  pitch__xval_set_int(lhs, r);
}

/**
   Shifts a left (if bLeft) or right by n bits, with SQLite's
   semantics: a negative n shifts the other way, right shifts
   propagate the sign bit, and shifting by 64 or more bits yields 0
   (or -1 for a right shift of a negative value).
*/
static int64_t pitch__xp_shift(bool bLeft, int64_t a, int64_t n){
  if( n<0 ){
    bLeft = !bLeft;
    n = INT64_MIN==n ? 64 : -n;
  }
  if( n>=64 ) return (bLeft || a>=0) ? 0 : -1;
  if( bLeft ) return (int64_t)((uint64_t)a << n);
  /* Right-shifting a negative value is implementation-defined in
     C99, so do it in terms of a non-negative one. */
  return a<0 ? ~(~a >> n) : a >> n;
}

/** Applies arithmetic or bitwise operator op to lhs and rhs, leaving
    the result in lhs. tOp is the operator's token. */
static int pitch__xp_arith(pitch__xp * p, int op, pitch__token const * tOp,
                          pitch__xval * lhs, pitch__xval const * rhs){
  int64_t a = 0, b = 0;
  if( !pitch__xval_intish(lhs, &a) || !pitch__xval_intish(rhs, &b) ){
    return pitch__xp_err(p, tOp->z, "Non-integer operand for '%.*s'.",
                        (int)tOp->n, tOp->z);
  }
  uint64_t const ua = (uint64_t)a, ub = (uint64_t)b;
  int64_t r = 0;
  switch( op ){
    case XOp_plus:  r = (int64_t)(ua + ub); break;
    case XOp_minus: r = (int64_t)(ua - ub); break;
    case XOp_mul:   r = (int64_t)(ua * ub); break;
    case XOp_band:  r = (int64_t)(ua & ub); break;
    case XOp_bor:   r = (int64_t)(ua | ub); break;
    case XOp_bxor:  r = (int64_t)(ua ^ ub); break;
    case XOp_shl:   r = pitch__xp_shift(true, a, b); break;
    case XOp_shr:   r = pitch__xp_shift(false, a, b); break;
    case XOp_div:
    case XOp_mod:
      if( 0==b ){
        return pitch__xp_err(p, tOp->z, "Division by zero.");
      }
      if( -1==b ){
        /* Avoid the INT64_MIN / -1 trap. */
        r = XOp_div==op ? (int64_t)(0 - ua) : 0;
      }else{
        r = XOp_div==op ? a / b : a % b;
      }
      break;
    default: assert(!"not an arithmetic op");
  }
  pitch__xval_set_int(lhs, r);
  return 0;
}

/** Applies glob or not-glob: is lhs matched by the pattern rhs? */
static void pitch__xp_glob(int op, pitch__xval * lhs,
                          pitch__xval const * rhs){
  char bufL[24], bufR[24];
  char const *zL, *zR;
  pitch_size_t nL, nR;
  bool m;
  pitch__xval_bytes(lhs, bufL, &zL, &nL);
  pitch__xval_bytes(rhs, bufR, &zR, &nR);
  m = 0==sqlite3_strglob(zR, zL);
  if( XOp_notGlob==op ) m = !m;
  pitch__xval_set_int(lhs, m);
}

/**
   The core of the precedence climber: parses an operand, then
   consumes binary operators which bind more tightly than minBp.
*/
static int pitch__xp_expr(pitch__xp * p, int minBp, pitch__xval * rv){
  pitch__xval rhs = pitch__xval_empty_m;
  if( pitch__xp_prefix(p, rv) ) return xpCode;
  while( 0==xpCode ){
    pitch__token const tOp = p->tok;
    int op = p->op;
    pitch__tizer tzSave = pitch__tizer_empty_m;
    if( pitch__tt_EOF==tOp.ttype ) break;
    if( XOp_none==op ){
      pitch__xp_err(p, tOp.z, "Expecting an operator but got: %.*s",
                   (int)tOp.n, tOp.z);
      break;
    }else if( XOp_unsupported==op ){
      pitch__xp_err(p, tOp.z, "Unsupported operator: %.*s",
                   (int)tOp.n, tOp.z);
      break;
    }
    if( XOp_not==op ){
      /* Infix "not" is only legal as "not glob" and "not in". */
      tzSave = *p->tz;
      if( pitch__xp_next(p) ) break;
      if( XOp_glob==p->op ) op = XOp_notGlob;
      else if( XOp_in==p->op ) op = XOp_notIn;
      else{
        pitch__xp_err(p, tOp.z, "Infix 'not' must be followed by 'glob' "
                     "or 'in'.");
        break;
      }
    }
    int const lbp = pitch__xp_lbp(op);
    if( !lbp ){
      pitch__xp_err(p, tOp.z, "Expecting a binary operator but got: %.*s",
                   (int)tOp.n, tOp.z);
      break;
    }
    if( lbp<=minBp ){
      if( XOp_notGlob==op || XOp_notIn==op ){
        /* Un-read the "glob" or "in". */
        *p->tz = tzSave;
        p->tok = tOp;
        p->op = XOp_not;
      }
      break;
    }
    if( XOp_in==op || XOp_notIn==op ){
      pitch__xp_err(p, tOp.z, "The 'in' operator is reserved but not yet "
                   "implemented.");
      break;
    }
    if( pitch__xp_next(p) ) break;
    bool shortCircuit = false;
    if( !p->skip && (XOp_and==op || XOp_or==op) ){
      bool const t = pitch__xval_truth(rv);
      shortCircuit = XOp_and==op ? !t : t;
      pitch__xval_set_int(rv, t);
    }
    if( shortCircuit ) ++p->skip;
    pitch__xp_expr(p, lbp, &rhs);
    if( shortCircuit ) --p->skip;
    if( xpCode || p->skip || shortCircuit ) continue;
    switch( op ){
      case XOp_and:
      case XOp_or:
        /* Not short-circuited, so the result is the RHS's truth. */
        pitch__xval_set_int(rv, pitch__xval_truth(&rhs));
        break;
      case XOp_eq: case XOp_ne:
      case XOp_lt: case XOp_le: case XOp_gt: case XOp_ge:
        pitch__xp_compare(op, rv, &rhs);
        break;
      case XOp_glob:
      case XOp_notGlob:
        pitch__xp_glob(op, rv, &rhs);
        break;
      default:
        pitch__xp_arith(p, op, &tOp, rv, &rhs);
        break;
    }
  }
  pitch__xval_clear(p->pp, &rhs);
  return xpCode;
}

/**
   Implements pitch__expr() and, if checkOnly, pitch__expr_check(), for
   which out may be NULL.
*/
static int pitch__expr2(pitch * pp, unsigned char const * z, pitch_size_t n,
                       bool checkOnly, pitch_b * out){
  pitch__tizer tz;
  pitch__tizer * const up = pp->eval.tz;
  pitch__xval v = pitch__xval_empty_m;
  pitch__xp xp = {
    .pp = pp, .tz = &tz, .tok = pitch__token_empty_m, .op = 0,
    .skip = checkOnly ? 1 : 0
  };
  pitch__xp * const p = &xp /* for the xpCode macro */;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  pitch_err_reset(pp) /* errors are detected via the result code */;
  {
    /* An empty expression has an empty value. */
    unsigned char const * zz = z;
    pitch__skip_snl(&zz, z + n);
    if( zz==z + n ) return 0;
  }
  pitch_error_reset(&pp->eval.tzErr);
  pitch__tizer_init(&tz, &pp->eval.tzErr, z, (pitch_strlen_t)n);
  if( up && pitch__tizer_contains(up, tz.zBegin)
      && pitch__tizer_contains(up, tz.zEnd) ){
    /* Report error positions relative to the enclosing script. */
    tz.parent = up;
  }
  pp->eval.tz = &tz;
  if( 0==pitch__xp_next(p) ){
    pitch__xp_expr(p, BP_NONE, &v);
    /* pitch__xp_expr() only stops early on error or at EOF. */
    assert( xpCode || pitch__tt_EOF==p->tok.ttype );
  }
  pp->eval.tz = up;
  if( 0==xpCode && !checkOnly ){
    if( v.isInt ){
      pitch_b_appendf(out, "%lld", (long long)v.i);
    }else if( xvalUsed(&v) ){
      pitch_b_append(out, v.b->mem, (pitch_strlen_t)v.b->used);
    }
    if( out->rc ) pitch__err_setf(pp, out->rc, NULL);
  }
  pitch__xval_clear(pp, &v);
  return xpCode;
}

int pitch__expr(pitch * pp, unsigned char const * z, pitch_size_t n,
               pitch_b * out){
  return pitch__expr2(pp, z, n, false, out);
}

int pitch__expr_check(pitch * pp, unsigned char const * z, pitch_size_t n){
  return pitch__expr2(pp, z, n, true, NULL);
}

#undef xpCode
#undef xvalMem
#undef xvalUsed
#undef pitch__xval_empty_m
/* end file: expr.c */
/* begin file: io.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
/* Pedantic license note: some of this code originated in libfossil
   and was ported here, relicensed, by the same person who put it in
   libfossil. */
#include <errno.h>
#include <unistd.h>
#include <string.h>

const pitch_outputer pitch_outputer_FILE = {
  .out = pitch_output_f_FILE,
  .flush = pitch_flush_f_FILE,
  .cleanup = pitch_outputer_cleanup_f_FILE,
  .state = NULL
};
const pitch_outputer pitch_outputer_empty = pitch_outputer_empty_m;

PITCH__EXPORT(int, pitch_errno_rc)(int errNo, int dflt){
  switch(errNo){
    /* Please expand on this as tests/use cases call for it... */
    case 0:
      return 0;
    case EINVAL:
      return PITCH_RC_MISUSE;
    case ENOMEM:
      return PITCH_RC_OOM;
    case EROFS:
    case EACCES:
    case EBUSY:
    case EPERM:
    case EDQUOT:
    case EAGAIN:
    case ETXTBSY:
      return PITCH_RC_ACCESS;
    case EISDIR:
    case ENOTDIR:
      return PITCH_RC_TYPE;
    case ENAMETOOLONG:
    case ELOOP:
    case ERANGE:
      return PITCH_RC_RANGE;
    case ENOENT:
    case ESRCH:
      return PITCH_RC_NOT_FOUND;
    case EEXIST:
    case ENOTEMPTY:
      return PITCH_RC_ALREADY_EXISTS;
    case EIO:
      return PITCH_RC_IO;
    default:
      return dflt;
  }
}

PITCH__EXPORT(int, pitch_flush_f_FILE)(void * _FILE){
  return fflush(_FILE) ? pitch_errno_rc(errno, PITCH_RC_IO) : 0;
}

PITCH__EXPORT(int, pitch_output_f_FILE)( void * state,
                                       void const * src, pitch_size_t n ){
  return (1 == fwrite(src, n, 1, state ? (pitch_FILE*)state : stdout))
    ? 0 : PITCH_RC_IO;
}

PITCH__EXPORT(int, pitch_output_f_fd)( void * state, void const * src, pitch_size_t n ){
  if( !n ) return 0;
  int const fd = *((int*)state);
  while( n ){
    ssize_t const wn = write(fd, src, n);
    if( wn<0 ){
      if( EINTR==errno ) continue;
      return pitch_errno_rc(errno, PITCH_RC_IO);
    }else if( 0==wn ){
      return PITCH_RC_IO;
    }
    src = (unsigned char const *)src + wn;
    n -= (pitch_size_t)wn;
  }
  return 0;
}

PITCH__EXPORT(int, pitch_input_f_FILE)( void * state, void * dest, pitch_size_t * n ){
  if( !*n ) return PITCH_RC_RANGE;
  pitch_FILE * f = (pitch_FILE*) state;
  pitch_size_t const rn = *n;
  *n = (size_t)fread(dest, 1, rn, f);
  if(*n==rn || feof(f)) return 0;
  else{
    int const eno = errno;
    return eno ? pitch_errno_rc(eno, PITCH_RC_IO) : PITCH_RC_IO;
  }
}

PITCH__EXPORT(int, pitch_input_f_fd)( void * state, void * dest, pitch_size_t * n ){
  int const fd = *((int*)state);
  ssize_t const rn = read(fd, dest, *n);
  if( rn<0 ){
    return pitch_errno_rc(errno, PITCH_RC_IO);
  }else{
    *n = (pitch_size_t)rn;
    return 0;
  }
}

PITCH__EXPORT(void, pitch_outputer_cleanup_f_FILE)(pitch_outputer *self){
  if( self->state ){
    pitch__fclose( self->state );
    self->name = NULL;
    self->state = NULL;
  }
}

PITCH__EXPORT(void, pitch_outputer_cleanup_f_b)(pitch_outputer *self){
  if( self->state ) pitch_b_clear(self->state);
}

PITCH__EXPORT(int, pitch_outputer_out)(pitch_outputer *o, void const *p, pitch_size_t n){
  return o->out ? o->out(o->state, p, n) : 0;
}

PITCH__EXPORT(int, pitch_outputer_flush)(pitch_outputer *o){
  return o->flush ? o->flush(o->state) : 0;
}

PITCH__EXPORT(void, pitch_outputer_cleanup)(pitch_outputer *o){
  if( o->cleanup ){
    o->cleanup( o );
  }
}

PITCH__EXPORT(int, pitch_stream)( pitch_input_f inF, void * inState,
                                pitch_output_f outF, void * outState ){
  int rc = 0;
  enum { BufSize = 1024 * 4 };
  unsigned char buf[BufSize];
  pitch_size_t rn = BufSize;
  while( 0==rc
         && (rn==BufSize)
         && (0==(rc=inF(inState, buf, &rn))) ){
    if(rn) rc = outF(outState, buf, rn);
  }
  return rc;
}

PITCH__EXPORT(int, pitch_slurp)(pitch_input_f fIn, void *sIn,
                              unsigned char **pOut, pitch_size_t * nOut){
  unsigned char zBuf[1024 * 16];
  unsigned char * pDest = 0;
  unsigned nAlloc = 0;
  unsigned nOff = 0;
  int rc = 0;
  pitch_size_t nr = 0;
  while( 0==rc ){
    nr = sizeof(zBuf);
    if( (rc = fIn(sIn, zBuf, &nr)) ){
      break;
    }
    if(nr>0){
      if(nAlloc < nOff + nr + 1){
        nAlloc = nOff + nr + 1;
        pDest = pitch_mrealloc(pDest, nAlloc);
      }
      memcpy(pDest + nOff, zBuf, nr);
      nOff += nr;
    }else{
      break;
    }
  }
  if( 0==rc ){
    if(pDest) pDest[nOff] = 0;
    *pOut = pDest;
    *nOut = nOff;
  }else{
    pitch_mfree(pDest);
  }
  return rc;
}

PITCH__EXPORT(int,pitch_slurp_file)(char const *fn,
                                  pitch_b * b, pitch_error *err){
  if( err && err->code ) return err->code;
  int rc;
  pitch_FILE * const fp = pitch__fopen(fn, "rb");
  if( fp ){
  /* TODO: get file size (seek() to end, tell(), rewind()) and
     pitch_b_reserve() enough space. */
    rc = pitch_stream(pitch_input_f_FILE, fp, pitch_output_f_b, b);
    pitch__fclose(fp);
    if( rc && err ){
      rc = pitch_errf(err, rc, "Error reading file %s", fn);
    }
  }else{
    rc = pitch_errno_rc(errno, PITCH_RC_IO);
    if( err ){
      rc = pitch_errf(err, rc, "Error opening file %s", fn);
    }
  }
  return rc;
}

pitch_FILE *pitch__fopen(const char *zName, const char *zMode){
  pitch_FILE *f;
  if(zName && ('-'==*zName && !zName[1])){
    f = (strchr(zMode, 'w') || strchr(zMode,'+'))
      ? stdout
      : stdin
      ;
  }else{
    f = fopen(zName, zMode);
  }
  return f;
}

bool pitch__file_is_readable(char const * zName){
  return 0==access(zName, R_OK);
}

void pitch__fclose( pitch_FILE * f ){
  if(f && (stdin!=f) && (stdout!=f) && (stderr!=f)){
    fclose(f);
  }
}
/* end file: io.c */
/* begin file: itch.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the Itch evaluator: the command registry, argument
** interpolation, and command dispatch.
*/
#include <assert.h>
#include <string.h>

/************************************************************************
  Command registry: an array of pitch__cmd_reg pointers sorted by name.
************************************************************************/

/** Compares [z,z+n) with c's name, as memcmp() would. */
static int pitch__cmd_cmp(char const * z, pitch_size_t n,
                         pitch__cmd const * c){
  pitch_size_t const min = n<c->nName ? n : c->nName;
  int const rc = memcmp(z, c->zName, min);
  if( rc || n==c->nName ) return rc;
  return n < c->nName ? -1 : 1;
}

/**
   Returns the index of the command named [z,z+n), or, if there is
   none, the index at which it would be inserted, and sets *pFound
   accordingly.
*/
static unsigned pitch__cmd_index(pitch const * pp, char const * z,
                                pitch_size_t n, bool * pFound){
  unsigned lo = 0, hi = pp->cmd.n;
  while( lo < hi ){
    unsigned const mid = lo + (hi - lo) / 2;
    int const cmp = pitch__cmd_cmp(z, n, &pp->cmd.a[mid]->c);
    if( 0==cmp ){
      *pFound = true;
      return mid;
    }else if( cmp < 0 ){
      hi = mid;
    }else{
      lo = mid + 1;
    }
  }
  *pFound = false;
  return lo;
}

/** Returns the registry entry named [z,z+n), or NULL. */
static pitch__cmd_reg * pitch__cmd_reg_search(pitch const * pp, char const * z,
                                            pitch_size_t n){
  bool found = false;
  unsigned const i = pitch__cmd_index(pp, z, n, &found);
  return found ? pp->cmd.a[i] : NULL;
}

pitch__cmd const * pitch__cmd_search(pitch const * pp, char const * z,
                                   pitch_size_t n){
  pitch__cmd_reg const * const r = pitch__cmd_reg_search(pp, z, n);
  return r ? &r->c : NULL;
}

int pitch__cmd_unsafe_check(pitch__cmd_args const * args,
                           pitch_flag32_t fNo){
  pitch * const pp = args->pp;
  bool const sandbox = 0!=(pp->flags & pitch_ctor_F_SANDBOX_MODE);
  if( !sandbox && !(pp->flags & fNo) ) return 0;
  pitch__itch_errpos(pp, &args->argv[0].tok);
  return pitch__itch_err_code(pp, PITCH_RC_ACCESS, "%s %s%s is disabled%s.",
                             args->isDirective ? "Directive" : "Command",
                             args->isDirective ? pitch__delim_cur(pp)->z : "",
                             args->cmd->zName,
                             sandbox ? " in sandbox mode" : "");
}

/**
   Returns a new directive for the ##/NAME closer of c, named NAME, or
   NULL on OOM. Free it with pitch_mfree().
*/
static pitch__cmd * pitch__cmd_closer_new(char const * zName,
                                        pitch_size_t nName){
  pitch__cmd * const d = pitch_malloc(sizeof(pitch__cmd) + nName + 2);
  char * zC;
  if( !d ) return NULL;
  zC = (char *)(d + 1);
  zC[0] = '/';
  memcpy(zC + 1, zName, nName + 1);
  memset(d, 0, sizeof(*d));
  d->zName = zC;
  d->nName = nName + 1;
  d->f = pitch__dx_dangling;
  d->arity = -1;
  d->flags = pitch_cmd_F_RAW_LINE;
  /* The opener's name, as for the built-in closers. */
  d->state = zC + 1;
  d->zUsage = "?anything?";
  return d;
}

/** Calls r's dtor and frees r and its closer. */
static void pitch__cmd_reg_free(pitch__cmd_reg * r){
  if( r->c.dtor ) r->c.dtor(r->c.state);
  pitch_mfree(r->c.closer);
  pitch_mfree(r);
}

/**
   Takes r out of service: frees it now, or, if a call of it is
   running, when that call returns (see pitch__cmd_unref()).
*/
static void pitch__cmd_reg_retire(pitch__cmd_reg * r){
  if( r->nRef ) r->zombie = true;
  else pitch__cmd_reg_free(r);
}

/** Marks a call of r as running. */
static void pitch__cmd_ref(pitch__cmd_reg * r){
  ++r->nRef;
}

/** Ends a call started by pitch__cmd_ref(). */
static void pitch__cmd_unref(pitch__cmd_reg * r){
  assert( r->nRef );
  if( 0==--r->nRef && r->zombie ) pitch__cmd_reg_free(r);
}

int pitch__cmd_add(pitch * pp, pitch__cmd const * c){
  bool found = false;
  pitch_size_t const nName = c->zName ? strlen(c->zName) : 0;
  pitch__cmd_reg * r;
  unsigned i;
  if( !nName ){
    if( c->dtor ) c->dtor(c->state);
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_cmd_add(): "
                          "a command name may not be NULL or empty.");
  }
  r = pitch_malloc(sizeof(*r));
  if( !r ){
    if( c->dtor ) c->dtor(c->state);
    return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
  }
  memset(r, 0, sizeof(*r));
  r->c = *c;
  r->c.nName = nName;
  r->c.closer = NULL;
  if( c->flags & pitch_cmd_F_BLOCK ){
    r->c.closer = pitch__cmd_closer_new(c->zName, nName);
    if( !r->c.closer ){
      pitch__cmd_reg_free(r) /* calls c->dtor */;
      return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
    }
  }
  i = pitch__cmd_index(pp, c->zName, nName, &found);
  if( found ){
    pitch__cmd_reg_retire(pp->cmd.a[i]);
  }else{
    if( pp->cmd.n == pp->cmd.na ){
      unsigned const na = pp->cmd.na ? pp->cmd.na * 2 : 64;
      pitch__cmd_reg ** const a =
        pitch_mrealloc(pp->cmd.a, sizeof(pitch__cmd_reg*) * na);
      if( !a ){
        pitch__cmd_reg_free(r);
        return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
      }
      pp->cmd.a = a;
      pp->cmd.na = na;
    }
    memmove(&pp->cmd.a[i+1], &pp->cmd.a[i],
            sizeof(pitch__cmd_reg*) * (pp->cmd.n - i));
    ++pp->cmd.n;
  }
  pp->cmd.a[i] = r;
  return 0;
}

void pitch__cmd_clear(pitch * pp){
  for( unsigned i = 0; i < pp->cmd.n; ++i ){
    pitch__cmd_reg_retire(pp->cmd.a[i]);
  }
  pitch_mfree(pp->cmd.a);
  pp->cmd.a = NULL;
  pp->cmd.n = pp->cmd.na = 0;
  pp->cmd.builtins = false;
}

/************************************************************************
  Error reporting.
************************************************************************/

/** Like pitch__itch_errpos() but takes a raw position. */
static void pitch__itch_errpos_z(pitch * pp, unsigned char const * z){
  if( pp->eval.tz && z ) pitch__tizer_errpos_set(pp->eval.tz, z);
}

void pitch__itch_errpos(pitch * pp, pitch__token const * tok){
  if( tok ) pitch__itch_errpos_z(pp, tok->z);
}

static int pitch__itch_errv(pitch * pp, int code, char const * fmt,
                           va_list args){
  sqlite3_str * const s = sqlite3_str_new(NULL);
  char const * zName = 0;
  pitch_size_t line = 0, col = 0;
  int rc;
  if( pp->eval.tz
      && pitch__tizer_where(pp->eval.tz, NULL, &zName, &line, &col) ){
    sqlite3_str_appendf(s, "%s:%llu:%llu: ", zName,
                        (unsigned long long)line,
                        (unsigned long long)col);
  }
  sqlite3_str_vappendf(s, fmt, args);
  rc = sqlite3_str_errcode(s)
    ? pitch__err_setf(pp, PITCH_RC_OOM, NULL)
    : pitch__err_setf(pp, code, "%.*s", sqlite3_str_length(s),
                     sqlite3_str_value(s));
  sqlite3_str_free(s);
  return rc;
}

int pitch__itch_errf(pitch * pp, char const * fmt, ...){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch__itch_errv(pp, PITCH_RC_ITCH_ERROR, fmt, args);
  va_end(args);
  return rc;
}

int pitch__itch_err_code(pitch * pp, int code, char const * fmt, ...){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch__itch_errv(pp, code, fmt, args);
  va_end(args);
  return rc;
}

/**
   Moves a tokenization error from pp->eval.tzErr into pp's result. A
   syntax error becomes a (catchable) PITCH_RC_ITCH_ERROR. The message
   already has its location prefix.
*/
int pitch__itch_uplift_tzerr(pitch * pp){
  pitch_error * const err = &pp->eval.tzErr;
  char const * zMsg = 0;
  pitch_size_t nMsg = 0;
  int code = pitch_error_get(err, &zMsg, &nMsg);
  assert( code );
  if( PITCH_RC_SYNTAX==code ) code = PITCH_RC_ITCH_ERROR;
  code = zMsg
    ? pitch__err_setf(pp, code, "%.*s", (int)nMsg, zMsg)
    : pitch__err_setf(pp, code, NULL);
  pitch_error_reset(err);
  return code;
}

int pitch__nul_check(pitch * pp, char const * zName, void const * z,
                    pitch_size_t n){
  unsigned char const * const zNul = n ? memchr(z, 0, n) : NULL;
  pitch__tizer tz;
  if( !zNul ) return 0;
  pitch_error_reset(&pp->eval.tzErr);
  pitch__tizer_init(&tz, &pp->eval.tzErr, z, (pitch_strlen_t)n);
  tz.name = zName;
  pitch__tizer_errpos_set(&tz, zNul);
  pitch__tizer_err_setf(&tz, PITCH_RC_SYNTAX, "Input contains a NUL byte.");
  return pitch__itch_uplift_tzerr(pp);
}

int pitch__itch_stacktrace(pitch * pp, pitch_b * out, bool asJson,
                          unsigned * pN){
  pitch_b cur = pitch_b_empty;
  char const * zPrev = 0;
  pitch_size_t linePrev = 0;
  unsigned n = 0;
  int rc = 0;
  if( asJson ) rc = pitch_b_append(pitch_b_reuse(out), "[]", 2);
  for( pitch__tizer const * tz = pp->eval.tz; 0==rc && tz; tz = tz->up ){
    char const * zName = 0;
    pitch_size_t line = 0, col = 0;
    if( !pitch__tizer_where(tz, NULL, &zName, &line, &col) ) continue;
    if( zPrev && line==linePrev && 0==strcmp(zName, zPrev) ) continue;
    zPrev = zName;
    linePrev = line;
    ++n;
    if( asJson ){
      rc = pitch_b_appendf(pitch_b_reuse(&cur), "%s:%llu:%llu", zName,
                          (unsigned long long)line,
                          (unsigned long long)col);
      if( 0==rc ) rc = pitch__json_append(pp, out, (char const *)cur.mem,
                                         cur.used);
    }else{
      rc = pitch_b_appendf(out, "\n  at %s:%llu:%llu", zName,
                          (unsigned long long)line,
                          (unsigned long long)col);
    }
  }
  pitch_b_clear(&cur);
  if( pN ) *pN = n;
  return rc;
}

/**
   If rc is an error code (not return/break/continue) and no trace
   has been captured for the current error yet, captures one into
   pp->eval.trace. Traces with fewer than two entries are not kept,
   as the error message already names that location.
*/
static void pitch__itch_trace_capture(pitch * pp, int rc){
  unsigned n = 0;
  switch( rc ){
    case 0:
    case PITCH_RC_ITCH_RETURN:
    case PITCH_RC_ITCH_BREAK:
    case PITCH_RC_ITCH_CONTINUE:
      return;
    default: break;
  }
  if( pp->eval.traced ) return;
  pp->eval.traced = true;
  pitch_b_reuse(&pp->eval.trace);
  if( pitch__itch_stacktrace(pp, &pp->eval.trace, false, &n) || n<2 ){
    pitch_b_reuse(&pp->eval.trace);
  }
}

/**
   Sets up tz to evaluate [z,z+n) as the innermost eval level, but
   does not install it as pp->eval.tz.
*/
static void pitch__eval_tz_init(pitch * pp, pitch__tizer * tz,
                               char const * zName, char const * z,
                               pitch_strlen_t n){
  pitch__tizer * const up = pp->eval.tz;
  pitch__tizer_init(tz, &pp->eval.tzErr, (unsigned char const *)z, n);
  if( !zName && up && pitch__tizer_contains(up, tz->zBegin)
      && pitch__tizer_contains(up, tz->zEnd) ){
    /* A part of the current script, e.g. [...]: report error
       locations relative to that one. */
    tz->parent = up;
  }else{
    tz->name = zName;
  }
  tz->up = up;
}

int pitch__itch_err_brc(pitch * pp, int rc, char const * zName,
                       char const * z, pitch_size_t n, char const * zFmt){
  char const * const zWhat =
    PITCH_RC_ITCH_BREAK==rc ? "break" : "continue";
  uintptr_t const p = (uintptr_t)pp->eval.zBrc;
  pitch__tizer tz;
  if( !pp->eval.zBrc || p<(uintptr_t)z || p>=(uintptr_t)z + n ){
    return pitch__itch_errf(pp, zFmt, zWhat);
  }
  pitch__eval_tz_init(pp, &tz, zName, z, (pitch_strlen_t)n);
  pp->eval.tz = &tz;
  pitch__tizer_errpos_set(&tz, pp->eval.zBrc);
  rc = pitch__itch_errf(pp, zFmt, zWhat);
  pitch__itch_trace_capture(pp, rc);
  pp->eval.tz = (pitch__tizer *)tz.up;
  return rc;
}

/************************************************************************
  Interpolation.
************************************************************************/


/** Reports out's allocation error, if any. */
static int pitch__interp_oom(pitch * pp, pitch_b const * out){
  return out->rc ? pitch__err_setf(pp, out->rc, NULL) : 0;
}

/**
   If *pz points to a character which may be part of a $name, advances
   *pz past it and returns true, else returns false. isBegin is true
   for the first character, which may be the start of a "::"
   prefix. A run of bytes with the high bit set is
   consumed as one character: it is assumed to be UTF-8.
*/
static bool pitch__interp_name_ch(unsigned char const ** pz,
                                 unsigned char const * zEnd,
                                 bool isBegin){
  unsigned char const * z = *pz;
  if( z>=zEnd ) return false;
  switch( *z ){
    case ':':
      if( isBegin && z+1<zEnd && ':'==z[1] ) z += 2;
      break;
    case '_':
    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
    case 'g': case 'h': case 'i': case 'j': case 'k': case 'l':
    case 'm': case 'n': case 'o': case 'p': case 'q': case 'r':
    case 's': case 't': case 'u': case 'v': case 'w': case 'x':
    case 'y': case 'z':
    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
    case 'G': case 'H': case 'I': case 'J': case 'K': case 'L':
    case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R':
    case 'S': case 'T': case 'U': case 'V': case 'W': case 'X':
    case 'Y': case 'Z':
      ++z;
      break;
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
      ++z;
      break;
    default:
      if( 0x80 & *z ){
        while( ++z<zEnd && (0x80 & *z) ){}
      }
      break;
  }
  if( z==*pz ) return false;
  *pz = z;
  return true;
}

bool pitch__varname_local_ok(unsigned char const * z, pitch_size_t n){
  unsigned char const * const zEnd = z + n;
  unsigned char const * zPos = z;
  if( !n || (n>1 && ':'==z[0] && ':'==z[1]) ) return false;
  while( pitch__interp_name_ch(&zPos, zEnd, zPos==z) ){}
  return zPos==zEnd;
}

/**
   Handles the backslash escape at *pz (which points to the
   backslash), appending its value to out and advancing *pz past it.
   Returns 0 or an error code.
*/
static int pitch__interp_escape(pitch * pp, unsigned char const ** pz,
                               unsigned char const * zEnd, pitch_b * out){
  unsigned char const * z = *pz;
  unsigned char ch;
  assert( '\\'==*z );
  if( z+1>=zEnd ){
    pitch__itch_errpos_z(pp, z);
    return pitch__itch_errf(pp, "Stray backslash at the end of input.");
  }
  switch( (ch = z[1]) ){
    case 'b': ch = '\b'; break;
    case 'n': ch = '\n'; break;
    case 'r': ch = '\r'; break;
    case 't': ch = '\t'; break;
    case '\\': case '$': case '[': case ']': case '{': case '}':
    case '(': case ')':
    case '"': case '\'': case '`': case ';': case '#': case ' ':
      break;
    case '\r':
      if( z+2<zEnd && '\n'==z[2] ) ++z;
      else goto unhandled;
      PITCH_SWITCH_FALL_THROUGH;
    case '\n':
      /* Backslash-newline, plus any following spaces and tabs, is a
         single space, as in Tcl. */
      z += 2;
      pitch__skip_space(&z, zEnd);
      *pz = z;
      pitch_b_appendch(out, ' ');
      return pitch__interp_oom(pp, out);
    case 'u': case 'U':{
      unsigned const nHex = 'u'==ch ? 4u : 8u;
      unsigned int cp = 0;
      unsigned char buf[4];
      int nOut;
      if( z+2+nHex > zEnd
          || (int)nHex != pitch__read_hex(z+2, nHex, &cp)
          || (nOut = pitch__utf8_encode(cp, buf, sizeof(buf))) < 0 ){
        pitch__itch_errpos_z(pp, z);
        return pitch__itch_errf(pp, "Invalid \\%c escape sequence.", ch);
      }
      pitch_b_append(out, buf, nOut);
      *pz = z + 2 + nHex;
      return pitch__interp_oom(pp, out);
    }
    default:
    unhandled:
      pitch__itch_errpos_z(pp, *pz);
      return pitch__itch_errf(pp, "Unhandled escape sequence \\%c.",
                             (char)(*pz)[1]);
  }
  pitch_b_appendch(out, (char)ch);
  *pz = z + 2;
  return pitch__interp_oom(pp, out);
}

/**
   Handles the $name or ${name} reference at *pz (which points to the
   '$'), appending the var's value to out and advancing *pz past it.
   Returns 0 or an error code.
*/
static int pitch__interp_var(pitch * pp, unsigned char const ** pz,
                            unsigned char const * zEnd, pitch_b * out){
  unsigned char const * const zDollar = *pz;
  unsigned char const * zName = zDollar + 1;
  unsigned char const * zAfter;
  pitch_size_t nName;
  pitch_b bName = pitch_b_empty;
  int rc;
  assert( '$'==*zDollar );
  if( zName<zEnd && '{'==*zName ){
    unsigned char const * zClose = zName;
    if( pitch__find_closing(&zClose, zEnd) ){
      pitch__itch_errpos_z(pp, zDollar);
      return pitch__itch_errf(pp, "Mismatched '{' in var reference.");
    }
    ++zName;
    nName = (pitch_size_t)(zClose - zName);
    zAfter = zClose + 1;
    if( nName && (memchr(zName, '$', nName) || memchr(zName, '[', nName)
                  || memchr(zName, '\\', nName)) ){
      /* ${a$b} and the like: the name is itself interpolated. */
      rc = pitch__interp(pp, zName, zClose, &bName, pitch__interp_F_ALL);
      if( rc ){
        pitch_b_clear(&bName);
        return rc;
      }
      zName = bName.mem ? bName.mem : (unsigned char const *)"";
      nName = bName.used;
    }
  }else{
    zAfter = zName;
    while( pitch__interp_name_ch(&zAfter, zEnd, zAfter==zName) ){}
    nName = (pitch_size_t)(zAfter - zName);
  }
  if( !nName ){
    pitch__itch_errpos_z(pp, zDollar);
    pitch_b_clear(&bName);
    return pitch__itch_errf(pp, "Malformed '$' reference.");
  }
  rc = pitch__var_get(pp, pitch__frame_REL, 0, (char const *)zName,
                     (pitch_strlen_t)nName, out);
  if( PITCH_RC_NOT_FOUND==rc ){
    pitch__itch_errpos_z(pp, zDollar);
    rc = pitch__itch_errf(pp, "Var not found: %.*s", (int)nName, zName);
  }
  pitch_b_clear(&bName);
  if( 0==rc ) *pz = zAfter;
  return rc;
}

/**
   Handles the [script] at *pz (which points to the '['): evaluates
   the script, appends its result to out, and advances *pz past the
   ']'. Returns 0 or an error code.
*/
static int pitch__interp_call(pitch * pp, unsigned char const ** pz,
                             unsigned char const * zEnd, pitch_b * out){
  unsigned char const * const zOpen = *pz;
  unsigned char const * zClose = zOpen;
  int rc;
  pitch__itch_errpos_z(pp, zOpen);
  if( pitch__find_closing(&zClose, zEnd) ){
    return pitch__itch_errf(pp, "Did not find closing ']'.");
  }
  rc = pitch__eval(pp, NULL, (char const *)zOpen + 1,
                  (pitch_strlen_t)(zClose - zOpen - 1));
  if( 0==rc && pp->result.b.used ){
    pitch_b_append(out, pp->result.b.mem, (pitch_strlen_t)pp->result.b.used);
    rc = pitch__interp_oom(pp, out);
  }
  if( 0==rc ) *pz = zClose + 1;
  return rc;
}

int pitch__interp(pitch * pp, unsigned char const * z,
                 unsigned char const * zEnd, pitch_b * out,
                 pitch_flag32_t flags){
  int rc = 0;
  while( 0==rc && z<zEnd ){
    unsigned char const * zRun = z;
    /* Copy any run of ordinary bytes in one go. */
    while( z<zEnd && '\\'!=*z && '$'!=*z && '['!=*z ) ++z;
    if( z>zRun ){
      pitch_b_append(out, zRun, (pitch_strlen_t)(z - zRun));
      if( (rc = pitch__interp_oom(pp, out)) ) break;
    }
    if( z>=zEnd ) break;
    if( !(flags & ('\\'==*z ? pitch__interp_F_ESCAPE
                   : ('$'==*z ? pitch__interp_F_VAR
                      : pitch__interp_F_CALL))) ){
      /* This kind of substitution is disabled: the byte is literal. */
      pitch_b_appendch(out, (char)*z++);
      rc = pitch__interp_oom(pp, out);
      continue;
    }
    switch( *z ){
      case '\\': rc = pitch__interp_escape(pp, &z, zEnd, out); break;
      case '[':  rc = pitch__interp_call(pp, &z, zEnd, out); break;
      case '$':
        if( z+1==zEnd ){
          /* A trailing '$' is literal. */
          pitch_b_appendch(out, '$');
          rc = pitch__interp_oom(pp, out);
          ++z;
        }else{
          rc = pitch__interp_var(pp, &z, zEnd, out);
        }
        break;
    }
  }
  return rc;
}

/**
   Appends the value of the command argument tok to out: interpolated
   if doInterp is true, else its plain content.
*/
int pitch__interp_token(pitch * pp, pitch__token const * tok,
                       bool doInterp, pitch_b * out){
  pitch__itch_errpos(pp, tok);
  if( !doInterp || !tok->needsInterp ){
    if( pitch__token_content(tok, out, pitch__token_content_APPEND
                            | pitch__token_content_NO_UNESCAPE) ){
      return pitch__interp_oom(pp, out);
    }
    return 0;
  }
  switch( tok->ttype ){
    case pitch__tt_GroupBrace:{
      /* A whole-token [script]. */
      unsigned char const * z = tok->z;
      return pitch__interp_call(pp, &z, tok->z + tok->n, out);
    }
    case pitch__tt_GroupParen:
      return pitch__expr(pp, tok->zInner, tok->nInner, out);
    case pitch__tt_StringDQ:
    case pitch__tt_StringSQ:
    case pitch__tt_StringBT:
      return pitch__interp(pp, tok->zInner, tok->zInner + tok->nInner, out,
                          pitch__interp_F_ALL);
    default:
      return pitch__interp(pp, tok->z, tok->z + tok->n, out,
                          pitch__interp_F_ALL);
  }
}

/************************************************************************
  Evaluation.
************************************************************************/

static void pitch__arglist_clear(pitch__arglist * al){
  pitch_mfree(al->a);
  pitch_mfree(al->aOff);
  pitch_b_clear(&al->vals);
}

/**
   Initializes *al, taking it from pp's recycled arglists if one is
   available. Pass it to pitch__arglist_put() when done.
*/
static void pitch__arglist_get(pitch * pp, pitch__arglist * al){
  if( pp->eval.recycle.n ){
    *al = pp->eval.recycle.a[--pp->eval.recycle.n];
    al->n = 0;
    pitch_b_reuse(&al->vals);
  }else{
    pitch__arglist const empty = pitch__arglist_empty_m;
    *al = empty;
  }
}

/**
   Gives al's memory to pp's recycled arglists, or frees it if there is
   no room for it or it is larger than we care to keep.
*/
static void pitch__arglist_put(pitch * pp, pitch__arglist * al){
  if( pp->eval.recycle.n < PITCH__ARGLIST_RECYCLE
      && al->na <= PITCH__ARGLIST_KEEP_N
      && al->vals.capacity <= PITCH__ARGLIST_KEEP_BYTES
      && 0==al->vals.rc ){
    pp->eval.recycle.a[pp->eval.recycle.n++] = *al;
  }else{
    pitch__arglist_clear(al);
  }
}

void pitch__arglist_recycle_clear(pitch * pp){
  while( pp->eval.recycle.n ){
    pitch__arglist_clear(&pp->eval.recycle.a[--pp->eval.recycle.n]);
  }
}

/** Ensures that al has room for at least n entries. */
static int pitch__arglist_reserve(pitch * pp, pitch__arglist * al,
                                 unsigned n){
  if( n > al->na ){
    unsigned na = al->na ? al->na : 8;
    while( na < n ) na *= 2;
    pitch__arg * const a = pitch_mrealloc(al->a, sizeof(pitch__arg) * na);
    if( !a ) return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
    al->a = a;
    pitch_size_t * const aOff = pitch_mrealloc(al->aOff,
                                             sizeof(pitch_size_t) * na);
    if( !aOff ) return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
    al->aOff = aOff;
    al->na = na;
  }
  return 0;
}

static int pitch__arglist_append(pitch * pp, pitch__arglist * al,
                                pitch__token const * tok){
  int const rc = pitch__arglist_reserve(pp, al, al->n + 1);
  if( rc ) return rc;
  al->a[al->n].tok = *tok;
  al->a[al->n].z = NULL;
  al->a[al->n].n = 0;
  ++al->n;
  return 0;
}

/**
   Collects the tokens of tz's next command line into al. On success,
   al->n is 0 if there are no more commands.
*/
static int pitch__eval_next_line(pitch * pp, pitch__tizer * tz,
                                pitch__arglist * al){
  pitch_flag32_t tflags = pitch__tizer_next_SKIP_NL | pitch__tizer_next_EXPAND;
  int rc;
  al->n = 0;
  pitch__tizer_foreach(tz, rc, tflags){
    pitch__token const * const tok = &tz->token;
    if( pitch__tt_EOL==tok->ttype || pitch__tt_EOC==tok->ttype ){
      if( al->n ) break;
      continue /* an empty command */;
    }
    /* Newlines are only skipped while looking for a command. */
    tflags &= ~(pitch_flag32_t)pitch__tizer_next_SKIP_NL;
    if( (rc = pitch__arglist_append(pp, al, tok)) ) return rc;
  }
  if( rc && pp->eval.tzErr.code ){
    rc = pitch__itch_uplift_tzerr(pp);
  }
  return rc;
}

/**
   Replaces entries [i,i+nOld) of al with nNew entries, which the
   caller must populate. Entries after them are moved.
*/
static int pitch__arglist_splice(pitch * pp, pitch__arglist * al,
                                unsigned i, unsigned nOld, unsigned nNew){
  unsigned const nTail = al->n - i - nOld;
  int const rc = pitch__arglist_reserve(pp, al, al->n - nOld + nNew);
  if( rc ) return rc;
  memmove(&al->a[i+nNew], &al->a[i+nOld], sizeof(pitch__arg) * nTail);
  memmove(&al->aOff[i+nNew], &al->aOff[i+nOld],
          sizeof(pitch_size_t) * nTail);
  al->n = al->n - nOld + nNew;
  return 0;
}

/** State for pitch__eval_expand_f(). */
typedef struct {
  pitch * pp;
  pitch__arglist * al;
  /** Index of the next al entry to populate. */
  unsigned pos;
  /** The whole {*}word, as the token of each new entry. */
  pitch__token tok;
} PitchExpand;

/** pitch__json_each_f() impl for pitch__eval_expand(). */
static int pitch__eval_expand_f(void * state, char const * zKey,
                               pitch_size_t nKey, char const * zVal,
                               pitch_size_t nVal){
  PitchExpand * const e = state;
  pitch_b * const v = &e->al->vals;
  pitch__arg * const a = &e->al->a[e->pos];
  (void)zKey; (void)nKey;
  a->tok = e->tok;
  a->z = NULL;
  a->n = nVal;
  e->al->aOff[e->pos++] = v->used;
  pitch_b_append(v, zVal, (pitch_strlen_t)nVal);
  pitch_b_appendch(v, 0);
  return pitch__interp_oom(e->pp, v);
}

/**
   Expects al->a[i] to be a pitch__tt_Expand token. Interpolates
   al->a[i+1], which must then be a JSON list, and replaces both
   entries with one entry per list element, with its value already in
   al->vals. Sets *pnNew to the number of new entries, which may be 0.

   Each new entry's token is the whole {*}word, with ttype
   pitch__tt_Expand, so that it is never taken for a flag (only bare
   words are) or evaluated from its source (only {...} groups are).
*/
static int pitch__eval_expand(pitch * pp, pitch__arglist * al, unsigned i,
                             unsigned * pnNew){
  pitch__token const * const tX = &al->a[i].tok;
  pitch_b bV = pitch_b_empty;
  int64_t nEnt = 0;
  int rc;
  *pnNew = 0;
  if( i+1>=al->n || pitch__tt_Expand==al->a[i+1].tok.ttype ){
    pitch__itch_errpos(pp, tX);
    return pitch__itch_errf(pp, "Expecting a word after {*}.");
  }
  PitchExpand e = {.pp = pp, .al = al, .pos = i, .tok = *tX};
  {
    pitch__token const * const tV = &al->a[i+1].tok;
    e.tok.n = (pitch_size_t)(tV->z + tV->n - tX->z);
    e.tok.zInner = tV->z;
    e.tok.nInner = tV->n;
  }
  if( (rc = pitch__interp_token(pp, &al->a[i+1].tok, true, &bV)) ){
    goto end;
  }
  if( !pitch__json_is(pp, pitch__json_LIST, (char const *)bV.mem,
                     bV.used) ){
    if( 0==(rc = pp->result.code) ){
      pitch__itch_errpos(pp, &e.tok);
      rc = pitch__itch_errf(pp, "{*} expects a JSON list but got: %.*s%s",
                           (int)(bV.used > 40 ? 40 : bV.used),
                           bV.used ? (char const *)bV.mem : "",
                           bV.used > 40 ? "..." : "");
    }
    goto end;
  }
  rc = pitch__json_length(pp, pitch__json_LIST, (char const *)bV.mem,
                         bV.used, &nEnt);
  if( 0==rc ){
    rc = pitch__arglist_splice(pp, al, i, 2, (unsigned)nEnt);
  }
  if( 0==rc ){
    rc = pitch__json_each(pp, pitch__json_LIST, (char const *)bV.mem,
                         bV.used, pitch__eval_expand_f, &e);
  }
  if( 0==rc ){
    assert( e.pos == i + (unsigned)nEnt );
    *pnNew = (unsigned)nEnt;
  }
end:
  pitch_b_clear(&bV);
  return rc;
}

/**
   Returns the command named [z,z+n): if isDirective, a directive (see
   pitch__dx_search()) or, failing that, an Itch command, else only an
   Itch command. Returns NULL if there is none. If pReg is not NULL,
   *pReg is set to the command's registry entry, or to NULL if it has
   none (built-in directives and closers, whose lifetimes are not
   managed by the registry).
*/
static pitch__cmd const * pitch__eval_cmd_search(pitch const * pp,
                                                 char const * z,
                                                 pitch_size_t n,
                                                 bool isDirective,
                                                 pitch__cmd_reg ** pReg){
  pitch__cmd const * const d = isDirective ? pitch__dx_search(pp, z, n) : NULL;
  pitch__cmd_reg * const r = d ? NULL : pitch__cmd_reg_search(pp, z, n);
  if( pReg ) *pReg = r;
  return d ? d : (r ? &r->c : NULL);
}

/**
   Interpolates the arguments in al and calls the command. If
   isDirective, the command name is looked up as per
   pitch__eval_cmd_search() and must name a command.
*/
static int pitch__eval_line(pitch * pp, pitch__arglist * al,
                           bool isDirective){
  pitch_b * const v = &al->vals;
  pitch__cmd const * cmd;
  pitch__cmd_reg * reg = NULL;
  bool doInterp = true;
  bool isLambda = false;
  unsigned nPre = 0 /* entries [0,nPre) came from {*} expansion, so
                       are already interpolated */;
  int rc = 0;
  pitch_b_reuse(v);
  /* While this line's arguments are interpolated, e.g. while a [...]
     runs, stack traces should name this line. */
  pitch__itch_errpos(pp, &al->a[0].tok);
  for( unsigned i = 0; i < al->n; ++i ){
    while( i>=nPre && i<al->n && pitch__tt_Expand==al->a[i].tok.ttype ){
      /* {*}word */
      unsigned k = 0;
      if( !doInterp ){
        pitch__itch_errpos(pp, &al->a[i].tok);
        return pitch__itch_errf(pp, "{*} cannot be used in the arguments "
                               "of %s.", cmd->zName);
      }
      if( (rc = pitch__eval_expand(pp, al, i, &k)) ) return rc;
      nPre = i + k;
    }
    if( i>=al->n ) break;
    pitch__token const * const tok = &al->a[i].tok;
    if( i>=nPre ){
      al->aOff[i] = v->used;
      if( (rc = pitch__interp_token(pp, tok, doInterp, v)) ) return rc;
      al->a[i].n = v->used - al->aOff[i];
      pitch_b_appendch(v, 0);
      if( (rc = pitch__interp_oom(pp, v)) ) return rc;
    }
    if( 0==i ){
      char const * const zName = (char const *)v->mem + al->aOff[0];
      if( !al->a[0].n ){
        pitch__itch_errpos(pp, tok);
        return pitch__itch_errf(pp, "Empty command name.");
      }
      cmd = pitch__eval_cmd_search(pp, zName, al->a[0].n, isDirective,
                                  NULL);
      if( cmd ){
        doInterp = 0==(cmd->flags & pitch_cmd_F_NO_INTERPOLATE);
        if( !doInterp && nPre>1 ){
          pitch__itch_errpos(pp, tok);
          return pitch__itch_errf(pp, "{*} cannot be used in the "
                                 "arguments of %s.", cmd->zName);
        }
      }else if( isDirective ){
        pitch__itch_errpos(pp, tok);
        return pitch__itch_errf(pp, "Unknown directive: %.*s",
                               (int)al->a[0].n, zName);
      }else if( pitch__lambda_shape(zName, al->a[0].n) ){
        /* A command name never has a lambda's spaces and braces, so
           this cannot change the meaning of a script. */
        isLambda = true;
      }else{
        pitch__itch_errpos(pp, tok);
        return pitch__itch_errf(pp, "Unknown command: %.*s",
                               (int)al->a[0].n, zName);
      }
    }
  }
  if( !al->n ){
    /* Everything expanded to nothing, e.g. {*}$emptyList. As in Tcl,
       that's a no-op. */
    pitch_err_reset(pp);
    return 0;
  }
  if( isLambda ){
    for( unsigned i = 0; i < al->n; ++i ){
      al->a[i].z = (char const *)v->mem + al->aOff[i];
    }
    pitch__itch_errpos(pp, &al->a[0].tok);
    pitch_err_reset(pp);
    return pitch__lambda_call(pp, al->n, al->a);
  }
  /* Interpolation may have run other commands, which may have changed
     the registry, so look the command up again. */
  cmd = pitch__eval_cmd_search(pp, (char const *)v->mem + al->aOff[0],
                              al->a[0].n, isDirective, &reg);
  pitch__itch_errpos(pp, &al->a[0].tok);
  if( !cmd ){
    return pitch__itch_errf(pp, "Command %.*s was removed while its "
                           "arguments were evaluated.",
                           (int)al->a[0].n,
                           (char const *)v->mem + al->aOff[0]);
  }
  /* Directives are named with their delimiter in messages. */
  char const * const zD = isDirective ? pitch__delim_cur(pp)->z : "";
  if( (cmd->flags & pitch_cmd_F_NOT_IN_SANDBOX)
      && (pp->flags & pitch_ctor_F_SANDBOX_MODE) ){
    return pitch__itch_err_code(pp, PITCH_RC_ACCESS,
                               "%s %s%s is disabled in sandbox mode.",
                               isDirective ? "Directive" : "Command",
                               zD, cmd->zName);
  }
  if( cmd->arity>=0 && (unsigned)cmd->arity != al->n-1 ){
    char const * const zU = cmd->zUsage ? cmd->zUsage : "";
    return pitch__itch_errf(pp, "Invalid argument count (%u) for "
                           "%s %s%s. Usage: %s%s%s%s", al->n-1,
                           isDirective ? "directive" : "command",
                           zD, cmd->zName, zD, cmd->zName,
                           *zU ? " " : "", zU);
  }
  for( unsigned i = 0; i < al->n; ++i ){
    al->a[i].z = (char const *)v->mem + al->aOff[i];
  }
  {
    pitch__cmd_args const args = {
      .pp = pp, .cmd = cmd, .argc = al->n, .argv = al->a,
      .isDirective = isDirective
    };
    pitch_err_reset(pp) /* start with an empty result */;
    /* The ref keeps cmd (and its state) alive even if f(), or anything
       it calls, replaces it in the registry. */
    if( reg ) pitch__cmd_ref(reg);
    rc = cmd->f(&args);
  }
  if( PITCH_RC_ITCH_F_USAGE==rc && !pp->result.b.used ){
    char const * const zU = cmd->zUsage ? cmd->zUsage : "";
    pitch__itch_errpos(pp, &al->a[0].tok);
    rc = pitch__itch_err_code(pp, PITCH_RC_ITCH_F_USAGE,
                             "Usage: %s%s%s%s", zD, cmd->zName,
                             *zU ? " " : "", zU);
  }else if( rc && !pp->result.code ){
    pitch__itch_errpos(pp, &al->a[0].tok);
    rc = pitch__itch_err_code(pp, rc, "%s %s%s failed without "
                             "setting a message.",
                             isDirective ? "Directive" : "Command",
                             zD, cmd->zName);
  }else{
    rc = pp->result.code;
  }
  if( reg ) pitch__cmd_unref(reg);
  return rc;
}

int pitch__eval(pitch * pp, char const * zName, char const * z,
               pitch_strlen_t n){
  pitch__tizer tz;
  pitch__tizer * const up = pp->eval.tz;
  pitch__arglist al;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !z ) return pitch__err_setf(pp, PITCH_RC_MISUSE, "NULL script.");
  if( pp->eval.depth >= PITCH__MAX_FRAMES ){
    return pitch__itch_errf(pp, "Recursion too deep (max %d levels). "
                           "Infinite recursion?", PITCH__MAX_FRAMES);
  }
  if( !pp->cmd.builtins ){
    if( (rc = pitch__cmd_install_builtins(pp)) ) return rc;
    pp->cmd.builtins = true;
  }
  pitch_error_reset(&pp->eval.tzErr);
  pitch__arglist_get(pp, &al);
  pitch__eval_tz_init(pp, &tz, zName, z, n);
  pp->eval.tz = &tz;
  ++pp->eval.depth;
  pitch_err_reset(pp) /* an empty script has an empty result */;
  rc = 0;
  while( 0==rc && tz.zPos<tz.zEnd ){
    rc = pitch__eval_next_line(pp, &tz, &al);
    if( 0==rc && al.n ) rc = pitch__eval_line(pp, &al, false);
  }
  pitch__itch_trace_capture(pp, rc);
  pitch__arglist_put(pp, &al);
  --pp->eval.depth;
  pp->eval.tz = up;
  return rc;
}

PITCH__EXPORT(int,pitch_eval)(pitch * pp, char const * zName,
                              char const * zScript,
                              pitch_strlen_t n){
  char const * zN = zName;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !zScript ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_eval(): "
                          "NULL script.");
  }
  if( !zN ){
    /* Part of the running script (e.g. a {...} argument)? Then
       report error positions relative to that one. */
    pitch__tizer const * const tz = pp->eval.tz;
    unsigned char const * const z = (unsigned char const *)zScript;
    if( !tz || !pitch__tizer_contains(tz, z)
        || !pitch__tizer_contains(tz, z + pitch__strlen(zScript, n)) ){
      zN = "<unnamed>";
    }
  }
  if( n>0 && (rc = pitch__nul_check(pp, zN, zScript, (pitch_size_t)n)) ){
    return rc;
  }
  if( pp->eval.depth ){
    /* Called while Itch code is running, e.g. from a command's
       callback: let return, break, and continue propagate. */
    return pitch__eval(pp, zN, zScript, n);
  }
  rc = pitch__eval(pp, zN, zScript, n);
  switch( rc ){
    case PITCH_RC_ITCH_RETURN:
      /* A top-level return ends the script successfully. */
      pp->result.code = 0;
      return 0;
    case PITCH_RC_ITCH_BREAK:
    case PITCH_RC_ITCH_CONTINUE:
      rc = pitch__itch_err_brc(pp, rc, zN, zScript,
                              pitch__strlen(zScript, n),
                              "%s used outside of a loop.");
      break;
    default:
      break;
  }
  pitch__itch_trace_append(pp, rc);
  return rc;
}

void pitch__itch_trace_append(pitch * pp, int rc){
  if( rc && 0==pp->eval.depth && pp->eval.trace.used
      && PITCH_RC_OOM!=pp->result.code ){
    /* The outermost eval: append the trace to the message. On OOM the
       message is left as it is. Do not clear traced: a caller of
       this function is not the place where the error happened. */
    pitch_b_append(&pp->result.b, pp->eval.trace.mem, pp->eval.trace.used);
    pitch_b_reuse(&pp->eval.trace);
  }
}

/**
   Collects the tokens of the directive line at tz's position into
   al: everything up to the first unescaped newline outside of a
   group, or EOF. A ';' may be followed only by a comment.
*/
static int pitch__eval_directive_next(pitch * pp, pitch__tizer * tz,
                                     pitch__arglist * al){
  bool gotEOC = false;
  int rc;
  al->n = 0;
  pitch__tizer_foreach(tz, rc, pitch__tizer_next_EXPAND){
    pitch__token const * const tok = &tz->token;
    if( pitch__tt_EOL==tok->ttype ) break;
    if( pitch__tt_EOC==tok->ttype ){
      gotEOC = true;
    }else if( gotEOC ){
      pitch__itch_errpos(pp, tok);
      return pitch__itch_errf(pp, "A directive line may contain only "
                             "one command.");
    }else if( (rc = pitch__arglist_append(pp, al, tok)) ){
      return rc;
    }
  }
  if( rc && pp->eval.tzErr.code ){
    rc = pitch__itch_uplift_tzerr(pp);
  }
  return rc;
}

int pitch__eval_directive(pitch * pp, pitch__tizer * tz){
  pitch__tizer * const up = pp->eval.tz;
  pitch__arglist al;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !pp->cmd.builtins ){
    if( (rc = pitch__cmd_install_builtins(pp)) ) return rc;
    pp->cmd.builtins = true;
  }
  pitch_error_reset(&pp->eval.tzErr);
  pitch__arglist_get(pp, &al);
  /* A '#' right after the delimiter is part of the name, not a
     comment. */
  tz->atBOX = false;
  tz->up = up;
  pp->eval.tz = tz;
  ++pp->eval.depth;
  pitch_err_reset(pp);
  rc = pitch__eval_directive_next(pp, tz, &al);
  if( rc ){
    /* already reported */
  }else if( !al.n ){
    pitch__tizer_errpos_set(tz, tz->zBegin);
    rc = pitch__itch_errf(pp, "Missing directive name after the "
                         "delimiter.");
  }else if( pitch__tt_Word!=al.a[0].tok.ttype || al.a[0].tok.needsInterp ){
    pitch__itch_errpos(pp, &al.a[0].tok);
    rc = pitch__itch_errf(pp, "A directive name must be a literal word.");
  }else{
    if( pp->dx ) pp->dx->zPos = tz->zPos;
    rc = pitch__eval_line(pp, &al, true);
  }
  switch( rc ){
    case 0:
      /* Directives elide their results. */
      pitch_b_reuse(&pp->result.b);
      break;
    case PITCH_RC_ITCH_BREAK:
    case PITCH_RC_ITCH_CONTINUE:
      rc = pitch__itch_err_brc(pp, rc, NULL, (char const *)tz->zBegin,
                              (pitch_size_t)(tz->zPos - tz->zBegin),
                              "%s used outside of a loop.");
      break;
    case PITCH_RC_ITCH_RETURN:
      pitch__itch_errpos(pp, &al.a[0].tok);
      rc = pitch__itch_errf(pp, "return used outside of a lambda.");
      break;
    default:
      break;
  }
  pitch__itch_trace_capture(pp, rc);
  pitch__arglist_put(pp, &al);
  --pp->eval.depth;
  pp->eval.tz = up;
  return rc;
}

/************************************************************************
  The public API for client-defined commands (see pitch.h).
************************************************************************/

PITCH__EXPORT(int,pitch_cmd_add)(pitch * pp, pitch_cmd const * c){
  pitch_flag32_t const fPublic = pitch_cmd_F_NO_INTERPOLATE
    | pitch_cmd_F_NOT_IN_SANDBOX | pitch_cmd_F_BLOCK
    | pitch_cmd_F_BLOCK_ALWAYS | pitch_cmd_F_RAW_BLOCK;
  pitch__cmd cp;
  char const * zWhy = 0;
  int rc = pitch__sticky(pp);
  if( rc ){
    /* Report that. */
  }else if( !c ){
    zWhy = "NULL";
  }else if( !c->f ){
    zWhy = "no callback";
  }else if( c->flags & ~fPublic ){
    zWhy = "unknown flags";
  }else if( (c->flags & pitch_cmd_F_RAW_BLOCK)
            && (!(c->flags & pitch_cmd_F_BLOCK)
                || (c->flags & pitch_cmd_F_BLOCK_ALWAYS)) ){
    zWhy = "pitch_cmd_F_RAW_BLOCK needs pitch_cmd_F_BLOCK and excludes "
      "pitch_cmd_F_BLOCK_ALWAYS";
  }
  if( zWhy ){
    rc = pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_cmd_add(): "
                        "invalid argument: %s.", zWhy);
  }
  if( rc ){
    if( c && c->dtor ) c->dtor(c->state);
    return rc;
  }
  cp = *c;
  cp.nName = 0;
  cp.closer = NULL;
  if( cp.flags & pitch_cmd_F_BLOCK_ALWAYS ) cp.flags |= pitch_cmd_F_BLOCK;
  return pitch__cmd_add(pp, &cp);
}

bool pitch_args_flaglike(pitch_args const * args, unsigned i){
  return i < args->argc && pitch_arg_flaglike(&args->argv[i]);
}

PITCH__EXPORT(bool,pitch_args_isflag)(pitch_args const * args, unsigned i,
                                      char const * zFlag){
  size_t const n = strlen(zFlag);
  return pitch_args_flaglike(args, i) && n==args->argv[i].n
    && 0==memcmp(args->argv[i].z, zFlag, n);
}

PITCH__EXPORT(int,pitch_args_badflag)(pitch_args const * args, unsigned i){
  assert( i < args->argc );
  return pitch_arg_badflag(args, &args->argv[i]);
}

int pitch_args_errf(pitch_args const * args, unsigned i,
                   char const * fmt, ...){
  int rc;
  va_list va;
  assert( i < args->argc );
  pitch__itch_errpos(args->pp, &args->argv[i].tok);
  va_start(va, fmt);
  rc = pitch__itch_errv(args->pp, PITCH_RC_ITCH_ERROR, fmt, va);
  va_end(va);
  return rc;
}

PITCH__EXPORT(bool,pitch_arg_flaglike)(pitch_arg const * arg){
  return pitch__tt_Word==arg->tok.ttype && !arg->tok.needsInterp
    && arg->n>1 && '-'==arg->z[0];
}
/* end file: itch.c */
/* begin file: json.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the JSON list and object support. Lists and
** objects are plain strings holding JSON, manipulated via SQLite's
** JSON functions. See PITCH__JSON_VALUE() in internal.h for the rule
** which decides how values are stored in them.
**
** Errors in the input (wrong container type, malformed JSON, bad
** keys) are reported as catchable script errors via pp's result.
** Allocation and other db-level errors are sticky.
*/
#include <assert.h>
#include <stdlib.h> /* strtoll() */
#include <string.h>

/** Binds [z,z+n) as text, using "" for a NULL z. */
static void pitch__json_bind(sqlite3_stmt * q, int ndx, char const * z,
                            pitch_size_t n, bool transient){
  sqlite3_bind_text(q, ndx, z ? z : "", z ? (int)n : 0,
                    transient ? SQLITE_TRANSIENT : SQLITE_STATIC);
}

/**
   sqlite3_step() wrapper for JSON queries. Returns SQLITE_ROW or
   SQLITE_DONE on success. On error it returns 0 after reporting it:
   SQLITE_NOMEM is sticky and all others (e.g. malformed JSON or a
   bad path) are script errors.
*/
static int pitch__json_step(pitch * pp, sqlite3_stmt * q){
  int const rc = sqlite3_step(q);
  switch( rc ){
    case SQLITE_ROW:
    case SQLITE_DONE:
      return rc;
    case SQLITE_NOMEM:
      pitch__err_setf(pp, PITCH_RC_OOM, NULL);
      return 0;
    default:
      pitch__itch_errf(pp, "%s", sqlite3_errmsg(sqlite3_db_handle(q)));
      return 0;
  }
}

/** Resets q and returns pp's result code. */
static int pitch__json_done(pitch * pp, sqlite3_stmt * q){
  sqlite3_clear_bindings(q);
  sqlite3_reset(q);
  return pp->result.code;
}

/**
   Replaces out's contents with column iCol of q's current row. Returns
   0 or an allocation error code (reported via pp).
*/
static int pitch__json_column(pitch * pp, sqlite3_stmt * q, int iCol,
                             pitch_b * out){
  char const * const z = (char const *)sqlite3_column_text(q, iCol);
  int const n = sqlite3_column_bytes(q, iCol);
  pitch_b_reuse(out);
  if( z && n ) pitch_b_append(out, z, (pitch_strlen_t)n);
  return out->rc ? pitch__err_setf(pp, out->rc, NULL) : 0;
}

PITCH__EXPORT(int,pitch_json_valid)(pitch * pp, char const * z,
                                    pitch_strlen_t n,
                                    bool * pValid){
  sqlite3_stmt * q;
  int rc;
  *pValid = false;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !z ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_json_valid(): "
                          "NULL JSON.");
  }
  if( !(q = pitch__stmt(pp, pitch__stmt_jsonValid)) ) return pp->result.code;
  pitch__json_bind(q, 1, z, pitch__strlen(z, n), false);
  rc = sqlite3_step(q);
  if( SQLITE_ROW==rc ){
    *pValid = 0!=sqlite3_column_int(q, 0);
    rc = 0;
  }else{
    rc = pitch__db_rc(pp, rc, sqlite3_sql(q));
  }
  sqlite3_clear_bindings(q);
  sqlite3_reset(q);
  return rc;
}

int pitch__json_pretty(pitch * pp, char const * z, pitch_size_t n,
                      char const * zIndent, pitch_size_t nIndent,
                      pitch_b * out){
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonPretty);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, false);
  pitch__json_bind(q, 2, zIndent, nIndent, false);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, out);
  }
  return pitch__json_done(pp, q);
}

bool pitch__json_is(pitch * pp, int type, char const * z, pitch_size_t n){
  bool rv = false;
  char const cOpen = pitch__json_LIST==type ? '[' : '{';
  char const cClose = pitch__json_LIST==type ? ']' : '}';
  if( n<2 || cOpen!=z[0] || cClose!=z[n-1] ) return false;
  if( 2==n ) return true;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonValid);
  if( !q ) return false;
  pitch__json_bind(q, 1, z, n, false);
  if( SQLITE_ROW==sqlite3_step(q) ) rv = 0!=sqlite3_column_int(q, 0);
  sqlite3_clear_bindings(q);
  sqlite3_reset(q);
  return rv;
}

int pitch__json_check(pitch * pp, int type, char const * z, pitch_size_t n){
  if( pitch__json_is(pp, type, z, n) ) return 0;
  return pp->result.code ? pp->result.code
    : pitch__itch_errf(pp, "Value is not %s: %.*s",
                      pitch__json_LIST==type ? "a list" : "an object",
                      (int)n, z);
}

int pitch__json_length(pitch * pp, int type, char const * z,
                      pitch_size_t n, int64_t * pOut){
  int rc = pitch__json_check(pp, type, z, n);
  if( rc ) return rc;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__json_LIST==type
                                      ? pitch__stmt_jsonLength
                                      : pitch__stmt_jsonCount);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, false);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    *pOut = sqlite3_column_int64(q, 0);
  }
  return pitch__json_done(pp, q);
}

/**
   Converts key [z,z+n) to a JSON path in out. A key which looks like
   a path ("$[..." for lists, "$...." for objects) is used as-is. Any
   other list key is wrapped as "$[KEY]" (after dropping a "$."
   prefix) and any other object key is quoted, $."KEY", so that it
   is always a single literal key. The path "$", which would replace
   the whole container, is rejected.
*/
static int pitch__json_path(pitch * pp, int type, char const * z,
                           pitch_size_t n, pitch_b * out){
  bool const isList = pitch__json_LIST==type;
  pitch_b_reuse(out);
  if( 1==n && '$'==z[0] ){
    return pitch__itch_errf(pp, "JSON path key '$' is not legal in this "
                           "context.");
  }
  if( n>1 && '$'==z[0] && (isList ? '['==z[1] : '.'==z[1]) ){
    pitch_b_append(out, z, (pitch_strlen_t)n);
  }else if( isList ){
    if( n>1 && '$'==z[0] && '.'==z[1] ){
      z += 2;
      n -= 2;
    }
    pitch_b_append(out, "$[", 2);
    pitch_b_append(out, z, (pitch_strlen_t)n);
    pitch_b_appendch(out, ']');
  }else{
    pitch_b_append(out, "$.\"", 3);
    for( pitch_size_t i = 0; i < n; ++i ){
      if( '"'==z[i] || '\\'==z[i] ) pitch_b_appendch(out, '\\');
      pitch_b_appendch(out, z[i]);
    }
    pitch_b_appendch(out, '"');
  }
  return out->rc ? pitch__err_setf(pp, out->rc, NULL) : 0;
}

/**
   Steps jsonGet for key [zKey,zKey+nKey) of container [z,z+n). On
   success returns 0 and *pQ is the statement, positioned on its row,
   which the caller must pass to pitch__json_done(). Column 0 is NULL
   only if the entry does not exist, and column 1 is its value.
*/
static int pitch__json_lookup(pitch * pp, int type, char const * z,
                             pitch_size_t n, char const * zKey,
                             pitch_size_t nKey, sqlite3_stmt ** pQ){
  pitch_b bKey = pitch_b_empty;
  sqlite3_stmt * q;
  int rc;
  *pQ = NULL;
  if( (rc = pitch__json_check(pp, type, z, n)) ) return rc;
  if( (rc = pitch__json_path(pp, type, zKey, nKey, &bKey)) ){
    pitch_b_clear(&bKey);
    return rc;
  }
  if( (q = pitch__stmt(pp, pitch__stmt_jsonGet)) ){
    /* TRANSIENT because the caller's output buffer may own z. */
    pitch__json_bind(q, 1, z, n, true);
    pitch__json_bind(q, 2, (char const *)bKey.mem, bKey.used, true);
    if( SQLITE_ROW==pitch__json_step(pp, q) ){
      *pQ = q;
    }else{
      pitch__json_done(pp, q);
    }
  }
  pitch_b_clear(&bKey);
  return *pQ ? 0 : pp->result.code;
}

int pitch__json_get(pitch * pp, int type, char const * z, pitch_size_t n,
                   char const * zKey, pitch_size_t nKey, pitch_b * out){
  sqlite3_stmt * q = NULL;
  int rc = pitch__json_lookup(pp, type, z, n, zKey, nKey, &q);
  if( rc ) return rc;
  if( SQLITE_NULL==sqlite3_column_type(q, 0) ){
    pitch__itch_err_code(pp, PITCH_RC_ITCH_NOT_FOUND, "No such %s: %.*s",
                        pitch__json_LIST==type ? "index" : "key",
                        (int)nKey, zKey);
  }else{
    /* Column 1 is SQLite's memory (z was bound TRANSIENT), so it's
       safe to reuse out even if out owns z. */
    pitch__json_column(pp, q, 1, out);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_has(pitch * pp, int type, char const * z, pitch_size_t n,
                   char const * zKey, pitch_size_t nKey, bool * pOut){
  sqlite3_stmt * q = NULL;
  int const rc = pitch__json_lookup(pp, type, z, n, zKey, nKey, &q);
  if( rc ) return rc;
  *pOut = SQLITE_NULL!=sqlite3_column_type(q, 0);
  return pitch__json_done(pp, q);
}

int pitch__json_indexof(pitch * pp, char const * z, pitch_size_t n,
                       char const * zVal, pitch_size_t nVal,
                       int64_t * pOut){
  int rc = pitch__json_check(pp, pitch__json_LIST, z, n);
  if( rc ) return rc;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonIndexOf);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, false);
  pitch__json_bind(q, 2, zVal, nVal, false);
  *pOut = -1;
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    *pOut = sqlite3_column_int64(q, 0);
  }
  return pitch__json_done(pp, q);
}

/** True if [z,z+n) is all decimal digits. */
static bool pitch__json_is_index(char const * z, pitch_size_t n){
  if( !n ) return false;
  for( pitch_size_t i = 0; i < n; ++i ){
    if( z[i]<'0' || z[i]>'9' ) return false;
  }
  return true;
}

int pitch__json_set(pitch * pp, int type, pitch_b * c, char const * zKey,
                   pitch_size_t nKey, char const * zVal, pitch_size_t nVal){
  char const * const z = (char const *)c->mem;
  pitch_b bKey = pitch_b_empty;
  sqlite3_stmt * q;
  int rc = pitch__json_check(pp, type, z, c->used);
  if( rc ) return rc;
  if( (rc = pitch__json_path(pp, type, zKey, nKey, &bKey)) ){
    pitch_b_clear(&bKey);
    return rc;
  }
  if( (q = pitch__stmt(pp, pitch__stmt_jsonSet)) ){
    pitch__json_bind(q, 1, z, c->used, true);
    pitch__json_bind(q, 2, (char const *)bKey.mem, bKey.used, false);
    pitch__json_bind(q, 3, zVal, nVal, false);
    if( SQLITE_ROW==pitch__json_step(pp, q) ){
      if( pitch__json_LIST==type && pitch__json_is_index(zKey, nKey)
          && (nKey>18
              || strtoll(zKey, NULL, 10) > sqlite3_column_int64(q, 1)) ){
        /* json_set() silently ignores such indexes. The one just past
           the end appends. */
        pitch__itch_errf(pp, "List index out of range: %.*s (length %lld)",
                        (int)nKey, zKey,
                        (long long)sqlite3_column_int64(q, 1));
      }else{
        pitch__json_column(pp, q, 0, c);
      }
    }
    pitch__json_done(pp, q);
  }
  pitch_b_clear(&bKey);
  return pp->result.code;
}

int pitch__json_append(pitch * pp, pitch_b * list, char const * zVal,
                      pitch_size_t nVal){
  int rc = pitch__json_check(pp, pitch__json_LIST,
                            (char const *)list->mem, list->used);
  if( rc ) return rc;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonAppend);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, (char const *)list->mem, list->used, true);
  pitch__json_bind(q, 2, zVal, nVal, false);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, list);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_keys(pitch * pp, char const * z, pitch_size_t n,
                    pitch_b * out){
  int rc = pitch__json_check(pp, pitch__json_OBJECT, z, n);
  if( rc ) return rc;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonKeys);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, true);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, out);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_unset(pitch * pp, int type, pitch_b * c, char const * zKey,
                     pitch_size_t nKey){
  pitch_b bKey = pitch_b_empty;
  sqlite3_stmt * q;
  int rc = pitch__json_check(pp, type, (char const *)c->mem, c->used);
  if( rc ) return rc;
  if( (rc = pitch__json_path(pp, type, zKey, nKey, &bKey)) ){
    pitch_b_clear(&bKey);
    return rc;
  }
  if( (q = pitch__stmt(pp, pitch__stmt_jsonRemove)) ){
    pitch__json_bind(q, 1, (char const *)c->mem, c->used, true);
    pitch__json_bind(q, 2, (char const *)bKey.mem, bKey.used, false);
    if( SQLITE_ROW==pitch__json_step(pp, q) ){
      pitch__json_column(pp, q, 0, c);
    }
    pitch__json_done(pp, q);
  }
  pitch_b_clear(&bKey);
  return pp->result.code;
}

int pitch__json_canon(pitch * pp, char const * z, pitch_size_t n,
                     pitch_b * out){
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonCanon);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, true);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, out);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_join(pitch * pp, char const * z, pitch_size_t n,
                    char const * zSep, pitch_size_t nSep, pitch_b * out){
  int rc = pitch__json_check(pp, pitch__json_LIST, z, n);
  if( rc ) return rc;
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonJoin);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, true);
  pitch__json_bind(q, 2, zSep, nSep, false);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, out);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_slice(pitch * pp, char const * z, pitch_size_t n,
                     int64_t iFrom, int64_t iTo, pitch_b * out){
  int rc = pitch__json_check(pp, pitch__json_LIST, z, n);
  if( rc ) return rc;
  assert( iFrom>=0 );
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_jsonSlice);
  if( !q ) return pp->result.code;
  pitch__json_bind(q, 1, z, n, true);
  sqlite3_bind_int64(q, 2, iFrom);
  sqlite3_bind_int64(q, 3, iTo<0 ? INT64_MAX : iTo);
  if( SQLITE_ROW==pitch__json_step(pp, q) ){
    pitch__json_column(pp, q, 0, out);
  }
  return pitch__json_done(pp, q);
}

int pitch__json_each(pitch * pp, int type, char const * z, pitch_size_t n,
                    pitch__json_each_f callback, void * state){
  sqlite3_stmt * q = NULL;
  sqlite3 * const db = pitch_db_handle(pp);
  int rc = pitch__json_check(pp, type, z, n);
  if( rc || 2==n /* empty */ ) return rc;
  if( !db ) return pp->result.code;
  /* Not a cached statement, because callback may recurse. */
  /* Objects iterate in SQLite's order, which is unspecified. */
  rc = sqlite3_prepare_v2(db, pitch__json_LIST==type
                          ? "SELECT key, value FROM json_each(?1)"
                            " ORDER BY key"
                          : "SELECT key, value FROM json_each(?1)",
                          -1, &q, NULL);
  if( rc ) return pitch__db_rc(pp, rc, "json_each");
  /* TRANSIENT because callback might modify z's owner. */
  pitch__json_bind(q, 1, z, n, true);
  while( 0==rc ){
    int const src = pitch__json_step(pp, q);
    if( SQLITE_ROW!=src ){
      if( !src ) rc = pp->result.code;
      break;
    }
    /* A JSON null comes back as an SQL NULL: pass it on as "". */
    char const * const zK = (char const *)sqlite3_column_text(q, 0);
    pitch_size_t const nK = (pitch_size_t)sqlite3_column_bytes(q, 0);
    char const * const zV = (char const *)sqlite3_column_text(q, 1);
    pitch_size_t const nV = (pitch_size_t)sqlite3_column_bytes(q, 1);
    rc = callback(state, zK ? zK : "", nK, zV ? zV : "", nV);
  }
  sqlite3_finalize(q);
  return rc;
}

PITCH__EXPORT(int,pitch_json_append)(pitch * pp, pitch_b * list,
                                     char const * zVal,
                                     pitch_strlen_t nVal){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !list ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_json_append(): "
                          "NULL list.");
  }
  if( !zVal ) zVal = "";
  return pitch__json_append(pp, list, zVal,
                           nVal<0 ? strlen(zVal) : (pitch_size_t)nVal);
}
/* end file: json.c */
/* begin file: lambda.c */
/*
** 2026-11-22:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses Itch lambdas: values with the shape
** "?name? {params} {body}" which are called when they appear in a
** command position. See doc/itch.md.
*/
#include <assert.h>
#include <string.h>

/** Max number of lambda parameters. */
#define PITCH__LAMBDA_MAX_PARAMS 32

/**
   A parsed lambda. All tokens point into the lambda's text, which
   must outlive this object.
*/
typedef struct {
  /** The whole text. */
  char const * z;
  pitch_size_t n;
  /** The optional name. Its ttype is pitch__tt_None if not set. */
  pitch__token name;
  /** The {params} and {body} groups. */
  pitch__token params;
  pitch__token body;
  /** The parameters. */
  struct {
    pitch__token name;
    /** The default value, if its ttype is not pitch__tt_None. */
    pitch__token dflt;
  } aParam[PITCH__LAMBDA_MAX_PARAMS];
  unsigned nParam;
  /** Number of parameters without defaults. They come first. */
  unsigned nRequired;
  /**
     True if the last parameter is a plain "args", which collects the
     remaining arguments. It counts in nParam but not nRequired.
  */
  bool hasRest;
} pitch__lambda;

/**
   Collects up to nMax tokens of [z,z+n) into aTok. Returns the token
   count, nMax+1 if there are more than nMax, or 0 on a tokenization
   error or if a command separator is found.
*/
static unsigned pitch__lambda_tokens(unsigned char const * z, pitch_size_t n,
                                    pitch__token * aTok, unsigned nMax){
  pitch__tizer tz;
  unsigned nTok = 0;
  int rc;
  pitch__tizer_init(&tz, NULL, z, (pitch_strlen_t)n);
  pitch__tizer_foreach(&tz, rc, pitch__tizer_next_SKIP_NL){
    if( pitch__tt_EOL==tz.token.ttype || pitch__tt_EOC==tz.token.ttype ){
      return 0;
    }
    if( nTok==nMax ) return nMax+1;
    aTok[nTok++] = tz.token;
  }
  return rc ? 0 : nTok;
}

/** True if tok is a bare word. */
static bool pitch__lambda_isword(pitch__token const * tok){
  return pitch__tt_Word==tok->ttype && !tok->needsInterp;
}

/**
   Populates L's text, name, params, and body from [z,z+n) and returns
   true if it has a lambda's shape, else returns false.
*/
static bool pitch__lambda_parse_shape(char const * z, pitch_size_t n,
                                     pitch__lambda * L){
  pitch__token aTok[3];
  unsigned const nTok =
    n ? pitch__lambda_tokens((unsigned char const *)z, n, aTok, 3) : 0;
  if( nTok<2 || nTok>3 ) return false;
  memset(L, 0, sizeof(*L));
  L->z = z;
  L->n = n;
  if( 3==nTok ){
    if( !pitch__lambda_isword(&aTok[0]) ) return false;
    L->name = aTok[0];
  }
  L->params = aTok[nTok-2];
  L->body = aTok[nTok-1];
  return pitch__tt_GroupSquiggly==L->params.ttype
    && pitch__tt_GroupSquiggly==L->body.ttype;
}

bool pitch__lambda_shape(char const * z, pitch_size_t n){
  pitch__lambda L;
  return pitch__lambda_parse_shape(z, n, &L);
}

/** True if tokens a and b have the same bytes. */
static bool pitch__lambda_tok_eq(pitch__token const * a,
                                pitch__token const * b){
  return a->n==b->n && 0==memcmp(a->z, b->z, a->n);
}

/**
   Reports a validation error for tok via pp's result, if pp is not
   NULL, and returns PITCH_RC_ITCH_ERROR (or an allocation error code).
   zFmt must contain exactly one "%.*s", which gets tok's text.
*/
static int pitch__lambda_err(pitch * pp, pitch__token const * tok,
                            char const * zFmt){
  if( !pp ) return PITCH_RC_ITCH_ERROR;
  pitch__itch_errpos(pp, tok);
  return pitch__itch_errf(pp, zFmt, (int)tok->n, tok->z);
}

/**
   Parses and validates the lambda in [z,z+n) into L. Returns 0 on
   success. On error it reports why via pp's result, if pp is not
   NULL, and returns the error code.
*/
static int pitch__lambda_parse(pitch * pp, char const * z, pitch_size_t n,
                              pitch__lambda * L){
  pitch__token aTok[PITCH__LAMBDA_MAX_PARAMS];
  unsigned nTok;
  if( !pitch__lambda_parse_shape(z, n, L) ){
    return pp
      ? pitch__itch_errf(pp, "Not a lambda: %.*s", (int)n, z)
      : PITCH_RC_ITCH_ERROR;
  }
  if( L->name.ttype
      && !pitch__varname_local_ok(L->name.z, L->name.n) ){
    return pitch__lambda_err(pp, &L->name, "Invalid lambda name: %.*s");
  }
  nTok = L->params.nInner
    ? pitch__lambda_tokens(L->params.zInner, L->params.nInner,
                          aTok, PITCH__LAMBDA_MAX_PARAMS)
    : 0;
  if( nTok>PITCH__LAMBDA_MAX_PARAMS ){
    if( pp ){
      pitch__itch_errpos(pp, &L->params);
      return pitch__itch_errf(pp, "Too many lambda parameters (max %d).",
                             PITCH__LAMBDA_MAX_PARAMS);
    }
    return PITCH_RC_ITCH_ERROR;
  }
  if( !nTok && L->params.nInner ){
    /* Not empty, so a tokenization error or a separator. */
    unsigned char const * zz = L->params.zInner;
    unsigned char const * zEnd = zz + L->params.nInner;
    pitch__skip_snl(&zz, zEnd);
    if( zz<zEnd ){
      return pitch__lambda_err(pp, &L->params,
                              "Malformed lambda parameter list: %.*s");
    }
  }
  for( unsigned i = 0; i < nTok; ++i ){
    pitch__token tName = aTok[i];
    pitch__token tDflt = pitch__token_empty_m;
    if( pitch__tt_GroupSquiggly==aTok[i].ttype ){
      /* {name default} */
      pitch__token aD[2];
      if( 2!=pitch__lambda_tokens(aTok[i].zInner, aTok[i].nInner, aD, 2) ){
        return pitch__lambda_err(pp, &aTok[i], "Expecting {name "
                                "defaultValue} for lambda parameter: %.*s");
      }
      tName = aD[0];
      tDflt = aD[1];
    }
    if( !pitch__lambda_isword(&tName)
        || !pitch__varname_local_ok(tName.z, tName.n) ){
      return pitch__lambda_err(pp, &tName, "Invalid lambda parameter name: %.*s");
    }
    for( unsigned j = 0; j < L->nParam; ++j ){
      if( pitch__lambda_tok_eq(&L->aParam[j].name, &tName) ){
        return pitch__lambda_err(pp, &tName,
                                "Duplicate lambda parameter name: %.*s");
      }
    }
    if( L->name.ttype && pitch__lambda_tok_eq(&L->name, &tName) ){
      return pitch__lambda_err(pp, &tName, "Lambda parameter has the "
                              "same name as the lambda: %.*s");
    }
    if( !tDflt.ttype && i+1==nTok
        && 4==tName.n && 0==memcmp(tName.z, "args", 4) ){
      /* As in Tcl, args is only special as the last parameter. */
      L->hasRest = true;
    }else if( !tDflt.ttype ){
      if( L->nRequired<L->nParam ){
        return pitch__lambda_err(pp, &tName, "Required lambda parameter "
                                "%.*s may not follow one with a default "
                                "value.");
      }
      ++L->nRequired;
    }
    L->aParam[L->nParam].name = tName;
    L->aParam[L->nParam].dflt = tDflt;
    ++L->nParam;
  }
  return 0;
}

bool pitch__lambda_valid(char const * z, pitch_size_t n){
  pitch__lambda L;
  return 0==pitch__lambda_parse(NULL, z, n, &L);
}

int pitch__lambda_name(pitch * pp, char const * z, pitch_size_t n){
  pitch__lambda L;
  int const rc = pitch__lambda_parse(pp, z, n, &L);
  if( rc ) return rc;
  return L.name.ttype
    ? pitch_result_set(pp, (char const *)L.name.z,
                      (pitch_strlen_t)L.name.n)
    : pitch_result_set(pp, "", 0);
}

int pitch__lambda_new(pitch * pp, pitch__arg const * aName,
                     pitch__arg const * aParams, pitch__arg const * aBody){
  pitch_b b = pitch_b_empty;
  pitch__lambda L;
  int rc;
  if( aName ) pitch_b_appendf(&b, "%.*s ", (int)aName->n, aName->z);
  pitch_b_appendf(&b, "{%.*s} {%.*s}", (int)aParams->n, aParams->z,
                 (int)aBody->n, aBody->z);
  if( b.rc ){
    rc = pitch__err_setf(pp, b.rc, NULL);
  }else if( !pitch__lambda_parse_shape((char const *)b.mem, b.used, &L)
            /* Each part must be exactly one of the lambda's parts,
               not, e.g., a brace-shifted piece of another. */
            || (aName ? !L.name.ttype || L.name.n!=aName->n
                : 0!=L.name.ttype)
            || L.params.nInner!=aParams->n
            || L.body.nInner!=aBody->n ){
    rc = pitch__itch_errf(pp, "lambda new: the parts do not form a "
                         "lambda: %.*s", (int)b.used, (char const *)b.mem);
  }else if( 0==(rc = pitch__lambda_parse(pp, (char const *)b.mem, b.used,
                                         &L)) ){
    rc = pitch_result_set(pp, (char const *)b.mem, (pitch_strlen_t)b.used);
  }
  pitch_b_clear(&b);
  return rc;
}

/** Sets the call's local vars: parameters and the lambda's name. */
static int pitch__lambda_set_vars(pitch * pp, pitch__lambda const * L,
                                 unsigned nArg, pitch__arg const * argv){
  pitch_b b = pitch_b_empty;
  unsigned const nNamed = L->nParam - L->hasRest;
  int rc = 0;
  for( unsigned i = 0; 0==rc && i < nNamed; ++i ){
    pitch__token const * const tName = &L->aParam[i].name;
    char const * zVal;
    pitch_size_t nVal;
    if( i<nArg ){
      zVal = argv[i].z;
      nVal = argv[i].n;
    }else{
      /* The default is used as-is: not interpolated or unescaped. */
      if( pitch__token_content(&L->aParam[i].dflt, &b,
                              pitch__token_content_NO_UNESCAPE) ){
        rc = pitch__err_setf(pp, b.rc, NULL);
        break;
      }
      zVal = b.used ? (char const *)b.mem : "";
      nVal = b.used;
    }
    rc = pitch__var_set(pp, pitch__frame_REL, 0, (char const *)tName->z,
                       (pitch_strlen_t)tName->n, zVal, (pitch_strlen_t)nVal);
  }
  if( 0==rc && L->hasRest ){
    /* args: a JSON list of the remaining arguments. */
    pitch__token const * const tName = &L->aParam[nNamed].name;
    pitch_b_reuse(&b);
    pitch_b_append(&b, "[]", 2);
    if( b.rc ) rc = pitch__err_setf(pp, b.rc, NULL);
    for( unsigned i = nNamed; 0==rc && i < nArg; ++i ){
      rc = pitch__json_append(pp, &b, argv[i].z, argv[i].n);
    }
    if( 0==rc ){
      rc = pitch__var_set(pp, pitch__frame_REL, 0, (char const *)tName->z,
                         (pitch_strlen_t)tName->n, (char const *)b.mem,
                         (pitch_strlen_t)b.used);
    }
  }
  pitch_b_clear(&b);
  if( 0==rc && L->name.ttype ){
    rc = pitch__var_set(pp, pitch__frame_REL, 0, (char const *)L->name.z,
                       (pitch_strlen_t)L->name.n, L->z, (pitch_strlen_t)L->n);
  }
  return rc;
}

/**
   Implements pitch__lambda_call(). If zVar is not NULL, it also sets
   the call's local variable zVar to [zVal,zVal+nVal), after the
   parameters.
*/
static int pitch__lambda_call_v(pitch * pp, unsigned argc,
                               pitch__arg const * argv, char const * zVar,
                               char const * zVal, pitch_size_t nVal){
  pitch__lambda L;
  unsigned const nArg = argc - 1;
  uint32_t fid;
  int rc;
  /* The body's script name, or NULL to use the current script's. */
  char const * zName = NULL;
  char zNameBuf[80];
  assert( argc>0 );
  if( pitch__tt_GroupSquiggly==argv[0].tok.ttype ){
    /* A literal {...} lambda: parse the script's own bytes, which are
       the same as its value, so that error positions in the body are
       relative to the script. */
    rc = pitch__lambda_parse(pp, (char const *)argv[0].tok.zInner,
                            argv[0].tok.nInner, &L);
  }else{
    rc = pitch__lambda_parse(pp, argv[0].z, argv[0].n, &L);
    if( 0==rc ){
      /* The body is a copy, not part of any script, so its error
         positions are relative to the body, named after the lambda.
         A long name is truncated. */
      if( L.name.ttype ){
        pitch_snprintf(zNameBuf, sizeof(zNameBuf), "<lambda %.*s>",
                      (int)L.name.n, (char const *)L.name.z);
        zName = zNameBuf;
      }else{
        zName = "<lambda>";
      }
    }
  }
  if( rc ) return rc;
  unsigned const nMax = L.nParam - L.hasRest;
  if( nArg<L.nRequired || (!L.hasRest && nArg>nMax) ){
    char zN[48];
    if( L.hasRest ){
      pitch_snprintf(zN, sizeof(zN), "at least %u", L.nRequired);
    }else if( L.nRequired==nMax ){
      pitch_snprintf(zN, sizeof(zN), "%u", L.nRequired);
    }else{
      pitch_snprintf(zN, sizeof(zN), "%u to %u", L.nRequired, nMax);
    }
    pitch__itch_errpos(pp, &argv[0].tok);
    return pitch__itch_errf(pp, "Lambda%s%.*s expects %s argument(s) "
                           "but got %u.", L.name.ttype ? " " : "",
                           (int)L.name.n,
                           L.name.ttype ? (char const *)L.name.z : "",
                           zN, nArg);
  }
  if( !(fid = pitch_frame_push(pp)) ) return pp->result.code;
  rc = pitch__lambda_set_vars(pp, &L, nArg, argv + 1);
  if( 0==rc && zVar ){
    rc = pitch__var_set(pp, pitch__frame_REL, 0, zVar,
                       (pitch_strlen_t)strlen(zVar), zVal,
                       (pitch_strlen_t)nVal);
  }
  if( 0==rc ){
    pitch_err_reset(pp) /* an empty body has an empty result */;
    rc = pitch__eval(pp, zName, (char const *)L.body.zInner,
                    (pitch_strlen_t)L.body.nInner);
    switch( rc ){
      case PITCH_RC_ITCH_RETURN:
        pp->result.code = rc = 0;
        break;
      case PITCH_RC_ITCH_BREAK:
      case PITCH_RC_ITCH_CONTINUE:
        pitch__itch_errpos(pp, &argv[0].tok);
        rc = pitch__itch_err_brc(pp, rc, zName, (char const *)L.body.zInner,
                                L.body.nInner,
                                "Unhandled %s in lambda body.");
        break;
    }
  }
  {
    /* Popping keeps the body's result unless it fails. */
    int const rc2 = pitch_frame_pop(pp, fid);
    if( rc2 ) rc = rc2;
  }
  return rc;
}

int pitch__lambda_call(pitch * pp, unsigned argc, pitch__arg const * argv){
  return pitch__lambda_call_v(pp, argc, argv, NULL, NULL, 0);
}

/**
   The state of a command made by pitch__lambda_cmd_add(). It is one
   allocation, which also holds the name and lambda text.
*/
typedef struct {
  /** The command's name, NUL-terminated. */
  char * zName;
  /** The lambda, NUL-terminated. */
  char * zLambda;
  pitch_size_t nLambda;
  /** The pitch__lambda_cmd_e value it was made with. */
  int mode;
} pitch__lambda_cmd;

/** Returns the name of the block variable for a pitch__lambda_cmd_e,
    or NULL if it has none. */
static char const * pitch__lambda_cmd_var(int mode){
  switch( mode ){
    case pitch__lambda_cmd_BLOCK: return "block";
    case pitch__lambda_cmd_HEREDOC: return "heredoc";
    default: return NULL;
  }
}

/** The callback of commands made by pitch__lambda_cmd_add(). */
static int pitch__lambda_cmd_f(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__lambda_cmd const * const lc = args->cmd->state;
  pitch_b blk = pitch_b_empty;
  unsigned char const * zBlk = 0;
  pitch_size_t nBlk = 0;
  bool hasBlk = false;
  unsigned argc = args->argc;
  pitch__arg * av = 0;
  int rc = 0;
  /* Get the block first: see pitch_dx_block(). */
  switch( lc->mode ){
    case pitch__lambda_cmd_BLOCK:
      rc = pitch_dx_block(args, &blk, &hasBlk);
      if( 0==rc && hasBlk ){
        zBlk = blk.used ? blk.mem : (unsigned char const *)"";
        nBlk = blk.used;
      }
      break;
    case pitch__lambda_cmd_HEREDOC:
      rc = pitch_dx_heredoc(args, &zBlk, &nBlk, &hasBlk);
      break;
    default:
      break;
  }
  if( rc ) goto end;
  if( hasBlk ) --argc /* the << or <<< */;
  av = pitch_malloc(sizeof(pitch__arg) * argc);
  if( !av ){
    rc = pitch__err_setf(pp, PITCH_RC_OOM, NULL);
    goto end;
  }
  memcpy(av, args->argv, sizeof(pitch__arg) * argc);
  /* argv[0] keeps the name's token, so that errors about the call
     point to it, but its value is the lambda. */
  av[0].z = lc->zLambda;
  av[0].n = lc->nLambda;
  rc = pitch__lambda_call_v(pp, argc, av,
                           hasBlk ? pitch__lambda_cmd_var(lc->mode) : NULL,
                           (char const *)zBlk, nBlk);
end:
  pitch_mfree(av);
  pitch_b_clear(&blk);
  return rc;
}

int pitch__lambda_cmd_add(pitch * pp, int mode, char const * z,
                         pitch_size_t n){
  pitch__lambda L;
  pitch__lambda_cmd * lc;
  pitch__cmd c;
  char const * const zVar = pitch__lambda_cmd_var(mode);
  pitch__cmd const * old;
  int rc = pitch__lambda_parse(pp, z, n, &L);
  if( rc ) return rc;
  if( !L.name.ttype ){
    return pitch__itch_errf(pp, "A lambda registered as a command must "
                           "have a name: %.*s", (int)n, z);
  }
  if( zVar ){
    pitch__token const * aT[PITCH__LAMBDA_MAX_PARAMS + 1];
    unsigned nT = 0;
    pitch_size_t const nVar = strlen(zVar);
    aT[nT++] = &L.name;
    for( unsigned i = 0; i < L.nParam; ++i ) aT[nT++] = &L.aParam[i].name;
    for( unsigned i = 0; i < nT; ++i ){
      if( aT[i]->n==nVar && 0==memcmp(aT[i]->z, zVar, nVar) ){
        return pitch__lambda_err(pp, aT[i], "The name %.*s is reserved "
                                "for the block variable.");
      }
    }
  }
  if( pitch__dx_search(pp, (char const *)L.name.z, L.name.n)
      || ((old = pitch__cmd_search(pp, (char const *)L.name.z, L.name.n))
          && old->f!=pitch__lambda_cmd_f) ){
    return pitch__lambda_err(pp, &L.name, "Cannot replace a command which "
                            "is not lambda-defined: %.*s");
  }
  lc = pitch_malloc(sizeof(*lc) + L.name.n + 1 + n + 1);
  if( !lc ) return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
  lc->zName = (char *)(lc + 1);
  memcpy(lc->zName, L.name.z, L.name.n);
  lc->zName[L.name.n] = 0;
  lc->zLambda = lc->zName + L.name.n + 1;
  memcpy(lc->zLambda, z, n);
  lc->zLambda[n] = 0;
  lc->nLambda = n;
  lc->mode = mode;
  memset(&c, 0, sizeof(c));
  c.zName = lc->zName;
  c.f = pitch__lambda_cmd_f;
  c.state = lc;
  c.dtor = pitch_mfree;
  c.arity = -1;
  c.zUsage = "?arg...?";
  switch( mode ){
    case pitch__lambda_cmd_BLOCK:
      c.flags = pitch_cmd_F_BLOCK;
      c.zUsage = "?arg...? ?<<|<<<?";
      break;
    case pitch__lambda_cmd_HEREDOC:
      c.flags = pitch_cmd_F_BLOCK | pitch_cmd_F_RAW_BLOCK;
      c.zUsage = "?arg...? ?<<|<<<?";
      break;
    default:
      break;
  }
  rc = pitch__cmd_add(pp, &c) /* frees lc on error */;
  return rc ? rc : pitch_result_set(pp, lc->zLambda,
                                    (pitch_strlen_t)lc->nLambda);
}
/* end file: lambda.c */
/* begin file: module.c */
/* end file: module.c */
/* begin file: pipe.c */
/* end file: pipe.c */
/* begin file: query.c */
/*
** 2026-11-23:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the query command, which runs SQL in pp's db.
**
** Errors in the SQL, its bindings, or its execution are reported as
** catchable script errors via pp's result. Allocation errors are
** sticky.
*/
#include <assert.h>
#include <string.h>

/**
   Reports db error rc, as for pitch__json_step(): SQLITE_NOMEM is
   sticky and all others are script errors. Returns pp's result code.
*/
static int pitch__query_err(pitch * pp, sqlite3 * db, int rc){
  if( SQLITE_NOMEM==rc ) return pitch__err_setf(pp, PITCH_RC_OOM, NULL);
  return pitch__itch_errf(pp, "%s", sqlite3_errmsg(db));
}

/**
   Binds q's parameters from the JSON list or object
   [zBind,zBind+nBind): a list's entries by index (from 1), an
   object's by name. Each object key must be a parameter's full name,
   including its ':', '$', or '@' prefix. Returns 0 or an error code.
*/
static int pitch__query_bind(pitch * pp, sqlite3_stmt * q,
                            char const * zBind, pitch_size_t nBind){
  bool const isList = pitch__json_is(pp, pitch__json_LIST, zBind, nBind);
  sqlite3_stmt * qe;
  int rc = 0;
  if( !isList && !pitch__json_is(pp, pitch__json_OBJECT, zBind, nBind) ){
    return pitch__itch_errf(pp, "bind expects a JSON list or object.");
  }
  qe = pitch__stmt(pp, pitch__stmt_jsonEach);
  if( !qe ) return pp->result.code;
  sqlite3_bind_text(qe, 1, zBind, (int)nBind, SQLITE_STATIC);
  while( 0==rc ){
    int ndx;
    int const dbrc = sqlite3_step(qe);
    if( SQLITE_DONE==dbrc ) break;
    if( SQLITE_ROW!=dbrc ){
      rc = pitch__query_err(pp, sqlite3_db_handle(qe), dbrc);
      break;
    }
    if( isList ){
      ndx = sqlite3_column_int(qe, 0) + 1;
      if( ndx > sqlite3_bind_parameter_count(q) ){
        rc = pitch__itch_errf(pp, "Bind index %d is out of range: the SQL "
                             "has %d parameter(s).", ndx,
                             sqlite3_bind_parameter_count(q));
        break;
      }
    }else{
      char const * const zKey = (char const *)sqlite3_column_text(qe, 0);
      if( !zKey || !strchr(":$@", zKey[0]) ){
        rc = pitch__itch_errf(pp, "Bind name must start with ':', '$', "
                             "or '@': %s", zKey ? zKey : "");
        break;
      }
      ndx = sqlite3_bind_parameter_index(q, zKey);
      if( !ndx ){
        rc = pitch__itch_errf(pp, "No such bind parameter: %s", zKey);
        break;
      }
    }
    int const brc = sqlite3_bind_value(q, ndx, sqlite3_column_value(qe, 1));
    if( brc ) rc = pitch__query_err(pp, sqlite3_db_handle(q), brc);
  }
  sqlite3_clear_bindings(qe);
  sqlite3_reset(qe);
  return rc;
}

/**
   The "bind $" form: binds each of q's parameters from the var named
   by the parameter's name, minus its ':', '$', or '@' prefix, as
   text. Var names are resolved as for $name interpolation. Unset vars,
   names which are not valid var names, and other parameter forms
   (?, ?NNN) are errors. Returns 0 or an error code.
*/
static int pitch__query_bind_vars(pitch * pp, sqlite3_stmt * q){
  int const nParam = sqlite3_bind_parameter_count(q);
  pitch_b b = pitch_b_empty;
  int rc = 0;
  for( int i = 1; 0==rc && i <= nParam; ++i ){
    char const * const zParam = sqlite3_bind_parameter_name(q, i);
    char const * zName;
    pitch_size_t nName;
    if( !zParam || !strchr(":$@", zParam[0]) ){
      rc = pitch__itch_errf(pp, "bind $ binds only :name, $name, and "
                           "@name parameters: %s",
                           zParam ? zParam : "?");
      break;
    }
    zName = zParam + 1;
    nName = (pitch_size_t)strlen(zName);
    if( !pitch__varname_local_ok((unsigned char const *)zName, nName)
        && !(nName>2 && ':'==zName[0] && ':'==zName[1]
             && pitch__varname_local_ok((unsigned char const *)zName+2,
                                        nName-2)) ){
      rc = pitch__itch_errf(pp, "Not a valid var name: %s", zParam);
      break;
    }
    pitch_b_reuse(&b);
    rc = pitch__var_get(pp, pitch__frame_REL, 0, zName,
                        (pitch_strlen_t)nName, &b);
    if( PITCH_RC_NOT_FOUND==rc ){
      rc = pitch__itch_errf(pp, "Var not found: %s", zName);
    }else if( 0==rc ){
      int const brc =
        sqlite3_bind_text(q, i, b.used ? (char const *)b.mem : "",
                          (int)b.used, SQLITE_TRANSIENT);
      if( brc ) rc = pitch__query_err(pp, sqlite3_db_handle(q), brc);
    }
  }
  pitch_b_clear(&b);
  return rc;
}

/**
   Runs every statement in [z,zEnd), ignoring any result rows. Returns
   0 or an error code.
*/
static int pitch__query_batch(pitch * pp, sqlite3 * db,
                             char const * z, char const * zEnd){
  while( z<zEnd ){
    sqlite3_stmt * q = NULL;
    char const * zTail = NULL;
    int dbrc = sqlite3_prepare_v2(db, z, (int)(zEnd - z), &q, &zTail);
    if( dbrc ) return pitch__query_err(pp, db, dbrc);
    if( !q ) break /* only whitespace or comments left */;
    while( SQLITE_ROW==(dbrc = sqlite3_step(q)) ){}
    sqlite3_finalize(q);
    if( SQLITE_DONE!=dbrc ) return pitch__query_err(pp, db, dbrc);
    z = zTail;
  }
  return 0;
}

/**
   The loop form of query: runs aBody, in the current frame, once per
   result row of q, after setting a var for each result column. If
   there are no rows, it runs aElse instead, if it is not NULL. The
   result is empty, a break's value, or aElse's result. Finalizes q.
*/
static int pitch__query_loop(pitch * pp, sqlite3_stmt * q,
                            pitch__arg const * aSql,
                            pitch__arg const * aBody,
                            pitch__arg const * aElse){
  int const nCol = sqlite3_column_count(q);
  bool stop = false;
  bool gotRow = false;
  int dbrc = SQLITE_DONE;
  int rc = 0;
  for( int c = 0; c < nCol; ++c ){
    char const * const zCol = sqlite3_column_name(q, c);
    if( !zCol ){
      rc = pitch__err_setf(pp, PITCH_RC_OOM, NULL);
      goto end;
    }
    if( !pitch__varname_local_ok((unsigned char const *)zCol,
                                strlen(zCol)) ){
      rc = pitch__itch_errf(pp, "Result column name is not a valid "
                           "variable name: %s. Use AS to name it.", zCol);
      goto end;
    }
  }
  pitch_err_reset(pp);
  while( !stop ){
    pitch__itch_errpos(pp, &aSql->tok);
    dbrc = sqlite3_step(q);
    if( SQLITE_ROW!=dbrc ) break;
    gotRow = true;
    for( int c = 0; 0==rc && c < nCol; ++c ){
      char const * const zCol = sqlite3_column_name(q, c);
      char const * const zVal = (char const *)sqlite3_column_text(q, c);
      int const nVal = sqlite3_column_bytes(q, c);
      rc = zCol
        ? pitch__var_set(pp, pitch__frame_REL, 0, zCol,
                        (pitch_strlen_t)strlen(zCol), zVal ? zVal : "",
                        (pitch_strlen_t)nVal)
        : pitch__err_setf(pp, PITCH_RC_OOM, NULL);
    }
    if( 0==rc ) rc = pitch_loop_rc(pp, pitch__cmd_eval_arg(pp, "<query>", aBody), &stop);
    if( rc ) goto end;
  }
  if( !stop ){
    if( SQLITE_DONE!=dbrc ){
      rc = pitch__query_err(pp, sqlite3_db_handle(q), dbrc);
    }else{
      pitch_err_reset(pp);
      if( !gotRow && aElse ){
        sqlite3_finalize(q);
        q = NULL;
        rc = pitch__cmd_eval_arg(pp, "<query>", aElse);
      }
    }
  }
end:
  sqlite3_finalize(q);
  return rc;
}

/**
   query ?-batch? SQL ?bind JSON|$? ?BODY ?else NOROWS??

   Without -batch: SQL must be a single statement with result
   columns. Without BODY, the result is the first column of the first
   result row, or empty if there are no rows, and as a directive it
   emits that result. With BODY, it is a loop: see pitch__query_loop().
   With -batch: SQL may hold any number of statements, any result rows
   are ignored, and the result is empty. A word "bind" directly after
   SQL is always the keyword, never a BODY. See doc/itch.md.
*/
int pitch__cmd_query(pitch__cmd_args const * args){
  pitch * const pp = args->pp;
  pitch__arg const * aBind = NULL;
  pitch__arg const * aSql;
  pitch__arg const * aBody = NULL;
  pitch__arg const * aElse = NULL;
  bool batch = false;
  sqlite3 * db;
  sqlite3_stmt * q = NULL;
  char const * zTail = NULL;
  char const * zEnd;
  unsigned i = 1;
  int rc = pitch__cmd_unsafe_check(args, pitch_ctor_F_NO_DB);
  int dbrc;
  if( rc ) return rc;
  for( ; i < args->argc; ++i ){
    pitch__arg const * const a = &args->argv[i];
    if( pitch_arg_isflag(a, "-batch") && !batch ){
      batch = true;
    }else if( pitch_arg_flaglike(a) ){
      return pitch_arg_badflag(args, a);
    }else{
      break;
    }
  }
  if( i == args->argc ) return PITCH_RC_ITCH_F_USAGE;
  aSql = &args->argv[i++];
  if( i < args->argc && pitch_arg_is(&args->argv[i], "bind") ){
    if( ++i == args->argc ) return PITCH_RC_ITCH_F_USAGE;
    aBind = &args->argv[i++];
  }
  switch( args->argc - i ){
    case 0: break;
    case 1: aBody = &args->argv[i]; break;
    case 3:
      if( pitch_arg_is(&args->argv[i+1], "else") ){
        aBody = &args->argv[i];
        aElse = &args->argv[i+2];
        break;
      }
      /* fall through */
    default: return PITCH_RC_ITCH_F_USAGE;
  }
  if( batch && (aBind || aBody) ){
    pitch__arg const * const a = aBind ? aBind : aBody;
    pitch__itch_errpos(pp, &a->tok);
    return pitch__itch_errf(pp, "-batch may not be used with %s.",
                           aBind ? "bind" : "a body");
  }
  pitch__itch_errpos(pp, &aSql->tok);
  db = pitch_db_handle(pp);
  if( !db ) return pitch__sticky(pp);
  zEnd = aSql->z + aSql->n;
  if( batch ) return pitch__query_batch(pp, db, aSql->z, zEnd);

  dbrc = sqlite3_prepare_v2(db, aSql->z, (int)aSql->n, &q, &zTail);
  if( dbrc ) return pitch__query_err(pp, db, dbrc);
  if( !q ) return pitch__itch_errf(pp, "Empty SQL.");
  if( zTail<zEnd ){
    /* Anything after the first statement must be whitespace or
       comments. */
    sqlite3_stmt * q2 = NULL;
    dbrc = sqlite3_prepare_v2(db, zTail, (int)(zEnd - zTail), &q2, NULL);
    if( q2 || dbrc ){
      sqlite3_finalize(q2);
      rc = dbrc ? pitch__query_err(pp, db, dbrc)
        : pitch__itch_errf(pp, "The SQL holds more than one statement. "
                          "Use -batch for that.");
      goto end;
    }
  }
  if( 0==sqlite3_column_count(q) ){
    rc = pitch__itch_errf(pp, "The SQL has no result columns. "
                         "Use -batch for that.");
    goto end;
  }
  if( aBind ){
    pitch__itch_errpos(pp, &aBind->tok);
    rc = pitch_arg_is(aBind, "$")
      ? pitch__query_bind_vars(pp, q)
      : pitch__query_bind(pp, q, aBind->z, aBind->n);
    if( rc ) goto end;
    pitch__itch_errpos(pp, &aSql->tok);
  }
  if( aBody ) return pitch__query_loop(pp, q, aSql, aBody, aElse);
  dbrc = sqlite3_step(q);
  if( SQLITE_ROW==dbrc ){
    char const * const z = (char const *)sqlite3_column_text(q, 0);
    int const n = sqlite3_column_bytes(q, 0);
    if( z && n ){
      rc = args->isDirective
        ? pitch__out(pp, z, (pitch_size_t)n)
        : pitch_result_set(pp, z, (pitch_strlen_t)n);
    }
  }else if( SQLITE_DONE!=dbrc && SQLITE_ROW!=dbrc ){
    rc = pitch__query_err(pp, db, dbrc);
  }
end:
  sqlite3_finalize(q);
  return rc;
}
/* end file: query.c */
/* begin file: pitch.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
/* Pedantic license note: some of this code originated in libfossil
   and was ported here, relicensed, by the same person who put it in
   libfossil. */
#include <assert.h>
#include <limits.h> /* LONG_MAX on darwin */
#include <string.h> /* strlen() */
#include <stddef.h> /* NULL on linux */
#include <errno.h>
#include <stdlib.h>

static const pitch_api_thunk pitchApiMethods = {
  .thunkVersion = pitch_api_thunk_version,
};

PITCH__EXPORT(void *,pitch_malloc)( pitch_size_t n ){
  return n
    ? pitch_mrealloc(NULL, n)
    : NULL;
}

PITCH__EXPORT(void,pitch_mfree)( void * mem ){
  if(mem) pitch_mrealloc(mem, 0);
}

PITCH__EXPORT(void *,pitch_mrealloc)( void * mem, pitch_size_t n ){
#if SIZE_MAX < UINT64_MAX
  if( n > (pitch_size_t)SIZE_MAX ){
    /* No object of n bytes can exist here, and passing n on to an
       allocator taking size_t would truncate it. */
    return NULL;
  }
#endif
  if(!mem){
    return n
      ? sqlite3_malloc64(n)
      : NULL;
  }else if(!n){
    sqlite3_free(mem);
    return NULL;
  }else return sqlite3_realloc64(mem, n);
}

PITCH__EXPORT(char const *,pitch_rc_cstr)(int rc){
  switch((pitch_rc_e)rc){
#define E(N,V,H) case N: return # N;
    pitch_rc_e_map(E)
#undef E
  }
  return NULL;
}

PITCH__EXPORT(bool,pitch_rc_is_script)(int rc){
  return pitch__rc_is_script(rc);
}

PITCH__EXPORT(char const *,pitch_delimiter_default)(void){
  return PITCH_DEFAULT_DELIM;
}

PITCH__EXPORT(char const *,pitch_version)(void){
  return PITCH_VERSION;
}

PITCH__EXPORT(char const *,pitch_version_json)(pitch_size_t *n){
  static char const * const j = "{"
    "\"version\":\"" PITCH_LIB_VERSION "\","
    "\"hash\":\"" PITCH_LIB_VERSION_HASH "\","
    "\"timestamp\":\"" PITCH_LIB_VERSION_TIMESTAMP "\""
    "}";
  if( n ) *n = pitch__strlen(j, -1);
  return j;
}

PITCH__EXPORT(int,pitch_ctor)(pitch **p, pitch_ctor_opt const * opt){
  static const pitch_ctor_opt dfltOpt = {0};
  static const pitch empty = {
    .api    = &pitchApiMethods,
    .db     = {.h = NULL, .zFile = NULL, .aStmt = {0}},
    .flags  = 0,
    .out    = pitch_outputer_empty_m,
    .result = {.code = 0, .b = pitch_b_empty_m},
    .eval   = {.tz = NULL, .depth = 0, .tzErr = pitch_error_empty_m,
               .trace = pitch_b_empty_m, .traced = false, .zBrc = NULL},
    .cmd    = {.a = NULL, .n = 0, .na = 0, .builtins = false},
    .test   = {.nPass = 0, .nFail = 0},
    .dx     = NULL,
    .delim  = {.a = {{.n = sizeof(PITCH_DEFAULT_DELIM) - 1,
                     .z = PITCH_DEFAULT_DELIM}}, .n = 1},
    .at     = {.a = {{.on = false, .open = {.n = 1, .z = "@"},
                  .close = {.n = 1, .z = "@"}}}, .n = 1},
    .frame  = {.a = {{0,0,0}}, .n = 1, .cur = 0, .nextId = 0}
  };
  pitch * pp;

  *p = NULL;
  if( !opt ) opt = &dfltOpt;

  if( sqlite3_libversion_number() < 3054000 ){
    return pitch_error_setf(opt->error, PITCH_RC_UNSUPPORTED,
                           "Pitch requires SQLite 3.54.0+ "
                           "for %%J formatting, but got version %s.",
                            sqlite3_libversion());
  }
  if( opt->flags & ~(pitch_flag32_t)pitch__ctor_F_ALL ){
    return pitch_error_setf(opt->error, PITCH_RC_MISUSE,
                           "pitch_ctor(): invalid flags.");
  }
  pp = pitch_malloc(sizeof(*pp));
  if( !pp ) return pitch_error_set(opt->error, PITCH_RC_OOM, 0, 0);
  memcpy(pp, &empty, sizeof(empty))
    /* memcpy() so that scmp::api can be a (T const * const). */;
  pp->flags = opt->flags;
  if( opt->dbFile && !(pp->db.zFile = pitch_strdup(opt->dbFile)) ){
    pitch_mfree(pp);
    return pitch_error_set(opt->error, PITCH_RC_OOM, 0, 0);
  }
  if( opt->init ){
    int const rc = opt->init(pp);
    if( rc ){
      if( opt->error ){
        pitch_b_swap(&pp->result.b, &opt->error->msg);
        opt->error->code = rc
          /* There is room for rc!=pitch_err_get().  We're returning rc
             as-is but taking the message from pitch_err_get(). When
             used properly, they'll match. */;
      }
      pitch_dtor(pp);
      return rc;
    }
  }
  *p = pp;
  return 0;
}

PITCH__EXPORT(void,pitch_dtor)(pitch *pp){
  if( !pp ) return;
  pitch__cmd_clear(pp);
  pitch__db_close(pp);
  pitch_b_clear(&pp->result.b);
  pitch_error_clear(&pp->eval.tzErr);
  pitch_b_clear(&pp->eval.trace);
  pitch__arglist_recycle_clear(pp);
  pitch_b_clear(&pp->inclDirs);
  pitch__bpool_clear(pp) /* after the above: they may return buffers */;
  pitch_mfree(pp->db.zFile);
  memset(pp, 0, sizeof(*pp));
  pitch_mfree(pp);
}

PITCH__EXPORT(bool,pitch_is_sandboxed)(pitch const *pp){
  return pp->flags & pitch_ctor_F_SANDBOX_MODE;
}

PITCH__EXPORT(int,pitch_arg_err_if_sandboxed)(pitch *pp,
                                              pitch_arg const * arg){
  if( 0==pp->result.code
      && pp->flags & pitch_ctor_F_SANDBOX_MODE ){
    if( arg ){
        pitch__itch_errpos(pp, &arg->tok);
        return pitch__itch_err_code(pp, PITCH_RC_ACCESS,
                                  "Unavailable in sandbox mode: %s",
                                  arg->z);
    }else{
      return pitch__itch_err_code(pp, PITCH_RC_ACCESS,
                                  "Not available in sandbox mode.");
    }
  }
  return pp->result.code;
}

int pitch__err_setfv(pitch * pp, int code, char const * fmt, va_list args){
  pitch_b * const b = &pp->result.b;
  pitch_b_reuse(b);
  pitch_b_reuse(&pp->eval.trace);
  pp->eval.traced = false;
  pp->result.code = code;
  if( code && PITCH_RC_OOM!=code ){
    int rc;
    if( fmt ){
      rc = pitch_b_appendfv(b, fmt, args);
    }else{
      char const * const zRc = pitch_rc_cstr(code);
      rc = zRc
        ? pitch_b_appendf(b, "%s", zRc)
        : pitch_b_appendf(b, "Result code #%d", code);
    }
    if( rc ){
      pitch_b_reuse(b);
      pp->result.code = rc;
    }
  }
  return pp->result.code;
}

int pitch__err_setf(pitch * pp, int code, char const * fmt, ...){
  int rc;
  va_list args;
  va_start(args, fmt);
  rc = pitch__err_setfv(pp, code, fmt, args);
  va_end(args);
  return rc;
}

PITCH__EXPORT(int,pitch_err_get)(pitch const * pp, char const ** zMsg,
                                 pitch_size_t * nMsg){
  int const code = pp->result.code;
  bool const hasMsg = code && pp->result.b.used;
  if( zMsg ) *zMsg = hasMsg ? (char const *)pp->result.b.mem : NULL;
  if( nMsg ) *nMsg = hasMsg ? pp->result.b.used : 0;
  return code;
}

int pitch_err_setf(pitch * pp, int code, char const * fmt, ...){
  int rc;
  va_list args;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  va_start(args, fmt);
  rc = pitch__err_setfv(pp, code, fmt, args);
  va_end(args);
  return rc;
}

PITCH__EXPORT(int,pitch_err_set)(pitch * pp, int code, char const * zMsg,
                                 pitch_strlen_t nMsg){
  if( !zMsg || !nMsg ) return pitch_err_setf(pp, code, NULL);
  nMsg = pitch__strlen(zMsg, nMsg);
  return pitch_err_setf(pp, code, "%.*s", (int)nMsg, zMsg);
}

PITCH__EXPORT(void,pitch_err_reset)(pitch * pp){
  pp->result.code = 0;
  pitch_b_reuse(&pp->result.b);
  pitch_b_reuse(&pp->eval.trace);
  pp->eval.traced = false;
}

PITCH__EXPORT(int,pitch_result_get)(pitch const * pp, char const ** z,
                                    pitch_size_t * n){
  if( z ){
    *z = pp->result.b.used ? (char const *)pp->result.b.mem : "";
  }
  if( n ) *n = pp->result.b.used;
  return pp->result.code;
}

PITCH__EXPORT(int,pitch_result_set)(pitch * pp, char const * z,
                                    pitch_strlen_t n){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  pitch_b_reuse(&pp->result.b);
  pp->result.code = 0;
  if( z && pitch_b_append(&pp->result.b, z, n) ){
    return pitch__err_setf(pp, pp->result.b.rc, NULL);
  }
  return 0;
}

int pitch_result_setf(pitch * pp, char const * fmt, ...){
  va_list va;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  pitch_b_reuse(&pp->result.b);
  pp->result.code = 0;
  va_start(va, fmt);
  pitch_b_appendfv(&pp->result.b, fmt, va);
  va_end(va);
  return pp->result.b.rc ? pitch__err_setf(pp, pp->result.b.rc, NULL) : 0;
}

/* end file: pitch.c */
/* begin file: string.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/
#include <assert.h>
#include <limits.h> /* LONG_MAX on darwin */
#include <stddef.h> /* NULL on linux */
#include <errno.h>
#include <string.h>

PITCH__EXPORT(bool, pitch_isspace)(int ch){
  return ' '==ch || '\t'==ch;
}

PITCH__EXPORT(bool, pitch_chomp)(void const * zV, pitch_size_t * n){
  unsigned char const * const z = zV;
  if( *n && '\n'==z[*n-1] ){
    --*n;
    if( *n && '\r'==z[*n-1] ) --*n;
    return true;
  }
  return false;
}

PITCH__EXPORT(void, pitch_skip_space)(char const ** p, char const * zEnd){
  unsigned char const * z = (unsigned char const *)*p;
  pitch__skip_space(&z, (unsigned char const *)zEnd);
  *p = (char const *)z;
}

PITCH__EXPORT(void, pitch_skip_snl)(char const ** p, char const * zEnd){
  unsigned char const * z = (unsigned char const *)*p;
  pitch__skip_snl(&z, (unsigned char const *)zEnd);
  *p = (char const *)z;
}

PITCH__EXPORT(void, pitch_skip_snl_trailing)(char const * zBegin,
                                           char const ** p){
  unsigned char const * z = (unsigned char const *)*p;
  pitch__skip_snl_trailing((unsigned char const *)zBegin, &z);
  *p = (char const *)z;
}

PITCH__EXPORT(bool, pitch_truthy)(char const * z, pitch_strlen_t n){
  return pitch__truthy(z, pitch__strlen(z, n));
}

PITCH__EXPORT(pitch_size_t, pitch_strlen)(char const *z, pitch_strlen_t n){
  return pitch__strlen(z, n);
}


PITCH__EXPORT(char *, pitch_strndup)( char const * src, pitch_strlen_t len ){
  if(!src) return NULL;
  pitch_b b = pitch_b_empty;
  if( pitch_b_append( &b, src, len ) ){
    assert( !b.mem );
  }
  return (char*)b.mem /*transfer ownership*/;
}

PITCH__EXPORT(char *, pitch_strdup)( char const * src ){
  return pitch_strndup(src, -1);
}

void pitch__skip_space(unsigned char const **p,
                      unsigned char const *zEnd){
  unsigned char const * z = *p;
  assert( z <= zEnd );
  while( z<zEnd && pitch_isspace(*z) ) ++z;
  *p = z;
}

void pitch__skip_snl(unsigned char const **p,
                    unsigned char const *zEnd){
  unsigned char const * z = *p;
  while( z<zEnd ){
    int const nNl = pitch__isnl(z, zEnd);
    if( nNl ) z += nNl;
    else if( pitch_isspace(*z) ) ++z;
    else break;
  }
  *p = z;
}

void pitch__skip_snl_trailing(unsigned char const *zBegin,
                             unsigned char const **p){
  unsigned char const * const zEnd = *p;
  unsigned char const * z = zEnd;
  assert( z >= zBegin );
  while( z>zBegin ){
    if( pitch_isspace(z[-1]) || '\n'==z[-1] ) --z;
    else if( '\r'==z[-1] && z<zEnd && '\n'==*z ){
      /* CR of a CRLF whose LF we just skipped. */
      --z;
    }else break;
  }
  *p = z;
}

pitch_size_t pitch__count_nl(unsigned char const *zBegin,
                           unsigned char const *zPos,
                           pitch_size_t *pCol){
  pitch_size_t nl = 0, col = 0;
  assert( zPos >= zBegin );
  for( unsigned char const * z = zBegin; z < zPos; ++z ){
    if( '\n'==*z ){
      ++nl;
      col = 0;
    }else{
      ++col;
    }
  }
  if( pCol ) *pCol = col;
  return nl;
}

int pitch__parse_int(unsigned char const *z, pitch_size_t n,
                    int64_t *pOut, unsigned char const **pEnd,
                    int *pBase){
  unsigned char const * const zStart = z;
  unsigned char const * const ze = z + n;
  bool neg = false;
  bool overflow = false;
  uint64_t u = 0;
  int base = 10;
  if( pEnd ) *pEnd = zStart;
  if( z<ze && ('-'==*z || '+'==*z) ){
    neg = '-'==*z;
    ++z;
  }
  if( z+2<ze && '0'==*z ){
    switch( z[1] ){
      case 'x': case 'X': base = 16; break;
      case 'b': case 'B': base = 2; break;
    }
  }
  unsigned char const * const zDigits = 10==base ? z : z+2;
  for( z = zDigits; z<ze; ++z ){
    unsigned d;
    unsigned char const c = *z;
    if( c>='0' && c<='9' ) d = (unsigned)(c - '0');
    else if( c>='a' && c<='f' ) d = 10u + (unsigned)(c - 'a');
    else if( c>='A' && c<='F' ) d = 10u + (unsigned)(c - 'A');
    else break;
    if( d >= (unsigned)base ) break;
    if( overflow ) continue;
    switch( base ){
      case 10:
        if( u > (UINT64_MAX - d) / 10 ) overflow = true;
        else u = u*10 + d;
        break;
      case 16:
        if( u >> 60 ) overflow = true;
        else u = (u << 4) | d;
        break;
      default:
        if( u >> 63 ) overflow = true;
        else u = (u << 1) | d;
        break;
    }
  }
  if( z==zDigits || (!pEnd && z!=ze) ) return 0;
  if( pEnd ) *pEnd = z;
  if( 10==base && u > (uint64_t)INT64_MAX + (neg ? 1 : 0) ){
    overflow = true;
  }
  if( overflow ) return -1;
  if( pOut ) *pOut = neg ? (int64_t)(0 - u) : (int64_t)u;
  if( pBase ) *pBase = base;
  return 1;
}

int pitch__find_closing(unsigned char const **zPos,
                       unsigned char const *zEnd){
  unsigned char const * z = *zPos;
  unsigned char const opener = *z;
  unsigned char const closer = pitch__closer(opener);
  bool esc = false;
  int count = 1;
  assert( closer );
  for( ++z; z < zEnd; ++z ){
    if( '\\'==*z ){
      esc = !esc;
    }else if( esc ){
      esc = false;
    }else if( closer==*z && 0==--count ){
      /* Checked before the opener for the case of "" and ''. */
      *zPos = z;
      return 0;
    }else if( opener==*z ){
      ++count;
    }
  }
  return PITCH_RC_SYNTAX;
}

int pitch__utf8_encode(unsigned int c, unsigned char *out, pitch_size_t n){
  int size;
  if( 0==c /* NUL has no place in text */
      || (c > 0xD7FF && c < 0xE000) /* UTF-16 surrogates */
      || c == 0xFFFE || c == 0xFFFF
      || c > 0x10FFFF ){
    return -1;
  }
  if( c < 0x80 ) size = 1;
  else if( c < 0x800 ) size = 2;
  else if( c < 0x10000 ) size = 3;
  else size = 4;
  if( !out ) return size;
  if( (pitch_size_t)size > n ) return -1;
  switch( size ){
    case 4:
      out[3] = (unsigned char)(0x80 | (c & 0x3F));
      c = (c >> 6) | 0x10000;
      PITCH_SWITCH_FALL_THROUGH;
    case 3:
      out[2] = (unsigned char)(0x80 | (c & 0x3F));
      c = (c >> 6) | 0x800;
      PITCH_SWITCH_FALL_THROUGH;
    case 2:
      out[1] = (unsigned char)(0x80 | (c & 0x3F));
      c = (c >> 6) | 0xC0;
      PITCH_SWITCH_FALL_THROUGH;
    default:
      out[0] = (unsigned char)c;
  }
  return size;
}

pitch_size_t pitch__utf8_offset(unsigned char const *z, pitch_size_t n,
                                pitch_size_t nChar){
  pitch_size_t i = 0;
  for( ; i < n && nChar; --nChar ){
    for( ++i; i < n && 0x80==(z[i] & 0xC0); ++i ){}
  }
  return i;
}

pitch_size_t pitch__utf8_count(unsigned char const *z, pitch_size_t n){
  pitch_size_t i = 0, c = 0;
  for( ; i < n; ++c ){
    for( ++i; i < n && 0x80==(z[i] & 0xC0); ++i ){}
  }
  return c;
}

static int pitch__hexdigit(int ch){
  if( ch>='0' && ch<='9' ) return ch - '0';
  else if( ch>='a' && ch<='f' ) return ch - 'a' + 10;
  else if( ch>='A' && ch<='F' ) return ch - 'A' + 10;
  else return -1;
}

int pitch__read_hex(unsigned char const *z, unsigned n, unsigned int *pOut){
  unsigned int v = 0;
  assert( 0==(n % 2) );
  for( unsigned i = 0; i < n; ++i ){
    int const d = pitch__hexdigit(z[i]);
    if( d<0 ) return -1;
    v = (v << 4) | (unsigned)d;
  }
  *pOut = v;
  return (int)n;
}
/* end file: string.c */
/* begin file: tok.c */
/*
** 2026-11-21:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses the tokenizer used for directive arguments and
** Itch scripts.
*/
#include <assert.h>
#include <string.h>

char const * pitch__tt_cstr(int e){
  switch( e ){
#define E(NAME,ID,SHAPE) case ID | SHAPE: return # NAME;
    pitch__tt_map(E)
#undef E
    default: return NULL;
  }
}

static int pitch__tt_for_group_char(int ch){
  switch( ch ){
    case '{': return pitch__tt_GroupSquiggly;
    case '[': return pitch__tt_GroupBrace;
    case '(': return pitch__tt_GroupParen;
    case '"': return pitch__tt_StringDQ;
    case '\'': return pitch__tt_StringSQ;
    case '`': return pitch__tt_StringBT;
    default: return 0;
  }
}

/**
   True only for bytes which may legally immediately follow a group
   or string token, or (if groupType is 0) end a run of '!'.
*/
static bool pitch__tizer_terminates_group(int groupType, int ch){
  switch( ch ){
    case 0:
    case ' ': case '\n': case '\r': case '\t': case ';': return true;
    case ']': case ')': case '}':
      /* A closer ends a run of '!', as in {a b !!}. It does not end
         a group or string token: that token's own closer has already
         been consumed, so this one is stray, e.g. {a}} or "a"}. */
      return 0==groupType;
    default: return false;
  }
}

/** True if ch may start an expression operator. */
static bool pitch__expr_op_ch(int ch){
  switch( ch ){
    case '=': case '<': case '>': case '!': case '+': case '-':
    case '*': case '/': case '%': case '&': case '|': case '^':
    case '~':
      return true;
    default:
      return false;
  }
}

/**
   Returns the length of the longest expression operator at z, which
   must satisfy pitch__expr_op_ch(). Spellings which expressions reject
   (e.g. <>) are matched too, so that they get a useful error.
*/
static unsigned pitch__expr_op_len(unsigned char const * z,
                                  unsigned char const * zEnd){
  static char const * const az[] = {
    "<<<", "==", "!=", "<=", ">=", "&&", "||", "<<", ">>", "<>"
  };
  pitch_size_t const n = (pitch_size_t)(zEnd - z);
  for( unsigned i = 0; i < sizeof(az)/sizeof(az[0]); ++i ){
    pitch_size_t const nOp = strlen(az[i]);
    if( nOp<=n && 0==memcmp(z, az[i], nOp) ) return (unsigned)nOp;
  }
  return 1;
}

/**
   Sets *zBegin and *zEnd to the input range of tz's outermost
   ancestor whose input contains tz's, for line/column purposes.
*/
static void pitch__tizer_full_range(pitch__tizer const * tz,
                                   unsigned char const **zBegin,
                                   unsigned char const **zEnd){
  pitch__tizer const * up;
  while( (up = tz->parent) ){
    if( tz->zBegin>=up->zBegin && tz->zEnd<=up->zEnd ){
      tz = up;
    }else{
      break;
    }
  }
  *zBegin = tz->zBegin;
  *zEnd = tz->zEnd;
}

bool pitch__tizer_contains(pitch__tizer const * tz,
                          unsigned char const *z){
  unsigned char const * zB = 0;
  unsigned char const * zE = 0;
  pitch__tizer_full_range(tz, &zB, &zE);
  return z>=zB && z<=zE;
}

char const * pitch__tizer_name(pitch__tizer const *tz){
  char const * z = tz->name;
  while( !z && (tz = tz->parent) ){
    z = tz->name;
  }
  return z;
}

void pitch__tizer_errpos_set(pitch__tizer *tz, unsigned char const *z){
  if( !z ){
    tz->zErrPos = NULL;
  }else if( pitch__tizer_contains(tz, z) ){
    tz->zErrPos = z;
  }
}

unsigned char const * pitch__tizer_errpos(pitch__tizer const * tz){
  unsigned char const * const z = tz->zErrPos
    ? tz->zErrPos
    : (tz->token.z ? tz->token.z : tz->zPos);
  return (z && pitch__tizer_contains(tz, z)) ? z : NULL;
}

void pitch__token_lc(pitch__tizer const * tz, pitch__token const * tok,
                    pitch_size_t *pLine, pitch_size_t *pCol){
  unsigned char const * zB = 0;
  unsigned char const * zE = 0;
  if( !tok ) tok = &tz->token;
  assert( tok->z );
  pitch__tizer_full_range(tz, &zB, &zE);
  *pLine = 1 + pitch__count_nl(zB, tok->z, pCol);
}

bool pitch__tizer_where(pitch__tizer const * tz, unsigned char const * z,
                       char const ** pzName,
                       pitch_size_t * pLine, pitch_size_t * pCol){
  pitch__token tok = pitch__token_empty_m;
  char const * zName;
  if( !z ) z = pitch__tizer_errpos(tz);
  if( !z || !pitch__tizer_contains(tz, z) ) return false;
  tok.z = z;
  pitch__token_lc(tz, &tok, pLine, pCol);
  zName = pitch__tizer_name(tz);
  *pzName = zName ? zName : "<unnamed>";
  return true;
}

static int pitch__tizer_err_setv(pitch__tizer * tz, int code,
                                char const *fmt, va_list args){
  if( !tz->err ) return code;
  sqlite3_str * const s = sqlite3_str_new(NULL);
  char const * zName = 0;
  pitch_size_t line = 0, col = 0;
  if( pitch__tizer_where(tz, NULL, &zName, &line, &col) ){
    sqlite3_str_appendf(s, "%s:%llu:%llu: ", zName,
                        (unsigned long long)line,
                        (unsigned long long)col);
  }
  sqlite3_str_vappendf(s, fmt, args);
  if( sqlite3_str_errcode(s) ){
    code = pitch_error_setf(tz->err, PITCH_RC_OOM, NULL);
  }else{
    code = pitch_error_set(tz->err, code, sqlite3_str_value(s),
                          sqlite3_str_length(s));
  }
  sqlite3_str_free(s);
  return code;
}

int pitch__tizer_err_setf(pitch__tizer * tz, int code, char const *fmt, ...){
  va_list args;
  va_start(args, fmt);
  code = pitch__tizer_err_setv(tz, code, fmt, args);
  va_end(args);
  return code;
}

void pitch__tizer_init(pitch__tizer * tz, pitch_error *err,
                      unsigned char const *z, pitch_strlen_t n){
  static const pitch__tizer empty = pitch__tizer_empty_m;
  assert( z );
  *tz = empty;
  tz->err = err;
  tz->zBegin = z;
  tz->zEnd = z + pitch__strlenu(z, n);
  pitch__tizer_rewind(tz);
}

void pitch__tizer_init_sub(pitch__tizer const *tzParent,
                          pitch__token const * tok,
                          pitch__tizer * tzSub){
  if( !tok ) tok = &tzParent->token;
  assert( tok->zInner >= tzParent->zBegin );
  assert( tok->zInner + tok->nInner <= tzParent->zEnd );
  pitch__tizer_init(tzSub, tzParent->err, tok->zInner,
                   (pitch_strlen_t)tok->nInner);
  tzSub->parent = tzParent;
}

void pitch__tizer_rewind(pitch__tizer *tz){
  static const pitch__token empty = pitch__token_empty_m;
  tz->zPos = tz->zBegin;
  tz->token = empty;
  tz->zErrPos = NULL;
  tz->atBOX = true;
}

#if !defined(PITCH_AMALGAMATION)
/* Used only by the native test tools in the canonical build. */
bool pitch__tizer_eof(pitch__tizer const *tz){
  return tz->zPos>=tz->zEnd || pitch__tt_EOF==tz->token.ttype;
}
#endif

static int pitch__tizer_next_impl(pitch__tizer * const tz,
                                 pitch_flag32_t flags){
  pitch__token * const tok = &tz->token;
  unsigned char const * z = tz->zPos;
  unsigned char const * const zEnd = tz->zEnd;
  unsigned char const * const zOrigin = z;
  unsigned char const * zEsc = 0;
  bool keepGoing = true;
  int rc = 0;
  bool const skipNL = pitch__tizer_next_SKIP_NL & flags;
  bool const skipCComments = pitch__tizer_next_SKIP_C_COMMENTS & flags;
  bool const isExpr = pitch__tizer_next_EXPR & flags;

  tz->zErrPos = NULL;
  assert( tz->zPos < tz->zEnd && "Expected from pitch__tizer_next()" );
  tok->z = z;
  tok->zInner = 0;
  tok->n = tok->nInner = 0;
  tok->ttype = pitch__tt_None;
  tok->needsInterp = false;
#define maybeSetTtype(T) if(!tok->ttype) tok->ttype = pitch__tt_ ## T
  while( z<zEnd && 0==rc && keepGoing ){
    if( isExpr && !zEsc && pitch__expr_op_ch(*z) ){
      if( tok->ttype ){
        /* End the pending token. The operator starts the next one. */
        keepGoing = false;
        continue;
      }else if( !(skipCComments && '/'==*z && z+1<zEnd && '*'==z[1]) ){
        z += pitch__expr_op_len(z, zEnd);
        tok->ttype = pitch__tt_Word;
        keepGoing = false;
        tz->atBOX = false;
        continue;
      }
      /* Else a C comment: the switch skips it. */
    }
    switch( *z ){
      case '/':
        if( tok->ttype || !skipCComments || zEsc
            || z+1==zEnd || '*'!=z[1] ){
          goto do_word;
        }
        /* Skip a C-style comment. */
        z += 2;
        while( z+1<zEnd && !('*'==*z && '/'==z[1]) ){
          ++z;
        }
        if( z+1>=zEnd ){
          pitch__tizer_errpos_set(tz, tok->z);
          rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                    "Did not find closing */ "
                                    "for C comment.");
          break;
        }
        z += 2;
        tok->z = z;
        break;
      case '!':
        /* A run of '!' is tagged as OpNot. Expression code is
           responsible for reducing it to NOT or NOT NOT. */
        if( zEsc ){
          maybeSetTtype(Word);
          zEsc = 0;
          ++z;
        }else if( tok->ttype ){
          goto do_word;
        }else{
          while( z<zEnd && '!'==*z ) ++z;
          if( z<zEnd && !pitch__tizer_terminates_group(0, *z) ){
            tok->ttype = pitch__tt_Word;
            goto do_word;
          }
          tok->ttype = pitch__tt_OpNot;
          keepGoing = false;
        }
        break;
      case '\\':
        if( zEsc ){
          maybeSetTtype(Word);
          zEsc = 0;
        }else{
          zEsc = z;
        }
        tok->needsInterp = true;
        ++z;
        tz->atBOX = false;
        continue;
      case ';':
        if( zEsc ){
          ++z;
          maybeSetTtype(Word);
        }else if( tok->ttype ){
          /* End the pending token. The ';' becomes the next one. */
          keepGoing = false;
        }else{
          tok->ttype = pitch__tt_EOC;
          ++z;
          keepGoing = false;
          tz->atBOX = true;
        }
        break;
      case '-': case '+':
      case '0': case '1': case '2': case '3': case '4':
      case '5': case '6': case '7': case '8': case '9':{
        if( zEsc ){
          rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                    "Invalid escape sequence \\%c.", *z);
          break;
        }else if( tok->ttype ){
          goto do_word;
        }
        assert( z==tok->z );
        /* Decimal, 0x hex, or 0b binary. Out-of-range values are
           still tagged as ints: range is checked where they're
           used. */
        unsigned char const * zIntEnd = 0;
        if( pitch__parse_int(z, (pitch_size_t)(zEnd - z), 0, &zIntEnd, 0)
            && (zIntEnd==zEnd || ';'==*zIntEnd || '\n'==*zIntEnd
                || pitch_isspace(*zIntEnd)
                || (isExpr && pitch__expr_op_ch(*zIntEnd))) ){
          /* No need to check for ')', '}', or the like here, e.g. for
             "{a + 1}": a group's content is sub-tokenized on its own,
             without its closer. */
          z = zIntEnd;
          tok->ttype = pitch__tt_Int;
          keepGoing = false;
          break;
        }
        /* Not a number (e.g. "-", "-x", or "1a"): a word. */
        goto do_word;
      }
      case '#':
        if( zEsc ){
          maybeSetTtype(Word);
          ++z;
          break;
        }else if( tz->atBOX ){
          /* Skip a shell/Tcl-style comment through the end of its
             line, including backslash-continued lines. */
        continue_comment:
          while( ++z<zEnd && '\n'!=*z ){}
          if( z<zEnd ){
            assert( '\n'==*z );
            if( '\\'==z[-1] ){
              goto continue_comment;
            }
            ++z /* consume \n */;
            if( skipNL ){
              tok->z = z;
              tok->ttype = 0;
            }else{
              /* A comment may end a command, so treat it as an
                 EOL. */
              tok->ttype = pitch__tt_EOL;
              keepGoing = false;
            }
            tz->atBOX = true;
            break;
          }
          /* The comment runs to the end of input, e.g. eval {# x}.
             Drop it, making this an EOF token. */
          tok->z = z;
          tok->ttype = 0;
          break;
        }
        goto do_word;
      case '\r':
        if( z+1<zEnd && '\n'==z[1] ){
          if( tok->ttype && !zEsc ){
            /* End the pending token before the CR. The next call
               sees the CRLF as an EOL. */
            keepGoing = false;
            break;
          }
          ++z;
          goto do_nl;
        }
        pitch__tizer_errpos_set(tz, z);
        rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                  "Carriage return (\\r) which is not "
                                  "part of a CRLF newline.");
        break;
      case '\n':
      do_nl:
        if( zEsc ){
          /* A backslash-escaped newline acts as a space. */
          if( tok->ttype ){
            z = zEsc /* go back to the backslash */;
            keepGoing = false;
            break;
          }
          ++z;
          pitch__skip_space(&z, zEnd);
          tok->z = z;
          /* The backslash was whitespace, not part of a token. */
          tok->needsInterp = false;
          tz->atBOX = false;
        }else if( tok->ttype ){
          /* Don't consume it: there's a pending word. */
          keepGoing = false;
          tz->atBOX = true;
        }else if( skipNL ){
          tok->z = ++z;
          tok->ttype = 0;
          tz->atBOX = true;
        }else{
          ++z;
          keepGoing = false;
          tz->atBOX = true;
          tok->ttype = pitch__tt_EOL;
        }
        break;
      case ' ': case '\t':
        if( zEsc ){
          ++z;
          maybeSetTtype(Word);
        }else if( tok->ttype ){
          keepGoing = false;
        }else{
          tok->z = ++z;
        }
        break;
      case '{': case '[': case '(':
      case '"': case '`': case '\'':{
        if( tok->ttype || zEsc ){
          if( '['==*z && !zEsc ){
            /* As in Tcl, a [...] within a word is part of that word,
               spaces and all, e.g. a[set x 1]b. */
            unsigned char const * zClose = z;
            if( pitch__find_closing(&zClose, zEnd) ){
              pitch__tizer_errpos_set(tz, z);
              rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                        "Did not find closing character "
                                        "for '['.");
              break;
            }
            z = zClose + 1;
            tok->ttype = pitch__tt_Word;
            tok->needsInterp = true;
            tz->atBOX = false;
            break;
          }
          goto do_word;
        }
        int const tty = pitch__tt_for_group_char(*z);
        unsigned char const chOpen = *z;
        assert( tty );
        tok->zInner = z+1;
        if( 0==pitch__find_closing(&z, zEnd) ){
          tok->ttype = tty;
          tok->nInner = (pitch_size_t)(z - tok->zInner);
          switch( tty ){
            case pitch__tt_GroupSquiggly:
              tok->needsInterp = false;
              break;
            case pitch__tt_GroupBrace:
            case pitch__tt_GroupParen:
              tok->needsInterp = true;
              break;
            default:
              tok->needsInterp =
                memchr(tok->zInner, '\\', tok->nInner)
                || memchr(tok->zInner, '$', tok->nInner)
                || memchr(tok->zInner, '[', tok->nInner);
              break;
          }
          ++z /* consume the closer */;
          if( z<zEnd ){
            bool const isEnd = pitch__tizer_terminates_group(tty, *z)
              || (isExpr && pitch__expr_op_ch(*z));
            if( pitch__tt_GroupBrace==tty && !isEnd ){
              /* As in Tcl, [...] followed by more word characters,
                 e.g. [set x 1]b or [a][b], is a single word. */
              tok->ttype = pitch__tt_Word;
              tok->zInner = 0;
              tok->nInner = 0;
              tok->needsInterp = true;
            }else if( (pitch__tizer_next_EXPAND & flags)
                      && pitch__tt_GroupSquiggly==tty
                      && 1==tok->nInner && '*'==*tok->zInner
                      && !isEnd ){
              /* {*}$x: this token is only the {*}. The next one is
                 the word it applies to. */
              tok->ttype = pitch__tt_Expand;
              keepGoing = false;
            }else if( !isEnd ){
              rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                        "Trailing junk (char=%c) after "
                                        "group token.", *z);
            }
          }
        }else{
          rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                    "Did not find closing character "
                                    "for '%c'.", (char)chOpen);
        }
        tz->atBOX = false;
        break;
      }
      case 'u': case 'U':
        if( zEsc ){
          /* \uXXXX and \UXXXXXXXX: validate them here so that
             unescaping can assume they are valid. */
          unsigned const nHex = 'u'==*z ? 4u : 8u;
          unsigned int cp = 0;
          if( z+nHex >= zEnd
              || (int)nHex != pitch__read_hex(z+1, nHex, &cp) ){
            rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                      "Invalid \\%c sequence. Expecting "
                                      "\\uXXXX or \\UXXXXXXXX.", *z);
            break;
          }
          if( pitch__utf8_encode(cp, NULL, 0) < 0 ){
            rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                      "Invalid code point in \\%c "
                                      "sequence.", *z);
            break;
          }
          z += 1 + nHex;
          maybeSetTtype(Word);
          break;
        }
        PITCH_SWITCH_FALL_THROUGH;
      default:
      do_word:
        if( '$'==*z ){
          tok->needsInterp = true;
          if( isExpr && !zEsc && z+1<zEnd && '{'==z[1] ){
            /* ${...}: its name may contain operator characters. */
            unsigned char const * zClose = z + 1;
            if( 0==pitch__find_closing(&zClose, zEnd) ) z = zClose;
          }
        }
        ++z;
        maybeSetTtype(Word);
        tz->atBOX = false;
        break;
    }
    zEsc = NULL;
  }
#undef maybeSetTtype
  if( 0==rc ){
    if( z==tok->z ){
      tok->ttype = pitch__tt_EOF;
      tok->n = tok->nInner = 0;
      tok->zInner = z;
    }else if( zEsc ){
      pitch__tizer_errpos_set(tz, zEsc);
      rc = pitch__tizer_err_setf(tz, PITCH_RC_SYNTAX,
                                "Stray escape sequence.");
    }else{
      assert( z>tok->z );
      assert( tok->ttype > 0 );
      tok->n = (pitch_size_t)(z - tok->z);
      if( !tok->zInner ){
        tok->zInner = tok->z;
        tok->nInner = tok->n;
      }
    }
    if( 0==rc ){
      tz->zPos = z;
      return 0;
    }
  }
  tok->ttype = pitch__tt_Error;
  tok->n = tok->nInner = 0;
  if( z<zEnd ) tok->z = z;
  tok->zInner = z;
  if( !tz->zErrPos ) tz->zErrPos = zOrigin;
  return rc;
}

int pitch__tizer_next(pitch__tizer * const tz, pitch_flag32_t flags){
  pitch__token * const tok = &tz->token;
  if( tz->zPos<tz->zEnd ){
    tok->n = 0;
    if( tz->zPos==tz->zBegin || (pitch__tizer_next_SKIP_NL & flags) ){
      pitch__skip_snl(&tz->zPos, tz->zEnd);
    }else{
      pitch__skip_space(&tz->zPos, tz->zEnd);
    }
    if( tz->zPos < tz->zEnd ){
      tok->z = tz->zPos;
      return pitch__tizer_next_impl(tz, flags);
    }
  }
  tok->ttype = pitch__tt_EOF;
  tok->n = tok->nInner = 0;
  tok->z = tok->zInner = tz->zEnd;
  return 0;
}

int pitch__token_content(pitch__token const * tok, pitch_b * b,
                        pitch_flag32_t flags){
  if( 0==(pitch__token_content_APPEND & flags) ){
    pitch_b_reuse(b);
  }
  if( pitch__token_content_WHOLE & flags ){
    return pitch_b_append(b, tok->z, (pitch_strlen_t)tok->n);
  }
  switch( tok->ttype ){
    case pitch__tt_None:
    case pitch__tt_EOF:
    case pitch__tt_Error:
      return b->rc;
    case pitch__tt_Int:
      /* Verbatim, so a leading '+' is kept, as in Tcl. */
      return pitch_b_append(b, tok->z, (pitch_strlen_t)tok->n);
    case pitch__tt_GroupBrace:
    case pitch__tt_GroupParen:
    case pitch__tt_GroupSquiggly:
    case pitch__tt_StringDQ:
    case pitch__tt_StringSQ:
    case pitch__tt_StringBT:{
      unsigned char const * z = tok->zInner;
      unsigned char const * zEnd = z + tok->nInner;
      pitch_size_t const nOld = b->used;
      int rc;
      if( pitch__token_content_TRIM & flags ){
        pitch__skip_snl(&z, zEnd);
        pitch__skip_snl_trailing(z, &zEnd);
      }
      rc = pitch_b_append(b, z, (pitch_strlen_t)(zEnd - z));
      if( 0==rc && pitch__token_is_string(tok)
          && 0==(pitch__token_content_NO_UNESCAPE & flags) ){
        pitch__b_unescape(b, nOld);
      }
      return rc;
    }
    case pitch__tt_Word:
    default:
      return pitch_b_append(b, tok->z, (pitch_strlen_t)tok->n);
  }
}

#if !defined(PITCH_AMALGAMATION)
int pitch__token_strcmp(pitch__token const * tok, char const *z,
                       pitch_strlen_t n){
  pitch_size_t const nz = pitch__strlen(z, n);
  pitch_size_t const min = nz<tok->n ? nz : tok->n;
  int const rc = memcmp(tok->z, z, min);
  if( rc || nz==tok->n ) return rc;
  return tok->n < nz ? -1 : 1;
}
#endif

int pitch__itch_is_complete(char const * zIn, pitch_strlen_t nIn){
  unsigned char const * const zB = (unsigned char const *)zIn;
  unsigned char const * const zE = zB + pitch__strlenu(zB, nIn);
  unsigned char const * z = zB;
  pitch__tizer tz;
  int rc;
  pitch__skip_snl(&z, zE);
  if( z==zE ) return pitch__complete_EMPTY;
  /* Tokenize the top level the same way pitch__eval_next_line() does,
     but without an error object: only the error position matters. */
  pitch__tizer_init(&tz, NULL, zB, (pitch_strlen_t)(zE - zB));
  pitch__tizer_foreach(&tz, rc, pitch__tizer_next_SKIP_NL
                      | pitch__tizer_next_EXPAND){}
  if( 0==rc ) return pitch__complete_YES;
  /* For an opener it cannot match, the tokenizer points errpos at
     that opener. For a stray escape it points at the backslash, and
     a trailing one is a line continuation. An opener only counts if
     nothing after it closes it, else the error was something else,
     e.g. trailing junk after a group. */
  z = pitch__tizer_errpos(&tz);
  if( z && z<zE ){
    if( '\\'==*z ){
      if( z+1==zE ) return pitch__complete_OPEN;
    }else if( pitch__tt_for_group_char(*z) ){
      if( pitch__find_closing(&z, zE) ) return pitch__complete_OPEN;
    }
  }
  return pitch__complete_NO;
}
/* end file: tok.c */
/* begin file: var.c */
/*
** 2026-11-21:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
** This file houses Itch's stack frames and variables.
*/
#include <assert.h>
#include <string.h>

#define pitch__frame_at(PP,SLOT) (&(PP)->frame.a[(SLOT)])
#define pitch__frame_cur(PP) pitch__frame_at((PP), (PP)->frame.cur)

PITCH__EXPORT(int,pitch_frame_depth)(pitch const * pp){
  return pitch__frame_cur(pp)->depth;
}

PITCH__EXPORT(uint32_t,pitch_frame_push)(pitch * pp){
  if( pp->frame.n > PITCH__MAX_FRAMES ){
    pitch__itch_errf(pp, "Recursion too deep (max %d levels). "
                    "Infinite recursion?", PITCH__MAX_FRAMES);
    return 0;
  }
  pitch__frame * const f = pitch__frame_at(pp, pp->frame.n);
  if( 0==++pp->frame.nextId ) ++pp->frame.nextId /* 0 is global */;
  f->id = pp->frame.nextId;
  f->up = pp->frame.cur;
  f->depth = (uint16_t)(pitch__frame_cur(pp)->depth + 1);
  pp->frame.cur = pp->frame.n++;
  return f->id;
}

PITCH__EXPORT(int,pitch_frame_pop)(pitch * pp, uint32_t id){
  uint16_t const slot = (uint16_t)(pp->frame.n - 1);
  pitch__frame const * const f = pitch__frame_at(pp, slot);
  if( pp->frame.n < 2 || f->id!=id || pp->frame.cur!=slot ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE, "pitch_frame_pop(): "
                          "frame #%u is not the current frame.",
                          (unsigned)id);
  }
  pp->frame.cur = f->up;
  --pp->frame.n;
  if( pp->db.h && !pitch__sticky(pp) ){
    /* If the db was never opened then no frame has any vars. */
    sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_varClearFrame);
    if( !q ) return pp->result.code;
    sqlite3_bind_int64(q, 1, (sqlite3_int64)id);
    pitch__stmt_step(pp, q, true);
  }
  return pitch__sticky(pp);
}

/**
   Resolves fi and frame to a frame slot. Returns 0 on success, else a
   script error code.
*/
static int pitch__frame_slot(pitch * pp, enum pitch__frame_e fi, int frame,
                             uint16_t * pSlot){
  int const depth = pitch_frame_depth(pp);
  int target;
  assert( pitch__frame_REL==fi || pitch__frame_ABS==fi );
  if( frame<0 || frame>depth ){
    return pitch__itch_errf(pp, "Illegal frame #%d.", frame);
  }
  target = pitch__frame_REL==fi ? depth - frame : frame;
  /* Walk up the current frame's parent chain. Each step up decreases
     the depth by exactly 1. */
  uint16_t slot = pp->frame.cur;
  while( pitch__frame_at(pp, slot)->depth > target ){
    assert( slot );
    slot = pitch__frame_at(pp, slot)->up;
  }
  assert( pitch__frame_at(pp, slot)->depth == target );
  *pSlot = slot;
  return 0;
}

PITCH__EXPORT(int,pitch_frame_up)(pitch * pp, int up, unsigned * pToken){
  uint16_t slot = 0;
  int const rc = pitch__frame_slot(pp, pitch__frame_REL, up, &slot);
  if( rc ) return rc;
  *pToken = pp->frame.cur;
  pp->frame.cur = slot;
  return 0;
}

PITCH__EXPORT(void,pitch_frame_restore)(pitch * pp, unsigned token){
  assert( token < pp->frame.n );
  pp->frame.cur = (uint16_t)token;
}

/**
   Common setup for var access: validates zName, handles a "::"
   prefix, and resolves the frame to its id. Returns 0 or an error
   code.
*/
static int pitch__var_prep(pitch * pp, enum pitch__frame_e fi, int frame,
                           char const ** pzName, pitch_strlen_t * pnName,
                           uint32_t * pFrameId){
  char const * zName = *pzName;
  pitch_size_t nName;
  uint16_t slot = 0;
  int rc;
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  if( !zName ){
    return pitch__err_setf(pp, PITCH_RC_MISUSE,
                          "NULL var name is not permitted.");
  }
  nName = pitch__strlen(zName, *pnName);
  if( nName>2 && ':'==zName[0] && ':'==zName[1] ){
    /* ::name always means the global frame. */
    fi = pitch__frame_ABS;
    frame = 0;
    zName += 2;
    nName -= 2;
  }
  rc = pitch__frame_slot(pp, fi, frame, &slot);
  if( rc ) return rc;
  *pzName = zName;
  *pnName = (pitch_strlen_t)nName;
  *pFrameId = pitch__frame_at(pp, slot)->id;
  return 0;
}

int pitch__var_set(pitch * pp, enum pitch__frame_e fi, int frame,
                   char const * zName, pitch_strlen_t nName,
                   char const * zVal, pitch_strlen_t nVal){
  uint32_t fid = 0;
  int rc = pitch__var_prep(pp, fi, frame, &zName, &nName, &fid);
  if( rc ) return rc;
  if( !zVal && !pp->db.h ) return 0 /* no vars exist yet */;
  sqlite3_stmt * const q = pitch__stmt(pp, zVal ? pitch__stmt_varSet
                                               : pitch__stmt_varUnset);
  if( !q ) return pp->result.code;
  sqlite3_bind_int64(q, 1, (sqlite3_int64)fid);
  sqlite3_bind_text(q, 2, zName, (int)nName, SQLITE_STATIC);
  if( zVal ){
    pitch_size_t const n = pitch__strlen(zVal, nVal);
    if( n ){
      /* Bound as text, not a blob: SQLite's JSON functions treat
         blobs as JSONB. */
      sqlite3_bind_text(q, 3, zVal, (int)n, SQLITE_STATIC);
    }else{
      sqlite3_bind_null(q, 3);
    }
  }
  rc = pitch__stmt_step(pp, q, true);
  return SQLITE_DONE==rc ? 0 : pp->result.code;
}

int pitch__var_get(pitch * pp, enum pitch__frame_e fi, int frame,
                  char const * zName, pitch_strlen_t nName,
                  pitch_b * out){
  uint32_t fid = 0;
  int rc = pitch__var_prep(pp, fi, frame, &zName, &nName, &fid);
  if( rc ) return rc;
  if( !pp->db.h ){
    /* No var has been set yet, so don't bother opening the db. */
    return PITCH_RC_NOT_FOUND;
  }
  sqlite3_stmt * const q = pitch__stmt(pp, pitch__stmt_varGet);
  if( !q ) return pp->result.code;
  sqlite3_bind_int64(q, 1, (sqlite3_int64)fid);
  sqlite3_bind_text(q, 2, zName, (int)nName, SQLITE_STATIC);
  switch( pitch__stmt_step(pp, q, false) ){
    case SQLITE_ROW:
      rc = 0;
      if( out ){
        int const n = sqlite3_column_bytes(q, 0);
        void const * const z = sqlite3_column_blob(q, 0);
        if( n && pitch_b_append(out, z, n) ){
          rc = pitch__err_setf(pp, out->rc, NULL);
        }
      }
      break;
    case SQLITE_DONE:
      rc = PITCH_RC_NOT_FOUND;
      break;
    default:
      rc = pp->result.code;
      break;
  }
  sqlite3_clear_bindings(q);
  sqlite3_reset(q);
  return rc;
}

/**
   If zName is NULL, sets pp's result to a sticky PITCH_RC_MISUSE
   naming zFunc and returns that, else returns pp's sticky error code,
   if any, else 0.
*/
static int pitch__var_name_check(pitch * pp, char const * zFunc,
                                char const * zName){
  if( pitch__sticky(pp) ) return pitch__sticky(pp);
  return zName ? 0 : pitch__err_setf(pp, PITCH_RC_MISUSE, "%s(): NULL "
                                    "var name.", zFunc);
}

PITCH__EXPORT(int,pitch_var_set)(pitch * pp, char const * zName,
                                 pitch_strlen_t nName,
                                 char const * zVal, pitch_strlen_t nVal){
  int const rc = pitch__var_name_check(pp, "pitch_var_set", zName);
  if( rc ) return rc;
  if( !zVal ) zVal = "";
  return pitch__var_set(pp, pitch__frame_REL, 0, zName, nName, zVal, nVal);
}

PITCH__EXPORT(int,pitch_var_get)(pitch * pp, char const * zName,
                                 pitch_strlen_t nName, pitch_b * out){
  int const rc = pitch__var_name_check(pp, "pitch_var_get", zName);
  if( rc ) return rc;
  return pitch__var_get(pp, pitch__frame_REL, 0, zName, nName, out);
}

PITCH__EXPORT(int,pitch_var_unset)(pitch * pp, char const * zName,
                                   pitch_strlen_t nName){
  int const rc = pitch__var_name_check(pp, "pitch_var_unset", zName);
  if( rc ) return rc;
  return pitch__var_set(pp, pitch__frame_REL, 0, zName, nName, NULL, 0);
}

#undef pitch__frame_at
#undef pitch__frame_cur
/* end file: var.c */
/* begin file: main.c */
/*
** 2026-11-20:
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**  * May you do good and not evil.
**  * May you find forgiveness for yourself and forgive others.
**  * May you share freely, never taking more than you give.
**
************************************************************************
*/

#if defined(PITCH_MAIN)
#include <assert.h>
#include <errno.h>
#include <stddef.h> /* NULL on linux */
#include <stdio.h>  /* FILE and friends */
#include <stdlib.h> /* EXIT_FAILURE */
#include <string.h>


#if defined(PITCH_TEST_NATIVE) || defined(PITCH_MAIN)
#include "sqlite3.h"
#endif


/**
   Called by the two main() impls, passed the newly-constructed pitch
   instance, the argv, and the nArg args which followed a "--" (aArg
   may be NULL if nArg is 0). It sets the var "::main().argv" to a
   concatenated string of all args and "::argv" to a JSON list of
   aArg, then invokes, if #defined, PITCH_MAIN_INIT(). The unusual
   characters in the first name mean that it must be written as
   ${main().argv} to dereference it from script code but
   @main().argv@ suffices for @tokens@.
*/
static int main__pitch_init(pitch *pp, int argc, char const * const * argv,
                           int nArg, char const * const * aArg){
  int rc = 0;
  pitch_b * const b = pitch_b_borrow(pp);
  int i;

  if( !b ) return PITCH_RC_OOM;
  /* Populate $::{main().argv} ... */
  for(i = 0; i < argc && !b->rc; ++i){
    if( i ) pitch_b_appendch(b, ' ');
    pitch_b_append(b, argv[i], -1);
  }
  rc = b->rc
    ? b->rc
    : pitch_var_set(pp, "::main().argv", 13,
                   (char*)b->mem, b->used);
  if( rc ) goto end;
  pitch_b_reuse(b);
  /* Args after "--" become a list in $::argv. */
  rc = pitch_b_append(b, "[]", 2);
  for(i = 0; 0==rc && i < nArg; ++i){
    rc = pitch_json_append(pp, b, aArg[i], -1);
  }
  if( 0==rc ){
    rc = pitch_var_set(pp, "::argv", 6, (char*)b->mem,
                      (pitch_strlen_t)b->used);
  }
  if( 0==rc ){
    pitch_size_t nv = 0;
    char const * const zv = pitch_version_json(&nv);
    rc = pitch_var_set(pp, "::libpitch.version", -1,
                       zv, (pitch_strlen_t)nv);
  }
#if defined(PITCH_MAIN_INIT)
  /**
     Define PITCH_MAIN_INIT to the name of a function with the
     pitch_client_init_f signature to have main() pass it on as
     pitch_ctor_opt::init. The intent is that client-side commands can be
     installed this way without editing this file.
  */
  if( 0==rc ){
    extern int PITCH_MAIN_INIT(pitch*);
    rc = PITCH_MAIN_INIT(pp);
  }
#endif
end:
  pitch_b_return(pp, b);
  return rc;
}


static void pitch__main_usage(char const * zApp, FILE * fp){
  fprintf(
    fp,
    "Usage: %s [--sandbox] [--test-summary] [--itch] [-o FILE]...\n"
    "         [-d DELIM]... [-I DIR]... [-L DIRS]... [-@]...\n"
    "         [-DNAME[=VALUE]]... [-FNAME=FILE]... [-UNAME]...\n"
    "         [--sql-trace|--sql-trace-x]... [-e SCRIPT]... FILE...\n"
    "         [-- ARG...]\n"
    "       %s --help|-?|--version\n"
    "\n"
    "Preprocesses each FILE, writing the output to stdout. Flags and\n"
    "FILEs are handled in the order given.\n"
    "\n"
    "  --sandbox       Disable commands which use the filesystem or\n"
    "                  run external programs. Must be the first\n"
    "                  argument.\n"
    "  --itch          Evaluate each FILE as an Itch script instead.\n"
    "  -o FILE         Send the output of later FILEs to FILE,\n"
    "                  truncating it first. - means stdout (the\n"
    "                  default).\n"
    "  -d DELIM|-dDELIM  Use DELIM as the directive delimiter. "
    "\"default\" means \"%s\"\n"
    "  -I DIR|-IDIR    Add DIR to ##include's search directories.\n"
    "  -@              Turn on @token@ expansion for later FILEs.\n"
    "  -DNAME[=VALUE]  Set global variable NAME to VALUE (default 1).\n"
    "  -FNAME=FILE     Set global variable NAME to FILE's contents,\n"
    "                  as-is.\n"
    "  -UNAME          Unset global variable NAME, if it is set.\n"
    "  --sql-trace     Write each SQL statement run to stderr.\n"
    "  --sql-trace-x   Like --sql-trace, with bound values expanded.\n"
    "  -e SCRIPT       Process SCRIPT as if it were a FILE named -e.\n"
    "  --version       Emit version info to stdout and exit with code 0.\n"
    "  --help|-?       Emit this very text to stdout and exit with code 0.\n"
    "  --test-summary  At the end, write \"#test summary: N passed,"
    " M failed\"\n"
    "                  to stderr.\n"
    "\n"
    "A FILE of - means stdin. The ARGs after --, which are not FILEs\n"
    "or flags, are passed to scripts as the global argv, a JSON list\n"
    "([] if there are none).\n",
    zApp, zApp, pitch_delimiter_default()
  );
}

/**
   Evaluates (if bItch) or processes the input [z,z+n) named zName,
   reporting any error to stderr. Returns 0 or an error code.
*/
static int pitch__main_run(pitch * pp, bool bItch, char const * zName,
                          char const * z, pitch_strlen_t n){
  int const rc = (bItch ? pitch_eval : pitch_process)(pp, zName, z, n);
  if( rc ){
    char const * zMsg = 0;
    pitch_err_get(pp, &zMsg, NULL);
    fprintf(stderr, "%s\n", zMsg ? zMsg : pitch_rc_cstr(rc));
  }
  return rc;
}

/**
   Points *out at a file named zName, opened for writing and truncated,
   or at stdout if zName is "-", after closing whatever it pointed at
   (unless that was stdout). Returns 0 on success. On error it reports
   the problem, leaves *out pointing at nothing, and returns non-0.
*/
static int pitch__main_out_open(char const * zApp, pitch_outputer * out,
                               char const * zName){
  pitch_outputer_cleanup(out);
  *out = pitch_outputer_FILE;
  if( 0==strcmp("-", zName) ){
    out->state = stdout;
  }else if( !(out->state = fopen(zName, "wb")) ){
    int const rc = pitch_errno_rc(errno, PITCH_RC_IO);
    fprintf(stderr, "%s: -o %s: %s: %s\n", zApp, zName,
            pitch_rc_cstr(rc), strerror(errno));
    *out = pitch_outputer_empty;
    return rc;
  }
  out->name = zName;
  return 0;
}

int main(int argc, char const * const * argv){
  bool bItch = false, bSummary = false;
  int nFile = 0;
  /* Index of the "--" arg, if any, else argc. */
  int iDashes = argc;
  int rc = 0;
  unsigned nPass = 0, nFail = 0;
  pitch * pp = 0;
  pitch_b b = pitch_b_empty;
  pitch_error err = pitch_error_empty;
  pitch_outputer out = pitch_outputer_empty;
  pitch_ctor_opt copt = {
    .error = &err
  };
  for( int i = 1; i < argc; ++i ){
    char const * const z = argv[i];
    size_t const nZ = strlen(z);
    if( '-'!=z[0] || 0==strcmp("-", z) ){
      ++nFile;
    }else if( 0==strcmp("--", z) ){
      /* The rest are script args, for $::argv. */
      iDashes = i;
      break;
    }else if( 0==strcmp("--itch", z) ){
      bItch = true;
    }else if( 0==strcmp("--sandbox", z) ){
      if( 1!=i ){
        fprintf(stderr, "%s: --sandbox, if used, must be the first "
                "argument\n", argv[0]);
        return EXIT_FAILURE;
      }
      copt.flags |= pitch_ctor_F_SANDBOX_MODE;
    }else if( 0==strcmp("-o", z) || 0==strcmp("--db-file", z) ){
      /* --db-file FILE is undocumented: a testing aid with no
         stability guarantees. */
      if( ++i==argc ){
        fprintf(stderr, "%s: %s requires a file name\n", argv[0], z);
        return EXIT_FAILURE;
      }
      if( 'd'==z[2] ) copt.dbFile = argv[i];
    }else if( 0==strncmp("-d", z, 2) ){
      if( 0==z[2] && ++i==argc ){
        fprintf(stderr, "%s: -d requires a delimiter\n", argv[0]);
        return EXIT_FAILURE;
      }
    }else if( nZ>=2 && (0==strncmp("-I", z, 2) || 0==strncmp("-L", z, 2)) ){
      if( 2==nZ && ++i==argc ){
        fprintf(stderr, "%s: %s requires a directory\n", argv[0], z);
        return EXIT_FAILURE;
      }
      /* Else the name is the part after -I */
    }else if( 0==strcmp("-@", z) ){
      /* Applied in order, below. */
    }else if( 0==strcmp("-e", z) ){
      if( ++i==argc ){
        fprintf(stderr, "%s: -e requires a script\n", argv[0]);
        return EXIT_FAILURE;
      }
      ++nFile;
    }else if( ('D'==z[1] || 'U'==z[1] || 'F'==z[1])
              && ':'==z[2] && ':'==z[3] ){
      /* As for #define and #undef. */
      fprintf(stderr, "%s: -%c names are always global, so may not "
              "start with '::': %s\n", argv[0], z[1], z);
      return EXIT_FAILURE;
    }else if( 'D'==z[1] || 'U'==z[1] ){
      char const * const zEq = strchr(z + 2, '=');
      if( !z[2] || zEq==z + 2 || ('U'==z[1] && zEq) ){
        fprintf(stderr, "%s: expecting -%cNAME%s, not %s\n", argv[0],
                z[1], 'D'==z[1] ? "[=VALUE]" : "", z);
        return EXIT_FAILURE;
      }
    }else if( 'F'==z[1] ){
      char const * const zEq = strchr(z + 2, '=');
      if( !zEq || zEq==z + 2 || !zEq[1] ){
        fprintf(stderr, "%s: expecting -FNAME=FILE, not %s\n", argv[0], z);
        return EXIT_FAILURE;
      }
    }else if( 0==strcmp("--sql-trace", z)
              || 0==strcmp("--sql-trace-x", z) ){
      /* Applied in order, below. */
    }else if( 0==strcmp("--test-summary", z) ){
      bSummary = true;
    }else if( 0==strcmp("--help", z) || 0==strcmp("-?", z)){
      pitch__main_usage(argv[0], stdout);
      return EXIT_SUCCESS;
    }else if( 0==strcmp("--version", z) ){
      printf("pitch version %s\nwith SQLite %s %s\n", pitch_version(),
             sqlite3_libversion(), sqlite3_sourceid());
      return EXIT_SUCCESS;
    }else{
      fprintf(stderr, "%s: unknown flag: %s\n", argv[0], z);
      pitch__main_usage(argv[0], stderr);
      return EXIT_FAILURE;
    }
  }
  if( !nFile ){
    pitch__main_usage(argv[0], stderr);
    return EXIT_FAILURE;
  }
  if( (rc = pitch_ctor(&pp, &copt)) ){
    char const * zErr = 0;
    pitch_error_get(&err, &zErr, NULL);
    fprintf(stderr, "%s: pitch_ctor() failed: %s%s%s\n", argv[0],
            pitch_rc_cstr(rc), zErr ? ": " : "", zErr ? zErr : "");
    pitch_error_clear(&err);
    return EXIT_FAILURE;
  }
  assert( !pitch_attokens_enabled(pp) && "Testing new API" );
  rc = main__pitch_init(pp, argc, argv, argc - iDashes - (iDashes<argc),
                       argv + iDashes + (iDashes<argc));
  if( 0==rc ){
    out = pitch_outputer_FILE;
    out.state = stdout;
    pitch_output_set(pp, &out);
  }
  for( int i = 1; 0==rc && i < iDashes; ++i ){
    char const * const zFile = argv[i];
    if( '-'==zFile[0] && 0!=strcmp("-", zFile) ){
      if( 0==strcmp("--db-file", zFile) ){
        ++i /* Handled before pitch_ctor(). */;
      }else if( 0==strcmp("-o", zFile) ){
        rc = pitch__main_out_open(argv[0], &out, argv[++i]);
        pitch_output_set(pp, &out);
      }else if( 0==strncmp("-d", zFile, 2) ){
        char const * const zz = zFile[2] ? zFile+2 : argv[++i];
        //fprintf(stderr, "zFile=%s zz=%s\n", zFile, zz);
        if( (rc = pitch_delimiter_set(pp, zz)) ){
          fprintf(stderr, "%s: -d %s: %s%s\n", argv[0], zz,
                  pitch_rc_cstr(rc), PITCH_RC_MISUSE==rc
                  ? ": a delimiter must be 1 to 32 bytes, with no spaces"
                    " or control characters" : "");
        }
      }else if( 'I'==zFile[1] ){
        char const * zz = zFile[2] ? zFile+2 : argv[++i];
        if( (rc = pitch_include_dir_add(pp, zz)) ){
          fprintf(stderr, "%s: -I %s: %s\n", argv[0], zz,
                  pitch_rc_cstr(rc));
        }
      }
      else if( 0==strcmp("-@", zFile) ){
        if( (rc = pitch_attokens_enable(pp, true)) ){
          fprintf(stderr, "%s: -@: %s\n", argv[0], pitch_rc_cstr(rc));
        }else{
          assert( pitch_attokens_enabled(pp) && "Testing new API" );
        }
      }else if( 'D'==zFile[1] || 'U'==zFile[1] ){
        char const * const zName = zFile + 2;
        char const * const zEq = strchr(zName, '=');
        pitch_strlen_t const nName = zEq
          ? (pitch_strlen_t)(zEq - zName) : -1;
        char const * zVal = zEq ? zEq+1 : "1";
        pitch_strlen_t nVal = strlen(zVal);
        rc = 'D'==zFile[1]
          ? pitch_var_set(pp, zName, nName, zVal, nVal)
          : pitch_var_unset(pp, zName, -1);
        if( rc ){
          fprintf(stderr, "%s: %s: %s\n", argv[0], zFile,
                  pitch_rc_cstr(rc));
        }
      }else if( 'F'==zFile[1] ){
        char const * const zName = zFile + 2;
        char const * const zEq = strchr(zName, '=');
        if( (rc = pitch_b_fill_from_filename(&b, zEq + 1)) ){
          fprintf(stderr, "%s: %s: cannot read %s: %s\n", argv[0], zFile,
                  zEq + 1, pitch_rc_cstr(rc));
        }else if( (rc = pitch_var_set(pp, zName,
                                     (pitch_strlen_t)(zEq - zName),
                                     b.used ? (char const *)b.mem : "",
                                     (pitch_strlen_t)b.used)) ){
          fprintf(stderr, "%s: %s: %s\n", argv[0], zFile,
                  pitch_rc_cstr(rc));
        }
      }else if( 0==strncmp("--sql-trace", zFile, 11) ){
        pitch_outputer tr = pitch_outputer_FILE;
        tr.state = stderr;
        tr.name = "stderr";
        if( (rc = pitch_sql_trace_set(pp, &tr, 'x'==zFile[12])) ){
          char const * zMsg = 0;
          pitch_err_get(pp, &zMsg, NULL);
          fprintf(stderr, "%s: %s: %s\n", argv[0], zFile,
                  zMsg ? zMsg : pitch_rc_cstr(rc));
        }
      }else if( 0==strcmp("-e", zFile) ){
        rc = pitch__main_run(pp, bItch, "-e", argv[++i], -1);
      }
      continue;
    }
    rc = pitch_b_fill_from_filename(&b, zFile);
    if( rc ){
      fprintf(stderr, "%s: cannot read %s: %s\n", argv[0], zFile,
              pitch_rc_cstr(rc));
      break;
    }
    rc = pitch__main_run(pp, bItch, zFile,
                        b.used ? (char const *)b.mem : "",
                        (pitch_strlen_t)b.used);
  }
  pitch_b_clear(&b);
  pitch_dtor(pp);
  pitch_outputer_cleanup(&out);
  sqlite3_shutdown();
  return (rc || nFail) ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* PITCH_MAIN */
/* end file: main.c */
#endif /* include guard */
