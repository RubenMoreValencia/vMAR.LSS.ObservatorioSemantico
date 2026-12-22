#include "vmar_lss_observatorio/observatorio.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(int argc,char **argv){
 CHECK(argc==2);
 CHECK(lss_obs_example_count()==17&&lss_obs_example_at(16)!=NULL&&lss_obs_example_at(17)==NULL);
 lss_es_bundle *es=NULL;lss_es_error err;lss_obs_engine *e=NULL;lss_obs_result *r=NULL;
 CHECK(lss_es_load(argv[1],&es,&err)==LSS_ES_OK);
 CHECK(lss_obs_create(es,&e)==LSS_OBS_OK);
 CHECK(lss_obs_query(e,"La evidencia confirma la mejora.","¿Qué confirma la evidencia?",&r)==0);
 CHECK(lss_obs_get_mode(r)==LSS_OBS_SEMANTIC);
 const lss_obs_metrics *m=lss_obs_get_metrics(r);
 CHECK(m->tokens>0&&m->adtr_available&&m->candidates>=1&&m->validated>=1);
 CHECK(lss_obs_evidence_count(r)==1&&lss_obs_evidence_at(r,0)->selected);
 CHECK(strstr(lss_obs_answer(r),"evidencia confirma")!=NULL);
 CHECK(lss_obs_expansion(r)==NULL || lss_obs_adtr(r)!=NULL);
 FILE *f=tmpfile();CHECK(f!=NULL);
 CHECK(lss_obs_write_json(r,f)==0&&lss_obs_write_html(r,f)==0&&lss_obs_write_dot(r,f)==0);
 fclose(f);lss_obs_result_free(r);r=NULL;
 CHECK(lss_obs_query(e,"El agua evapora lentamente. Las nubes contienen vapor.","¿Dónde hay nubes?",&r)==0);
 CHECK(lss_obs_evidence_count(r)==2);
 lss_obs_result_free(r);r=NULL;
 CHECK(lss_obs_query(e,"Un texto sencillo. Otro texto.","Otro texto",&r)==0);
 CHECK(lss_obs_get_mode(r)==LSS_OBS_DIRECT);
 CHECK(lss_obs_get_direct_relation(r)!=NULL);
 CHECK(lss_obs_evidence_at(r,1)->selected);
 lss_obs_result_free(r);r=NULL;
 CHECK(lss_obs_query(e,"","pregunta",&r)==LSS_OBS_ARGUMENT&&r==NULL);
 CHECK(lss_obs_query(e,"texto","  ",&r)==LSS_OBS_ARGUMENT&&r==NULL);
 CHECK(lss_obs_query(e,"\xff","pregunta",&r)==LSS_OBS_UTF8&&r==NULL);
 char longtext[2101];longtext[0]=0;
 for(int i=0;i<300;i++)strcat(longtext,"texto ");
 CHECK(lss_obs_query(e,longtext,"texto",&r)==0);
 CHECK(!lss_obs_get_metrics(r)->adtr_available);
 lss_obs_result_free(r);lss_obs_free(e);lss_es_free(es);
 puts("LSS-H09 contratos PASS");return 0;
}
