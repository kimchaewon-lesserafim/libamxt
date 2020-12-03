#if !defined(__AMXT_PRIV_H__)
#define __AMXT_PRIV_H__

#ifdef __cplusplus
extern "C"
{
#endif

// doxygen has problems with these attributes
#if !defined(USE_DOXYGEN)
#define AMXT_PRIVATE __attribute__ ((visibility("hidden")))
#define AMXT_CONSTRUCTOR(x) __attribute__((constructor(x)))
#define AMXT_DESTRUCTOR(x) __attribute__((destructor(x)))
#define AMXT_UNUSED __attribute__((unused))
#define AMXT_WARN_UNUSED_RETURN __attribute__ ((warn_unused_result))
#else
#define AMXT_PRIVATE
#define AMXT_CONSTRUCTOR(x)
#define AMXT_DESTRUCTOR(x)
#define AMXT_UNUSED
#endif

void AMXT_PRIVATE amxt_tty_resolve(amxc_string_t* txt, void* priv);

#ifdef __cplusplus
}
#endif

#endif // __AMXT_PRIV_H__
