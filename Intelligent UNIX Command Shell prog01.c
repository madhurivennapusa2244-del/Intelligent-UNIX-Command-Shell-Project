#include "prog01.h"

char history[MAX_HISTORY][MAX_LINE];
int history_number[MAX_HISTORY];

int history_count = 0;
int sequence = 1;


/* Add command to history */
void add_history(char *line)
{
    int i;

    if(strlen(line) == 0)
        return;

    if(history_count < MAX_HISTORY)
    {
        strcpy(history[history_count], line);
        history_number[history_count] = sequence;
        history_count++;
    }
    else
    {
        for(i = 0; i < MAX_HISTORY - 1; i++)
        {
            strcpy(history[i], history[i + 1]);
            history_number[i] = history_number[i + 1];
        }

        strcpy(history[MAX_HISTORY - 1], line);
        history_number[MAX_HISTORY - 1] = sequence;
    }
}


/* Display history */
void show_history(void)
{
    int i;

    for(i = 0; i < history_count; i++)
    {
        printf("%d %s\n",
               history_number[i],
               history[i]);
    }
}


/* Execute a single command */
void execute_command(char **args, int count)
{
    int i;
    int input_file = -1;
    int output_file = -1;
    pid_t pid;


    if(count == 0)
        return;


    /* Hist */
    if(strcmp(args[0], "Hist") == 0)
    {
        show_history();
        return;
    }


    /* curPid */
    if(strcmp(args[0], "curPid") == 0)
    {
        printf("%d\n", getpid());
        return;
    }


    /* pPid */
    if(strcmp(args[0], "pPid") == 0)
    {
        printf("%d\n", getppid());
        return;
    }


    /* cd */
    if(strcmp(args[0], "cd") == 0)
    {
        if(count < 2)
        {
            printf("cd: directory required\n");
            return;
        }

        if(chdir(args[1]) < 0)
            perror("cd");

        return;
    }


    /* quit */
    if(strcmp(args[0], "quit") == 0)
    {
        exit(0);
    }


    /*
     * Check input/output redirection
     */
    for(i = 0; i < count; i++)
    {
        /* Input redirection */
        if(strcmp(args[i], "<") == 0)
        {
            if(i + 1 >= count)
            {
                printf("Input file missing\n");
                return;
            }

            input_file = open(args[i + 1], O_RDONLY);

            if(input_file < 0)
            {
                perror("open");
                return;
            }

            args[i] = NULL;

            break;
        }


        /* Output redirection */
        if(strcmp(args[i], ">") == 0)
        {
            if(i + 1 >= count)
            {
                printf("Output file missing\n");
                return;
            }

            output_file = open(args[i + 1],
                               O_WRONLY | O_CREAT | O_TRUNC,
                               0644);

            if(output_file < 0)
            {
                perror("open");
                return;
            }

            args[i] = NULL;

            break;
        }
    }


    /* Create child */
    pid = fork();


    if(pid < 0)
    {
        perror("fork");
        return;
    }


    if(pid == 0)
    {
        /* Child process */


        /* Input redirection */
        if(input_file != -1)
        {
            dup2(input_file, STDIN_FILENO);
            close(input_file);
        }


        /* Output redirection */
        if(output_file != -1)
        {
            dup2(output_file, STDOUT_FILENO);
            close(output_file);
        }


        /* Execute command */
        execvp(args[0], args);


        /* If execvp fails */
        perror("Command failed");
        exit(1);
    }


    /* Parent process */
    waitpid(pid, NULL, 0);


    if(input_file != -1)
        close(input_file);

    if(output_file != -1)
        close(output_file);
}


/* Execute pipeline */
void execute_pipeline(char ***commands, int ncommands)
{
    int pipes[MAX_ARGS][2];
    pid_t pids[MAX_ARGS];

    int i;
    int j;


    /* Create pipes */
    for(i = 0; i < ncommands - 1; i++)
    {
        if(pipe(pipes[i]) < 0)
        {
            perror("pipe");
            return;
        }
    }


    /* Create processes */
    for(i = 0; i < ncommands; i++)
    {
        pids[i] = fork();


        if(pids[i] < 0)
        {
            perror("fork");
            return;
        }


        if(pids[i] == 0)
        {
            /* Child */


            /*
             * If not first command,
             * take input from previous pipe.
             */
            if(i > 0)
            {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }


            /*
             * If not last command,
             * send output to next pipe.
             */
            if(i < ncommands - 1)
            {
                dup2(pipes[i][1], STDOUT_FILENO);
            }


            /* Close all pipe descriptors */
            for(j = 0; j < ncommands - 1; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }


            /* Execute command */
            execvp(commands[i][0], commands[i]);


            perror("Command failed");
            exit(1);
        }
    }


    /* Parent closes all pipes */
    for(i = 0; i < ncommands - 1; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }


    /* Wait for all children */
    for(i = 0; i < ncommands; i++)
    {
        waitpid(pids[i], NULL, 0);
    }
}


/* Main function */
int main(int argc, char *argv[])
{
    char line[MAX_LINE];
    char hostname[100];


    /*
     * -c option
     *
     * Example:
     * ./PROG1 -c ls -l
     */
    if(argc >= 3 && strcmp(argv[1], "-c") == 0)
    {
        char command[MAX_LINE] = "";
        char *args[MAX_ARGS];
        char *token;

        int count = 0;
        int i;


        /* Combine command arguments */
        for(i = 2; i < argc; i++)
        {
            strcat(command, argv[i]);

            if(i != argc - 1)
                strcat(command, " ");
        }


        /* Convert command into arguments */
        token = strtok(command, " \t");


        while(token != NULL &&
              count < MAX_ARGS - 1)
        {
            args[count++] = token;

            token = strtok(NULL, " \t");
        }


        args[count] = NULL;


        /*
         * Built-in commands are not
         * allowed with -c.
         */
        execute_command(args, count);

        return 0;
    }


    /* Get machine name */
    if(gethostname(hostname, sizeof(hostname)) < 0)
    {
        strcpy(hostname, "unknown");
    }


    /*
     * Main shell loop
     */
    while(1)
    {
        char modified[MAX_LINE * 3];
        char *token;
        char *saveptr1;

        int i;


        /*
         * Display prompt
         *
         * Example:
         * <1 ubuntu>
         */
        printf("<%d %s> ",
               sequence,
               hostname);

        fflush(stdout);


        /* Read input */
        if(fgets(line, sizeof(line), stdin) == NULL)
            break;


        /* Remove newline */
        line[strcspn(line, "\n")] = '\0';


        /* Empty input */
        if(strlen(line) == 0)
        {
            sequence++;
            continue;
        }


        /* Add command to history */
        add_history(line);


        /*
         * Add spaces around special characters:
         *
         * <
         * >
         * |
         * ;
         */
        modified[0] = '\0';


        for(i = 0; line[i] != '\0'; i++)
        {
            if(line[i] == '<' ||
               line[i] == '>' ||
               line[i] == '|' ||
               line[i] == ';')
            {
                strcat(modified, " ");

                strncat(modified,
                        &line[i],
                        1);

                strcat(modified, " ");
            }
            else
            {
                strncat(modified,
                        &line[i],
                        1);
            }
        }


        /*
         * Separate commands using ;
         *
         * Example:
         *
         * ls ; pwd ; date
         *
         * becomes:
         *
         * ls
         * pwd
         * date
         */
        token = strtok_r(modified,
                         ";",
                         &saveptr1);


        while(token != NULL)
        {
            char *args[MAX_ARGS];
            char *word;

            int count = 0;


            /*
             * Separate command into words
             */
            word = strtok(token, " \t");


            while(word != NULL &&
                  count < MAX_ARGS - 1)
            {
                args[count++] = word;

                word = strtok(NULL, " \t");
            }


            args[count] = NULL;


            if(count > 0)
            {
                int has_pipe = 0;


                /*
                 * Check whether pipe exists
                 */
                for(i = 0; i < count; i++)
                {
                    if(strcmp(args[i], "|") == 0)
                    {
                        has_pipe = 1;
                        break;
                    }
                }


                if(has_pipe)
                {
                    char **pipeline[MAX_ARGS];

                    int ncommands = 0;
                    int start = 0;


                    /*
                     * Separate pipeline commands
                     */
                    for(i = 0; i <= count; i++)
                    {
                        if(i == count ||
                           strcmp(args[i], "|") == 0)
                        {
                            if(i > start)
                            {
                                pipeline[ncommands] =
                                    &args[start];

                                ncommands++;
                            }

                            start = i + 1;
                        }
                    }


                    /* Execute pipeline */
                    if(ncommands >= 2)
                    {
                        execute_pipeline(pipeline,
                                          ncommands);
                    }
                }
                else
                {
                    /* Execute normal command */
                    execute_command(args,
                                    count);
                }
            }


            /*
             * Get next command after ;
             */
            token = strtok_r(NULL,
                             ";",
                             &saveptr1);
        }


        /* Next command number */
        sequence++;
    }


    return 0;
}