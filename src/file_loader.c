#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>   // 用来遍历文件夹
#include "document.h"

// 读取单个文件的内容
char* read_file_text(const char* filepath) {
    FILE *f = fopen(filepath, "r");
    if (!f) return NULL; // 打不开文件就返回空

    // 移动到文件末尾算大小
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *text = (char*)malloc(size + 1);
    if (text) {
        fread(text, 1, size, f);
        text[size] = '\0';       // 最后加上结束符
    }
    fclose(f);
    return text;
}

// 加载整个集合的函数
DocumentCollection* load_collection(const char *folder_path) {
    DocumentCollection *coll = (DocumentCollection*)malloc(sizeof(DocumentCollection));
    coll->docs = NULL;
    coll->count = 0;
    coll->total_terms = 0;

    DIR *dir = opendir(folder_path);
    if (!dir) {
        printf("Error: Cannot open folder %s\n", folder_path);
        return coll;
    }

    struct dirent *entry;
    int capacity = 10; // 初始容量
    coll->docs = (Document*)malloc(capacity * sizeof(Document));

    int doc_id_counter = 1;

    // 遍历文件夹
    while ((entry = readdir(dir)) != NULL) {
        // 跳过 "." 和 ".." 以及不是 .txt 结尾的文件
        if (entry->d_name[0] == '.') continue;
        int len = strlen(entry->d_name);
        if (len < 4 || strcmp(entry->d_name + len - 4, ".txt") != 0) continue;

        // 如果满了，就扩容
        if (coll->count >= capacity) {
            capacity *= 2;
            coll->docs = (Document*)realloc(coll->docs, capacity * sizeof(Document));
        }

        // 拼接完整路径
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", folder_path, entry->d_name);

        // 填入文档信息
        Document *doc = &coll->docs[coll->count];
        doc->doc_id = doc_id_counter++;
        doc->filename = strdup(entry->d_name);
        doc->filepath = strdup(fullpath);
        doc->text = read_file_text(fullpath);
        doc->total_terms = 0; 
        doc->unique_terms = 0;

        if (doc->text) {
            coll->count++;
            printf("Loaded: %s (ID: %d)\n", doc->filename, doc->doc_id);
        }
    }
    closedir(dir);
    return coll;
}

// 释放内存
void free_collection(DocumentCollection *coll) {
    if (!coll) return;
    for (int i = 0; i < coll->count; i++) {
        free(coll->docs[i].filename);
        free(coll->docs[i].filepath);
        free(coll->docs[i].text);
    }
    free(coll->docs);
    free(coll);
}

// 打印统计
void print_collection_stats(const DocumentCollection *coll) {
    if (!coll || coll->count == 0) {
        printf("Collection is empty. Load documents first.\n");
        return;
    }
    printf("\n--- Collection Statistics ---\n");
    printf("Total Documents: %d\n", coll->count);
    printf("-----------------------------\n");
}

// 根据ID找文档
Document* get_document_by_id(DocumentCollection *coll, int doc_id) {
    if (!coll) return NULL;
    for (int i = 0; i < coll->count; i++) {
        if (coll->docs[i].doc_id == doc_id) {
            return &coll->docs[i];
        }
    }
    return NULL;
}