/**
 * Project : IFJ26 language compiler
 *
 * @brief Error codes of the compiler
 * @author Sava Rakic (xrakic00)
 */

#ifndef ERROR_H
#define ERROR_H

#define OK 0
#define LEX_ERROR 1
#define SYN_ERROR 2
#define SEM_ERROR_UNDEF 3
#define SEM_ERROR_REDEF 4
#define SEM_ERROR_ARGS 5
#define SEM_ERROR_TYPE 6
#define SEM_ERROR_IMMUTABLE 7
#define SEM_ERROR_OTHER 10
#define RUNTIME_ERROR 40
#define INT_ERROR 99

#endif
