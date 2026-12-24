#ifndef VMAR_LSS_OBS_INTEGRADO_H
#define VMAR_LSS_OBS_INTEGRADO_H
#include "vmar_lss_observatorio/observatorio.h"
#include "vmar_lss_multilingue/native_es.h"
#include "vmar_lss_multilingue/coordination.h"
#include "vmar_lss_udtmt/memoria.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct lss_h20_result lss_h20_result;
typedef enum { LSS_H20_OK=0,LSS_H20_ARGUMENT=1,LSS_H20_MEMORY=2,
 LSS_H20_ENGINE=3,LSS_H20_REVISION=4,LSS_H20_SPAN=5 } lss_h20_status;
typedef struct {
 size_t tokens,dependencies,relations,mapped,unresolved;
 size_t obs_evidence,obs_selected,obs_transformations;
 int observatorio_available;
 const char *profile;
} lss_h20_metrics;
/* ES runs Observatorio and the H19 native route. EN uses the H19 English
   profile. The result owns a copy of the original document. ES resources
   are borrowed during this call only. Language must be exactly es or en. */
lss_h20_status lss_h20_analyze(const lss_es_bundle *,const char *id,const char *language,
 const char *source,const char *question,lss_h20_result **);
void lss_h20_free(lss_h20_result *);
const vmar_lss_document *lss_h20_document(const lss_h20_result *);
lss_h20_metrics lss_h20_get_metrics(const lss_h20_result *);
size_t lss_h20_signature_count(const lss_h20_result *);
/* Borrowed strings live until result_free. */
lss_h20_status lss_h20_signature_at(const lss_h20_result *,size_t,lss_mlng_signature *);
/* Optional original Observatorio result, available for ES only. */
const lss_obs_result *lss_h20_observatorio(const lss_h20_result *);
/* UTF-8 JSON, schema lss.h20.integrated.v1. Caller owns the stream. */
lss_h20_status lss_h20_write_json(const lss_h20_result *,uint32_t revision,FILE *);
#ifdef __cplusplus
}
#endif
#endif
