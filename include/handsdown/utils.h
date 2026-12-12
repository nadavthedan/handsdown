#ifndef UTILS_H
#define UTILS_H
#include <stdlib.h>

#define DEFINE_ARRAY(T, Name)                                                  \
  typedef struct {                                                             \
    T *data;                                                                   \
    size_t len, cap;                                                           \
  } Name;                                                                      \
  static inline int Name##_push(Name *a, T value) {                            \
    if (a->len == a->cap) {                                                    \
      size_t cap = a->cap ? a->cap * 2 : 8;                                    \
      T *p = realloc(a->data, cap * sizeof *p);                                \
      if (!p)                                                                  \
        return 0;                                                              \
      a->data = p;                                                             \
      a->cap = cap;                                                            \
    }                                                                          \
    a->data[a->len++] = value;                                                 \
    return 1;                                                                  \
  }                                                                            \
  static inline int Name##_pop(Name *a, T *out) {                              \
    if (a->len <= 0) {                                                         \
      return -1;                                                               \
    };                                                                         \
    *out = a->data[--a->len];                                                  \
    return 0;                                                                  \
  }                                                                            \
  static inline void Name##_free(Name *a) {                                    \
    if (!a)                                                                    \
      return;                                                                  \
    free(a->data);                                                             \
    free(a);                                                                   \
  }

double middle(double a, double b);

enum handsdown_modes {
  FREE_MODE,
  FOUR_WAY_GRID_MODE,
  QWERTY_GRID_MODE,
};

#endif
