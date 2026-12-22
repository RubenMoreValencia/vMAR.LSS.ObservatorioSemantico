#include "vmar_lss_observatorio/observatorio.h"
#include "vmar_lss/lss.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

struct lss_obs_engine {lss_lex_engine *lex;lss_pln_engine *pln;lss_exp_engine *exp;};
struct lss_obs_result {
 char *source,*question,*answer,*direct_origin;
 lss_obs_direct_relation direct;
 lss_obs_evidence *ev;size_t n;
 lss_obs_mode mode;lss_obs_metrics metrics;
 lss_pln_analysis *pln;lss_udtmt_unit *udt;lss_atx_unit *atx;lss_exp_result *exp;
};
static char *slice(const char *s,size_t n){
 if(n==SIZE_MAX)return NULL;
 char *p=malloc(n+1);if(p){memcpy(p,s,n);p[n]=0;}return p;
}
static int wordchar(unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9');}
/* Spanish map used by the R TXT normalizer. Preserve punctuation for sentence boundaries. */
static char *fold(const char *s){
 size_t n=strlen(s);char *p=malloc(n+1);if(!p)return NULL;
 size_t k=0;int gap=0;
 for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)s[i];int a=0;
  if(c<128){if(isspace(c)){gap=1;continue;}a=tolower(c);}
  else if(c==0xc3&&i+1<n){
   unsigned char d=(unsigned char)s[++i];
   if((d>=0x80&&d<=0x85)||(d>=0xa0&&d<=0xa5))a='a';
   else if((d>=0x88&&d<=0x8b)||(d>=0xa8&&d<=0xab))a='e';
   else if((d>=0x8c&&d<=0x8f)||(d>=0xac&&d<=0xaf))a='i';
   else if((d>=0x92&&d<=0x96)||(d>=0xb2&&d<=0xb6))a='o';
   else if((d>=0x99&&d<=0x9c)||(d>=0xb9&&d<=0xbc))a='u';
   else if(d==0x91||d==0xb1)a='n';
   else if(d==0x87||d==0xa7)a='c';
   else a=' ';
  }else {while(i+1<n&&((unsigned char)s[i+1]&0xc0)==0x80)i++;a=' ';}
  if(gap&&k){p[k++]=' ';}gap=0;p[k++]=(char)a;
 }
 p[k]=0;return p;
}
static const char *stop="|que|evidencia|confirma|muestra|indica|explica|como|cual|cuales|cuando|donde|porque|para|del|de|la|el|los|las|un|una|unos|unas|y|o|a|en|por|con|sin|se|su|sus|al|es|son|ser|puede|pueden|entre|sobre|desde|forma|traves|diferentes|muchas|maneras|";
static int stopword(const char *s){
 size_t n=strlen(s);for(const char *p=stop;(p=strchr(p,'|'));){p++;const char *e=strchr(p,'|');if(!e)break;if((size_t)(e-p)==n&&!memcmp(p,s,n))return 1;p=e;}return 0;
}
typedef struct {char *buf;char **v;size_t n;} tokens;
static void tokens_free(tokens *t){free(t->buf);free(t->v);memset(t,0,sizeof *t);}
static int has(const tokens *t,const char *s){for(size_t i=0;i<t->n;i++)if(!strcmp(t->v[i],s))return 1;return 0;}
static int tokenize(const char *s,tokens *t){
 memset(t,0,sizeof *t);t->buf=fold(s);if(!t->buf)return 0;
 size_t n=strlen(t->buf);if(n==SIZE_MAX||n+1>SIZE_MAX/sizeof(char*)){tokens_free(t);return 0;}
 t->v=calloc(n+1,sizeof(char*));if(!t->v){tokens_free(t);return 0;}
 char *p=t->buf;
 while(*p){while(*p&&!wordchar((unsigned char)*p))p++;if(!*p)break;
  char *a=p;while(*p&&wordchar((unsigned char)*p))p++;
  if(*p)*p++=0;
  if(strlen(a)>=3&&!stopword(a)&&!has(t,a))t->v[t->n++]=a;
 }return 1;
}
static const char *bonuses[]={"evapora","vapor","nubes","condensa","precipitacion","lluvia","suelo","penetrar","plantas","atmosfera","hielo","agua"};
static double score(const char *text,const char *question,const tokens *q,size_t *overlap,size_t *bonus,int *ok){
 tokens t={0};char *a=fold(text),*b=fold(question);
 if(!a||!b||!tokenize(text,&t)){free(a);free(b);tokens_free(&t);*ok=0;return 0;}
 *overlap=0;*bonus=0;
 for(size_t i=0;i<q->n;i++)if(has(&t,q->v[i]))(*overlap)++;
 if(q->n&&t.n)for(size_t i=0;i<sizeof bonuses/sizeof bonuses[0];i++)
  if(strstr(a,bonuses[i])&&strstr(b,bonuses[i]))(*bonus)++;
 double v=q->n?(double)(*overlap+*bonus)+(double)*overlap/q->n:0;
 free(a);free(b);tokens_free(&t);return v;
}
lss_obs_status lss_obs_create(const lss_es_bundle *es,lss_obs_engine **out){
 if(!out)return LSS_OBS_ARGUMENT;
 *out=NULL;if(!es)return LSS_OBS_ARGUMENT;
 lss_obs_engine *e=calloc(1,sizeof *e);if(!e)return LSS_OBS_MEMORY;
 if(lss_lex_create(es,LSS_LEX_LEGACY_ES,&e->lex)||lss_pln_create(e->lex,es,&e->pln)||lss_exp_create(es,&e->exp)){
  lss_obs_free(e);return LSS_OBS_ENGINE;
 }
 *out=e;return LSS_OBS_OK;
}
void lss_obs_free(lss_obs_engine *e){
 if(!e)return;
 lss_exp_free(e->exp);lss_pln_free(e->pln);lss_lex_free(e->lex);free(e);
}
void lss_obs_result_free(lss_obs_result *r){
 if(!r)return;
 for(size_t i=0;i<r->n;i++)free((void*)r->ev[i].text);
 free(r->ev);free(r->direct_origin);free(r->answer);free(r->source);free(r->question);
 lss_exp_result_free(r->exp);lss_atx_free(r->atx);lss_udtmt_free(r->udt);lss_pln_analysis_free(r->pln);free(r);
}
static int spacebyte(unsigned char c){return c<128&&isspace(c);}
static int add_evidence(lss_obs_result *r,size_t a,size_t b,const tokens *q){
 if(b<=a)return 1;
 if(r->n==SIZE_MAX/sizeof *r->ev)return 0;
 char *t=slice(r->source+a,b-a);if(!t)return 0;
 size_t overlap=0,bonus=0;int ok=1;double sc=score(t,r->question,q,&overlap,&bonus,&ok);
 if(!ok){free(t);return 0;}
 lss_obs_evidence *p=realloc(r->ev,(r->n+1)*sizeof *p);
 if(!p){free(t);return 0;}r->ev=p;
 r->ev[r->n++]=(lss_obs_evidence){a,b,t,sc,overlap,bonus,0};return 1;
}
static int evidence_build(lss_obs_result *r){
 tokens q;if(!tokenize(r->question,&q))return 0;
 size_t n=strlen(r->source),a=0;
 for(size_t i=0;i<n;i++){
  char c=r->source[i];
  if((c=='.'||c=='!'||c=='?')&&(i+1==n||spacebyte((unsigned char)r->source[i+1]))){
   size_t start=a;while(start<i+1&&spacebyte((unsigned char)r->source[start]))start++;
   if(!add_evidence(r,start,i+1,&q)){tokens_free(&q);return 0;}a=i+1;
  }
 }
 size_t b=n;while(a<b&&spacebyte((unsigned char)r->source[a]))a++;
 while(b>a&&spacebyte((unsigned char)r->source[b-1]))b--;
 if(!add_evidence(r,a,b,&q)){tokens_free(&q);return 0;}
 tokens_free(&q);return 1;
}
/* Original R water-domain templates are exposed as hypotheses, never as facts. */
static int direct_relation(lss_obs_result *r,size_t index){
 static const struct {const char *key,*origin,*op,*dest;} rules[]={
  {"evapora","agua liquida","se evapora","vapor de agua"},
  {"transporta","vapor de agua","se transporta","atmosfera"},
  {"condensa","vapor de agua","se condensa","nubes"},
  {"nubes","vapor de agua","forma","nubes"},
  {"precipitacion","agua","regresa como","precipitacion"},
  {"lluvia","agua","regresa como","lluvia o nieve"},
  {"flujo","agua","fluye","tierra"},{"fluir","agua","fluye","tierra"},
  {"suelo","agua","penetra en","suelo"},{"plantas","agua","es absorbida por","plantas"},
  {"atmosfera","agua","vuelve a","atmosfera"},
  {"hielo","agua","regresa desde","hielo o nieve"},{"nieve","agua","regresa desde","hielo o nieve"}
 };
 char *q=fold(r->question),*s=fold(r->ev[index].text);
 if(!q||!s){free(q);free(s);return 0;}
 lss_obs_direct_relation d={0};d.evidence_index=index;d.supported_by_overlap=r->ev[index].overlap>0;
 for(size_t i=0;i<sizeof rules/sizeof rules[0];i++)if(strstr(q,rules[i].key)&&strstr(s,rules[i].key)){
  d.origin=rules[i].origin;d.operator_name=rules[i].op;d.destination=rules[i].dest;d.rule=rules[i].key;break;
 }
 if(!d.origin){
  tokens t;if(!tokenize(r->question,&t)){free(q);free(s);return 0;}
  const char *o=has(&t,"agua")?"agua":t.n?t.v[0]:"fuente";
  r->direct_origin=slice(o,strlen(o));tokens_free(&t);
  if(!r->direct_origin){free(q);free(s);return 0;}
  d.origin=r->direct_origin;d.operator_name="se evidencia en";d.destination="oracion seleccionada";d.rule="generica";
 }
 r->direct=d;free(q);free(s);return 1;
}
size_t lss_obs_best_direct_index(const lss_obs_result *r){
 if(!r||!r->n)return SIZE_MAX;
 size_t best=0;
 for(size_t i=1;i<r->n;i++)if(r->ev[i].score>r->ev[best].score)best=i;
 return best;
}
static int make_answer(lss_obs_result *r){
 if(!r->n)return 0;
 size_t best=lss_obs_best_direct_index(r);
 /* Prefer a locally validated H08 core with question focus and real source span. */
 r->mode=LSS_OBS_DIRECT;
 for(size_t i=0;i<lss_exp_candidate_count(r->exp);i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);
  if(c->selected!=1||c->validation!=LSS_EXP_VALIDATED||!c->focus_count||c->end<=c->start)continue;
  for(size_t j=0;j<r->n;j++)if(c->start>=r->ev[j].start&&c->end<=r->ev[j].end){
   best=j;r->mode=LSS_OBS_SEMANTIC;break;
  }
  if(r->mode==LSS_OBS_SEMANTIC)break;
 }
 r->ev[best].selected=1;
 if(r->mode==LSS_OBS_DIRECT&&!direct_relation(r,best))return 0;
 const char *prefix=r->mode==LSS_OBS_SEMANTIC?"Evidencia del candidato seleccionado: ":(r->ev[best].overlap>0?"La fuente permite responder la consulta con evidencia directa: ":"Sin coincidencia léxica suficiente. Primera oración disponible: ");
 size_t a=strlen(prefix),b=strlen(r->ev[best].text);
 if(b>SIZE_MAX-a-1)return 0;
 r->answer=malloc(a+b+1);if(!r->answer)return 0;
 memcpy(r->answer,prefix,a);memcpy(r->answer+a,r->ev[best].text,b+1);return 1;
}
lss_obs_status lss_obs_query(const lss_obs_engine *e,const char *source,const char *question,lss_obs_result **out){
 if(!out)return LSS_OBS_ARGUMENT;
 *out=NULL;if(!e||!source||!question)return LSS_OBS_ARGUMENT;
 if(vmar_lss_utf8_validate(source,strlen(source))||vmar_lss_utf8_validate(question,strlen(question)))return LSS_OBS_UTF8;
 const char *s=source,*q=question;
 while(*s&&spacebyte((unsigned char)*s))s++;
 while(*q&&spacebyte((unsigned char)*q))q++;
 if(!*s||!*q)return LSS_OBS_ARGUMENT;
 lss_obs_result *r=calloc(1,sizeof *r);if(!r)return LSS_OBS_MEMORY;
 r->source=slice(source,strlen(source));r->question=slice(question,strlen(question));
 if(!r->source||!r->question){lss_obs_result_free(r);return LSS_OBS_MEMORY;}
 if(lss_pln_analyze(e->pln,source,question,&r->pln)||lss_udtmt_create(source,r->pln,&r->udt))goto engine;
 r->metrics.tokens=r->pln->lexical->count;r->metrics.registered=r->pln->registered;
 r->metrics.relations=r->udt->relation_count;
 if(r->metrics.tokens<=256){
  if(lss_atx_create(source,"observatorio-query",r->udt,&r->atx)!=LSS_ATX_OK)goto engine;
  r->metrics.adtr_available=1;r->metrics.transformations=lss_atx_transform_count(r->atx);
 }
 if(lss_exp_analyze(e->exp,source,question,r->pln,r->atx,&r->exp))goto engine;
 r->metrics.candidates=lss_exp_candidate_count(r->exp);
 for(size_t i=0;i<r->metrics.candidates;i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);
  if(c->validation==LSS_EXP_VALIDATED)r->metrics.validated++;
  if(c->selected)r->metrics.selected++;
 }
 if(!evidence_build(r)||!make_answer(r)){lss_obs_result_free(r);return LSS_OBS_MEMORY;}
 *out=r;return LSS_OBS_OK;
engine:lss_obs_result_free(r);return LSS_OBS_ENGINE;
}
lss_obs_mode lss_obs_get_mode(const lss_obs_result *r){return r?r->mode:LSS_OBS_DIRECT;}
const char *lss_obs_answer(const lss_obs_result *r){return r?r->answer:NULL;}
const lss_obs_metrics *lss_obs_get_metrics(const lss_obs_result *r){return r?&r->metrics:NULL;}
size_t lss_obs_evidence_count(const lss_obs_result *r){return r?r->n:0;}
const lss_obs_evidence *lss_obs_evidence_at(const lss_obs_result *r,size_t i){return r&&i<r->n?&r->ev[i]:NULL;}
const lss_pln_analysis *lss_obs_pln(const lss_obs_result *r){return r?r->pln:NULL;}
const lss_udtmt_unit *lss_obs_udtmt(const lss_obs_result *r){return r?r->udt:NULL;}
const lss_exp_result *lss_obs_expansion(const lss_obs_result *r){return r?r->exp:NULL;}
const lss_obs_direct_relation *lss_obs_get_direct_relation(const lss_obs_result *r){return r&&r->mode==LSS_OBS_DIRECT?&r->direct:NULL;}
const lss_atx_unit *lss_obs_adtr(const lss_obs_result *r){return r?r->atx:NULL;}
static void json_string(FILE *f,const char *s){
 fputc('"',f);
 for(const unsigned char *p=(const unsigned char*)(s?s:"");*p;p++){
  if(*p=='"'||*p=='\\'){fputc('\\',f);fputc(*p,f);}
  else if(*p<32)fprintf(f,"\\u%04x",(unsigned)*p);
  else fputc(*p,f);
 }
 fputc('"',f);
}
static void html_string(FILE *f,const char *s){
 for(const unsigned char *p=(const unsigned char*)(s?s:"");*p;p++){
  switch(*p){case '&':fputs("&amp;",f);break;case '<':fputs("&lt;",f);break;
   case '>':fputs("&gt;",f);break;case '"':fputs("&quot;",f);break;
   case '\'':fputs("&#39;",f);break;default:fputc(*p,f);}
 }
}
static const char *valid_name(lss_exp_validation v){
 return v==LSS_EXP_VALIDATED?"validada_localmente":v==LSS_EXP_REVIEW?"requiere_revision":"rechazada";
}
static const char *mode_name(const lss_obs_result *r){return r->mode==LSS_OBS_SEMANTIC?"semantic":"direct";}
lss_obs_status lss_obs_write_json(const lss_obs_result *r,FILE *f){
 if(!r||!f)return LSS_OBS_ARGUMENT;
 fputs("{\"schema\":\"lss.observatorio.v1\",\"mode\":",f);json_string(f,mode_name(r));
 fputs(",\"question\":",f);json_string(f,r->question);
 fputs(",\"answer\":",f);json_string(f,r->answer);
 const lss_obs_metrics *m=&r->metrics;
 fprintf(f,",\"metrics\":{\"tokens\":%zu,\"registered\":%zu,\"relations\":%zu,\"transformations\":%zu,\"adtr_available\":%s,\"candidates\":%zu,\"validated\":%zu,\"selected\":%zu}",
  m->tokens,m->registered,m->relations,m->transformations,m->adtr_available?"true":"false",m->candidates,m->validated,m->selected);
 fputs(",\"pipeline\":{\"intent\":",f);json_string(f,r->pln->intent);
 fputs(",\"trajectory\":",f);json_string(f,r->udt->trajectory_reading);
 fputs(",\"regime\":",f);json_string(f,r->atx?lss_atx_get_metrics(r->atx)->dominant_regime:"");
 fputs("},\"evidence\":[",f);
 for(size_t i=0;i<r->n;i++){
  const lss_obs_evidence *e=&r->ev[i];if(i)fputc(',',f);
  fprintf(f,"{\"start\":%zu,\"end\":%zu,\"score\":%.6f,\"overlap\":%zu,\"bonus\":%zu,\"selected\":%s,\"text\":",
   e->start,e->end,e->score,e->overlap,e->bonus,e->selected?"true":"false");
  json_string(f,e->text);fputc('}',f);
 }
 fputs("],\"direct_relation\":",f);
 if(r->mode==LSS_OBS_DIRECT){
  const lss_obs_direct_relation *d=&r->direct;
  fputs("{\"origin\":",f);json_string(f,d->origin);fputs(",\"operator\":",f);json_string(f,d->operator_name);
  fputs(",\"destination\":",f);json_string(f,d->destination);fputs(",\"rule\":",f);json_string(f,d->rule);
  fprintf(f,",\"evidence_index\":%zu,\"positive_overlap\":%s}",d->evidence_index,d->supported_by_overlap?"true":"false");
 }else fputs("null",f);
 fputs(",\"candidates\":[",f);
 for(size_t i=0;i<m->candidates;i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);if(i)fputc(',',f);
  fputs("{\"origin\":",f);json_string(f,c->origin);fputs(",\"operator\":",f);json_string(f,c->operator_name);
  fputs(",\"destination\":",f);json_string(f,c->destination);
  fputs(",\"validation\":",f);json_string(f,valid_name(c->validation));
  fputs(",\"quality\":",f);json_string(f,c->quality);
  fputs(",\"type\":",f);json_string(f,c->type);
  fprintf(f,",\"start\":%zu,\"end\":%zu,\"weight\":%.3f,\"relevance\":%.3f,\"coupling\":%.3f,\"selected\":%d}",c->start,c->end,c->weight,c->relevance,c->coupling,c->selected);
 }
 fputs("]}\n",f);return ferror(f)?LSS_OBS_IO:LSS_OBS_OK;
}
lss_obs_status lss_obs_write_html(const lss_obs_result *r,FILE *f){
 if(!r||!f)return LSS_OBS_ARGUMENT;
 fputs("<!doctype html><html lang=\"es\"><meta charset=\"utf-8\"><title>vMAR.LSS Observatorio</title>"
 "<style>body{font:16px system-ui;max-width:1050px;margin:2rem auto;padding:0 1rem;color:#193047}"
 "table{border-collapse:collapse;width:100%}td,th{border:1px solid #ccd6df;padding:.5rem;text-align:left}"
 ".selected{background:#d9f3e8}section{margin:1.5rem 0}small{color:#526779}</style><body>"
 "<h1>Observatorio semántico vMAR.LSS</h1><h2>Consulta</h2><p>",f);
 html_string(f,r->question);fputs("</p><h2>Respuesta trazable</h2><p>",f);html_string(f,r->answer);
 fputs("</p><small>Modo ",f);html_string(f,mode_name(r));fputs("</small><section><h2>Indicadores</h2>",f);
 const lss_obs_metrics *m=&r->metrics;
 fprintf(f,"<p>Tokens %zu · Registrados %zu · Relaciones UDTMT %zu · Transformaciones ADTR %zu · Candidatos %zu · Validados %zu</p>",
  m->tokens,m->registered,m->relations,m->transformations,m->candidates,m->validated);
 if(!m->adtr_available)fputs("<p>ADTR omitido por límite de 256 tokens.</p>",f);
 fputs("<details><summary>Trayectoria de motores</summary><p>Intención PLN: ",f);html_string(f,r->pln->intent);
 fputs("</p><p>",f);html_string(f,r->udt->trajectory_reading);
 if(r->atx){fputs("</p><p>Régimen ADTR: ",f);html_string(f,lss_atx_get_metrics(r->atx)->dominant_regime);}
 fputs("</p></details>",f);
 fputs("</section><section><h2>Evidencia textual</h2><table><tr><th>Intervalo UTF-8</th><th>Puntaje</th><th>Texto</th></tr>",f);
 for(size_t i=0;i<r->n;i++){
  const lss_obs_evidence *e=&r->ev[i];fprintf(f,"<tr%s><td>%zu–%zu</td><td>%.3f</td><td>",e->selected?" class=\"selected\"":"",e->start,e->end,e->score);
  html_string(f,e->text);fputs("</td></tr>",f);
 }
 fputs("</table></section><section><h2>Red de relaciones candidatas</h2>"
 "<table><tr><th>Origen</th><th>Operador</th><th>Destino</th><th>Validación</th><th>Selección</th></tr>",f);
 for(size_t i=0;i<lss_exp_candidate_count(r->exp);i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);
  fprintf(f,"<tr%s><td>",c->selected?" class=\"selected\"":"");html_string(f,c->origin);
  fputs("</td><td>",f);html_string(f,c->operator_name);fputs("</td><td>",f);html_string(f,c->destination);
  fputs("</td><td>",f);html_string(f,valid_name(c->validation));fprintf(f,"</td><td>%d</td></tr>",c->selected);
 }
 fputs("</table></section><section><h2>Red de relaciones</h2>",f);
 for(size_t i=0;i<lss_exp_candidate_count(r->exp);i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);
  fputs("<p style=\"border-left:3px solid #7397aa;padding:.5rem\"",f);
  fputs("><strong>",f);html_string(f,c->origin);fputs("</strong> → <em>",f);
  html_string(f,c->operator_name);fputs("</em> → <strong>",f);html_string(f,c->destination);
  fputs("</strong> <small>",f);html_string(f,valid_name(c->validation));fputs("</small></p>",f);
 }
 fputs("</section>",f);
 if(r->mode==LSS_OBS_DIRECT){
  fputs("<section><h2>Hipótesis de respaldo</h2><p>",f);html_string(f,r->direct.origin);
  fputs(" → ",f);html_string(f,r->direct.operator_name);fputs(" → ",f);html_string(f,r->direct.destination);
  fputs("</p><small>Plantilla heurística. Verifique la oración y la pertinencia.</small></section>",f);
 }
 fputs("<small>Las relaciones son propuestas exploratorias y requieren revisión científica.</small></body></html>\n",f);
 return ferror(f)?LSS_OBS_IO:LSS_OBS_OK;
}
static void dot_string(FILE *f,const char *s){
 fputc('"',f);
 for(const unsigned char *p=(const unsigned char*)(s?s:"");*p;p++){
  if(*p=='"'||*p=='\\')fputc('\\',f);
  if(*p=='\n'||*p=='\r')fputs("\\n",f);
  else if(*p>=32)fputc(*p,f);
 }
 fputc('"',f);
}
lss_obs_status lss_obs_write_dot(const lss_obs_result *r,FILE *f){
 if(!r||!f)return LSS_OBS_ARGUMENT;
 fputs("digraph LSS {\n  rankdir=LR;\n",f);
 for(size_t i=0;i<lss_exp_candidate_count(r->exp);i++){
  const lss_exp_candidate *c=lss_exp_candidate_at(r->exp,i);
  fputs("  ",f);dot_string(f,c->origin);fputs(" -> ",f);dot_string(f,c->destination);
  fputs(" [label=",f);dot_string(f,c->operator_name);
  fprintf(f,", style=%s];\n",c->validation==LSS_EXP_VALIDATED?"solid":"dashed");
 }
 if(r->mode==LSS_OBS_DIRECT){
  fputs("  ",f);dot_string(f,r->direct.origin);fputs(" -> ",f);dot_string(f,r->direct.destination);
  fputs(" [label=",f);dot_string(f,r->direct.operator_name);fputs(", style=dashed];\n",f);
 }
 fputs("}\n",f);return ferror(f)?LSS_OBS_IO:LSS_OBS_OK;
}
