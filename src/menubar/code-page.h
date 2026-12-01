#ifndef MAK4_CODE_PAGE_H
#define MAK4_CODE_PAGE_H

/* Requires stddef.h and stdint.h. */
/* ldr x16, #8; br x16: jump to the 64-bit address that follows. */
static const uint32_t mak4_code_jump[] = {0x58000050, 0xd61f0200};

#ifdef __cplusplus
extern "C" {
#endif
const char *mak4_code_page_patch(uint32_t *target, const uint32_t *words,
    size_t count, int *kernel_error);
#ifdef __cplusplus
}
#endif

#endif
