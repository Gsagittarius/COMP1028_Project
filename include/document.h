#ifndef DOCUMENT_H
#define DOCUMENT_H


typedef struct {
    int    doc_id;          
    char  *filename;        
    char  *filepath;        
    char  *text;           
    long   total_terms;     
    long   unique_terms;    
} Document;


typedef struct {
    Document *docs;         
    int       count;        
    long      total_terms;  
} DocumentCollection;


DocumentCollection* load_collection(const char *folder_path);
void free_collection(DocumentCollection *coll);
void print_collection_stats(const DocumentCollection *coll);
Document* get_document_by_id(DocumentCollection *coll, int doc_id);

#endif