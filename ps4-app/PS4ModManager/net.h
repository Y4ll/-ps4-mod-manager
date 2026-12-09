#ifndef NET_H
#define NET_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int  net_init(void);                                   /* 1 = ok */
int  dl_begin(const char *url, const char *dst);       /* 1 = ok */
int  dl_step(void);                                    /* 1 = en curso, 0 = terminado, -1 = error */
void dl_abort(void);
uint64_t dl_done(void);
uint64_t dl_total(void);
int  dl_http_status(void);
#ifdef __cplusplus
}
#endif
#endif
