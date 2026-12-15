#ifndef JGR_CPP_RUNTIME_H
#define JGR_CPP_RUNTIME_H

/* a C++ destructor. it destroys object, and frees it too when release is
 * above 0. destroy_partial_array passes -1 for an array element */
typedef void (*Destructor)(void *object, int release);

typedef struct {
    char *base;
    unsigned stride;
    unsigned count;
    Destructor destroy;
    unsigned built;
} PartialArray;

typedef struct GlobalObject GlobalObject;
struct GlobalObject {
    GlobalObject *next;
    Destructor destroy;
    void *object;
};

/* the records __register_global_object has linked, newest first, or null.
 * nothing walks the chain, so no destructor in it runs */
extern GlobalObject *__global_destructor_chain;

/* destroy_partial_array links under its C++ symbol, the destructor of class
 * __partial_array_destructor */
#define destroy_partial_array __dt__26__partial_array_destructorFv

/* link record, holding object and destroy, at the head of
 * __global_destructor_chain, and return object. record must not be in the
 * chain already, and nothing unlinks it */
void *__register_global_object(void *object, Destructor destroy,
                               GlobalObject *record);
/* the destructor of the PartialArray an array's construction keeps. if fewer
 * than count elements were built and destroy isn't null, it destroys the built
 * ones, last first. release above 0 then frees array. it returns array, which
 * may be null */
void *destroy_partial_array(PartialArray *array, short release);
/* operator delete(void *), by its C++ symbol */
void __dl__FPv(void *ptr);

#endif
