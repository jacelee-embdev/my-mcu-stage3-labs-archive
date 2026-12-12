/**
 * @file   cjson.c
 * @brief  嵌入式轻量级 JSON 实现
 *
 * 模块划分：
 *   - 内存与节点生命周期
 *   - 创建 / 挂载 / 访问
 *   - 词法解析（parse）
 *   - 序列化（print）
 */
#include "cjson.h"

#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__GNUC__) || defined(__clang__)
#include <strings.h>
#endif

#ifndef CJSON_NESTING_LIMIT
#define CJSON_NESTING_LIMIT 64
#endif

#ifndef isinf
#define isinf(d) (isnan((d - d)) && !isnan(d))
#endif

#ifndef isnan
#define isnan(d) (d != d)
#endif

/* ======================== 全局分配器与错误指针 ======================== */
static cjson_malloc_fn global_malloc = malloc;
static cjson_free_fn global_free = free;
static const char *global_error = NULL; /* 解析失败时的出错位置 */

#if defined(_MSC_VER)
#define cjson_stricmp _stricmp
#elif defined(__GNUC__) || defined(__clang__)
#define cjson_stricmp strcasecmp
#else
static int cjson_stricmp(const char *a, const char *b)
{
    if ((a == NULL) || (b == NULL)) {
        return (a != b) ? 1 : 0;
    }
    while ((*a != '\0') && (*b != '\0')) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}
#endif

void cjson_init_hooks(const cjson_hooks_t *hooks)
{
    if (hooks == NULL) {
        global_malloc = malloc;
        global_free = free;
        return;
    }
    global_malloc = (hooks->malloc_fn != NULL) ? hooks->malloc_fn : malloc;
    global_free = (hooks->free_fn != NULL) ? hooks->free_fn : free;
}

const char *cjson_get_error_ptr(void)
{
    return global_error;
}

static void *cjson_alloc(size_t size)
{
    return global_malloc(size);
}

static char *cjson_strdup(const char *str)
{
    size_t len;
    char *copy;

    if (str == NULL) {
        return NULL;
    }
    len = strlen(str) + 1U;
    copy = (char *)cjson_alloc(len);
    if (copy != NULL) {
        memcpy(copy, str, len);
    }
    return copy;
}

static cjson_t *cjson_new_item(void)
{
    cjson_t *node = (cjson_t *)cjson_alloc(sizeof(cjson_t));
    if (node != NULL) {
        memset(node, 0, sizeof(cjson_t));
    }
    return node;
}

/* ======================== 节点释放 ======================== */
void cjson_delete(cjson_t *item)
{
    cjson_t *next;

    while (item != NULL) {
        next = item->next;
        if ((item->type & CJSON_OBJECT) || (item->type & CJSON_ARRAY)) {
            cjson_delete(item->child);
        }
        if (item->valuestring != NULL) {
            global_free(item->valuestring);
        }
        if (item->string != NULL) {
            global_free(item->string);
        }
        global_free(item);
        item = next;
    }
}

/* 将 child 挂到 object/array 子链表末尾 */
static void cjson_suffix_object(cjson_t *item, cjson_t *child)
{
    cjson_t *last = item->child;
    child->next = NULL;
    child->prev = child;
    if (last == NULL) {
        item->child = child;
        return;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = child;
    child->prev = last;
}

void cjson_add_item_to_array(cjson_t *array, cjson_t *item)
{
    if ((array == NULL) || (item == NULL) || ((array->type & CJSON_ARRAY) == 0)) {
        return;
    }
    cjson_suffix_object(array, item);
}

static void cjson_add_item_to_object_internal(cjson_t *object, const char *string, cjson_t *item, int constant_key)
{
    if ((object == NULL) || (string == NULL) || (item == NULL) || ((object->type & CJSON_OBJECT) == 0)) {
        return;
    }
    if (constant_key) {
        item->string = (char *)string;
    } else {
        item->string = cjson_strdup(string);
    }
    cjson_suffix_object(object, item);
}

void cjson_add_item_to_object(cjson_t *object, const char *string, cjson_t *item)
{
    cjson_add_item_to_object_internal(object, string, item, 0);
}

void cjson_add_item_to_object_cs(cjson_t *object, const char *string, cjson_t *item)
{
    cjson_add_item_to_object_internal(object, string, item, 1);
}

void cjson_add_null_to_object(cjson_t *object, const char *name)
{
    cjson_add_item_to_object(object, name, cjson_create_null());
}

void cjson_add_true_to_object(cjson_t *object, const char *name)
{
    cjson_add_item_to_object(object, name, cjson_create_true());
}

void cjson_add_false_to_object(cjson_t *object, const char *name)
{
    cjson_add_item_to_object(object, name, cjson_create_false());
}

void cjson_add_bool_to_object(cjson_t *object, const char *name, int boolean)
{
    cjson_add_item_to_object(object, name, cjson_create_bool(boolean));
}

void cjson_add_number_to_object(cjson_t *object, const char *name, double number)
{
    cjson_add_item_to_object(object, name, cjson_create_number(number));
}

void cjson_add_string_to_object(cjson_t *object, const char *name, const char *string)
{
    cjson_add_item_to_object(object, name, cjson_create_string(string));
}

void cjson_detach_item_via_pointer(cjson_t *parent, cjson_t *item)
{
    if ((parent == NULL) || (item == NULL)) {
        return;
    }
    if (parent->child == item) {
        parent->child = item->next;
    }
    if (item->prev != item) {
        item->prev->next = item->next;
    }
    if (item->next != NULL) {
        item->next->prev = item->prev;
    }
    item->next = NULL;
    item->prev = item;
}

void cjson_delete_item_from_object(cjson_t *object, const char *string)
{
    cjson_t *item = cjson_get_object_item(object, string);
    if (item != NULL) {
        cjson_detach_item_via_pointer(object, item);
        cjson_delete(item);
    }
}

/* ======================== 创建节点 ======================== */
cjson_t *cjson_create_null(void)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_NULL;
    }
    return item;
}

cjson_t *cjson_create_true(void)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_TRUE;
    }
    return item;
}

cjson_t *cjson_create_false(void)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_FALSE;
    }
    return item;
}

cjson_t *cjson_create_bool(int boolean)
{
    return boolean ? cjson_create_true() : cjson_create_false();
}

cjson_t *cjson_create_number(double num)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_NUMBER;
        item->valuedouble = num;
        if (num >= (double)INT_MAX) {
            item->valueint = INT_MAX;
        } else if (num <= (double)INT_MIN) {
            item->valueint = INT_MIN;
        } else {
            item->valueint = (int)num;
        }
    }
    return item;
}

cjson_t *cjson_create_string(const char *string)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_STRING;
        item->valuestring = cjson_strdup(string);
        if ((string != NULL) && (item->valuestring == NULL)) {
            cjson_delete(item);
            return NULL;
        }
    }
    return item;
}

cjson_t *cjson_create_array(void)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_ARRAY;
    }
    return item;
}

cjson_t *cjson_create_object(void)
{
    cjson_t *item = cjson_new_item();
    if (item != NULL) {
        item->type = CJSON_OBJECT;
    }
    return item;
}

int cjson_is_invalid(const cjson_t *item) { return (item == NULL) || (item->type == CJSON_INVALID); }
int cjson_is_false(const cjson_t *item) { return (item != NULL) && (item->type == CJSON_FALSE); }
int cjson_is_true(const cjson_t *item) { return (item != NULL) && (item->type == CJSON_TRUE); }
int cjson_is_bool(const cjson_t *item) { return cjson_is_false(item) || cjson_is_true(item); }
int cjson_is_null(const cjson_t *item) { return (item != NULL) && (item->type == CJSON_NULL); }
int cjson_is_number(const cjson_t *item) { return (item != NULL) && (item->type == CJSON_NUMBER); }
int cjson_is_string(const cjson_t *item) { return (item != NULL) && (item->type == CJSON_STRING); }
int cjson_is_array(const cjson_t *item) { return (item != NULL) && (item->type & CJSON_ARRAY); }
int cjson_is_object(const cjson_t *item) { return (item != NULL) && (item->type & CJSON_OBJECT); }

cjson_t *cjson_get_array_item(const cjson_t *array, int index)
{
    cjson_t *child;
    int i = 0;

    if ((array == NULL) || ((array->type & CJSON_ARRAY) == 0)) {
        return NULL;
    }
    child = array->child;
    while ((child != NULL) && (i < index)) {
        i++;
        child = child->next;
    }
    return child;
}

int cjson_get_array_size(const cjson_t *array)
{
    cjson_t *child;
    int size = 0;

    if ((array == NULL) || ((array->type & CJSON_ARRAY) == 0)) {
        return 0;
    }
    child = array->child;
    while (child != NULL) {
        size++;
        child = child->next;
    }
    return size;
}

static cjson_t *cjson_get_object_item_internal(const cjson_t *object, const char *string, int case_sensitive)
{
    cjson_t *child;

    if ((object == NULL) || (string == NULL) || ((object->type & CJSON_OBJECT) == 0)) {
        return NULL;
    }
    child = object->child;
    while (child != NULL) {
        if (case_sensitive) {
            if ((child->string != NULL) && (strcmp(string, child->string) == 0)) {
                return child;
            }
        } else if ((child->string != NULL) && (cjson_stricmp(string, child->string) == 0)) {
            return child;
        }
        child = child->next;
    }
    return NULL;
}

cjson_t *cjson_get_object_item(const cjson_t *object, const char *string)
{
    return cjson_get_object_item_internal(object, string, 0);
}

cjson_t *cjson_get_object_item_case_sensitive(const cjson_t *object, const char *string)
{
    return cjson_get_object_item_internal(object, string, 1);
}

/* ======================== JSON 解析 ======================== */

static int cjson_parse_number(cjson_t *item, const char *num)
{
    double n = 0.0;
    double sign = 1.0;
    double scale = 0.0;
    int subscale = 0;
    int signsubscale = 1;
    const char *input = num;

    if (*input == '-') {
        sign = -1.0;
        input++;
    }
    if (*input == '0') {
        input++;
    } else {
        while ((*input >= '0') && (*input <= '9')) {
            n = (n * 10.0) + (*input++ - '0');
        }
    }
    if (*input == '.') {
        input++;
        while ((*input >= '0') && (*input <= '9')) {
            n = (n * 10.0) + (*input++ - '0');
            scale--;
        }
    }
    if ((*input == 'e') || (*input == 'E')) {
        input++;
        if (*input == '+') {
            input++;
        } else if (*input == '-') {
            signsubscale = -1;
            input++;
        }
        while ((*input >= '0') && (*input <= '9')) {
            subscale = (subscale * 10) + (*input++ - '0');
        }
    }

    n = sign * n * pow(10.0, scale + (double)(subscale * signsubscale));
    item->valuedouble = n;
    if (n >= (double)INT_MAX) {
        item->valueint = INT_MAX;
    } else if (n <= (double)INT_MIN) {
        item->valueint = INT_MIN;
    } else {
        item->valueint = (int)n;
    }
    item->type = CJSON_NUMBER;
    return (int)(input - num);
}

static unsigned parse_hex4(const char *input)
{
    unsigned h = 0U;
    int i;

    for (i = 0; i < 4; i++) {
        if ((*input >= '0') && (*input <= '9')) {
            h += (unsigned)(*input - '0');
        } else if ((*input >= 'A') && (*input <= 'F')) {
            h += (unsigned)(10 + *input - 'A');
        } else if ((*input >= 'a') && (*input <= 'f')) {
            h += (unsigned)(10 + *input - 'a');
        } else {
            return 0U;
        }
        if (i < 3) {
            h = h << 4;
        }
        input++;
    }
    return h;
}

static const char *cjson_parse_string_end(const char *input)
{
    const char *ptr = input + 1;

    if (*input != '\"') {
        return NULL;
    }
    while (*ptr != '\0') {
        if (*ptr == '\\') {
            ptr++;
            if (*ptr == '\0') {
                return NULL;
            }
        } else if (*ptr == '\"') {
            return ptr + 1;
        }
        ptr++;
    }
    return NULL;
}

static char *cjson_parse_string_value(const char *input, const char **end_at)
{
    const char *ptr = input + 1;
    const char *end;
    char *output;
    size_t len = 0U;
    size_t alloc = 0U;

    end = cjson_parse_string_end(input);
    if (end == NULL) {
        global_error = input;
        return NULL;
    }

    while ((ptr + len) < (end - 1)) {
        if (ptr[len] == '\\') {
            len++;
            if ((ptr + len) >= (end - 1)) {
                global_error = ptr;
                return NULL;
            }
        }
        len++;
    }

    alloc = len + 1U;
    output = (char *)cjson_alloc(alloc);
    if (output == NULL) {
        return NULL;
    }

    ptr = input + 1;
    len = 0U;
    while (ptr < (end - 1)) {
        if (*ptr != '\\') {
            output[len++] = *ptr++;
        } else {
            ptr++;
            switch (*ptr) {
            case 'b': output[len++] = '\b'; break;
            case 'f': output[len++] = '\f'; break;
            case 'n': output[len++] = '\n'; break;
            case 'r': output[len++] = '\r'; break;
            case 't': output[len++] = '\t'; break;
            case '\"':
            case '\\':
            case '/':
                output[len++] = *ptr;
                break;
            case 'u': {
                unsigned uc = parse_hex4(ptr + 1);
                ptr += 4;
                if (uc < 0x80U) {
                    output[len++] = (char)uc;
                } else if (uc < 0x800U) {
                    output[len++] = (char)(0xC0U | (uc >> 6));
                    output[len++] = (char)(0x80U | (uc & 0x3FU));
                } else {
                    output[len++] = (char)(0xE0U | (uc >> 12));
                    output[len++] = (char)(0x80U | ((uc >> 6) & 0x3FU));
                    output[len++] = (char)(0x80U | (uc & 0x3FU));
                }
                break;
            }
            default:
                global_free(output);
                global_error = ptr;
                return NULL;
            }
            ptr++;
        }
    }
    output[len] = '\0';
    if (end_at != NULL) {
        *end_at = end;
    }
    return output;
}

static const char *cjson_skip(const char *in)
{
    if (in == NULL) {
        return NULL;
    }
    while ((*in != '\0') && isspace((unsigned char)*in)) {
        in++;
    }
    return in;
}

static const char *cjson_parse_value(cjson_t *item, const char *value, int depth);

static const char *cjson_parse_array(cjson_t *item, const char *value, int depth)
{
    cjson_t *child;
    const char *input = value + 1;

    if (depth >= CJSON_NESTING_LIMIT) {
        global_error = value;
        return NULL;
    }
    item->type = CJSON_ARRAY;
    input = cjson_skip(input);
    if (*input == ']') {
        return input + 1;
    }
    if (*input == '\0') {
        global_error = value;
        return NULL;
    }

    item->child = child = cjson_new_item();
    if (child == NULL) {
        return NULL;
    }
    input = cjson_parse_value(child, input, depth + 1);
    if (input == NULL) {
        return NULL;
    }
    input = cjson_skip(input);

    while (*input == ',') {
        cjson_t *new_item;
        input = cjson_skip(input + 1);
        new_item = cjson_new_item();
        if (new_item == NULL) {
            return NULL;
        }
        child->next = new_item;
        new_item->prev = child;
        child = new_item;
        input = cjson_parse_value(child, input, depth + 1);
        if (input == NULL) {
            return NULL;
        }
        input = cjson_skip(input);
    }

    if (*input != ']') {
        global_error = input;
        return NULL;
    }
    return input + 1;
}

static const char *cjson_parse_object(cjson_t *item, const char *value, int depth)
{
    cjson_t *child;
    const char *input = value + 1;

    if (depth >= CJSON_NESTING_LIMIT) {
        global_error = value;
        return NULL;
    }
    item->type = CJSON_OBJECT;
    input = cjson_skip(input);
    if (*input == '}') {
        return input + 1;
    }
    if (*input == '\0') {
        global_error = value;
        return NULL;
    }

    item->child = child = cjson_new_item();
    if (child == NULL) {
        return NULL;
    }
    input = cjson_skip(input);
    if (*input != '\"') {
        global_error = input;
        return NULL;
    }
    child->string = cjson_parse_string_value(input, &input);
    if (child->string == NULL) {
        return NULL;
    }
    input = cjson_skip(input);
    if (*input != ':') {
        global_error = input;
        return NULL;
    }
    input = cjson_skip(input + 1);
    input = cjson_parse_value(child, input, depth + 1);
    if (input == NULL) {
        return NULL;
    }
    input = cjson_skip(input);

    while (*input == ',') {
        cjson_t *new_item;
        input = cjson_skip(input + 1);
        new_item = cjson_new_item();
        if (new_item == NULL) {
            return NULL;
        }
        child->next = new_item;
        new_item->prev = child;
        child = new_item;
        if (*input != '\"') {
            global_error = input;
            return NULL;
        }
        child->string = cjson_parse_string_value(input, &input);
        if (child->string == NULL) {
            return NULL;
        }
        input = cjson_skip(input);
        if (*input != ':') {
            global_error = input;
            return NULL;
        }
        input = cjson_skip(input + 1);
        input = cjson_parse_value(child, input, depth + 1);
        if (input == NULL) {
            return NULL;
        }
        input = cjson_skip(input);
    }

    if (*input != '}') {
        global_error = input;
        return NULL;
    }
    return input + 1;
}

static const char *cjson_parse_value(cjson_t *item, const char *value, int depth)
{
    const char *input = cjson_skip(value);
    if ((input == NULL) || (item == NULL)) {
        return NULL;
    }

    if (*input == '\"') {
        item->type = CJSON_STRING;
        item->valuestring = cjson_parse_string_value(input, &input);
        return (item->valuestring != NULL) ? input : NULL;
    }
    if ((*input == '-') || ((*input >= '0') && (*input <= '9'))) {
        int len = cjson_parse_number(item, input);
        return (len > 0) ? (input + len) : NULL;
    }
    if (strncmp(input, "false", 5) == 0) {
        item->type = CJSON_FALSE;
        return input + 5;
    }
    if (strncmp(input, "true", 4) == 0) {
        item->type = CJSON_TRUE;
        return input + 4;
    }
    if (strncmp(input, "null", 4) == 0) {
        item->type = CJSON_NULL;
        return input + 4;
    }
    if (*input == '[') {
        return cjson_parse_array(item, input, depth);
    }
    if (*input == '{') {
        return cjson_parse_object(item, input, depth);
    }

    global_error = input;
    return NULL;
}

static cjson_t *cjson_parse_internal(const char *value, size_t length)
{
    cjson_t *root;
    const char *end;
    const char *parsed;

    global_error = NULL;
    if (value == NULL) {
        return NULL;
    }

    end = value;
    if (length > 0U) {
        end = value + length;
    } else {
        while (*end != '\0') {
            end++;
        }
    }

    root = cjson_new_item();
    if (root == NULL) {
        return NULL;
    }

    parsed = cjson_parse_value(root, value, 0);
    if (parsed == NULL) {
        cjson_delete(root);
        return NULL;
    }
    parsed = cjson_skip(parsed);
    if ((parsed < end) && (*parsed != '\0')) {
        global_error = parsed;
        cjson_delete(root);
        return NULL;
    }
    return root;
}

cjson_t *cjson_parse(const char *value)
{
    return cjson_parse_internal(value, 0U);
}

cjson_t *cjson_parse_with_length(const char *value, size_t length)
{
    return cjson_parse_internal(value, length);
}

/* ======================== JSON 序列化 ======================== */

typedef struct {
    char *buffer;
    size_t length;
    size_t offset;
    int noalloc;
    int format;
} printbuffer_t;

static int ensure(printbuffer_t *p, size_t needed)
{
    char *newbuffer;
    size_t newsize;

    if (p == NULL) {
        return 0;
    }
    if (p->noalloc) {
        return (p->offset + needed <= p->length);
    }
    if (p->offset + needed < p->length) {
        return 1;
    }
    newsize = (p->length == 0U) ? 256U : (p->length * 2U);
    while (newsize < (p->offset + needed)) {
        newsize *= 2U;
    }
    newbuffer = (char *)cjson_alloc(newsize);
    if (newbuffer == NULL) {
        return 0;
    }
    if (p->buffer != NULL) {
        memcpy(newbuffer, p->buffer, p->offset);
        global_free(p->buffer);
    }
    p->buffer = newbuffer;
    p->length = newsize;
    return 1;
}

static int update(printbuffer_t *p, size_t used)
{
    if ((p == NULL) || (p->buffer == NULL)) {
        return 0;
    }
    p->offset += used;
    if (p->offset >= p->length) {
        p->buffer[p->length - 1U] = '\0';
        return 0;
    }
    p->buffer[p->offset] = '\0';
    return 1;
}

static int print_string_ptr(const char *str, printbuffer_t *p)
{
    size_t i;
    size_t len;
    unsigned char c;
    char numbuf[8];
    int n;

    if (str == NULL) {
        return ensure(p, 5U) && update(p, (size_t)snprintf(p->buffer + p->offset, p->length - p->offset, "null"));
    }

    len = strlen(str);
    if (!ensure(p, len + 3U)) {
        return 0;
    }
    p->buffer[p->offset++] = '\"';
    for (i = 0U; i < len; i++) {
        c = (unsigned char)str[i];
        switch (c) {
        case '\"':
        case '\\':
        case '/':
            if (!ensure(p, 2U)) {
                return 0;
            }
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = (char)c;
            break;
        case '\b':
            if (!ensure(p, 2U)) return 0;
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = 'b';
            break;
        case '\f':
            if (!ensure(p, 2U)) return 0;
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = 'f';
            break;
        case '\n':
            if (!ensure(p, 2U)) return 0;
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = 'n';
            break;
        case '\r':
            if (!ensure(p, 2U)) return 0;
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = 'r';
            break;
        case '\t':
            if (!ensure(p, 2U)) return 0;
            p->buffer[p->offset++] = '\\';
            p->buffer[p->offset++] = 't';
            break;
        default:
            if (c < 32U) {
                n = snprintf(numbuf, sizeof(numbuf), "\\u%04x", c);
                if (!ensure(p, (size_t)n)) {
                    return 0;
                }
                memcpy(p->buffer + p->offset, numbuf, (size_t)n);
                p->offset += (size_t)n;
            } else {
                if (!ensure(p, 1U)) {
                    return 0;
                }
                p->buffer[p->offset++] = (char)c;
            }
            break;
        }
    }
    if (!ensure(p, 2U)) {
        return 0;
    }
    p->buffer[p->offset++] = '\"';
    p->buffer[p->offset] = '\0';
    return 1;
}

static int print_number(const cjson_t *item, printbuffer_t *p)
{
    char numbuf[64];
    int n;
    double d = item->valuedouble;

    if (isnan(d) || isinf(d)) {
        d = 0.0;
    }
    if ((d == (double)item->valueint) && (fabs(d) < 1.0e9)) {
        n = snprintf(numbuf, sizeof(numbuf), "%d", item->valueint);
    } else {
        n = snprintf(numbuf, sizeof(numbuf), "%.17g", d);
    }
    if (!ensure(p, (size_t)n + 1U)) {
        return 0;
    }
    memcpy(p->buffer + p->offset, numbuf, (size_t)n + 1U);
    p->offset += (size_t)n;
    return 1;
}

static int print_value(const cjson_t *item, printbuffer_t *p, int depth);

static int print_array(const cjson_t *item, printbuffer_t *p, int depth)
{
    cjson_t *child = item->child;
    int i = 0;

    if (!ensure(p, 2U)) {
        return 0;
    }
    p->buffer[p->offset++] = '[';
    if (p->format) {
        p->buffer[p->offset++] = '\n';
    }
    update(p, 0U);

    while (child != NULL) {
        if (p->format) {
            if (!ensure(p, (size_t)(depth + 1) * 2U)) {
                return 0;
            }
            memset(p->buffer + p->offset, '\t', (size_t)(depth + 1));
            p->offset += (size_t)(depth + 1);
        }
        if (!print_value(child, p, depth + 1)) {
            return 0;
        }
        if (child->next != NULL) {
            if (!ensure(p, 2U)) {
                return 0;
            }
            p->buffer[p->offset++] = ',';
            if (p->format) {
                p->buffer[p->offset++] = '\n';
            }
        } else if (p->format) {
            p->buffer[p->offset++] = '\n';
        }
        update(p, 0U);
        child = child->next;
        i++;
    }
    if (p->format && (i > 0)) {
        if (!ensure(p, (size_t)depth + 2U)) {
            return 0;
        }
        memset(p->buffer + p->offset, '\t', (size_t)depth);
        p->offset += (size_t)depth;
    }
    if (!ensure(p, 2U)) {
        return 0;
    }
    p->buffer[p->offset++] = ']';
    p->buffer[p->offset] = '\0';
    return 1;
}

static int print_object(const cjson_t *item, printbuffer_t *p, int depth)
{
    cjson_t *child = item->child;

    if (!ensure(p, 2U)) {
        return 0;
    }
    p->buffer[p->offset++] = '{';
    if (p->format) {
        p->buffer[p->offset++] = '\n';
    }
    update(p, 0U);

    while (child != NULL) {
        if (p->format) {
            if (!ensure(p, (size_t)(depth + 1) * 2U)) {
                return 0;
            }
            memset(p->buffer + p->offset, '\t', (size_t)(depth + 1));
            p->offset += (size_t)(depth + 1);
        }
        if (!print_string_ptr(child->string, p)) {
            return 0;
        }
        if (!ensure(p, 2U)) {
            return 0;
        }
        p->buffer[p->offset++] = ':';
        if (p->format) {
            p->buffer[p->offset++] = '\t';
        }
        update(p, 0U);
        if (!print_value(child, p, depth + 1)) {
            return 0;
        }
        if (child->next != NULL) {
            if (!ensure(p, 2U)) {
                return 0;
            }
            p->buffer[p->offset++] = ',';
            if (p->format) {
                p->buffer[p->offset++] = '\n';
            }
        } else if (p->format) {
            p->buffer[p->offset++] = '\n';
        }
        update(p, 0U);
        child = child->next;
    }
    if (p->format && (item->child != NULL)) {
        if (!ensure(p, (size_t)depth + 2U)) {
            return 0;
        }
        memset(p->buffer + p->offset, '\t', (size_t)depth);
        p->offset += (size_t)depth;
    }
    if (!ensure(p, 2U)) {
        return 0;
    }
    p->buffer[p->offset++] = '}';
    p->buffer[p->offset] = '\0';
    return 1;
}

static int print_value(const cjson_t *item, printbuffer_t *p, int depth)
{
    if ((item == NULL) || (p == NULL)) {
        return 0;
    }
    switch (item->type) {
    case CJSON_NULL:
        return ensure(p, 5U) && update(p, (size_t)snprintf(p->buffer + p->offset, p->length - p->offset, "null"));
    case CJSON_FALSE:
        return ensure(p, 6U) && update(p, (size_t)snprintf(p->buffer + p->offset, p->length - p->offset, "false"));
    case CJSON_TRUE:
        return ensure(p, 5U) && update(p, (size_t)snprintf(p->buffer + p->offset, p->length - p->offset, "true"));
    case CJSON_NUMBER:
        return print_number(item, p);
    case CJSON_STRING:
        return print_string_ptr(item->valuestring, p);
    case CJSON_ARRAY:
        return print_array(item, p, depth);
    case CJSON_OBJECT:
        return print_object(item, p, depth);
    default:
        return 0;
    }
}

static char *cjson_print_internal(const cjson_t *item, int formatted)
{
    printbuffer_t p;

    memset(&p, 0, sizeof(p));
    p.format = formatted;
    if (!print_value(item, &p, 0)) {
        if (p.buffer != NULL) {
            global_free(p.buffer);
        }
        return NULL;
    }
    return p.buffer;
}

char *cjson_print(const cjson_t *item)
{
    return cjson_print_internal(item, 1);
}

char *cjson_print_unformatted(const cjson_t *item)
{
    return cjson_print_internal(item, 0);
}

size_t cjson_print_buffered(const cjson_t *item, char *buffer, size_t length, int formatted)
{
    printbuffer_t p;

    if ((buffer == NULL) || (length == 0U)) {
        return 0U;
    }
    memset(&p, 0, sizeof(p));
    p.buffer = buffer;
    p.length = length;
    p.noalloc = 1;
    p.format = formatted;
    if (!print_value(item, &p, 0)) {
        return 0U;
    }
    return p.offset;
}
