// PS4: en la consola pthread_mutexattr_t es un puntero (8 bytes), pero los encabezados del SDK le reservan 4.
// Pasarle el objeto tal cual pisa la memoria de al lado y el programa se cae al arrancar. Aca los 4 bytes guardan
// solo el tipo de candado, y el atributo de la consola se arma recien al crear el mutex. Autor: MXV9
#include <errno.h>
#include <pthread.h>
extern int __real_pthread_mutexattr_init(void **); extern int __real_pthread_mutexattr_settype(void **, int); extern int __real_pthread_mutexattr_destroy(void **);
extern int __real_pthread_mutex_init(pthread_mutex_t *, void **);
int __wrap_pthread_mutexattr_init(int *a) { *a = PTHREAD_MUTEX_DEFAULT; return 0; }
int __wrap_pthread_mutexattr_destroy(int *a) { (void)a; return 0; }
int __wrap_pthread_mutexattr_settype(int *a, int t) { if (t < 1 || t > 4) return EINVAL; *a = t; return 0; }
int __wrap_pthread_mutex_init(pthread_mutex_t *m, const int *a) {
    if (!a || *a == PTHREAD_MUTEX_DEFAULT) return __real_pthread_mutex_init(m, 0);
    void *real[2] = { 0, 0 }; int r = __real_pthread_mutexattr_init(real); if (r) return r;
    r = __real_pthread_mutexattr_settype(real, *a); if (!r) r = __real_pthread_mutex_init(m, real);
    __real_pthread_mutexattr_destroy(real); return r;
}
