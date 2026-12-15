void free(void *ptr);

/* operator delete(void *), by its mangled name */
void __dl__FPv(void *ptr)
{
    if (ptr) {
        free(ptr);
        ptr = 0;
    }
}
