#include "util.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>



void util_today(char *buf, size_t n)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, n, "%Y-%m-%d", tm);
}

int util_parse_double(const char *s, double *out)
{
    char tmp[64];
    char *end;
    if (!s) return 0;
    snprintf(tmp, sizeof tmp, "%s", s);
    for (char *p = tmp; *p; p++)
        if (*p == ',') *p = '.';
    *out = strtod(tmp, &end);
    if (end == tmp) return 0;
    while (*end && isspace((unsigned char)*end)) end++;
    return *end == '\0';
}

int util_date_valid(const char *date)
{
    char months[3];
    char days[3];
    strncpy(months,date+5,2);
    strncpy(days,date+8,2);
    months[2]='\0';
    days[2]='\0';
    printf("%s\n", months);
    printf("%s\n", days);
    if (strlen(date)!=10 || atoi(months)==0 || atoi(months)>12 || atoi(days)<=0 || atoi(days)>31) return 0;
    else{  
        switch(atoi(months)){
            case 1:
                if(atoi(days)>31) return 0;
            break;

            case 2:
                if(atoi(days)>29) return 0; //no distinction between sana kabisa or not
            break;

            case 3:
                if(atoi(days)>31) return 0; 
            break;

            case 4:
                if(atoi(days)>30) return 0;
            break;

            case 5:
                if(atoi(days)>31) return 0;
            break;

            case 6:
                if(atoi(days)>30) return 0;
            break;

            case 7:
                if(atoi(days)>31) return 0;
            break;

            case 8:
                if(atoi(days)>31) return 0;
            break;

            case 9:
                if(atoi(days)>30) return 0;
            break;

            case 10:
                if(atoi(days)>31) return 0;
            break;

            case 11:
                if(atoi(days)>30) return 0;
            break;
            
            case 12:
                if(atoi(days)>31) return 0;
            break;
            
            default:
                return 0;
        }
    }
    return 1;


}

int util_check_contact(char *contact){
    if(strlen(contact)!=8) return ERR_CONTACT;
    else{
        fprintf(stderr, "DEBUG contact='%s' len=%zu\n", contact ? contact : "(null)", contact ? strlen(contact) : 0);
        for(char *c = contact; *c != '\0'; c++){
            if(!isdigit(*c)) return ERR_CONTACT;
        }
        return OK;
    }
}

