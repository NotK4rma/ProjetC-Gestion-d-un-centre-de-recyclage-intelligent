#ifndef COMMON_H
#define COMMON_H

#define NAME_LEN 64
#define DATE_LEN 11 


typedef enum {
    OK            =  0,
    ERR_INVALID   = -1,   /* donnee invalide ou doublon        */
    ERR_NOT_FOUND = -2,   /* element introuvable / file vide   */
    ERR_STATE     = -3,   /* operation impossible dans cet etat */
    ERR_MEMORY    = -4,
    ERR_SAVE      = -5,
    ERR_DATE      = -6, 
    ERR_CONTACT   = -7 
} Status;

#endif
