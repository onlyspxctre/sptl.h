#ifndef SPTL_H
#define SPTL_H

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#include <stdbit.h>
#endif

#if defined(_WIN32) && !defined(SP_STATIC)
#if defined(SP_WIN32_EXPORT)
#define SPExtern __declspec(dllexport)
#else
#define SPExtern __declspec(dllimport)
#endif
#else
#define SPExtern
#endif

#define INNER_CONCAT(a, b) a##b
#define CONCAT(a, b) INNER_CONCAT(a, b)

#define macro_var(id) CONCAT(id, __LINE__)

#if defined(__GNUC__) || defined(__clang__)
#define sp_unreachable()                                                                       \
    do {                                                                                       \
        fprintf(stderr, "[ERROR] <%s:%d> Unreachable segment reached!\n", __FILE__, __LINE__); \
        __builtin_unreachable();                                                               \
    } while (0)

#endif

#define KNRM "\x1B[0m"  // Normal/Reset
#define KRED "\x1B[31m" // Red Foreground
#define KGRN "\x1B[32m" // Green Foreground
#define KYEL "\x1B[33m" // Yellow Foreground
#define KBLU "\x1B[34m" // Blue Foreground
#define KMAG "\x1B[35m" // Magenta Foreground
#define KCYN "\x1B[36m" // Cyan Foreground
#define KWHT "\x1B[37m" // White Foreground

#ifdef SP_VERBOSE_LOGS
#define __fprintf_verbose(fd, format) fprintf(fd, format)
#else
#define __fprintf_verbose(fd, format) return 0
#endif

typedef enum {
    SP_INFO,
    SP_WARNING,
    SP_ERROR,
    SP_VERBOSE,
} Sp_Log_Level;

__attribute__((format(printf, 2, 3))) static inline int sp_log(Sp_Log_Level log_level, const char *format, ...) {
    va_list arg;
    FILE *fd;

    switch (log_level) {
        case SP_VERBOSE:
            fd = stdout;
            __fprintf_verbose(fd, "[" KCYN "INFO" KNRM "] ");
            break;
        case SP_WARNING:
            fd = stderr;
            fprintf(fd, "[" KYEL "WARNING" KNRM "] ");
            break;
        case SP_ERROR:
            fd = stderr;
            fprintf(fd, "[" KRED "ERROR" KNRM "] ");
            break;
        case SP_INFO:
        default:
            fd = stdout;
            fprintf(fd, "[" KGRN "INFO" KNRM "] ");
            break;
    }

    va_start(arg, format);

    int count = vfprintf(fd, format, arg);

    va_end(arg);
    fputc('\n', fd);

    return count;
}

__attribute__((format(printf, 2, 3))) static inline void sp_die(int code, const char *format, ...) {
    va_list arg;

    va_start(arg, format);

    vfprintf(stderr, format, arg);

    va_end(arg);

    exit(code);
}

#define sp_swap(a, b)                             \
    do {                                          \
        if (a == b) break;                        \
        char macro_var(temp)[sizeof(*a)];         \
        memcpy(macro_var(temp), (a), sizeof(*a)); \
        memcpy((a), (b), sizeof(*a));             \
        memcpy((b), macro_var(temp), sizeof(*a)); \
    } while (0)

#define Sp_Pair(Ta, Tb) \
    struct {            \
        Ta left;        \
        Tb right;       \
    }

/* Used to specify an Sp_Pair type as a function parameter. */
#define sp_pair_params(name, Ta, Tb) Ta CONCAT(name, _left), Tb CONCAT(name, _right)

/* Used to supply an Sp_Pair type as a function argument. */
#define sp_pair_arg(pair) (pair).left, (pair).right

/* Rebind an Sp_Pair passed as a function argument into its own structure. */
#define sp_pair_from_arg(name) {.left = CONCAT(name, _left), .right = CONCAT(name, _right)}

#define sp_pair_ptr_params(name, Ta, Tb) Ta *CONCAT(name, _left), Tb *CONCAT(name, _right)
#define sp_pair_ptr_arg(pair) &(pair)->left, &(pair)->right

/*
 * Standard-issue dynamic array.
 *
 */
#define Sp_Dynamic_Array(T) \
    struct {                \
        T *data;            \
        size_t count;       \
        size_t capacity;    \
    }

#define sp_da_type(da) __typeof__((da)->data)
#define sp_da_get(da, i) (da)->data[i]

#define SP_DA_INIT_CAP 16

#define sp_da_alloc(da, __capacity__) \
    __sp_da_alloc((void **) &(da)->data, &(da)->capacity, __capacity__, sizeof(*(da)->data))
static inline void __sp_da_alloc(void **data, size_t *capacity, size_t new_capacity, size_t type_size) {
    if (!data || !capacity) {
        return;
    }

    void *alloc = malloc(new_capacity * type_size);
    assert(alloc);

    if (*data) {
        memcpy(alloc, *data, ((new_capacity < *capacity ? new_capacity : *capacity) * type_size));
        free(*data);
    }
    *data = alloc;
    *capacity = new_capacity;
}

#define sp_da_reserve(da, __expected__)                         \
    do {                                                        \
        const size_t macro_var(expected) = (__expected__);      \
        size_t macro_var(capacity) = (da)->capacity;            \
        if (macro_var(capacity) < macro_var(expected)) {        \
            if (macro_var(capacity) == 0) {                     \
                macro_var(capacity) = macro_var(expected);      \
            }                                                   \
            while (macro_var(capacity) < macro_var(expected)) { \
                macro_var(capacity) *= 2;                       \
            }                                                   \
            sp_da_alloc(da, macro_var(capacity));               \
        }                                                       \
    } while (0)

#define sp_da_resize(da, __count__)                                                           \
    do {                                                                                      \
        size_t count = (__count__);                                                           \
        if (count > (da)->capacity) {                                                         \
            sp_da_reserve((da), count);                                                       \
        }                                                                                     \
        if (count > (da)->count) {                                                            \
            memset((da)->data + (da)->count, 0, (count - (da)->count) * sizeof(*(da)->data)); \
        }                                                                                     \
        (da)->count = count;                                                                  \
    } while (0)

#define sp_da_push(da, __element__)                                          \
    do {                                                                     \
        __typeof__(*(da)->data) macro_var(element) = (__element__);          \
        sp_da_reserve((da), !(da)->data ? SP_DA_INIT_CAP : (da)->count + 1); \
        (da)->data[(da)->count++] = macro_var(element);                      \
    } while (0)

#define sp_da_insert(da, __element__, __index__)                             \
    do {                                                                     \
        size_t macro_var(index) = (__index__);                               \
        __typeof__(*(da)->data) macro_var(element);                          \
        if (macro_var(index) > (da)->count) break;                           \
        macro_var(element) = (__element__);                                  \
        sp_da_reserve((da), !(da)->data ? SP_DA_INIT_CAP : (da)->count + 1); \
        memmove((da)->data + macro_var(index) + 1,                           \
                (da)->data + macro_var(index),                               \
                ((da)->count - macro_var(index)) * sizeof(*(da)->data));     \
        (da)->data[macro_var(index)] = macro_var(element);                   \
        ++(da)->count;                                                       \
    } while (0)

#define sp_da_remove(da, __index__)                                          \
    do {                                                                     \
        size_t macro_var(index) = (__index__);                               \
        if (macro_var(index) >= (da)->count) break;                          \
        memmove((da)->data + macro_var(index),                               \
                (da)->data + macro_var(index) + 1,                           \
                ((da)->count - macro_var(index) - 1) * sizeof(*(da)->data)); \
        --(da)->count;                                                       \
    } while (0)

#define sp_da_pop(da)                                                  \
    do {                                                               \
        if (!(da)->data || (da)->count == 0) break;                    \
        if ((da)->count > 0)                                           \
            --(da)->count;                                             \
        (da)->data[(da)->count] = (__typeof__(*(da)->data)) {0};       \
        if ((da)->count < (size_t) (0.25 * (double) (da)->capacity)) { \
            sp_da_alloc(da, (da)->capacity / 2);                       \
        }                                                              \
    } while (0)

/*
 * Clears the dynamic array, but does NOT free it.
 */
#define sp_da_clear(da)                             \
    do {                                            \
        if (!(da)->data || (da)->count == 0) break; \
        ((char *) (da)->data)[0] = '\0';            \
        (da)->count = 0;                            \
    } while (0)

#define sp_da_free(da)                  \
    do {                                \
        free((da)->data);               \
        memset((da), 0, sizeof(*(da))); \
    } while (0)

typedef Sp_Dynamic_Array(char) Sp_String_Builder;

static inline void sp_sb_append_c(Sp_String_Builder *sb, char c) {
    sp_da_push(sb, (char) c);
    sp_da_push(sb, '\0');
    --sb->count;
}

static inline void sp_sb_append(Sp_String_Builder *sb, const char *cstr) {
    for (size_t i = 0; i < strlen(cstr); ++i) {
        sp_sb_append_c(sb, cstr[i]);
    }
}

static inline void sp_sb_append_dec_ex(Sp_String_Builder *sb, int64_t val, uint64_t padding) {
    uint64_t uval;
    if (val < 0) {
        sp_sb_append_c(sb, '-');
        uval = -(uint64_t) val;
    } else {
        uval = (uint64_t) val;
    }

    size_t start = sb->count;

    do {
        sp_sb_append_c(sb, '0' + (uval % 10));
        uval /= 10;
    } while (uval > 0);

    while (sb->count - (uint64_t) start < padding) {
        sp_sb_append_c(sb, '0');
    }

    size_t end = sb->count - 1;

    while (start < end) {
        sp_swap(&sb->data[start], &sb->data[end]);
        ++start;
        --end;
    }
}

static inline void sp_sb_append_dec(Sp_String_Builder *sb, int64_t val) {
    sp_sb_append_dec_ex(sb, val, 0);
}

static inline void sp_sb_append_hex_ex(Sp_String_Builder *sb, int64_t val, uint8_t lower, uint64_t padding) {
    static const char LOWER_HEX[] = "0123456789abcdef";
    static const char UPPER_HEX[] = "0123456789ABCDEF";

    size_t start = sb->count;

    do {
        sp_sb_append_c(sb, lower ? LOWER_HEX[val & 0xF] : UPPER_HEX[val & 0xF]);
        val >>= 4;
    } while (val > 0);

    while (sb->count - (uint64_t) start < padding) {
        sp_sb_append_c(sb, '0');
    }

    size_t end = sb->count - 1;

    while (start < end) {
        sp_swap(&sb->data[start], &sb->data[end]);
        ++start;
        --end;
    }
}

static inline void sp_sb_append_hex(Sp_String_Builder *sb, int64_t val, uint8_t lower) {
    sp_sb_append_hex_ex(sb, val, lower, 0);
}

/*
 * Appends formatted `format` to `sb`, extending the dynamic array if necessary.
 *
 * Increments `sb->count` by the length of parsed `format` excluding the null terminator, but `sb->data`
 * itself is safe-to-use.
 */
__attribute__((format(printf, 2, 3))) static inline int sp_sb_appendf(Sp_String_Builder *sb, const char *format, ...) {
    va_list arg;

    errno = 0;
    va_start(arg, format);
    int count = vsnprintf(NULL, 0, format, arg);
    va_end(arg);

    if (count < 0) {
        sp_die(1, "sp_sb_appendf: vsnprintf to determine count failed (%s)", strerror(errno));
    }

    const size_t req = sb->count + (size_t) count + 1; // room for null terminator

    if (req > sb->capacity) {
        // Growing may realloc and move sb->data, so a format argument that
        // aliases the buffer (e.g. appending a view of sb onto itself) would
        // dangle. Format into a temporary first, then append after the move.
        char *tmp = (char *) malloc((size_t) count + 1);
        assert(tmp);

        va_start(arg, format);
        vsnprintf(tmp, (size_t) count + 1, format, arg);
        va_end(arg);

        sp_da_reserve(sb, req);
        memcpy(sb->data + sb->count, tmp, (size_t) count + 1);
        free(tmp);
    } else {
        // dest starts at sb->count, past any source that aliases [0, count),
        // so the in-place write cannot overlap its own input.
        char *dest = sb->data + sb->count;
        va_start(arg, format);
        vsnprintf(dest, (size_t) count + 1, format, arg);
        va_end(arg);
    }

    sb->count += (size_t) count; // increased allocated count but not include null terminator

    return count;
}

static inline Sp_String_Builder sp_cstr_to_sb(const char *cstr) {
    Sp_String_Builder sb = {0};
    sp_sb_appendf(&sb, "%s", cstr);
    return sb;
}

static inline const char *sp_sb_cstr(Sp_String_Builder *sb) { return sb->data; }

typedef struct {
    const char *ptr;
    size_t count;
} Sp_String_View;

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define sp_cstr(literal) \
    (static const char *const) { literal }

#define sp_cstr_static_slice(cstr) \
    (static const Sp_String_View){.ptr = cstr, .count = sizeof(cstr) - 1}
#else
#define sp_cstr(literal) \
    (const char *const) { literal }
#endif

#define SP_SV_FMT "%.*s"
#define sp_sv_arg(sv) ((int) ((sv).count > INT32_MAX ? INT32_MAX : (sv).count)), (sv).ptr

#define sp_cstr_slice(cstr) \
    (Sp_String_View) { .ptr = cstr, .count = strlen(cstr) }

static inline int sp_sv_cmp(const Sp_String_View *lhs, const Sp_String_View *rhs) {
    assert(lhs);
    assert(rhs);

    int res = 0;
    const size_t min = lhs->count < rhs->count ? lhs->count : rhs->count;
    if (min > 0) {
        res = memcmp(lhs->ptr, rhs->ptr, min);
    }

    if (res != 0) {
        return res;
    }

    if (lhs->count < rhs->count) {
        return -1;
    } else if (lhs->count > rhs->count) {
        return 1;
    }

    return 0;
}

static inline uint32_t sp_sv_eq(const Sp_String_View *lhs, const Sp_String_View *rhs) {
    return !sp_sv_cmp(lhs, rhs);
}

#define Sp_Queue(T)      \
    struct {             \
        T *data;         \
        size_t count;    \
        size_t head;     \
        size_t tail;     \
        size_t capacity; \
    }

// TODO: update to use sp_da_alloc() backend or similar
#define SP_QUEUE_INIT_CAP SP_DA_INIT_CAP
#define sp_queue_reserve(queue, __expected__)                                                                      \
    do {                                                                                                           \
        const size_t expected = (__expected__);                                                                    \
        size_t capacity = (queue)->capacity;                                                                       \
        if (capacity < expected) {                                                                                 \
            if (capacity == 0) {                                                                                   \
                capacity = SP_QUEUE_INIT_CAP;                                                                      \
            }                                                                                                      \
            while (capacity < expected) {                                                                          \
                capacity *= 2;                                                                                     \
            }                                                                                                      \
            __typeof__((queue)->data) data = (__typeof__((queue)->data)) calloc(capacity, sizeof(*(queue)->data)); \
            assert(data);                                                                                          \
            for (size_t i = 0; i < (queue)->capacity; ++i) {                                                       \
                data[i] = (queue)->data[((queue)->head + i) % (queue)->capacity];                                  \
            }                                                                                                      \
            free((queue)->data);                                                                                   \
            (queue)->data = data;                                                                                  \
            (queue)->head = 0;                                                                                     \
            (queue)->tail = (queue)->count;                                                                        \
            (queue)->capacity = capacity;                                                                          \
        }                                                                                                          \
    } while (0)

#define sp_queue_push(queue, element)                                                       \
    do {                                                                                    \
        sp_queue_reserve((queue), !(queue)->data ? SP_QUEUE_INIT_CAP : (queue)->count + 1); \
        (queue)->data[(queue)->tail++ % (queue)->capacity] = (element);                     \
        ++(queue)->count;                                                                   \
    } while (0)

#define sp_queue_pop(queue)       \
    do {                          \
        if ((queue)->count > 0) { \
            ++(queue)->head;      \
            --(queue)->count;     \
        }                         \
    } while (0)

#define sp_queue_peek(queue) ((queue)->count == 0 ? ((__typeof__(*(queue)->data)) {0}) : (queue)->data[(queue)->head % (queue)->capacity])

#define sp_queue_free(queue)                  \
    do {                                      \
        free((queue)->data);                  \
        memset((queue), 0, sizeof(*(queue))); \
    } while (0)

typedef struct sp_ll_node {
    struct sp_ll_node *prev;
    struct sp_ll_node *next;
    char data[];
} sp_ll_node;

#define Sp_Linked_List(T) \
    struct {              \
        T type;           \
        sp_ll_node *head; \
        sp_ll_node *tail; \
    }

/* Returns the type of the underlying data stored within the Sp_Linked_List. */
#define sp_ll_type(ll) __typeof__((ll)->type)
/* Returns a pointer of `sp_ll_type(ll)` to the underlying data stored at `sp_ll_node* node`. */
#define sp_ll_node_unwrap(ll, node) ((sp_ll_type(ll) *) (node)->data)

#define sp_ll_push_back(ll, element)                                                \
    do {                                                                            \
        if ((ll)->head == NULL && (ll)->tail == NULL) { /* uninitialized state */   \
            (ll)->head = calloc(1, sizeof(*(ll)->head) + sizeof((ll)->type));       \
            assert((ll)->head);                                                     \
            *sp_ll_node_unwrap(ll, (ll)->head) = (element);                         \
            (ll)->tail = (ll)->head;                                                \
        } else {                                                                    \
            (ll)->tail->next = calloc(1, sizeof(*(ll)->tail) + sizeof((ll)->type)); \
            assert((ll)->tail->next);                                               \
            (ll)->tail->next->prev = (ll)->tail;                                    \
            (ll)->tail = (ll)->tail->next;                                          \
            *sp_ll_node_unwrap(ll, (ll)->tail) = (element);                         \
        }                                                                           \
    } while (0)

#define sp_ll_push_front(ll, element)                                               \
    do {                                                                            \
        if ((ll)->head == NULL && (ll)->tail == NULL) { /* uninitialized state */   \
            (ll)->head = calloc(1, sizeof(*(ll)->head) + sizeof((ll)->type));       \
            assert((ll)->head);                                                     \
            *sp_ll_node_unwrap(ll, (ll)->head) = (element);                         \
            (ll)->tail = (ll)->head;                                                \
        } else {                                                                    \
            (ll)->head->prev = calloc(1, sizeof(*(ll)->head) + sizeof((ll)->type)); \
            assert((ll)->head->prev);                                               \
            (ll)->head->prev->next = (ll)->head;                                    \
            (ll)->head = (ll)->head->prev;                                          \
            *sp_ll_node_unwrap(ll, (ll)->head) = (element);                         \
        }                                                                           \
    } while (0)

// TODO: Make sp_ll_pop use a common backend for common functions

#define sp_ll_pop_back(ll)                                                        \
    do {                                                                          \
        if ((ll)->head == NULL && (ll)->tail == NULL) { /* uninitialized state */ \
            break;                                                                \
        } else if ((ll)->head == (ll)->tail) { /* count == 1 */                   \
            free((ll)->head);                                                     \
            (ll)->head = NULL;                                                    \
            (ll)->tail = NULL;                                                    \
        } else {                                                                  \
            (ll)->tail = (ll)->tail->prev;                                        \
            free((ll)->tail->next);                                               \
            (ll)->tail->next = NULL;                                              \
        }                                                                         \
    } while (0)

#define sp_ll_pop_front(ll)                                                       \
    do {                                                                          \
        if ((ll)->head == NULL && (ll)->tail == NULL) { /* uninitialized state */ \
            break;                                                                \
        } else if ((ll)->head == (ll)->tail) { /* count == 1 */                   \
            free((ll)->head);                                                     \
            (ll)->head = NULL;                                                    \
            (ll)->tail = NULL;                                                    \
        } else {                                                                  \
            (ll)->head = (ll)->head->next;                                        \
            free((ll)->head->prev);                                               \
            (ll)->head->prev = NULL;                                              \
        }                                                                         \
    } while (0)

#define sp_ll_free(ll)               \
    do {                             \
        void *next;                  \
        while ((ll)->head) {         \
            next = (ll)->head->next; \
            free((ll)->head);        \
            (ll)->head = next;       \
        }                            \
        (ll)->head = NULL;           \
        (ll)->tail = NULL;           \
    } while (0)

#define FNV_PRIME_32 16777619
#define FNV_OFFSET_BASIS_32 2166136261

static inline uint32_t hash_fnv(const char *const *data, const size_t bytes) {
    assert(data);

    uint32_t hash = FNV_OFFSET_BASIS_32;

    for (size_t i = 0; i < bytes; ++i) {
        hash = (hash ^ (unsigned char) (*data)[i]) * FNV_PRIME_32;
    }

    return hash;
}

static inline uint32_t sp_cstr_hash_fnv(const char *const *cstr) {
    assert(cstr);
    return hash_fnv(cstr, strlen(*cstr));
}

static inline uint32_t sp_sv_hash_fnv(const Sp_String_View *slice) {
    assert(slice);
    return hash_fnv(&slice->ptr, slice->count);
}

static inline uint32_t sp_ht_streq(const char *const *s1, const char *const *s2) { return (uint32_t) !strcmp(*s1, *s2); }

static inline uint8_t sp_bit_ceil_u8(uint8_t val) {
    --val;
    val |= val >> 1;
    val |= val >> 2;
    val |= val >> 4;

    return val + 1;
}

static inline uint16_t sp_bit_ceil_u16(uint16_t val) {
    --val;
    val |= val >> 1;
    val |= val >> 2;
    val |= val >> 4;
    val |= val >> 8;

    return val + 1;
}

static inline uint32_t sp_bit_ceil_u32(uint32_t val) {
    --val;
    val |= val >> 1;
    val |= val >> 2;
    val |= val >> 4;
    val |= val >> 8;
    val |= val >> 16;

    return val + 1;
}

static inline uint64_t sp_bit_ceil_u64(uint64_t val) {
    --val;
    val |= val >> 1;
    val |= val >> 2;
    val |= val >> 4;
    val |= val >> 8;
    val |= val >> 16;
    val |= val >> 32;

    return val + 1;
}

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define sp_bit_ceil(val) stdc_bit_ceil(val)
#elif UINTPTR_MAX == 0xFFFFFFFFU // 32-bit
#define sp_bit_ceil(val) (__typeof__(val)) sp_bit_ceil_u32(val)
#elif UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFULL // 64-bit
#define sp_bit_ceil(val) (__typeof__(val)) sp_bit_ceil_u64(val)
#else
#error "Unknown architecture pointer width"
#endif

/*
 * Hash table implementation with open addressing and Robinhood probing.
 *
 * Re-hashes entire table at 2x capacity on insertion when load factor reaches the ratio as defined by
 * `SP_HT_LOAD_CAPACITY` (default = 0.66).
 */
#define Sp_Hash_Table_Node(K, T) \
    struct {                     \
        K key;                   \
        T value;                 \
        uint32_t hash;           \
    }

#define Sp_Hash_Table(K, T)                      \
    struct {                                     \
        Sp_Hash_Table_Node(K, T) * buckets;      \
        uint8_t *psls;                           \
        size_t count;                            \
        size_t capacity;                         \
        uint32_t (*hash)(K const *);             \
        uint32_t (*equal)(K const *, K const *); \
    }

#define sp_ht_node_t(ht) __typeof__(*(ht)->buckets)
#define sp_ht_key_t(ht) __typeof__((ht)->buckets->key)
#define sp_ht_value_t(ht) __typeof__((ht)->buckets->value)

#define SP_HT_LOAD_CAPACITY 0.66
#define SP_HT_INIT_CAP 16
#define SP_HT_PSL_SENTINEL UINT8_MAX

#define __sp_ht_insert(ht, __key__, __value__) __sp_ht_insert_impl(ht, __key__, __value__, 1, NULL)
#define __sp_ht_reinsert(ht, __key__, __value__, __hash__) __sp_ht_insert_impl(ht, __key__, __value__, 0, __hash__)

#define __sp_ht_insert_impl(ht, __key__, __value__, __check_key__, __hash__)                                     \
    do {                                                                                                         \
        sp_ht_key_t(ht) __sp_ht_insert_key = (__key__);                                                          \
        sp_ht_value_t(ht) __sp_ht_insert_value = (__value__);                                                    \
        uint32_t __sp_ht_insert_hash = (__hash__) ? *(uint32_t *) (__hash__) : (ht)->hash(&__sp_ht_insert_key);  \
        uint8_t __sp_ht_insert_psl = 0;                                                                          \
        size_t __sp_ht_insert_probe = __sp_ht_insert_hash & ((ht)->capacity - 1);                                \
        bool __sp_ht_insert_die = false;                                                                         \
        while ((ht)->psls[__sp_ht_insert_probe] != SP_HT_PSL_SENTINEL) {                                         \
            if ((__check_key__) && (ht)->equal(&__sp_ht_insert_key, &(ht)->buckets[__sp_ht_insert_probe].key)) { \
                __sp_ht_insert_die = true;                                                                       \
                break;                                                                                           \
            }                                                                                                    \
            if (__sp_ht_insert_psl > (ht)->psls[__sp_ht_insert_probe]) {                                         \
                sp_swap(&(ht)->buckets[__sp_ht_insert_probe].key, &__sp_ht_insert_key);                          \
                sp_swap(&(ht)->buckets[__sp_ht_insert_probe].value, &__sp_ht_insert_value);                      \
                sp_swap(&(ht)->buckets[__sp_ht_insert_probe].hash, &__sp_ht_insert_hash);                        \
                sp_swap(&(ht)->psls[__sp_ht_insert_probe], &__sp_ht_insert_psl);                                 \
            }                                                                                                    \
            if (__sp_ht_insert_psl < SP_HT_PSL_SENTINEL - 1) ++__sp_ht_insert_psl;                               \
            __sp_ht_insert_probe = (__sp_ht_insert_probe + 1) & ((ht)->capacity - 1);                            \
        }                                                                                                        \
        if (__sp_ht_insert_die) break;                                                                           \
        (ht)->buckets[__sp_ht_insert_probe].key = __sp_ht_insert_key;                                            \
        (ht)->buckets[__sp_ht_insert_probe].value = __sp_ht_insert_value;                                        \
        (ht)->buckets[__sp_ht_insert_probe].hash = __sp_ht_insert_hash;                                          \
        (ht)->psls[__sp_ht_insert_probe] = __sp_ht_insert_psl;                                                   \
        ++(ht)->count;                                                                                           \
    } while (0)

#define sp_ht_reserve(ht, __expected__)                                                               \
    do {                                                                                              \
        size_t expected = (__expected__);                                                             \
        expected = sp_bit_ceil(expected);                                                             \
        if (!(ht)->hash) {                                                                            \
            (ht)->hash = _Generic((ht)->buckets->key,                                                 \
                const char *: &sp_cstr_hash_fnv,                                                      \
                Sp_String_View: &sp_sv_hash_fnv,                                                      \
                default: NULL);                                                                       \
        }                                                                                             \
        if (!(ht)->equal) {                                                                           \
            (ht)->equal = _Generic((ht)->buckets->key,                                                \
                const char *: &sp_ht_streq,                                                           \
                Sp_String_View: &sp_sv_eq,                                                            \
                default: NULL);                                                                       \
        }                                                                                             \
        if ((ht)->capacity == 0) {                                                                    \
            (ht)->capacity = SP_HT_INIT_CAP > expected ? SP_HT_INIT_CAP : expected;                   \
            (ht)->buckets = calloc((ht)->capacity, sizeof(*(ht)->buckets));                           \
            (ht)->psls = malloc((ht)->capacity * sizeof(*(ht)->psls));                                \
            assert((ht)->buckets);                                                                    \
            assert((ht)->psls);                                                                       \
            memset((ht)->psls, SP_HT_PSL_SENTINEL, (ht)->capacity * sizeof(*(ht)->psls));             \
        } else if (expected > (ht)->capacity) {                                                       \
            __typeof__((ht)->buckets) old_buckets = (ht)->buckets;                                    \
            __typeof__((ht)->psls) old_psls = (ht)->psls;                                             \
            size_t old_count = (ht)->count;                                                           \
            size_t old_capacity = (ht)->capacity;                                                     \
            (ht)->buckets = calloc(expected, sizeof(*(ht)->buckets));                                 \
            (ht)->psls = malloc(expected * sizeof(*(ht)->psls));                                      \
            (ht)->count = 0;                                                                          \
            (ht)->capacity = expected;                                                                \
            assert((ht)->buckets);                                                                    \
            assert((ht)->psls);                                                                       \
            memset((ht)->psls, SP_HT_PSL_SENTINEL, expected * sizeof(*(ht)->psls));                   \
            for (size_t i = 0; i < old_capacity; ++i) {                                               \
                if (old_psls[i] == SP_HT_PSL_SENTINEL) continue;                                      \
                __sp_ht_reinsert(ht, old_buckets[i].key, old_buckets[i].value, &old_buckets[i].hash); \
            }                                                                                         \
            assert(old_count == (ht)->count);                                                         \
            free(old_buckets);                                                                        \
            free(old_psls);                                                                           \
        }                                                                                             \
    } while (0)

/* Points `sp_ht_node_t_ptr` to the `sp_ht_node_t` instance containing the key, or NULL if not found.
 * This pointer can be invalidated by any subsequent instructions to the `Sp_Hash_Table` object. */
#define sp_ht_get(ht, __key__, sp_ht_node_t_ptr)                                            \
    do {                                                                                    \
        if (!(ht)->hash || !(ht)->equal) break;                                             \
        if ((sp_ht_node_t_ptr)) {                                                           \
            *((sp_ht_node_t_ptr)) = NULL;                                                   \
            sp_ht_key_t(ht) __sp_ht_get_key = (__key__);                                    \
            size_t __sp_ht_get_probe = (ht)->hash(&(__key__)) & ((ht)->capacity - 1);       \
            uint8_t __sp_ht_get_psl = 0;                                                    \
            while ((ht)->psls[__sp_ht_get_probe] != SP_HT_PSL_SENTINEL) {                   \
                if (__sp_ht_get_psl > (ht)->psls[__sp_ht_get_probe]) {                      \
                    break;                                                                  \
                }                                                                           \
                if ((ht)->equal(&__sp_ht_get_key, &(ht)->buckets[__sp_ht_get_probe].key)) { \
                    *((sp_ht_node_t_ptr)) = &(ht)->buckets[__sp_ht_get_probe];              \
                    break;                                                                  \
                }                                                                           \
                if (__sp_ht_get_psl < SP_HT_PSL_SENTINEL - 1) ++__sp_ht_get_psl;            \
                __sp_ht_get_probe = (__sp_ht_get_probe + 1) & ((ht)->capacity - 1);         \
            }                                                                               \
        }                                                                                   \
    } while (0)

#define sp_ht_insert(ht, __key__, __value__)                                                 \
    do {                                                                                     \
        if ((ht)->capacity == 0) {                                                           \
            sp_ht_reserve((ht), SP_HT_INIT_CAP);                                             \
        } else if ((double) (ht)->count > (SP_HT_LOAD_CAPACITY * (double) (ht)->capacity)) { \
            sp_ht_reserve((ht), (ht)->capacity * 2);                                         \
        }                                                                                    \
        assert((ht)->hash);                                                                  \
        assert((ht)->equal);                                                                 \
        __sp_ht_insert((ht), (__key__), (__value__));                                        \
    } while (0)

#define sp_ht_free(ht)                  \
    do {                                \
        free((ht)->buckets);            \
        free((ht)->psls);               \
        memset((ht), 0, sizeof(*(ht))); \
    } while (0)

typedef struct {
    Sp_Dynamic_Array(uint8_t) bits;
} Sp_Bitset;

static inline uint8_t sp_bitset_get_bitmask(size_t idx) {
    switch (idx % CHAR_BIT) {
        case 0:
            return 0x80;
        case 1:
            return 0x40;
        case 2:
            return 0x20;
        case 3:
            return 0x10;
        case 4:
            return 0x08;
        case 5:
            return 0x04;
        case 6:
            return 0x02;
        case 7:
            return 0x01;
        default:
            sp_unreachable();
    }
}

/* Logical ORs all other bits except for desired bit with 0 (keep constant).
 * The selected bit will be ORed with 1, and thus enabled. */
static inline void sp_bitset_set(Sp_Bitset *bitset, size_t idx) {
    if (bitset->bits.count < (idx / CHAR_BIT) + 1) sp_da_resize(&bitset->bits, (idx / CHAR_BIT) + 1);
    bitset->bits.data[idx / CHAR_BIT] |= sp_bitset_get_bitmask(idx);
}

/* Logical ANDs all other bits except for desired bit with 1 (keep constant).
 * The selected bit will be ANDed with 0, and thus disabled. */
static inline void sp_bitset_reset(Sp_Bitset *bitset, size_t idx) {
    if (idx / CHAR_BIT >= bitset->bits.count) {
        return;
    }
    bitset->bits.data[idx / CHAR_BIT] &= (~sp_bitset_get_bitmask(idx));
}

/* Logical ANDs all other bits except for desired bit with 0 (disable).
 * The selected bit will remain as is, and thus will return as a boolean.
 * This is immutable. */
static inline int sp_bitset_check(const Sp_Bitset *bitset, size_t idx) {
    if (idx / CHAR_BIT >= bitset->bits.count) {
        return 0;
    }

    return bitset->bits.data[idx / CHAR_BIT] & sp_bitset_get_bitmask(idx);
}

static inline void sp_bitset_free(Sp_Bitset *bitset) {
    sp_da_free(&bitset->bits);
}

#define sp_bt_capacity_from_height(height)   \
    ((height) >= (sizeof(size_t) * CHAR_BIT) \
         ? SIZE_MAX                          \
         : ((((size_t) 1) << (height)) - 1)) /* 1-based height. */
#define sp_bt_node_parent_idx(idx) (((idx) - 1) / 2)
#define sp_bt_node_lchild_idx(idx) ((2 * (idx)) + 1)
#define sp_bt_node_rchild_idx(idx) ((2 * (idx)) + 2)

#define SP_BT_INIT_HEIGHT 3
#define Sp_Heap(T)        \
    struct {              \
        T *data;          \
        size_t count;     \
        size_t height;    \
        int (*cmp)(T, T); \
    }

static inline int sp_lesser_int_cmp(const int a, const int b) {
    return a < b;
}

#define sp_bt_alloc(heap, __height__) \
    __sp_bt_alloc((void **) &(heap)->data, &(heap)->height, __height__, sizeof(*(heap)->data))
static inline void __sp_bt_alloc(void **data, size_t *height, size_t new_height, size_t type_size) {
    if (!data || !height) {
        return;
    }

    const size_t new_capacity = sp_bt_capacity_from_height(new_height);

    void *alloc = malloc(new_capacity * type_size);
    assert(alloc);

    if (*data) {
        memcpy(alloc, *data, ((new_capacity < sp_bt_capacity_from_height(*height) ? new_capacity : sp_bt_capacity_from_height(*height)) * type_size));
        free(*data);
    }
    *data = alloc;
    *height = new_height;
}

#define sp_heapify_up(heap, __idx__)                                                                   \
    do {                                                                                               \
        size_t idx = (__idx__);                                                                        \
        while (idx != 0 && (heap)->cmp((heap)->data[idx], (heap)->data[sp_bt_node_parent_idx(idx)])) { \
            sp_swap(&(heap)->data[idx], &(heap)->data[sp_bt_node_parent_idx(idx)]);                    \
            idx = sp_bt_node_parent_idx(idx);                                                          \
        }                                                                                              \
    } while (0)

#define sp_heapify(heap)                                                                               \
    do {                                                                                               \
        size_t parent_idx = 0;                                                                         \
        while (parent_idx < (heap)->count) {                                                           \
            size_t idx = parent_idx;                                                                   \
            if (sp_bt_node_lchild_idx(parent_idx) < (heap)->count) {                                   \
                idx = sp_bt_node_lchild_idx(parent_idx);                                               \
            }                                                                                          \
            if (sp_bt_node_rchild_idx(parent_idx) < (heap)->count) {                                   \
                if ((heap)->cmp((heap)->data[sp_bt_node_rchild_idx(parent_idx)], (heap)->data[idx])) { \
                    idx = sp_bt_node_rchild_idx(parent_idx);                                           \
                }                                                                                      \
            }                                                                                          \
            if (parent_idx != idx && (heap)->cmp((heap)->data[idx], (heap)->data[parent_idx])) {       \
                sp_swap(&(heap)->data[idx], &(heap)->data[parent_idx]);                                \
                parent_idx = idx;                                                                      \
            } else {                                                                                   \
                break;                                                                                 \
            }                                                                                          \
        }                                                                                              \
    } while (0)

/*
 * NOTE: `sp_heap_top()` is unguarded; calling this on an empty/invalid heap is undefined behavior.
 */
#define sp_heap_top(heap) (heap)->data[0]

#define sp_heap_push(heap, __element__)                                                    \
    do {                                                                                   \
        const __typeof__(__element__) element = (__element__);                             \
        if (!(heap)->cmp) {                                                                \
            (heap)->cmp = _Generic(*(heap)->data, int: &sp_lesser_int_cmp, default: NULL); \
        }                                                                                  \
        if ((heap)->height == 0) {                                                         \
            sp_bt_alloc((heap), SP_BT_INIT_HEIGHT);                                        \
        } else if ((heap)->count >= sp_bt_capacity_from_height((heap)->height)) {          \
            sp_bt_alloc((heap), (heap)->height + 1);                                       \
        }                                                                                  \
        (heap)->data[(heap)->count] = element;                                             \
        sp_heapify_up(heap, (heap)->count++);                                              \
    } while (0)

#define sp_heap_pop(heap)                                            \
    do {                                                             \
        if (!(heap)->data || (heap)->count == 0) break;              \
        --(heap)->count;                                             \
        sp_swap(&sp_heap_top((heap)), &(heap)->data[(heap)->count]); \
        sp_heapify((heap));                                          \
    } while (0)

#define sp_heap_free(heap)      \
    do {                        \
        if ((heap)->data) {     \
            free((heap)->data); \
        }                       \
        (heap)->data = NULL;    \
        (heap)->count = 0;      \
        (heap)->height = 0;     \
        (heap)->cmp = NULL;     \
    } while (0)

typedef struct Sp_Arena_Block {
    struct Sp_Arena_Block *next;
    size_t offset;
    size_t capacity;
    alignas(max_align_t) uint8_t buffer[];
} Sp_Arena_Block;

typedef struct {
    Sp_Arena_Block *head;
    Sp_Arena_Block *tail;
} Sp_Arena;

static inline int sp_arena_init(Sp_Arena *arena, size_t capacity) {
    if (!arena || arena->head || arena->tail || capacity > SIZE_MAX - sizeof(Sp_Arena_Block) || !capacity) {
        return -1;
    }

    arena->head = malloc(sizeof(Sp_Arena_Block) + capacity);
    if (!arena->head) {
        return -1;
    }
    arena->tail = arena->head;

    arena->head->next = NULL;
    arena->head->offset = 0;
    arena->head->capacity = capacity;
    return 0;
}

static inline void *sp_arena_alloc(Sp_Arena *arena, size_t size, size_t alignment) {
    if (!arena || !arena->head || !arena->tail || !size || !alignment || alignment & (alignment - 1) || alignment > alignof(max_align_t)) {
        return NULL;
    }

    if (size > arena->head->capacity) {
        // TODO: currently we do not support oversized allocations
        return NULL;
    }

    Sp_Arena_Block *block = arena->tail;

    size_t padding;
    while (block) {
        padding = (-block->offset) & (alignment - 1);

        if (block->offset >= block->capacity || padding >= block->capacity - block->offset || size > block->capacity - block->offset - padding) {
            if (block == block->next) {
                // next points to itself, probably will never happen but good to check here
                return NULL;
            }
            if (!block->next) {
                block->next = malloc(sizeof(Sp_Arena_Block) + block->capacity);
                if (!block->next) return NULL;
                block->next->next = NULL;
                block->next->capacity = block->capacity;
            }
            block->next->offset = 0; // lazy resetting a stale block after reset
            block = block->next;
            arena->tail = block;
            // blocks arena->tail hasn't traversed assumed to be a reset stale block or a allocated block
        } else {
            break;
        }
    }

    block->offset += padding + size;
    return (void *) (block->buffer + block->offset - size);
}

static inline void sp_arena_reset(Sp_Arena *arena) {
    arena->tail = arena->head;
    arena->head->offset = 0;
}

static inline void sp_arena_destroy(Sp_Arena *arena) {
    Sp_Arena_Block *block = arena->head;
    Sp_Arena_Block *next;
    while (block) {
        next = block->next;
        free(block);
        block = next;
    }
    arena->head = NULL;
    arena->tail = NULL;
}

#define sp_arena_new(arena, T) sp_arena_alloc((arena), sizeof(T), alignof(T))

#endif
