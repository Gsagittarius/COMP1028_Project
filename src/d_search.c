#include "d_search.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void d_free_search_results(DSearchResults *results)
{
    if (results == NULL) {
        return;
    }

    free(results->items);
    results->items = NULL;
    results->count = 0;
    results->capacity = 0;
}

const char *d_status_string(DStatus status)
{
    switch (status) {
    case D_STATUS_OK:
        return "success";
    case D_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case D_STATUS_TOKENIZER_ERROR:
        return "query tokenizer failed";
    case D_STATUS_MEMORY_ERROR:
        return "memory allocation failed";
    case D_STATUS_IO_ERROR:
        return "file I/O failed";
    case D_STATUS_LIMIT_EXCEEDED:
        return "query limit exceeded";
    default:
        return "unknown error";
    }
}
// 哈希表单个格子
typedef struct {
    int document_id;
    size_t result_index;//在DSearchResults数组中的索引
    int occupied;// 1 if this slot is occupied, 0 if it is empty
} CandidateSlot;
// 哈希表
typedef struct {
    CandidateSlot *slots;// 指向CandidateSlot数组的指针
    size_t capacity;// 多少个格子
    size_t count;// 多少个格子被占用
} CandidateMap;

static uint32_t hash_document_id(int document_id)// static仅在本文件中可见，把document_id映射为一个32位无符号整数
{
    uint32_t value = (uint32_t)document_id;

    value = value * 2654435761U; // Knuth's multiplicative hash
    return value;
}

static size_t find_slot(const CandidateMap *map,
                        int document_id,
                        int *found)
{
    uint32_t h = hash_document_id(document_id);
    size_t position = (size_t)(h % map->capacity);// 计算哈希值在哈希表中的位置

    while (map->slots[position].occupied) {
        if (map->slots[position].document_id == document_id) {
            *found = 1;
            return position;
        }
        position++;// 线性探测，寻找下一个空槽位
        if (position >= map->capacity) 
        {
            position = 0;
        }
    }// 如果找到了空槽位，说明document_id不在哈希表中

    *found = 0;
    return position;
}

static int map_resize(CandidateMap *map, size_t new_capacity)
{
    CandidateSlot *new_slots;
    size_t i;

    new_slots = (CandidateSlot *)calloc(new_capacity, sizeof(*new_slots));// 分配新的哈希表槽位数组，并初始化为0, 申请的内存划分为new_capacity个CandidateSlot结构体，大小为sizeof(*new_slots)字节
    if (new_slots == NULL) {
        return 0;
    }// 申请失败，返回0

    for (i = 0; i < map->capacity; i++) {
        if (map->slots[i].occupied) {
            size_t position;
            uint32_t h = hash_document_id(map->slots[i].document_id);

            position = (size_t)(h % new_capacity);
            while (new_slots[position].occupied) 
            {
                position++;// 线性探测，寻找下一个空槽位
                if (position >= new_capacity) 
                {
                    position = 0;// 如果到达数组末尾，则从头开始
                }
            }
            new_slots[position] = map->slots[i];// 将原哈希表中的槽位复制到新的哈希表中
        }
    }

    free(map->slots);// 释放原哈希表的槽位数组
    map->slots = new_slots;
    map->capacity = new_capacity;
    return 1;
}

static int ensure_map_capacity(CandidateMap *map)// 确保哈希表有足够的容量，如果当前容量为0，则将容量设置为16，如果当前负载因子超过70%，则将容量加倍
{
    if (map->capacity == 0) {
        return map_resize(map, 16);
    }

    /* Keep the open-addressed table below a 70% load factor. */
    if ((map->count + 1) * 10 >= map->capacity * 7) {
        if (map->capacity > ((size_t)-1) / 2) {
            return 0;
        }
        return map_resize(map, map->capacity * 2);
    }

    return 1;
}

static int ensure_result_capacity(DSearchResults *results, size_t needed)
{
    DSearchResult *new_items;
    size_t new_capacity;

    if (needed <= results->capacity) {
        return 1;
    }// 如果需要的容量小于等于当前容量，则不需要扩展，直接返回1

    if (needed > ((size_t)-1) / sizeof(*results->items)) {
        return 0;
    }// 如果需要的容量超过了size_t类型的最大值，返回0，表示无法扩展

    new_capacity = results->capacity == 0 ? 8 : results->capacity * 2;
    if (new_capacity < needed) {
        new_capacity = needed;
    }
    if (new_capacity > ((size_t)-1) / sizeof(*results->items)) {
        return 0;
    }
// 重新分配内存，扩展DSearchResults的items数组，如果分配失败，返回0
    new_items = (DSearchResult *)realloc(results->items,
                                         new_capacity * sizeof(*new_items));// realloc 直接在原来的内存块上扩展，如果原来的内存块无法扩展，则会分配一个新的内存块，并将原来的数据复制过去
    if (new_items == NULL) // 如果分配失败，返回0
    {
        return 0;
    }
    results->items = new_items;
    results->capacity = new_capacity;
    return 1;
}

static int add_posting(CandidateMap *map,
                       DSearchResults *results,
                       int document_id,
                       int term_frequency)
{
    int found;
    size_t position;

    if (term_frequency <= 0) {
        return 1;
    }// 如果term_frequency小于等于0，则不需要添加，直接返回1

    if (!ensure_map_capacity(map)) {
        return 0;
    }// 扩容失败直接返回0

    position = find_slot(map, document_id, &found);// 联动前面的find_slot函数，找到document_id在哈希表中的位置，如果找到了，则found为1，否则为0
    if (found) {
        DSearchResult *result = &results->items[map->slots[position].result_index];// 在map中找到find_slot返回的position位置的槽位，获取该槽位对应的DSearchResult结构体的指针
        result->score += (double)term_frequency;// 将term_frequency累加到score上，强行转换为double类型
        result->matched_term_count++;// 命中的术语数量加1
        return 1;
    }

    if (!ensure_result_capacity(results, results->count + 1)) {
        return 0;
    }

    results->items[results->count].document_id = document_id;// 将document_id存储到DSearchResults的items数组中
    results->items[results->count].score = (double)term_frequency;
    results->items[results->count].matched_term_count = 1;

    map->slots[position].document_id = document_id;// 将document_id存储到哈希表的槽位中
    map->slots[position].result_index = results->count;// 将DSearchResults的items数组中的索引存储到哈希表的槽位中，这样find_slot函数就可以通过document_id找到对应的DSearchResult结构体
    map->slots[position].occupied = 1;
    map->count++;
    results->count++;

    return 1;
}

static int compare_results(const void *left_pointer,
                           const void *right_pointer)
{
    const DSearchResult *left = (const DSearchResult *)left_pointer;// 将void指针转换为DSearchResult指针，以便访问结构体成员
    const DSearchResult *right = (const DSearchResult *)right_pointer;

    if (left->score > right->score) {
        return -1;
    }
    if (left->score < right->score) {
        return 1;
    }// 分数高的排在前面，分数低的排在后面，如果分数相同，则按document_id升序排列
    if (left->document_id < right->document_id) {
        return -1;
    }
    if (left->document_id > right->document_id) {
        return 1;
    }
    return 0;
}

static int normalize_and_deduplicate(DQuery *query)
{
    size_t read_index;// 读取索引，遍历query->terms数组
    size_t write_index = 0;// 写入索引，指向下一个要写入的位置

    if (query->count > D_MAX_QUERY_TERMS) 
    {
        return 0;
    }// 如果查询术语数量超过最大限制，则返回0，表示无法处理

    for (read_index = 0; read_index < query->count; read_index++) 
    {
        size_t length;
        size_t previous;// 遍历之前的术语，检查是否有重复
        int duplicate = 0;// 0表示不重复，1表示重复

        query->terms[read_index][D_MAX_TERM_LENGTH - 1] = '\0';// 确保术语以空字符结尾，防止越界访问
        length = strlen(query->terms[read_index]);
        if (length == 0) {
            continue;// 如果术语为空字符串，则跳过
        }

        for (previous = 0; previous < write_index; previous++) {
            if (strcmp(query->terms[previous], query->terms[read_index]) == 0) {
                duplicate = 1;// 如果找到了重复的术语，则设置duplicate为1，并跳出循环
                break;
            }
        }

        if (!duplicate) {
            if (write_index != read_index) {
                memcpy(query->terms[write_index],
                       query->terms[read_index],
                       length + 1);// 将术语复制到写入索引的位置，length + 1是为了包括空字符
            }
            write_index++;
        }
    }

    query->count = write_index;// 更新术语数量为去重后的数量
    return 1;
}

DStatus d_search_run(const char *raw_query,
                     size_t top_n,
                     DTokenizerFn tokenizer,// 把查询串切成规范术语的回调
                     void *tokenizer_context,// 上面这个回调要用的上下文
                     DIndexLookupFn lookup,// 术语 -> posting 链的回调
                     void *index_context,// 上面这个回调要用的上下文
                     DSearchResults *results)
{
    DQuery query;
    CandidateMap map;
    size_t term_index;// 遍历查询术语的索引

    if (results == NULL) {
        return D_STATUS_INVALID_ARGUMENT;// 如果results为NULL，则返回无效参数错误
    }

    results->items = NULL;// 初始化results的items为NULL，表示还没有分配内存
    results->count = 0;
    results->capacity = 0;// 容量也要一起清掉，否则旧容量会让后面误以为已有缓冲可用

    if (raw_query == NULL || tokenizer == NULL || lookup == NULL) {
        return D_STATUS_INVALID_ARGUMENT;
    }

    memset(&query, 0, sizeof(query));
    memset(&map, 0, sizeof(map));// 初始化query和map结构体为0，确保所有成员变量都被初始化

    if (!tokenizer(tokenizer_context, raw_query, &query)) // 分词失败直接返回错误
    {
        return D_STATUS_TOKENIZER_ERROR;
    }
    if (query.count == 0) // 分词成功但一个有效术语都没取到，同样按分词失败处理
    {
        return D_STATUS_TOKENIZER_ERROR;
    }
    if (!normalize_and_deduplicate(&query)) 
    {
        return D_STATUS_LIMIT_EXCEEDED;
    }

    for (term_index = 0; term_index < query.count; term_index++) // 每个术语取出它的 posting 链，把各文档的词频累加进去
    {
        const DPosting *posting = lookup(index_context,
                                         query.terms[term_index]);

        while (posting != NULL) 
        {
            if (!add_posting(&map,
                             results,
                             posting->document_id,
                             posting->term_frequency))// 将posting中的document_id和term_frequency添加到map和results中，如果返回0，则表示内存分配失败
            {
                free(map.slots);
                d_free_search_results(results);
                return D_STATUS_MEMORY_ERROR;
            }
            posting = posting->next;
        }
    }
    free(map.slots);

    if (results->count > 1) {
        qsort(results->items, results->count, sizeof(*results->items), compare_results);
    }// 对results中的搜索结果按照分数从高到低排序，如果分数相同，则按document_id升序排列

    if (top_n != 0 && results->count > top_n) {
        results->count = top_n;
    }// 如果top_n不为0，并且results中的搜索结果数量大于top_n，则将results的count设置为top_n，表示只保留前top_n个搜索结果

    return D_STATUS_OK;
}
