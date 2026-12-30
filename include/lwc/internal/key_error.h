/* Intentionally unguarded. Re-expand the offending key as a diagnostic so
 * the compiler can point to its invocation, even in a multiline template.
 * Only this diagnostic header is a system header. GCC then reports the
 * error at the caller and omits the internal expansion steps. */
#pragma GCC system_header

#if LWC_DYNAMIC
#define LWC_TMPL_KEY_SOURCE LWC_TMPL_CONCAT(LWC_TMPL_COLLECTION, _DYNAMIC)
#else
#define LWC_TMPL_KEY_SOURCE LWC_TMPL_COLLECTION
#endif

/* Form a single quoted message, then quote the whole directive for _Pragma. */
#define LWC_TMPL_KEY_PRAGMA(directive) #directive
#define LWC_TMPL_KEY_ERROR(...) LWC_TMPL_KEY_PRAGMA(GCC error #__VA_ARGS__)

#if LWC_TMPL_IS_TUPLE(LWC_TMPL_HASH_OPS)
#define LWC_TMPL_KEY_MESSAGE(collection) \
	LWC_TMPL_KEY_ERROR(collection requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM.)
#pragma push_macro("LWC_KEY_HASHED")
#undef LWC_KEY_HASHED
#define LWC_KEY_HASHED(...) _Pragma(LWC_TMPL_KEY_MESSAGE(LWC_TMPL_KEY_SOURCE))
LWC_OPTIONS
#pragma pop_macro("LWC_KEY_HASHED")
#else
#define LWC_TMPL_KEY_MESSAGE(collection) \
	LWC_TMPL_KEY_ERROR(collection requires a hashable key. Use a built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM.)
#pragma push_macro("LWC_KEY_ORDERED")
#undef LWC_KEY_ORDERED
#define LWC_KEY_ORDERED(...) _Pragma(LWC_TMPL_KEY_MESSAGE(LWC_TMPL_KEY_SOURCE))
LWC_OPTIONS
#pragma pop_macro("LWC_KEY_ORDERED")
#endif

#undef LWC_TMPL_KEY_MESSAGE
#undef LWC_TMPL_KEY_ERROR
#undef LWC_TMPL_KEY_PRAGMA
#undef LWC_TMPL_KEY_SOURCE
