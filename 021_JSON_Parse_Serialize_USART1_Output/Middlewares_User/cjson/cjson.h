/**
 * @file   cjson.h
 * @brief  嵌入式轻量级 JSON 库（解析 / 组包 / 遍历）
 *
 * 节点以双向链表组织：对象/数组的子节点挂在 child，同级节点用 next/prev 串联。
 * 使用完毕后必须调用 cjson_delete() 释放整棵树。
 */
#ifndef CJSON_H
#define CJSON_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** JSON 节点句柄 */
typedef struct cjson cjson_t;

/** 节点类型（可用位运算判断，如 type & CJSON_OBJECT） */
typedef enum {
    CJSON_INVALID = 0,
    CJSON_FALSE   = 1 << 0,
    CJSON_TRUE    = 1 << 1,
    CJSON_NULL    = 1 << 2,
    CJSON_NUMBER  = 1 << 3,
    CJSON_STRING  = 1 << 4,
    CJSON_ARRAY   = 1 << 5,
    CJSON_OBJECT  = 1 << 6
} cjson_type_t;

/**
 * @brief JSON 树节点
 * @note  object 成员：string 为键名，值在 valuestring/valuedouble/子 child 中
 *        array  元素：string 为 NULL，值同上
 */
struct cjson {
    cjson_t *next;          /**< 同级下一个节点 */
    cjson_t *prev;          /**< 同级上一个节点 */
    cjson_t *child;         /**< 子节点（object 成员或 array 元素） */
    cjson_type_t type;      /**< 类型 */
    char *valuestring;      /**< 字符串值 */
    double valuedouble;     /**< 数值（双精度） */
    int valueint;           /**< 数值（整数截断） */
    char *string;           /**< 仅 object：成员键名 */
};

typedef void *(*cjson_malloc_fn)(size_t size);
typedef void (*cjson_free_fn)(void *ptr);

/** 自定义内存分配器（可指向静态池） */
typedef struct {
    cjson_malloc_fn malloc_fn;
    cjson_free_fn free_fn;
} cjson_hooks_t;

/** 注册 malloc/free；传 NULL 恢复为标准库 */
void cjson_init_hooks(const cjson_hooks_t *hooks);

/* ---------- 解析 ---------- */

/** 解析以 '\\0' 结尾的 JSON 文本，失败返回 NULL */
cjson_t *cjson_parse(const char *value);

/** 解析指定长度的 JSON 文本（缓冲区未必以 '\\0' 结尾） */
cjson_t *cjson_parse_with_length(const char *value, size_t length);

/** 解析失败时，指向出错位置附近的指针；成功或未记录时为 NULL */
const char *cjson_get_error_ptr(void);

/* ---------- 序列化（打印） ---------- */

/** 格式化输出到堆缓冲区，用完后需 free */
char *cjson_print(const cjson_t *item);

/** 紧凑输出到堆缓冲区，用完后需 free */
char *cjson_print_unformatted(const cjson_t *item);

/**
 * 输出到用户缓冲区（推荐在 MCU 上使用）
 * @param formatted  非 0：带缩进换行；0：单行
 * @return 写入字节数；失败返回 0
 */
size_t cjson_print_buffered(const cjson_t *item, char *buffer, size_t length, int formatted);

/* ---------- 释放 ---------- */

/** 递归释放节点及其子树 */
void cjson_delete(cjson_t *item);

/* ---------- 类型判断 ---------- */

int cjson_is_invalid(const cjson_t *item);
int cjson_is_false(const cjson_t *item);
int cjson_is_true(const cjson_t *item);
int cjson_is_bool(const cjson_t *item);
int cjson_is_null(const cjson_t *item);
int cjson_is_number(const cjson_t *item);
int cjson_is_string(const cjson_t *item);
int cjson_is_array(const cjson_t *item);
int cjson_is_object(const cjson_t *item);

/* ---------- 访问 ---------- */

cjson_t *cjson_get_array_item(const cjson_t *array, int index);
int cjson_get_array_size(const cjson_t *array);

/** 按键名查找（键名大小写不敏感） */
cjson_t *cjson_get_object_item(const cjson_t *object, const char *string);

/** 按键名查找（大小写敏感） */
cjson_t *cjson_get_object_item_case_sensitive(const cjson_t *object, const char *string);

/* ---------- 创建节点 ---------- */

cjson_t *cjson_create_null(void);
cjson_t *cjson_create_true(void);
cjson_t *cjson_create_false(void);
cjson_t *cjson_create_bool(int boolean);
cjson_t *cjson_create_number(double num);
cjson_t *cjson_create_string(const char *string);
cjson_t *cjson_create_array(void);
cjson_t *cjson_create_object(void);

/* ---------- 挂载到 object / array ---------- */

void cjson_add_item_to_array(cjson_t *array, cjson_t *item);
void cjson_add_item_to_object(cjson_t *object, const char *string, cjson_t *item);

/** 与上相同，但 string 为常量区指针，库不再 strdup */
void cjson_add_item_to_object_cs(cjson_t *object, const char *string, cjson_t *item);

void cjson_add_null_to_object(cjson_t *object, const char *name);
void cjson_add_true_to_object(cjson_t *object, const char *name);
void cjson_add_false_to_object(cjson_t *object, const char *name);
void cjson_add_bool_to_object(cjson_t *object, const char *name, int boolean);
void cjson_add_number_to_object(cjson_t *object, const char *name, double number);
void cjson_add_string_to_object(cjson_t *object, const char *name, const char *string);

void cjson_detach_item_via_pointer(cjson_t *parent, cjson_t *item);
void cjson_delete_item_from_object(cjson_t *object, const char *string);

#ifdef __cplusplus
}
#endif

#endif /* CJSON_H */
