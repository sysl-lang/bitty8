/* Diagnostics (C99 §7.2, docs/libc.md § Diagnostics). Every inclusion defines assert afresh by the
   NDEBUG of that point, so this header has no include guard. A failing assertion is one call of
   __mica_assert, which writes "file:line: function: assertion failed: expression" and a newline on
   stderr and calls abort. */
#undef assert

#ifdef NDEBUG
#define assert(ignore) ((void)0)
#else
void __mica_assert(const char *expr, const char *file, int line, const char *func);
#define assert(expr) ((expr) ? (void)0 : __mica_assert(#expr, __FILE__, __LINE__, __func__))
#endif
