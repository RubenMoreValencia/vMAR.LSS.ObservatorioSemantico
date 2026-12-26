#include "h26.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
struct h26_result {
 lss_h20_result *docs[1024]; char *categories[64], *sources[64]; size_t nd,nc,nh;
 h26_hit hits[4096]; const char *intent; h26_state overall;
};
static char *dupstr(const char *s){size_t n=strlen(s)+1;char *p=malloc(n);if(p)memcpy(p,s,n);return p;}
static int word(unsigned char c){return c>=128||isalnum(c);}
static unsigned char lower(unsigned char c){return c<128?(unsigned char)tolower(c):c;}
static int equalword(const char *a,size_t n,const char *b,size_t m){
 if(n!=m)return 0;
 for(size_t i=0;i<n;i++)if(lower((unsigned char)a[i])!=lower((unsigned char)b[i]))return 0;
 return 1;
}
static int stop(const char *p,size_t n){
 const char *w[]={"la","el","los","las","de","del","en","que","cual","the","a","an","of","in","what","is","does","and","y","how","como","why","por"};
 for(size_t i=0;i<sizeof(w)/sizeof(*w);i++)if(equalword(p,n,w[i],strlen(w[i])))return 1;
 return 0;
}
/* Count distinct query tokens appearing in the evidence span. */
static size_t overlap(const char *q,const char *s,size_t n){
 const char *seen[64];size_t lens[64],ns=0,hits=0;
 for(size_t i=0;q[i]&&ns<64;){
  while(q[i]&&!word((unsigned char)q[i]))i++;
  size_t a=i;while(q[i]&&word((unsigned char)q[i]))i++;
  size_t len=i-a;if(!len||stop(q+a,len))continue;
  int dup=0;for(size_t k=0;k<ns;k++)if(equalword(q+a,len,seen[k],lens[k]))dup=1;
  if(dup)continue;
  seen[ns]=q+a;lens[ns++]=len;
  for(size_t j=0;j<n;){
   while(j<n&&!word((unsigned char)s[j]))j++;
   size_t b=j;while(j<n&&word((unsigned char)s[j]))j++;
   if(equalword(q+a,len,s+b,j-b)){hits++;break;}
  }
 }
 return hits;
}
static const char *intent(const char *q){
 const char *names[]={"causa","por que","why","compare","compara","evidence","evidencia","define","definicion","how","como","que","qué","cual","which","what"};
 const char *labels[]={"causa","causa","causa","comparacion","comparacion","evidencia","evidencia","definicion","definicion","procedimiento","procedimiento","informacion","informacion","informacion","informacion","informacion"};
 for(size_t i=0;i<sizeof(names)/sizeof(*names);i++){
  size_t n=strlen(names[i]);
  for(size_t j=0;q[j];j++)if((j==0||!word((unsigned char)q[j-1]))&&strlen(q+j)>=n&&
    equalword(q+j,n,names[i],n)&&(!q[j+n]||!word((unsigned char)q[j+n])))return labels[i];
 }
 return "desconocida";
}
const char *h26_state_name(h26_state s){
 switch(s){case H26_SUPPORTED:return "sustentada";case H26_PARTIAL:return "parcial";
 case H26_NO_EVIDENCE:return "sin_evidencia";case H26_CONFLICT:return "contradictoria";
 default:return "desconocida";}
}
void h26_free(h26_result *r){
 if(!r)return;
 for(size_t i=0;i<r->nd;i++)lss_h20_free(r->docs[i]);
 for(size_t i=0;i<r->nc;i++){free(r->categories[i]);free(r->sources[i]);}
 free(r);
}
static int same(const char *a,const char *b){return a&&b&&!strcmp(a,b);}
/* Bound each native analysis to a UTF-8 slice. Prefer a sentence boundary,
   then whitespace, then a code-point boundary. Offsets remain in the source. */
static size_t chunk_end(const char *s,size_t start,size_t len){
 const size_t limit=768;
 if(len-start<=limit)return len;
 size_t cap=start+limit, sentence=0, space=0;
 while(cap>start&&((unsigned char)s[cap]&0xc0)==0x80)cap--;
 for(size_t i=start;i<cap;i++){
  unsigned char c=(unsigned char)s[i];
  if(isspace(c))space=i+1;
  if((c=='.'||c=='!'||c=='?'||c==';'||c=='\n') &&
     (i+1==len||isspace((unsigned char)s[i+1])))sentence=i+1;
 }
 if(sentence>start+limit/2)return sentence;
 if(space>start+limit/2)return space;
 return cap;
}
int h26_query(const lss_es_bundle *es,const h26_document *docs,size_t n,const char *lang,
 const char *q,h26_filter f,h26_result **out){
 if(!out)return 1;
 *out=NULL;
 if(!es||!docs||!n||n>64||!lang||(!same(lang,"es")&&!same(lang,"en"))||!q||!*q||f.state < -1||f.state>H26_UNKNOWN)return 1;
 h26_result *r=calloc(1,sizeof(*r));if(!r)return 2;
 r->intent=intent(q);r->overall=H26_NO_EVIDENCE;
 for(size_t i=0;i<n;i++){
  const h26_document *d=&docs[i];
  if(!d->id||!*d->id||!d->language||!d->category||!d->text||!*d->text)goto fail;
  for(size_t j=0;j<i;j++)if(same(docs[j].id,d->id))goto fail;
  if(!same(d->language,lang)||(f.category&&*f.category&&!same(f.category,d->category)))continue;
  size_t k=r->nc++;
  r->categories[k]=dupstr(d->category);r->sources[k]=dupstr(d->text);
  if(!r->categories[k]||!r->sources[k])goto fail;
  const char *original=r->sources[k];size_t len=strlen(original);
  for(size_t off=0;off<len;){
   size_t end=chunk_end(original,off,len);
   if(end<=off||r->nd==1024)goto fail;
   size_t bytes=end-off;
   char *chunk=malloc(bytes+1);if(!chunk)goto fail;
   memcpy(chunk,original+off,bytes);chunk[bytes]=0;
   size_t t=r->nd++;
   int rc=lss_h20_analyze(es,d->id,lang,chunk,q,&r->docs[t]);free(chunk);
   if(rc)goto fail;
   const vmar_lss_document *doc=lss_h20_document(r->docs[t]);
   const char *text=vmar_lss_document_text(doc);
   size_t before=r->nh;
   for(size_t j=0;j<lss_h20_signature_count(r->docs[t]);j++){
    lss_mlng_signature s;if(lss_h20_signature_at(r->docs[t],j,&s))goto fail;
    if(!s.resolved||(f.relation&&*f.relation&&!same(f.relation,s.relation)))continue;
    size_t a=s.evidence.start,b=s.evidence.end;
    if(b<=a||b>bytes)goto fail;
    size_t score=overlap(q,text+a,b-a);if(!score)continue;
    if(r->nh==4096)goto fail;
    h26_hit *h=&r->hits[r->nh++];
    *h=(h26_hit){vmar_lss_document_id(doc),vmar_lss_document_language(doc),r->categories[k],s.subject,s.relation,
     s.object,s.polarity,s.modality,s.producer,original,off+a,off+b,score,
     score>=2&&same(s.modality,"asserted")?H26_SUPPORTED:H26_PARTIAL};
   }
   const lss_obs_result *obs=lss_h20_observatorio(r->docs[t]);
   if(r->nh==before&&obs&&(!f.relation||!*f.relation)){
    for(size_t j=0;j<lss_obs_evidence_count(obs);j++){
     const lss_obs_evidence *e=lss_obs_evidence_at(obs,j);
     if(!e||!e->selected||e->end<=e->start||e->end>bytes)continue;
     size_t score=overlap(q,text+e->start,e->end-e->start);if(!score)continue;
     if(r->nh==4096)goto fail;
     r->hits[r->nh++]=(h26_hit){vmar_lss_document_id(doc),vmar_lss_document_language(doc),
      r->categories[k],"","","","unknown","unknown","lss.observatorio.evidence",
      original,off+e->start,off+e->end,score,H26_PARTIAL};
    }
   }
   /* English H20 has no native Observatorio result. Recover literal
      sentences as partial evidence only, without assigning a relation or
      resolving pronouns. A relation filter requires a resolved signature. */
   if(!obs&&r->nh==before&&same(lang,"en")&&(!f.relation||!*f.relation)){
    size_t a=0;
    while(a<bytes){
     while(a<bytes&&isspace((unsigned char)text[a]))a++;
     size_t b=a;
     while(b<bytes&&text[b]!='.'&&text[b]!='!'&&text[b]!='?'&&text[b]!='\n')b++;
     if(b<bytes)b++;
     if(b>a){
      size_t score=overlap(q,text+a,b-a);
      if(score>=2){
       if(r->nh==4096)goto fail;
       r->hits[r->nh++]=(h26_hit){vmar_lss_document_id(doc),vmar_lss_document_language(doc),
        r->categories[k],"","","","unknown","unknown","lss.text.lexical",
        original,off+a,off+b,score,H26_PARTIAL};
      }
     }
     a=b;
    }
   }
   off=end;
  }
 }
 /* Exact opposite asserted signatures in the same language. */
 for(size_t i=0;i<r->nh;i++)for(size_t j=i+1;j<r->nh;j++){
  h26_hit *a=&r->hits[i],*b=&r->hits[j];
  if(a->subject&&*a->subject&&a->relation&&*a->relation&&a->object&&*a->object&&
   same(a->subject,b->subject)&&same(a->relation,b->relation)&&same(a->object,b->object)&&
   same(a->modality,"asserted")&&same(b->modality,"asserted")&&
   ((same(a->polarity,"positive")&&same(b->polarity,"negative"))||
    (same(b->polarity,"positive")&&same(a->polarity,"negative"))))a->state=b->state=H26_CONFLICT;
 }
 size_t w=0;for(size_t i=0;i<r->nh;i++)if(f.state==-1||r->hits[i].state==(h26_state)f.state)r->hits[w++]=r->hits[i];
 r->nh=w;
 if(!w&&same(r->intent,"desconocida"))r->overall=H26_UNKNOWN;
 for(size_t i=0;i<w;i++){
  h26_state s=r->hits[i].state;
  if(s==H26_CONFLICT)r->overall=s;
  else if(r->overall!=H26_CONFLICT&&(s==H26_SUPPORTED||r->overall!=H26_SUPPORTED))r->overall=s;
 }
 *out=r;return 0;
fail:h26_free(r);return 2;
}
size_t h26_count(const h26_result *r){return r?r->nh:0;}
const h26_hit *h26_at(const h26_result *r,size_t i){return r&&i<r->nh?&r->hits[i]:NULL;}
const char *h26_intent(const h26_result *r){return r?r->intent:"desconocida";}
h26_state h26_overall(const h26_result *r){return r?r->overall:H26_UNKNOWN;}
static void escaped(FILE *f,const char *s,size_t n,int fmt){
 fputc('"',f);
 for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)s[i];
  if(fmt==0){if(c=='"')fputc('"',f);fputc(c,f);}
  else if(fmt==1){
   if(c=='"'||c=='\\'){fputc('\\',f);fputc(c,f);}
   else if(c<32)fprintf(f,"\\u%04x",(unsigned)c);else fputc(c,f);
  }else{
   if(c=='&')fputs("&amp;",f);else if(c=='<')fputs("&lt;",f);
   else if(c=='>')fputs("&gt;",f);else if(c=='"')fputs("&quot;",f);
   else if(c=='\'')fputs("&#39;",f);else fputc(c,f);
  }
 }
 fputc('"',f);
}
int h26_export(const h26_result *r,FILE *f,int fmt){
 if(!r||!f||fmt<0||fmt>2)return 1;
 const char *keys[]={"documento","idioma","categoria","sujeto","relacion","objeto",
                     "polaridad","modalidad","productor","estado","evidencia"};
 if(fmt==0)fputs("documento,idioma,categoria,sujeto,relacion,objeto,polaridad,modalidad,productor,estado,evidencia,inicio,fin,solapamiento\n",f);
 if(fmt==1){fputs("{\"schema\":\"lss.h26.v1\",\"intencion\":",f);escaped(f,r->intent,strlen(r->intent),1);
  fputs(",\"estado\":",f);const char *s=h26_state_name(r->overall);escaped(f,s,strlen(s),1);fputs(",\"evidencias\":[",f);}
 if(fmt==2)fputs("<!doctype html><html lang=\"es\"><meta charset=\"utf-8\"><title>Observatorio H26</title><body><h1>Observatorio H26</h1><table><thead><tr>",f);
 if(fmt==2){for(size_t k=0;k<11;k++)fprintf(f,"<th>%s</th>",keys[k]);fputs("<th>Inicio</th><th>Fin</th><th>Solapamiento</th></tr></thead><tbody>",f);}
 for(size_t i=0;i<r->nh;i++){
  const h26_hit *h=&r->hits[i];
  const char *v[]={h->document,h->language,h->category,h->subject,h->relation,h->object,
                   h->polarity,h->modality,h->producer,h26_state_name(h->state),h->source+h->start};
  if(fmt==1){if(i)fputc(',',f);fputc('{',f);}if(fmt==2)fputs("<tr>",f);
  for(size_t k=0;k<11;k++){
   const char *s=v[k]?v[k]:"";size_t n=k==10?h->end-h->start:strlen(s);
   if(fmt==0){if(k)fputc(',',f);escaped(f,s,n,0);}
   if(fmt==1){if(k)fputc(',',f);fprintf(f,"\"%s\":",keys[k]);escaped(f,s,n,1);}
   if(fmt==2){fputs("<td>",f);/* HTML text is quoted for consistent escaping. */
    escaped(f,s,n,2);fputs("</td>",f);}
  }
  if(fmt==0)fprintf(f,",%zu,%zu,%zu\n",h->start,h->end,h->overlap);
  if(fmt==1)fprintf(f,",\"inicio\":%zu,\"fin\":%zu,\"solapamiento\":%zu}",h->start,h->end,h->overlap);
  if(fmt==2)fprintf(f,"<td>%zu</td><td>%zu</td><td>%zu</td></tr>",h->start,h->end,h->overlap);
 }
 if(fmt==1)fputs("]}\n",f);
 if(fmt==2)fputs("</tbody></table></body></html>\n",f);
 return ferror(f)?1:0;
}
