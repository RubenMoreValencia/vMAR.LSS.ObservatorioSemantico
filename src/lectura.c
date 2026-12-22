#include "vmar_lss_observatorio/observatorio.h"
#include "vmar_lss/lss.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
void lss_obs_text_free(char *s){free(s);}
lss_obs_status lss_obs_read_txt(const char *path,char **out,int *latin){
 if(!out)return LSS_OBS_ARGUMENT;
 *out=NULL;if(latin)*latin=0;if(!path||!*path)return LSS_OBS_ARGUMENT;
 FILE *f=fopen(path,"rb");if(!f)return LSS_OBS_IO;
 size_t n=0,cap=4096;char *s=malloc(cap);
 if(!s){fclose(f);return LSS_OBS_MEMORY;}
 for(;;){
  if(n==cap){if(cap>SIZE_MAX/2){free(s);fclose(f);return LSS_OBS_MEMORY;}
   cap*=2;char *p=realloc(s,cap);if(!p){free(s);fclose(f);return LSS_OBS_MEMORY;}s=p;}
  size_t got=fread(s+n,1,cap-n,f);n+=got;
  if(!got){if(ferror(f)){free(s);fclose(f);return LSS_OBS_IO;}break;}
 }
 if(fclose(f)){free(s);return LSS_OBS_IO;}
 if(!n||memchr(s,0,n)){free(s);return LSS_OBS_ARGUMENT;}
 size_t skip=n>=3&&(unsigned char)s[0]==0xef&&(unsigned char)s[1]==0xbb&&(unsigned char)s[2]==0xbf?3:0;
 if(skip)memmove(s,s+skip,n-skip);
 n-=skip;
 if(!n){free(s);return LSS_OBS_ARGUMENT;}
 if(vmar_lss_utf8_validate(s,n)==VMAR_LSS_OK){
  if(n==SIZE_MAX){free(s);return LSS_OBS_MEMORY;}
  char *p=realloc(s,n+1);if(!p){free(s);return LSS_OBS_MEMORY;}p[n]=0;*out=p;return LSS_OBS_OK;
 }
 if(skip){free(s);return LSS_OBS_UTF8;}
 if(n>(SIZE_MAX-1)/2){free(s);return LSS_OBS_MEMORY;}
 char *p=malloc(2*n+1);if(!p){free(s);return LSS_OBS_MEMORY;}
 size_t k=0;for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)s[i];if(c<128)p[k++]=(char)c;
  else {p[k++]=(char)(0xc0|(c>>6));p[k++]=(char)(0x80|(c&63));}
 }
 p[k]=0;free(s);*out=p;if(latin)*latin=1;return LSS_OBS_OK;
}
