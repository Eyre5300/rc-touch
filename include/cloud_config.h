#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

struct CloudSettings {
  uint32_t chip=0;
  uint8_t enabled=0;
  char product[65]{},device[65]{},token[769]{};
};
inline bool cloudIdentifier(const char* s,size_t cap=65){
  const char* end=static_cast<const char*>(memchr(s,0,cap));if(!end || end==s)return false;
  for(;s<end;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||strchr("_.:-",*s)))return false;
  return true;
}
inline int cloudHex(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
inline bool cloudDecode(const char* first,const char* last,char* out,size_t cap){
  size_t n=0;while(first<last){unsigned char c=*first++;if(c=='%'){if(last-first<2)return false;int a=cloudHex(*first++),b=cloudHex(*first++);if(a<0||b<0)return false;c=(a<<4)|b;}else if(c=='+')c=' ';
    if(!c || c<32 || c==127 || n+1>=cap)return false;
    out[n++]=c;
  }out[n]=0;return true;
}
// Accept only a token scoped to this exact device, never a product-wide token.
inline bool cloudTokenValid(const CloudSettings& c,uint64_t* expires=nullptr){
  if(!cloudIdentifier(c.product)||!cloudIdentifier(c.device)||!memchr(c.token,0,sizeof(c.token))||!c.token[0])return false;
  unsigned seen=0;uint64_t expiry=0;const char* p=c.token;
  while(*p){const char* end=strchr(p,'&');if(!end)end=p+strlen(p);const char* equal=static_cast<const char*>(memchr(p,'=',end-p));if(!equal)return false;
    char key[16],value[200];if(!cloudDecode(p,equal,key,sizeof(key))||!cloudDecode(equal+1,end,value,sizeof(value)))return false;
    unsigned flag=0;
    if(!strcmp(key,"version")){flag=1;if(strcmp(value,"2018-10-31"))return false;}
    else if(!strcmp(key,"res")){flag=2;char expected[160];snprintf(expected,sizeof(expected),"products/%s/devices/%s",c.product,c.device);if(strcmp(value,expected))return false;}
    else if(!strcmp(key,"et")){flag=4;if(!value[0])return false;for(char* q=value;*q;q++){if(*q<'0'||*q>'9'||expiry>999999999ULL)return false;expiry=expiry*10+(*q-'0');}if(expiry<1735689600ULL)return false;}
    else if(!strcmp(key,"method")){flag=8;if(strcmp(value,"md5")&&strcmp(value,"sha1")&&strcmp(value,"sha256"))return false;}
    else if(!strcmp(key,"sign")){flag=16;if(!value[0])return false;}
    else return false;
    if(seen&flag)return false;
    seen|=flag;p=*end?end+1:end;if(*end && !*p)return false;
  }
  if(expires)*expires=expiry;
  return seen==31;
}
inline bool cloudSettingsValid(const CloudSettings& c){
  if(!c.chip || c.enabled>1)return false;
  if(!c.product[0]&&!c.device[0]&&!c.token[0])return !c.enabled;
  return cloudTokenValid(c);
}
