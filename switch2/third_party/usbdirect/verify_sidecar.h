/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __SWITCH__
#include <switch/crypto/sha256.h>
typedef Sha256Context VerifyHash;
#else
#include <openssl/evp.h>
typedef EVP_MD_CTX *VerifyHash;
#endif
enum { VERIFY_SHA_LEN=32 };
typedef struct {
    uint64_t size;
    unsigned char sha[VERIFY_SHA_LEN];
} VerifySidecar;
/* 1 valid manifest; 0 missing; -1 present but invalid or unreadable. */
int verify_sidecar_read(const char *target, VerifySidecar *out);
bool verify_hash_start(VerifyHash *ctx);
bool verify_hash_update(VerifyHash *ctx, const void *buf, size_t len);
bool verify_hash_end(VerifyHash *ctx, unsigned char out[VERIFY_SHA_LEN]);
void verify_hash_close(VerifyHash *ctx);
