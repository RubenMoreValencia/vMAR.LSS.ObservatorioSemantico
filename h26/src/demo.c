#include "h26.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
static int export_all(const h26_result *r,const char *prefix,const char *lang){
 const char *ext[]={"csv","json","html"};char path[4096];
 for(int i=0;i<3;i++){
  int n=snprintf(path,sizeof path,"%s_%s.%s",prefix,lang,ext[i]);
  if(n<0||(size_t)n>=sizeof path)return 1;
  FILE *f=fopen(path,"w");if(!f)return 1;
  int err=h26_export(r,f,i);if(fclose(f))err=1;if(err)return 1;
 }
 return 0;
}
int main(int argc,char **argv){
 if(argc!=3){fprintf(stderr,"uso: lss_h26_demo recursos_es prefijo_salida\n");return 2;}
 lss_es_bundle *es=NULL;lss_es_error err;
 if(lss_es_load(argv[1],&es,&err)!=LSS_ES_OK){fprintf(stderr,"Recursos ES invalidos\n");return 1;}
 h26_document docs[]={
  {"es1","es","evidencia","La evidencia confirma la mejora."},
  {"es2","es","control","El riesgo aumenta y la revision reduce el error."},
  {"en1","en","evidencia","Evidence confirms improvement."},
  {"en2","en","control","The strategy reduces risk."}
 };
 const char *lang[]={"es","en"},*q[]={"Que evidencia confirma la mejora?","What evidence confirms improvement?"};
 for(size_t i=0;i<2;i++){
  h26_result *r=NULL;clock_t t=clock();
  if(h26_query(es,docs,4,lang[i],q[i],(h26_filter){NULL,NULL,-1},&r)){
   lss_es_free(es);return 1;
  }
  printf("%s | estado=%s | evidencias=%zu | intencion=%s | CPU=%.4fs\n",
   lang[i],h26_state_name(h26_overall(r)),h26_count(r),h26_intent(r),(double)(clock()-t)/CLOCKS_PER_SEC);
  if(export_all(r,argv[2],lang[i])){h26_free(r);lss_es_free(es);return 1;}
  for(size_t j=0;j<h26_count(r);j++){
   const h26_hit *h=h26_at(r,j);
   if(!h||h->end<=h->start||h->end>strlen(h->source)){h26_free(r);lss_es_free(es);return 1;}
  }
  h26_free(r);
 }
 lss_es_free(es);return 0;
}
