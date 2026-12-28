#include <sofab/ostream.h>

int main(void)
{
    uint8_t buf[16];
    sofab_ostream_t os;

    sofab_ostream_init(&os, buf, sizeof(buf), 0, NULL, NULL);
    sofab_ostream_write_unsigned(&os, 1, 42);
    return sofab_ostream_bytes_used(&os) == 2 ? 0 : 1;
}
