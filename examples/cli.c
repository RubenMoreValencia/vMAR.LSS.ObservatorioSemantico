#include "vmar_lss_observatorio/observatorio.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
static void csv(const char *s){fputc('"',stdout);for(;*s;s++){if(*s=='"')fputc('"',stdout);fputc(*s,stdout);}fputc('"',stdout);}
int main(int argc,char **argv){
 if(argc==2&&!strcmp(argv[1],"--examples")){
  puts("index,domain,question");
  for(size_t i=0;i<lss_obs_example_count();i++){
   const lss_obs_example *x=lss_obs_example_at(i);printf("%zu,",i+1);csv(x->domain);putchar(',');csv(x->question);putchar('\n');
  }return 0;
 }
 if(argc<4||argc>6){
  fprintf(stderr,"Uso: lss_obs_cli RECURSOS TEXTO PREGUNTA [MODO]\n"
   "     lss_obs_cli RECURSOS --file RUTA PREGUNTA [MODO]\n"
   "     lss_obs_cli RECURSOS --example INDICE [MODO]\n"
   "     lss_obs_cli --examples\n"
   "Modo: --json | --html | --dot | --evidence\n");return 2;
 }
 const char *source=NULL,*question=NULL,*mode=NULL;char *owned=NULL;
 if(!strcmp(argv[2],"--file")){
  if(argc<5)return 2;
  int latin=0;lss_obs_status st=lss_obs_read_txt(argv[3],&owned,&latin);
  if(st){fprintf(stderr,"No se pudo leer el TXT (codigo %d).\n",st);return 1;}
  if(latin)fprintf(stderr,"TXT convertido desde Latin-1.\n");
  source=owned;question=argv[4];mode=argc==6?argv[5]:"--json";
 }else if(!strcmp(argv[2],"--example")){
  if(argc>5)return 2;
  char *end=NULL;errno=0;unsigned long i=strtoul(argv[3],&end,10);
  if(errno||!end||*end||!i||i>lss_obs_example_count()){fprintf(stderr,"Indice invalido.\n");return 2;}
  const lss_obs_example *x=lss_obs_example_at((size_t)i-1);
  source=x->source;question=x->question;mode=argc==5?argv[4]:"--json";
 }else{
  if(argc>5)return 2;
  source=argv[2];question=argv[3];mode=argc==5?argv[4]:"--json";
 }
 if(strcmp(mode,"--json")&&strcmp(mode,"--html")&&strcmp(mode,"--dot")&&strcmp(mode,"--evidence")){
  lss_obs_text_free(owned);return 2;
 }
 lss_es_bundle *es=NULL;lss_es_error err;lss_obs_engine *e=NULL;lss_obs_result *r=NULL;int rc=1;
 if(lss_es_load(argv[1],&es,&err)){fprintf(stderr,"Recursos: %s\n",err.message);goto done;}
 if(lss_obs_create(es,&e)||lss_obs_query(e,source,question,&r)){fprintf(stderr,"Error de consulta (entrada o motor).\n");goto done;}
 lss_obs_status st=LSS_OBS_OK;
 if(!strcmp(mode,"--html"))st=lss_obs_write_html(r,stdout);
 else if(!strcmp(mode,"--dot"))st=lss_obs_write_dot(r,stdout);
 else if(!strcmp(mode,"--evidence")){
  puts("start,end,score,overlap,bonus,selected,direct_best,text");
  for(size_t i=0;i<lss_obs_evidence_count(r);i++){
   const lss_obs_evidence *v=lss_obs_evidence_at(r,i);
   printf("%zu,%zu,%.6f,%zu,%zu,%d,%d,",v->start,v->end,v->score,v->overlap,v->bonus,v->selected,i==lss_obs_best_direct_index(r));
   csv(v->text);putchar('\n');
  }
 }else st=lss_obs_write_json(r,stdout);
 rc=st||fflush(stdout)?1:0;
done:lss_obs_result_free(r);lss_obs_free(e);lss_es_free(es);lss_obs_text_free(owned);return rc;
}
