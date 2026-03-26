#ifdef WIN32

#ifndef SERVICE_H_
#define SERVICE_H_

#if defined(WIN32)
void service_install(void);
void service_uninstall(void);
void service_run(void);
#endif

#endif 

#endif