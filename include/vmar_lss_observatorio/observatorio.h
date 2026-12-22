#ifndef VMAR_LSS_OBSERVATORIO_H
#define VMAR_LSS_OBSERVATORIO_H
#include "vmar_lss_expansion/expansion.h"
#include <stdio.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define LSS_OBS_VERSION "0.1.0-h09"
typedef enum {LSS_OBS_OK=0,LSS_OBS_ARGUMENT=1,LSS_OBS_UTF8=2,LSS_OBS_MEMORY=3,LSS_OBS_ENGINE=4,LSS_OBS_IO=5} lss_obs_status;
typedef enum {LSS_OBS_SEMANTIC=0,LSS_OBS_DIRECT=1} lss_obs_mode;
typedef struct {
 size_t start,end; /* original UTF-8 byte offsets, [start,end), punctuation included */
 const char *text; /* original bytes, owned by result */
 double score;size_t overlap,bonus;int selected;
} lss_obs_evidence;
typedef struct {
 size_t tokens,registered,relations,transformations,candidates,validated,selected;
 int adtr_available;
} lss_obs_metrics;
typedef struct {
 const char *origin,*operator_name,*destination,*rule;
 size_t evidence_index;int supported_by_overlap;
} lss_obs_direct_relation;
typedef struct {const char *domain,*source,*question;} lss_obs_example;
size_t lss_obs_example_count(void);
const lss_obs_example *lss_obs_example_at(size_t);
/* Read UTF-8 (optional BOM) or Latin-1 TXT. Caller releases with lss_obs_text_free. */
lss_obs_status lss_obs_read_txt(const char *path,char **out,int *used_latin1);
void lss_obs_text_free(char *);
typedef struct lss_obs_engine lss_obs_engine;
typedef struct lss_obs_result lss_obs_result;
/* Engine borrows ES bundle; free results and engine before freeing ES. */
lss_obs_status lss_obs_create(const lss_es_bundle *,lss_obs_engine **);
void lss_obs_free(lss_obs_engine *);
/* Nonempty UTF-8 source and question. Result owns the pipeline and all views.
   H07 is skipped above its 256-token limit; the remaining analysis continues. */
lss_obs_status lss_obs_query(const lss_obs_engine *,const char *source,const char *question,lss_obs_result **);
void lss_obs_result_free(lss_obs_result *);
lss_obs_mode lss_obs_get_mode(const lss_obs_result *);
const char *lss_obs_answer(const lss_obs_result *);
const lss_obs_metrics *lss_obs_get_metrics(const lss_obs_result *);
size_t lss_obs_best_direct_index(const lss_obs_result *); /* SIZE_MAX when unavailable */
size_t lss_obs_evidence_count(const lss_obs_result *);
const lss_obs_evidence *lss_obs_evidence_at(const lss_obs_result *,size_t);
/* Read-only borrowed pipeline views, valid until result_free. */
const lss_pln_analysis *lss_obs_pln(const lss_obs_result *);
const lss_udtmt_unit *lss_obs_udtmt(const lss_obs_result *);
const lss_exp_result *lss_obs_expansion(const lss_obs_result *);
const lss_obs_direct_relation *lss_obs_get_direct_relation(const lss_obs_result *);
const lss_atx_unit *lss_obs_adtr(const lss_obs_result *);
/* Escaped, self-contained exports. Caller owns and closes stream. */
lss_obs_status lss_obs_write_json(const lss_obs_result *,FILE *);
lss_obs_status lss_obs_write_html(const lss_obs_result *,FILE *);
lss_obs_status lss_obs_write_dot(const lss_obs_result *,FILE *);
#ifdef __cplusplus
}
#endif
#endif
