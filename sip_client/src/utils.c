#include "utils.h"

#include <ctype.h>
#include <pj/types.h>
#include <string.h>

int
verify_number_format(char* ns)
{
    int i = 0, dot_count = 0;
    int len = strlen(ns);
    for (i = 0; i < len; ++i) {
        if ((*(ns + i)) == '.') {
            dot_count++;
            if (dot_count == 1)
                continue;
            else
                return PJ_FALSE;
        } else if ((*(ns + i)) == 'K' || (*(ns + i)) == 'k') {
            break;
        } else if ((*(ns + i)) == 'M' || (*(ns + i)) == 'm') {
            break;
        } else if (!isdigit(*(ns + i)))
            return PJ_FALSE;
    }
    return PJ_TRUE;
}