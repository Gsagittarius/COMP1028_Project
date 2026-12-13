#ifndef D_SEARCH_H
#define D_SEARCH_H

#include <stddef.h>
#include <stdio.h>

#define D_MAX_QUERY_TERMS 64
#define D_MAX_TERM_LENGTH 64
// 枚举，表示搜索操作的状态
typedef enum {
    D_STATUS_OK = 0,
    D_STATUS_INVALID_ARGUMENT,
    D_STATUS_TOKENIZER_ERROR,
    D_STATUS_MEMORY_ERROR,
    D_STATUS_IO_ERROR,
    D_STATUS_LIMIT_EXCEEDED
} DStatus;
// 查询结构体，包含查询的术语和术语数量
typedef struct {
    char terms[D_MAX_QUERY_TERMS][D_MAX_TERM_LENGTH];
    size_t count;
} DQuery;
// 结构体，表示一个文档的索引项，包括文档ID、分数和匹配的术语数量
typedef struct DPosting {
    int document_id;
    int term_frequency;
    const struct DPosting *next;
} DPosting;
// 结构体，表示搜索结果，包括文档ID、分数和匹配的术语数量，与哈希表中的槽位相关联
typedef struct {
    int document_id;
    double score;
    size_t matched_term_count;// 命中的术语数量
} DSearchResult;
// 结构体，表示搜索结果集合，包括搜索结果数组、结果数量和容量
typedef struct {
    DSearchResult *items;
    size_t count;
    size_t capacity;
} DSearchResults;
// 定义函数指针类型，用于将原始查询字符串分词为规范化术语， D把raw_query传给tokenizer， B，tokenizer把分词结果存储在out中
typedef int (*DTokenizerFn)(void *context,
                            const char *raw_query,
                            DQuery *out);// context: user-defined context for the tokenizer B
// D调用C lookup函数，传入规范化术语，返回一个指向DPosting链表的指针
typedef const DPosting *(*DIndexLookupFn)(void *context,
                                          const char *normalized_term);
// normalize_term: B将术语规范化，返回规范化后的术语
/* Optional callback used to turn a document ID into a display filename. */
//返回一个指向const char的指针，表示文档ID对应的文件名，如果找不到文件名，则返回一个空字符串
typedef const char *(*DDocumentNameFn)(void *context, int document_id);
//D对外提供的函数声明，包括运行搜索、释放搜索结果、打印搜索结果、保存搜索结果为CSV文件以及获取状态字符串
DStatus d_search_run(const char *raw_query,
                     size_t top_n,
                     DTokenizerFn tokenizer,
                     void *tokenizer_context,
                     DIndexLookupFn lookup,
                     void *index_context,
                     DSearchResults *results);
//释放搜索结果的内存
void d_free_search_results(DSearchResults *results);
//打印搜索结果到指定的输出流，使用提供的回调函数获取文档名，FILE 指向一个文件流，results 指向搜索结果，get_document_name 是一个回调函数，到A，用于获取文档名，document_context 是传递给回调函数的上下文
void d_print_results(FILE *output,
                     const DSearchResults *results,
                     DDocumentNameFn get_document_name,
                     void *document_context);
//保存搜索结果为CSV文件，使用提供的回调函数获取文档名
DStatus d_save_results_csv(const char *filename,
                           const DSearchResults *results,
                           DDocumentNameFn get_document_name,
                           void *document_context);
//把枚举类型DStatus转换为对应的字符串表示，便于调试和日志记录
const char *d_status_string(DStatus status);

#endif
