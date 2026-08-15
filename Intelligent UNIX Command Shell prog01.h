#ifndef PROG01_H
#define PROG01_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#define MAX_LINE 129
#define MAX_ARGS 50
#define MAX_HISTORY 10

void execute_command(char **args, int count);
void execute_pipeline(char ***commands, int ncommands);
void show_history(void);
void add_history(char *line);

#endif
         