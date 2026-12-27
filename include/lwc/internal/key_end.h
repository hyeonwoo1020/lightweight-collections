/* Intentionally unguarded. Clear the helpers after each keyed template. */
#ifdef LWC_TMPL_HASHTABLE
#undef LWC_MATCH_VALUE
#undef LWC_MATCH_FN
#undef LWC_HASH_FN
#undef LWC_TMPL_MATCH_VALUE
#undef LWC_TMPL_MATCH_FN
#undef LWC_TMPL_HASH_FN
#else
#undef LWC_COMPARE_FN
#undef LWC_TMPL_COMPARE_FN
#endif

#undef LWC_KEY_MEMBER
#undef LWC_TMPL_KEY_MEMBER
#undef LWC_TMPL_KEY_TYPE
