#ifndef LSS_H26_H
#define LSS_H26_H
#include "vmar_lss_observatorio/integrado.h"
typedef enum {H26_SUPPORTED,H26_PARTIAL,H26_NO_EVIDENCE,H26_CONFLICT,H26_UNKNOWN} h26_state;
typedef struct {const char *id,*language,*category,*text;} h26_document;
typedef struct {const char *category,*relation; int state; /* -1 means all */} h26_filter;
typedef struct {
 const char *document,*language,*category,*subject,*relation,*object,*polarity,*modality,*producer;
 const char *source; size_t start,end,overlap; h26_state state;
} h26_hit;
typedef struct h26_result h26_result;
/* Result owns native analyses. All hit views expire at free. Max 64 documents,
   4096 hits. Category is caller supplied. Retrieval is lexical, not entailment. */
int h26_query(const lss_es_bundle *,const h26_document *,size_t,const char *language,
              const char *question,h26_filter,h26_result **);
void h26_free(h26_result *);
size_t h26_count(const h26_result *);
const h26_hit *h26_at(const h26_result *,size_t);
const char *h26_intent(const h26_result *);
h26_state h26_overall(const h26_result *);
const char *h26_state_name(h26_state);
/* format 0 CSV, 1 JSON, 2 HTML. Caller owns stream. */
int h26_export(const h26_result *,FILE *,int format);
#endif
