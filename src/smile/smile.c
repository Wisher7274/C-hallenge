/**
 * 
 * :) ———— 一种极简，无用，但有趣的数据描述语言。只为给无聊的大一课设写一个有趣的底层 ———— smile
 *
 * smile的标准规约大致如下：
 * 
 * 只有一种结构——元组 ()，并列构建列表，嵌套构建树，按照顺序为最外层元组分配下标
 * 只有一种数据——字符串 str，实现为胖指针
 * 只有一种逻辑——映射对 :，任意str中的第一个:作为分割，前后分别作为两个元素，可以互相映射
 * 
 * 元组符号、映射对符号本身也可作为字符数据进行递归
 * 任何未经转义的( ) :都会作为结构解析，若这些符号仅作为数据，使用\转义，\用\\转义
 * 在最外层中任何不在元组内的字符将会忽略
 * 
 * 特别的，NULLSTR表示空字符串或任何未定义的字符串，与空元组()不同，尽管二者len都等于0。NULLSTR不允许作为任何入参
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "smile.h"



str newstrf(const char* s) {
    /* 防御空指针入参 */
    if (s == NULL) return NULLSTR;

    size_t len = strlen(s);
    str buf;
    buf.len = len;
    /* 空串也分配 1 字节，保持“确定空串 ptr != NULL”的约定 */
    buf.ptr = (char*)malloc(len ? len : 1);
    if (buf.ptr == NULL) return NULLSTR;

    /* 按精确长度拷贝，避免 sscanf("%s") 的越界写与空白截断问题。
       str 是胖指针，不依赖 NUL 结尾。 */
    if (len) {
        memcpy(buf.ptr, s, len);
    }
    return buf;
}

void freestr(str *s) {
    free(s->ptr);
    *s = NULLSTR;
}

int is_nullstr(str s) {
    return s.len == 0 && s.ptr == NULL;
}

int is_equal(str s1, str s2) {
    if (s1.len != s2.len) return 0;
    if (is_nullstr(s1) && is_nullstr(s2)) return 1;
    if (is_nullstr(s1) && !is_nullstr(s2)) return 1;
    if (!is_nullstr(s1) && is_nullstr(s2)) return 1;
    return memcmp(s1.ptr, s2.ptr, s1.len) == 0;
}

/*  
    元组()核心实现
*/

/* 返回下标为idx的元组的值，在堆上深拷贝新值，异常返回NULLSTR */
static str fetch(size_t idx, const str *src) {
    if (is_nullstr(*src)) return NULLSTR;

    str buf;

    size_t cnt = 0;
    int last_depth = 0;
    int depth = 0;
    size_t slice_begin = 0;
    size_t slice_end = 0;
    for (size_t i = 0; i < src->len; i++) {
        if (depth < 0) return NULLSTR;

        char c = src->ptr[i];
        last_depth = depth;
        switch (c) {
            case '\\':
                if (i == src->len - 1) break;
                i++;
                continue;
            case '(':
                depth++;
                break;
            case ')':
                depth--;
                break;
            default:
                break;
        }

        if (last_depth == 0 && depth == 1) {
            slice_begin = i;
            slice_end = i;
        }
        if (last_depth == 1 && depth == 0) {
            slice_end = i;
            cnt++;
        }

        if (cnt == idx + 1) {
            size_t slice_len = slice_end - slice_begin - 1;
            char *slice = (char*)malloc(slice_len ? slice_len : 1);
            if (slice == NULL) {
                return NULLSTR;
            }
            memcpy(slice, src->ptr + slice_begin + 1, slice_len);

            buf.len = slice_len;
            buf.ptr = slice;
            return buf;
        }
    }
    return NULLSTR;
}

/* 移除下标为idx的元组，失败静默 */
static void rm(size_t idx, str *src) {
    if (is_nullstr(*src)) return;

    size_t cnt = 0;
    int last_depth = 0;
    int depth = 0;
    size_t slice_begin = 0;
    size_t slice_end = 0;
    for (size_t i = 0; i < src->len; i++) {
        if (depth < 0) return;

        char c = src->ptr[i];
        last_depth = depth;
        switch (c) {
            case '\\':
                if (i == src->len - 1) break;
                i++;
                continue;
            case '(':
                depth++;
                break;
            case ')':
                depth--;
                break;
            default:
                break;
        }

        if (last_depth == 0 && depth == 1) {
            slice_begin = i;
            slice_end = i;
        }
        if (last_depth == 1 && depth == 0) {
            slice_end = i;
            cnt++;
        }

        if (cnt == idx + 1) {
            size_t del_len = slice_end - slice_begin + 1;
            size_t new_len = src->len - del_len;
            /* 先就地搬移被删区间之后的剩余内容（此时 src->ptr 仍然有效） */
            memmove(src->ptr + slice_begin, src->ptr + slice_end + 1, src->len - slice_end - 1);
            /* 按新长度收缩；new_len 为 0 时分配 1 字节，保持“确定空串 ptr != NULL”的约定 */
            char *tmp = realloc(src->ptr, new_len ? new_len : 1);
            if (tmp != NULL) {
                src->ptr = tmp;
            }
            /* 内容已经就位，长度必须同步更新；
               realloc 失败时原内存仍有效，只是未收缩，不会留下“内容已移动但 len 未变”的不一致状态 */
            src->len = new_len;
            return;
        }
    }
}

/* 在src末尾添加一个值为val的元组，失败静默 */
static void push(str val, str *src) {
    if (is_nullstr(val) || is_nullstr(*src)) return;

    size_t buf_len = val.len + 2;
    char *buf = (char*)malloc(buf_len * sizeof(char));
    if (buf == NULL) {
        /* 临时缓冲分配失败：静默返回，src 保持不变 */
        return;
    }
    /* 上方 guard 已保证 val 不是 NULLSTR，可直接拷贝 */
    memcpy(buf + 1, val.ptr, val.len);
    buf[0] = '(';
    buf[buf_len - 1] = ')';

    size_t base = src->len;
    char *tmp = realloc(src->ptr, src->len + buf_len);
    if (tmp == NULL) {
        free(buf);
        return;
    }
    src->ptr = tmp;
    memcpy(src->ptr + base, buf, buf_len);
    src->len += buf_len;

    free(buf);
}
/*
    元组()核心实现
*/

/*
    对:核心实现
*/

/* src中任意一半元素为val即返回1，否则返回0，异常也返回0 */
static int has(str val, str src) {
    if (is_nullstr(val) || is_nullstr(src)) return 0;
    
    size_t div = 0;
    size_t cnt = 0;
    for (size_t i = 0; i < src.len; i++) {
        char c = src.ptr[i];
        
        switch (c) {
            case '\\':
                if (i == src.len - 1) break;
                i++;
                continue;
            case ':':
                div = i;
                cnt++;
                break;
            default:
                break;
        }

        if (cnt > 0) break;
    }
    if (cnt == 0) return 0;

    str s1, s2;
    s1.len = div;
    s2.len = src.len - div - 1;
    s1.ptr = src.ptr;
    s2.ptr = src.ptr + div + 1;

    return is_equal(s1, val) || is_equal(s2, val);
}

/* 返回key所对应值，在堆上深拷贝数据 */
static str get(str key, str src) {
    if (is_nullstr(key) || is_nullstr(src)) return NULLSTR;

    size_t div = 0;
    size_t cnt = 0;
    for (size_t i = 0; i < src.len; i++) {
        char c = src.ptr[i];
        
        switch (c) {
            case '\\':
                if (i == src.len - 1) break;
                i++;
                continue;
            case ':':
                div = i;
                cnt++;
                break;
            default:
                break;
        }

        if (cnt > 0) break;
    }

    if (cnt == 0) return NULLSTR;

    str s1, s2;
    s1.len = div;
    s2.len = src.len - div - 1;
    s1.ptr = (char*)malloc(s1.len ? s1.len : 1);
    s2.ptr = (char*)malloc(s2.len ? s2.len : 1);
    if (s1.ptr == NULL || s2.ptr == NULL) {
        /* 任一侧分配失败：先释放已成功分配的一侧，避免内存泄漏，再返回哨兵 */
        free(s1.ptr);
        free(s2.ptr);
        return NULLSTR;
    }
    memcpy(s1.ptr, src.ptr, s1.len);
    memcpy(s2.ptr, src.ptr + div + 1, s2.len);

    if (is_equal(s1, key)) {
        free(s1.ptr);
        return s2;
    }
    if (is_equal(s2, key)) {
        free(s2.ptr);
        return s1;
    }

    free(s1.ptr);
    free(s2.ptr);
    return NULLSTR;
}

/* 构建一对映射对，在堆上分配 */
static str fmt(str s1, str s2) {
    if (is_nullstr(s1) || is_nullstr(s2)) return NULLSTR;

    size_t buf_len = s1.len + s2.len + 1;
    char *buf = (char*)malloc(buf_len);
    if (buf == NULL) {
        /* 分配失败：返回 NULLSTR 哨兵 */
        return NULLSTR;
    }

    memcpy(buf, s1.ptr, s1.len);
    memcpy(buf + s1.len + 1, s2.ptr, s2.len);
    buf[s1.len] = ':';

    str s = {
        .len = buf_len,
        .ptr = buf,
    };

    return s;
}

/*
    对:核心实现
*/
