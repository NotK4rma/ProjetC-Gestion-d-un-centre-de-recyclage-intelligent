#ifndef UTIL_H
#define UTIL_H
#include <stddef.h>

void util_today(char *buf, size_t n);                 // "AAAA-MM-JJ"            
int  util_parse_double(const char *s, double *out);   // 1 si ok, 0 sinon       
int util_date_valid(const char *d);  // checks if date is format is correct (months from 1-12, days 30-31 or 29 days for february)
int util_check_contact(char *contact); // checks contact is valid or not (8 digits)
#endif
