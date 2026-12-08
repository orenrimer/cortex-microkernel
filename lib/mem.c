// The project is built without the C library. The compiler can still emit calls to
// memcpy and memset on its own, for example for `uint32_t a[16] = {0};` or a struct copy.
// These two functions are here so that such code links.
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *dst, const void *src, size_t n) {
  uint8_t *d = dst;
  const uint8_t *s = src;
  while (n--) *d++ = *s++;
  return dst;
}

void *memset(void *dst, int value, size_t n) {
  uint8_t *d = dst;
  while (n--) *d++ = (uint8_t)value;
  return dst;
}
