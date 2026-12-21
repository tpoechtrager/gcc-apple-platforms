/* The digests of corecrypto and CommonCrypto that Xcode's ld and libcodedirectory use for the hashes of a code
   signature: SHA-1 and SHA-256 through ccdigest_info, as the inline functions of corecrypto expect it (the context
   is the state, a 64 bit count of bits, one block of input and the number of bytes in it), and CCDigest. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct ccdigest_info {
  size_t output_size;
  size_t state_size;
  size_t block_size;
  size_t oid_size;
  const unsigned char* oid;
  const void* initial_state;
  void (*compress)(void* state, size_t nblocks, const void* data);
  void (*final)(const struct ccdigest_info* di, void* ctx, unsigned char* digest);
};

#define ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static uint32_t load_be32(const unsigned char* p) {
  return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void store_be32(unsigned char* p, uint32_t v) {
  p[0] = (unsigned char)(v >> 24);
  p[1] = (unsigned char)(v >> 16);
  p[2] = (unsigned char)(v >> 8);
  p[3] = (unsigned char)v;
}

/* ---- SHA-256 ---- */
static const uint32_t sha256_k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
    0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8,
    0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819,
    0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2};

static const uint32_t sha256_init[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

static void sha256_compress(void* st, size_t nblocks, const void* data) {
  uint32_t* h = st;
  const unsigned char* p = data;

  while (nblocks--) {
    uint32_t w[64], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];

    for (int i = 0; i < 16; i++)
      w[i] = load_be32(p + 4 * i);

    for (int i = 16; i < 64; i++) {
      uint32_t s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);

      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    for (int i = 0; i < 64; i++) {
      uint32_t t1 = hh + (ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25)) + ((e & f) ^ (~e & g)) + sha256_k[i] + w[i];
      uint32_t t2 = (ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));

      hh = g;
      g = f;
      f = e;
      e = d + t1;
      d = c;
      c = b;
      b = a;
      a = t1 + t2;
    }

    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += hh;
    p += 64;
  }
}

/* ---- SHA-1 ---- */
static const uint32_t sha1_init[5] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0};

static void sha1_compress(void* st, size_t nblocks, const void* data) {
  uint32_t* h = st;
  const unsigned char* p = data;

  while (nblocks--) {
    uint32_t w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];

    for (int i = 0; i < 16; i++)
      w[i] = load_be32(p + 4 * i);

    for (int i = 16; i < 80; i++)
      w[i] = ROTL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

    for (int i = 0; i < 80; i++) {
      uint32_t f, k;

      if (i < 20) {
        f = (b & c) | (~b & d);
        k = 0x5a827999;
      } else if (i < 40) {
        f = b ^ c ^ d;
        k = 0x6ed9eba1;
      } else if (i < 60) {
        f = (b & c) | (b & d) | (c & d);
        k = 0x8f1bbcdc;
      } else {
        f = b ^ c ^ d;
        k = 0xca62c1d6;
      }

      uint32_t t = ROTL(a, 5) + f + e + k + w[i];

      e = d;
      d = c;
      c = ROTL(b, 30);
      b = a;
      a = t;
    }

    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    p += 64;
  }
}

/* ---- the context of ccdigest ---- */
/* state[state_size], uint64_t nbits, unsigned char data[block_size], unsigned int num: ccdigest_ctx_size of corecrypto. */
static uint64_t* ctx_nbits(const struct ccdigest_info* di, void* ctx) {
  return (uint64_t*)((unsigned char*)ctx + di->state_size);
}

static unsigned char* ctx_data(const struct ccdigest_info* di, void* ctx) {
  return (unsigned char*)ctx + di->state_size + sizeof(uint64_t);
}

static unsigned* ctx_num(const struct ccdigest_info* di, void* ctx) {
  return (unsigned*)((unsigned char*)ctx + di->state_size + sizeof(uint64_t) + di->block_size);
}

void ccdigest_init(const struct ccdigest_info* di, void* ctx) {
  memcpy(ctx, di->initial_state, di->state_size);
  memset(ctx_nbits(di, ctx), 0, sizeof(uint64_t));
  *ctx_num(di, ctx) = 0;
}

void ccdigest_update(const struct ccdigest_info* di, void* ctx, size_t len, const void* data) {
  const unsigned char* p = data;
  unsigned char* buf = ctx_data(di, ctx);
  unsigned* num = ctx_num(di, ctx);
  uint64_t nbits;

  memcpy(&nbits, ctx_nbits(di, ctx), sizeof nbits); /* the field follows a state that need not align it */
  nbits += (uint64_t)len * 8;
  memcpy(ctx_nbits(di, ctx), &nbits, sizeof nbits);

  while (len) {
    if (*num == 0 && len >= di->block_size) {
      size_t n = len / di->block_size;

      di->compress(ctx, n, p);
      p += n * di->block_size;
      len -= n * di->block_size;
      continue;
    }

    size_t take = di->block_size - *num;

    if (take > len)
      take = len;
    memcpy(buf + *num, p, take);
    *num += (unsigned)take;
    p += take;
    len -= take;

    if (*num == di->block_size) {
      di->compress(ctx, 1, buf);
      *num = 0;
    }
  }
}

/* Padding: 0x80, zeros, the length in bits as 64 bit big-endian, to a multiple of the block size. */
static void digest_final(const struct ccdigest_info* di, void* ctx, unsigned char* digest) {
  unsigned char* buf = ctx_data(di, ctx);
  unsigned* num = ctx_num(di, ctx);
  uint64_t nbits;

  memcpy(&nbits, ctx_nbits(di, ctx), sizeof nbits);
  buf[(*num)++] = 0x80;

  if (*num > di->block_size - 8) {
    memset(buf + *num, 0, di->block_size - *num);
    di->compress(ctx, 1, buf);
    *num = 0;
  }

  memset(buf + *num, 0, di->block_size - 8 - *num);
  store_be32(buf + di->block_size - 8, (uint32_t)(nbits >> 32));
  store_be32(buf + di->block_size - 4, (uint32_t)nbits);
  di->compress(ctx, 1, buf);
  *num = 0;

  for (size_t i = 0; i < di->output_size / 4; i++)
    store_be32(digest + 4 * i, ((uint32_t*)ctx)[i]);
}

/* The DER of the OID (the length byte first, as corecrypto has it): 2.16.840.1.101.3.4.2.1 and 1.3.14.3.2.26. */
static const unsigned char sha256_oid[] = {0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01};
static const unsigned char sha1_oid[] = {0x06, 0x05, 0x2b, 0x0e, 0x03, 0x02, 0x1a};

static const struct ccdigest_info sha256_info = {32, 32, 64, sizeof sha256_oid, sha256_oid,
                                                 sha256_init, sha256_compress, digest_final};
static const struct ccdigest_info sha1_info = {20, 20, 64, sizeof sha1_oid, sha1_oid,
                                               sha1_init, sha1_compress, digest_final};

const struct ccdigest_info* ccsha256_di(void) {
  return &sha256_info;
}

const struct ccdigest_info* ccsha1_di(void) {
  return &sha1_info;
}

/* CCDigest(algorithm, data, length, output): kCCDigestSHA1 is 8 and kCCDigestSHA256 is 10. The result is 0, or
   kCCParamError (-4300) for an algorithm that is not here. */
int CCDigest(int algorithm, const void* data, size_t len, unsigned char* out) {
  const struct ccdigest_info* di = algorithm == 8 ? &sha1_info : algorithm == 10 ? &sha256_info : 0;
  uint64_t ctx[(32 + 8 + 64 + 4 + 7) / 8];

  if (!di)
    return -4300;
  ccdigest_init(di, ctx);
  ccdigest_update(di, ctx, len, data);
  di->final(di, ctx, out);
  return 0;
}
