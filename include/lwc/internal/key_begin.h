/* Intentionally unguarded. Each keyed template pairs this with key_end.h. */
#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

/* Select fields from the key definition in lwc/key.h. */
#define LWC_TMPL_KEY_TYPE(type, member, hash_fn, match_fn, match_value, compare_fn) type
#define LWC_TMPL_KEY_MEMBER(type, member, hash_fn, match_fn, match_value, compare_fn) member
#define LWC_KEY_MEMBER LWC_TMPL_APPLY(LWC_TMPL_KEY_MEMBER, LWC_OPTIONS)

/* Qualifying the typedef also works when the key is a pointer. */
typedef LWC_TMPL_APPLY(LWC_TMPL_KEY_TYPE, LWC_OPTIONS) LWC_NAME(_key_type);

/* Define only the operations used by this collection. */
#if defined(LWC_TMPL_HASHSET) || defined(LWC_TMPL_HASHMAP)
#define LWC_TMPL_HASH_FN(type, member, hash_fn, match_fn, match_value, compare_fn) hash_fn
#define LWC_TMPL_MATCH_FN(type, member, hash_fn, match_fn, match_value, compare_fn) match_fn
#define LWC_TMPL_MATCH_VALUE(type, member, hash_fn, match_fn, match_value, compare_fn) match_value

#define LWC_HASH_FN LWC_TMPL_APPLY(LWC_TMPL_HASH_FN, LWC_OPTIONS)
#define LWC_MATCH_FN LWC_TMPL_APPLY(LWC_TMPL_MATCH_FN, LWC_OPTIONS)
#define LWC_MATCH_VALUE LWC_TMPL_APPLY(LWC_TMPL_MATCH_VALUE, LWC_OPTIONS)
#else
#define LWC_TMPL_COMPARE_FN(type, member, hash_fn, match_fn, match_value, compare_fn) compare_fn
#define LWC_COMPARE_FN LWC_TMPL_APPLY(LWC_TMPL_COMPARE_FN, LWC_OPTIONS)
#endif

#endif
