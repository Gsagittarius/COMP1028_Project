#include "d_search.h"

#include <stdio.h>

static const char *document_name_or_empty(DDocumentNameFn get_name,
                                          void *context,
                                          int document_id)// 
{
    const char *name;

    if (get_name == NULL) {
        return "";
    }

    name = get_name(context, document_id);
    return name == NULL ? "" : name;
}

static int write_csv_field(FILE *file, const char *value)// 将value写入file中，如果value中包含逗号、引号或换行符，则用引号括起来，并将引号转义为两个引号，value: 要写入的字符串，file: 文件流指针
{
    const char *cursor;
    int quote = 0;

    for (cursor = value; *cursor != '\0'; cursor++) {
        if (*cursor == ',' || *cursor == '"' ||
            *cursor == '\n' || *cursor == '\r') {
            quote = 1;// 如果value中包含逗号、引号或换行符，则需要用引号括起来
            break;
        }
    }

    if (quote && fputc('"', file) == EOF) // 如果需要用引号括起来，则先写入一个引号，EOF表示文件结束或写入错误
    {
        return 0;
    }

    for (cursor = value; *cursor != '\0'; cursor++) {
        if (*cursor == '"' && fputc('"', file) == EOF) {
            return 0;
        }
        if (fputc((unsigned char)*cursor, file) == EOF) // unsigned char是为了避免字符被当作负数处理，EOF表示文件结束或写入错误
        {
            return 0;
        }
    }

    if (quote && fputc('"', file) == EOF)// 如果需要用引号括起来，则最后写入一个引号，EOF表示文件结束或写入错误
    {
        return 0;
    }

    return 1;
}

void d_print_results(FILE *output,
                     const DSearchResults *results,
                     DDocumentNameFn get_document_name,
                     void *document_context)// 打印搜索结果到指定的输出流，使用提供的回调函数获取文档名，FILE 指向一个文件流，results 指向搜索结果，get_document_name 是一个回调函数，到A，用于获取文档名，document_context 是传递给回调函数的上下文
{
    size_t i;

    if (output == NULL || results == NULL) // 如果输出流或搜索结果为NULL，则直接返回
    {
        return;
    }

    if (results->count == 0) // 如果文档数量为0，则打印提示信息
    {
        fprintf(output, "No documents matched the query.\n");
        return;
    }

    fprintf(output, "Rank  Document ID  File name  Score  Matched terms\n");
    for (i = 0; i < results->count; i++) {
        const char *name = document_name_or_empty(get_document_name,
                                                   document_context,
                                                   results->items[i].document_id);// 把回调函数，context，document_id传给document_name_or_empty函数，返回一个指向const char的指针，表示文档ID对应的文件名，如果找不到文件名，则返回一个空字符串
        fprintf(output, "%lu  %d  %s  %.2f  %lu\n",
                (unsigned long)(i + 1),
                results->items[i].document_id,
                name,
                results->items[i].score,
                (unsigned long)results->items[i].matched_term_count);// 打印搜索结果的排名、文档ID、文件名、分数和匹配的术语数量
    }
}

DStatus d_save_results_csv(const char *filename,
                           const DSearchResults *results,
                           DDocumentNameFn get_document_name,
                           void *document_context)
{
    FILE *file;
    size_t i;

    if (filename == NULL || results == NULL) {
        return D_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(filename, "w");
    if (file == NULL) {
        return D_STATUS_IO_ERROR;
    }

    if (fprintf(file, "rank,document_id,file_name,score,matched_terms\n") < 0) // 有返回值，如果小于0，则表示写入失败，返回文件I/O错误
    {
        fclose(file);
        return D_STATUS_IO_ERROR;
    }

    for (i = 0; i < results->count; i++) {
        const char *name = document_name_or_empty(get_document_name,
                                                   document_context,
                                                   results->items[i].document_id);

        if (fprintf(file, "%lu,%d,", (unsigned long)(i + 1),
                    results->items[i].document_id) < 0 ||
            !write_csv_field(file, name) ||
            fprintf(file, ",%.2f,%lu\n",
                    results->items[i].score,
                    (unsigned long)results->items[i].matched_term_count) < 0) {
            fclose(file);
            return D_STATUS_IO_ERROR;
        }// 写入搜索结果的排名、文档ID、文件名、分数和匹配的术语数量，如果写入失败，则关闭文件并返回文件I/O错误
    }

    if (fclose(file) != 0) // 关闭文件，如果返回值不为0，则表示关闭文件失败，返回文件I/O错误
    {
        return D_STATUS_IO_ERROR;
    }

    return D_STATUS_OK;
}
