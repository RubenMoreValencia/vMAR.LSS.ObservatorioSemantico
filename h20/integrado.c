#include "vmar_lss_observatorio/integrado.h"
#include "vmar_lss_en/english.h"
#include <stdlib.h>
#include <string.h>
struct lss_h20_result {
 vmar_lss_document *doc;lss_obs_engine *engine;lss_obs_result *obs;
 lss_mlng_es_result *es;lss_mlng_result *en;lss_h20_metrics metrics;
};
void lss_h20_free(lss_h20_result *r){
 if(!r)return;
 lss_obs_result_free(r->obs);lss_obs_free(r->engine);lss_mlng_es_free(r->es);
 lss_mlng_free(r->en);vmar_lss_document_free(r->doc);free(r);
}
lss_h20_status lss_h20_analyze(const lss_es_bundle *bundle,const char *id,const char *lang,
 const char *source,const char *question,lss_h20_result **out){
 if(!out)return LSS_H20_ARGUMENT;*out=NULL;
 if(!bundle||!id||!*id||!lang||!source||!*source||!question||!*question||
    (strcmp(lang,"es")&&strcmp(lang,"en")))return LSS_H20_ARGUMENT;
 lss_h20_result *r=calloc(1,sizeof *r);if(!r)return LSS_H20_MEMORY;
 if(vmar_lss_document_create(id,lang,source,&r->doc)!=VMAR_LSS_OK||
    vmar_lss_utf8_validate(question,strlen(question))!=VMAR_LSS_OK)goto fail;
 if(!strcmp(lang,"es")){
  if(lss_obs_create(bundle,&r->engine)||lss_obs_query(r->engine,source,question,&r->obs)||
     lss_mlng_es_native(bundle,id,source,question,0,&r->es))goto fail;
  lss_mlng_es_metrics m=lss_mlng_es_get_metrics(r->es);
  const lss_obs_metrics *o=lss_obs_get_metrics(r->obs);
  r->metrics=(lss_h20_metrics){m.lexical_tokens,m.pln_edges,m.exp_candidates,m.mapped,m.unresolved,
    lss_obs_evidence_count(r->obs),o?o->selected:0,o?o->transformations:0,1,"lss.es.native.h19"};
 }else{
  if(lss_en_analyze(id,source,question,&r->en))goto fail;
  lss_mlng_metrics m=lss_mlng_get_metrics(r->en);
  r->metrics=(lss_h20_metrics){m.tokens,vmar_lss_dependency_count(lss_mlng_document(r->en)),
    m.relations,0,0,0,0,0,0,"lss.en.pilot.v1"};
  for(size_t i=0;i<lss_mlng_signature_count(r->en);i++){
   lss_mlng_signature s;if(lss_mlng_signature_at(r->en,i,&s))goto fail;
   if(s.resolved)r->metrics.mapped++;else r->metrics.unresolved++;
  }
  r->metrics.unresolved+=m.unresolved;
 }
 *out=r;return LSS_H20_OK;
fail:lss_h20_free(r);return LSS_H20_ENGINE;
}
const vmar_lss_document *lss_h20_document(const lss_h20_result *r){return r?r->doc:NULL;}
lss_h20_metrics lss_h20_get_metrics(const lss_h20_result *r){return r?r->metrics:(lss_h20_metrics){0};}
size_t lss_h20_signature_count(const lss_h20_result *r){
 return !r?0:r->es?lss_mlng_es_signature_count(r->es):lss_mlng_signature_count(r->en);
}
lss_h20_status lss_h20_signature_at(const lss_h20_result *r,size_t i,lss_mlng_signature *out){
 if(!r||!out)return LSS_H20_ARGUMENT;
 lss_mlng_status s=r->es?lss_mlng_es_signature_at(r->es,i,out):lss_mlng_signature_at(r->en,i,out);
 if(s!=LSS_MLNG_OK)return LSS_H20_ARGUMENT;
 if(out->resolved&&(out->evidence.end<=out->evidence.start||
    vmar_lss_span_validate(r->doc,out->evidence)!=VMAR_LSS_OK))return LSS_H20_SPAN;
 return LSS_H20_OK;
}
const lss_obs_result *lss_h20_observatorio(const lss_h20_result *r){return r?r->obs:NULL;}
static void json_string(FILE *f,const char *s){
 fputc('"',f);
 if(s)for(const unsigned char *p=(const unsigned char*)s;*p;p++){
  if(*p=='"'||*p=='\\'){fputc('\\',f);fputc(*p,f);}
  else if(*p<32)fprintf(f,"\\u%04x",(unsigned)*p);
  else fputc(*p,f);
 }
 fputc('"',f);
}
lss_h20_status lss_h20_write_json(const lss_h20_result *r,uint32_t rev,FILE *f){
 if(!r||!rev||!f)return LSS_H20_ARGUMENT;
 const vmar_lss_document *d=r->doc;
 fputs("{\"schema\":\"lss.h20.integrated.v1\",\"document\":",f);
 json_string(f,vmar_lss_document_id(d));fputs(",\"language\":",f);
 json_string(f,vmar_lss_document_language(d));fprintf(f,",\"revision\":%u,\"source\":",(unsigned)rev);
 json_string(f,vmar_lss_document_text(d));fputs(",\"profile\":",f);json_string(f,r->metrics.profile);
 fputs(",\"signatures\":[",f);
 for(size_t i=0;i<lss_h20_signature_count(r);i++){
  lss_mlng_signature s;lss_h20_status st=lss_h20_signature_at(r,i,&s);if(st)return st;
  if(i)fputc(',',f);fputs("{\"subject\":",f);json_string(f,s.subject);
  fputs(",\"relation\":",f);json_string(f,s.relation);
  fputs(",\"object\":",f);json_string(f,s.object);
  fputs(",\"polarity\":",f);json_string(f,s.polarity);
  fputs(",\"modality\":",f);json_string(f,s.modality);
  fputs(",\"producer\":",f);json_string(f,s.producer);
  fprintf(f,",\"start\":%zu,\"end\":%zu,\"resolved\":%s}",s.evidence.start,s.evidence.end,s.resolved?"true":"false");
 }
 fputs("]}\n",f);return ferror(f)?LSS_H20_ENGINE:LSS_H20_OK;
}
