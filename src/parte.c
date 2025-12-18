#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include "parte.h"
#include "partd.h"
#include "a3_parsing.h"

char foreground_command[INPUT_SIZE] = "";
pid_t foreground_pid = -1;
int global_job_counter = 1;
BackgroundJob *bg_jobs_head = NULL;

// Forward declarations
static BackgroundJob *find_job_by_number(int job_number);
static void move_job_to_foreground(BackgroundJob *job);
// static void send_signal_to_job(BackgroundJob *job, int sig);

// Add a background job

// Print running and stopped background jobs sorted lex by command name
void print_activities()
{
    check_background_jobs();

    // Count jobs
    int count = 0;
    BackgroundJob *temp = bg_jobs_head;
    while (temp)
    {
        count++;
        temp = temp->next;
    }
    if (count == 0)
    {
        printf("No background jobs.\n");
        fflush(stdout);

        return;
    }

    // Collect jobs into array for sorting
    BackgroundJob **jobs = malloc(sizeof(BackgroundJob *) * count);
    if (!jobs)
    {
        perror("malloc");
        return;
    }
    temp = bg_jobs_head;
    for (int i = 0; i < count; i++)
    {
        jobs[i] = temp;
        temp = temp->next;
    }

    // Simple lex sort by command name
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = i + 1; j < count; j++)
        {
            if (strcmp(jobs[i]->command, jobs[j]->command) > 0)
            {
                BackgroundJob *tmp = jobs[i];
                jobs[i] = jobs[j];
                jobs[j] = tmp;
            }
        }
    }

    // Print jobs
    for (int i = 0; i < count; i++)
    {
        printf("[%d] : %s - %s\n", jobs[i]->pid, jobs[i]->command,
               jobs[i]->state == RUNNING ? "Running" : "Stopped");
               fflush(stdout);

    }
    free(jobs);
}

// Send signal to a process and handle error messages

static int send_signal(pid_t pid, int sig)
{
    if (kill(pid, sig) == -1)
    {
        if (errno == ESRCH)
        {
            printf("No such process found\n");
            fflush(stdout);

        }
        else if (errno == EINVAL)
        {
            // Invalid signal number error
            printf("Invalid syntax!\n");
            fflush(stdout);

        }
        else
        {
            perror("kill");
        }
        return -1;
    }
    return 0;
}

// ping command implementation
void ping_command(int argc, char **argv)
{
    if (argc != 3)
    {
        printf("Invalid syntax!\n");
        fflush(stdout);

        return;
    }
    char *endptr;
     
    long pid_long = strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || pid_long <= 0)
    {
        printf("Invalid syntax!\n");
        fflush(stdout);

        return;
    }
    pid_t pid = (pid_t)pid_long;

    long sig_long = strtol(argv[2], &endptr, 10);
    if (*endptr != '\0' || sig_long < 0)
    {
        printf("Invalid syntax!\n");
        fflush(stdout);

        return;
    }
    int sig_to_send = (int)(sig_long % 32);

    if (send_signal(pid, sig_to_send) == 0)
    {
        printf("Sent signal %d to process with pid %d\n", (int)sig_long, (int)pid);
        fflush(stdout);

    }
    
}

// Find job by job_number in linked list
static BackgroundJob *find_job_by_number(int job_number)
{
    BackgroundJob *curr = bg_jobs_head;
    while (curr)
    {
        if (curr->job_number == job_number)
            return curr;
        curr = curr->next;
    }
    return NULL;
}

// Bring job to foreground helper
static void move_job_to_foreground(BackgroundJob *job)
{
    if (!job)
        return;

    pid_t pid = job->pid;
    foreground_pid = pid;

    // Set global command name for SIGTSTP handler
    strncpy(foreground_command, job->command, INPUT_SIZE - 1);
    foreground_command[INPUT_SIZE - 1] = '\0';

    // Send SIGCONT if stopped
    if (job->state == STOPPED)
    {
        if (kill(pid, SIGCONT) == -1)
        {
            perror("kill(SIGCONT)");
            return;
        }
        job->state = RUNNING;
    }

    printf("%s\n", job->command);
    fflush(stdout);


    int status;
    if (waitpid(pid, &status, WUNTRACED) == -1)
    {
        perror("waitpid");
    }

    // After foreground job finishes or stops
    if (WIFSTOPPED(status))
    {
        job->state = STOPPED;
        //printf("[%d] Stopped from fg %s\n", job->job_number, job->command);
        fflush(stdout);

    }
    else
    {
        // Remove job if exited
        remove_background_job(pid);
    }

    // Reset tracking
    foreground_pid = -1;
    foreground_command[0] = '\0';
}

// fg command implementation
void fg_command(int argc, char **argv)
{
    BackgroundJob *job = NULL;
    if (argc == 1)
    {
        // Use most recent background or stopped job (max job_number)
        int max_job = -1;
        BackgroundJob *curr = bg_jobs_head;
        while (curr)
        {
            if (curr->job_number > max_job)
            {
                max_job = curr->job_number;
                job = curr;
            }
            curr = curr->next;
        }
        if (!job)
        {
            printf("from jn == 1");
            printf("No such job\n");
            fflush(stdout);

            return;
        }
    }
    else if (argc == 2)
    {
        //after fg is sent so it gives job number
        int job_num = atoi(argv[0]);
        if (job_num <= 0)
        {
            printf("from jn <= 0 ; %d", job_num);
            printf("No such job\n");
            fflush(stdout);

            return;
        }
        job = find_job_by_number(job_num);
        if (!job)
        {
            printf("from jn not");
            printf("No such job\n");
            fflush(stdout);

            return;
        }
    }
    else
    {
        printf("Invalid syntax!\n");
        return;
    }

    move_job_to_foreground(job);
}

// bg command implementation
void bg_command(int argc, char **argv)
{
     if (argc != 2)  // expect only "1" after skipping "bg"
    {
        printf("Invalid syntax!\n");
        fflush(stdout);
        return;
    }
    //after bg is sent so it gives job number

    int job_num = atoi(argv[0]); 
    if (job_num <= 0)
    {
        printf("No such job\n");
        fflush(stdout);
        return;
    }
    BackgroundJob *job = find_job_by_number(job_num);
    if (!job)
    {
        printf("No such job\n");
        fflush(stdout);

        return;
    }

    if (job->state == RUNNING)
    {
        printf("Job already running\n");
        fflush(stdout);

        return;
    }

    if (kill(job->pid, SIGCONT) == -1)
    {
        perror("kill(SIGCONT)");
        return;
    }

    job->state = RUNNING;
    printf("[%d] %s &\n", job->job_number, job->command);
    fflush(stdout);

}

// Signal handler for Ctrl-C (SIGINT)
void sigint_handler(int sig)
{
    if (foreground_pid > 0)
    {
        kill(foreground_pid, SIGINT);
    }
}

// Signal handler for Ctrl-Z (SIGTSTP)
void sigtstp_handler(int sig)
{
    if (foreground_pid > 0)
    {
        kill(foreground_pid, SIGTSTP);

        // Check if this process is already in background job list
        BackgroundJob *job = NULL;
        BackgroundJob *curr = bg_jobs_head;
        while (curr)
        {
            if (curr->pid == foreground_pid)
            {
                job = curr;
                break;
            }
            curr = curr->next;
        }

        if (!job)
        {
            // Add new job with foreground_command
            add_background_job(global_job_counter++, foreground_pid, foreground_command, STOPPED);
            printf("[%d] Stopped %s\n", global_job_counter - 1, foreground_command);
            fflush(stdout);

        }
        else
        {
            job->state = STOPPED;
            printf("[%d] Stopped %s\n", job->job_number, job->command);
            fflush(stdout);

        }

        // Reset foreground tracking
        foreground_pid = -1;
        foreground_command[0] = '\0';
    }
}



// Handle Ctrl-D (EOF)
void handle_eof()
{
    printf("logout\n");
    fflush(stdout);


    // Kill all child processes
    BackgroundJob *curr = bg_jobs_head;
    while (curr)
    {
        kill(curr->pid, SIGKILL);
        curr = curr->next;
    }

    if (foreground_pid > 0)
        kill(foreground_pid, SIGKILL);

    exit(0);
}

// Install signal handlers for SIGINT and SIGTSTP
 
void install_signal_handlers()
{
    struct sigaction sa_int, sa_tstp;

    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    if (sigaction(SIGINT, &sa_int, NULL) == -1)
    {
        perror("sigaction SIGINT");
        exit(EXIT_FAILURE);
    }

    sa_tstp.sa_handler = sigtstp_handler;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;
    if (sigaction(SIGTSTP, &sa_tstp, NULL) == -1)
    {
        perror("sigaction SIGTSTP");
        exit(EXIT_FAILURE);
    }
}

