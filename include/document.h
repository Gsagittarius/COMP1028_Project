#ifndef DOCUMENT_H
#define DOCUMENT_H

/* 定义一个“文档”长什么样 */
typedef struct {
    int    doc_id;          /* 唯一文档编号，比如 1, 2, 3... */
    char  *filename;        /* 文件名，比如 "doc01.txt" */
    char  *filepath;        /* 完整路径 */
    char  *text;            /* 文档的全部内容（纯文本，以\0结尾） */
    long   total_terms;     /* 总词数（暂时填0，等B的分词模块写好后更新） */
    long   unique_terms;    /* 唯一词数（暂时填0，同上） */
} Document;

/* 定义一个“文档集合”，用来装所有的文档 */
typedef struct {
    Document *docs;         /* 指向一个动态数组，里面存所有文档 */
    int       count;        /* 一共加载了多少个文档 */
    long      total_terms;  /* 整个集合的总词数 */
} DocumentCollection;

/* ----- 声明你要写的函数（具体怎么写在 .c 里） ----- */
DocumentCollection* load_collection(const char *folder_path);
void free_collection(DocumentCollection *coll);
void print_collection_stats(const DocumentCollection *coll);
Document* get_document_by_id(DocumentCollection *coll, int doc_id);

#endif